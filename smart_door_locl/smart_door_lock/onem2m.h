#pragma once
#include <HTTPClient.h>

// Struktur: Mobius / SmartDoorLock (AE) / accesslog (container) / contentInstance
int m2mPost(const String &url, int ty, const String &body) {
  static unsigned long ri = 0;
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(1500);
  http.setTimeout(1500);
  if (!http.begin(client, url)) return -1;
  http.addHeader("Accept", "application/json");
  http.addHeader("X-M2M-RI", "req" + String(millis()) + "-" + String(++ri));
  http.addHeader("X-M2M-RVI", "2a");
  http.addHeader("X-M2M-Origin", AE_ORIGIN);
  http.addHeader("Content-Type", "application/json;ty=" + String(ty));
  int code = http.POST(body);
  Serial.printf("oneM2M ty=%d -> HTTP %d\n", ty, code);
  http.end();
  return code;
}

// Cipta AE dan container. 201 = dicipta, 409 = sudah wujud
bool m2mSetup() {
  int a = m2mPost(MOBIUS_URL, 2,
    "{\"m2m:ae\":{\"rn\":\"SmartDoorLock\",\"api\":\"N.smartdoor\",\"rr\":false,\"srv\":[\"2a\"]}}");
  if (a != 201 && a != 409) return false;
  // mia = 13 minggu dalam saat
  int c = m2mPost(String(MOBIUS_URL) + "/SmartDoorLock", 3,
    "{\"m2m:cnt\":{\"rn\":\"accesslog\",\"mia\":7862400}}");
  return c == 201 || c == 409;
}

// Baris log disimpan dalam queue supaya tidak hilang bila server offline sekejap
const int QSIZE = 20;
String q[QSIZE];
int qHead = 0, qCount = 0;
bool m2mReady = false;

void m2mQueue(const String &line) {
  if (qCount == QSIZE) { qHead = (qHead + 1) % QSIZE; qCount--; }  // buang yang lama
  q[(qHead + qCount) % QSIZE] = line;
  qCount++;
}

void m2mFlush() {   // hantar satu rekod setiap kali
  if (WiFi.status() != WL_CONNECTED || qCount == 0) return;
  if (!m2mReady) { m2mReady = m2mSetup(); return; }
  int code = m2mPost(String(MOBIUS_URL) + "/SmartDoorLock/accesslog", 4,
    "{\"m2m:cin\":{\"con\":\"" + q[qHead] + "\"}}");
  if (code == 201) { qHead = (qHead + 1) % QSIZE; qCount--; }
  else m2mReady = false;
}
