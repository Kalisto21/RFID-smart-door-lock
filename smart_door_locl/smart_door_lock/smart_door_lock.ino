#include "secrets.h"          // mesti sebelum library Blynk
#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <BlynkSimpleEsp32_SSL.h>
#include <SPI.h>
#include <MFRC522.h>
#include <time.h>
#include "onem2m.h"

// ---- Pin ----
const int PIN_SS = 5, PIN_RST = 27;
const int PIN_RELAY = 26, PIN_DOOR = 32;
const int PIN_GREEN = 25, PIN_RED = 33, PIN_BUZZ = 14;

// ---- Masa (ms) ----
const unsigned long UNLOCK_MS = 5000, LOCKOUT_MS = 60000;
const int MAX_FAIL = 3;

MFRC522 rfid(PIN_SS, PIN_RST);
BlynkTimer timer;

bool unlocked = false, lockedOut = false, forcedAlerted = false;
unsigned long unlockAt = 0, lockoutAt = 0;
int fails = 0;
String currentUid;

// Relay is released (not driven HIGH) when locked, so the lock stays secure
// even if the ESP32 reboots or loses power.
void setRelay(bool on) {
  if (on) { pinMode(PIN_RELAY, OUTPUT); digitalWrite(PIN_RELAY, LOW); }
  else    { pinMode(PIN_RELAY, INPUT); }
}

void beep(int times, int ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(PIN_BUZZ, HIGH); delay(ms);
    digitalWrite(PIN_BUZZ, LOW);  delay(80);
  }
}

void logEvent(const String &msg) {
  char ts[24] = "masa-belum-sync";
  struct tm t;
  if (getLocalTime(&t, 10)) strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &t);
  String line = String(ts) + " | " + msg;
  Serial.println(line);
  m2mQueue(line);
  if (Blynk.connected()) {
    Blynk.virtualWrite(V3, line + "\n");
    Blynk.virtualWrite(V1, msg);
  }
}

void unlockDoor() {
  unlocked = true; unlockAt = millis();
  setRelay(true);
  digitalWrite(PIN_GREEN, HIGH);
  beep(1, 150);
  logEvent("AKSES DIBENARKAN uid=" + currentUid);
}

void lockDoor() {
  unlocked = false;
  setRelay(false);
  digitalWrite(PIN_GREEN, LOW);
  logEvent("Pintu dikunci");
}

void deny(const String &reason) {
  fails++;
  digitalWrite(PIN_RED, HIGH); beep(3, 100); digitalWrite(PIN_RED, LOW);
  logEvent("AKSES DITOLAK: " + reason);
  if (fails >= MAX_FAIL) {
    lockedOut = true; lockoutAt = millis();
    digitalWrite(PIN_RED, HIGH);
    logEvent("LOCKOUT 60 saat");
    if (Blynk.connected()) Blynk.logEvent("access_denied", "3 cubaan gagal");
  }
}

bool isAllowed(const String &uid) {
  for (const char *u : ALLOWED_UIDS) if (uid == u) return true;
  return false;
}

void checkCard() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  String uid;
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  if (lockedOut || unlocked) return;
  if (!isAllowed(uid)) { deny("kad tidak dikenali uid=" + uid); return; }

  currentUid = uid;
  fails = 0;
  unlockDoor();
}

BLYNK_CONNECTED() {
  logEvent("Blynk connected");
}

void checkDoor() {
  bool open = digitalRead(PIN_DOOR) == HIGH;   // reed switch: tertutup = LOW
  if (Blynk.connected()) Blynk.virtualWrite(V2, open ? 1 : 0);
  if (open && !unlocked && !forcedAlerted) {
    forcedAlerted = true;
    logEvent("AMARAN: pintu terbuka");
    if (Blynk.connected()) Blynk.logEvent("door_forced", "Pintu dibuka tanpa kebenaran");
    beep(5, 200);
  }
  if (!open) forcedAlerted = false;
}

void setup() {
  Serial.begin(115200);
  setRelay(false);   // terkunci semasa boot
  pinMode(PIN_DOOR, INPUT_PULLUP);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);

  SPI.begin(18, 19, 23, PIN_SS);
  rfid.PCD_Init();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(8 * 3600, 0, "pool.ntp.org");     // waktu Malaysia
  Blynk.config(BLYNK_AUTH_TOKEN);
  timer.setInterval(1000L, checkDoor);
  timer.setInterval(3000L, m2mFlush);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) Blynk.run();
  timer.run();
  checkCard();

  unsigned long now = millis();
  if (unlocked && now - unlockAt >= UNLOCK_MS) lockDoor();
  if (lockedOut && now - lockoutAt >= LOCKOUT_MS) {
    lockedOut = false; fails = 0;
    digitalWrite(PIN_RED, LOW);
    logEvent("Lockout tamat");
  }
}