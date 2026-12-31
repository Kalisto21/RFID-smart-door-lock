// Isi maklumat sendiri. JANGAN upload fail ini ke GitHub atau masukkan dalam report.
#define BLYNK_TEMPLATE_ID "TMPL66eiWe_qP"
#define BLYNK_TEMPLATE_NAME "smart door"
#define BLYNK_AUTH_TOKEN "Bi5vq75TVIvoePLqEJskXuTenmXnrusM"

const char WIFI_SSID[] = "Kalisto";      // ESP32 hanya sokong 2.4 GHz
const char WIFI_PASS[] = "12345678";


// UID kad yang dibenarkan (HURUF BESAR, tanpa ruang). Lihat Serial Monitor.
const char *ALLOWED_UIDS[] = { "0B0E410C" };

// ---- Mobius (oneM2M) ----
const char MOBIUS_URL[] = "http://192.168.1.100:7579/Mobius";  // IP PC yang run Mobius
const char AE_ORIGIN[]  = "SDoorLock";

