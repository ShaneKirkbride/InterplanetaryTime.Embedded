#include "NetUtils.h"
#include <time.h>

bool wifiEnsureConnected(const char* ssid, const char* pass) {
  if (WiFi.status() == WL_CONNECTED) return true;

  WiFi.disconnect(true);
  delay(50);
  WiFi.begin(ssid, pass);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < 15000) {
    delay(250);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool resolveHostIPv4(const char* host, IPAddress& outIp) {
  if (!WiFi.hostByName(host, outIp)) return false;
  return true;
}

bool SyncTimeOnce() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  const uint32_t start = millis();
  time_t now = 0;

  while ((millis() - start) < 10000) {
    time(&now);
    if (now > 1700000000) { // ~2023; means time is set
      return true;
    }
    delay(250);
  }
  return false;
}

#include <time.h>

bool EnsureTimeSyncedUtc(uint32_t timeoutMs)
{
  // UTC (no offset). You can add more servers if you want.
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");

  const uint32_t start = millis();
  while ((millis() - start) < timeoutMs) {
    time_t now = time(nullptr);
    if (now > 1700000000) { // sanity threshold (~2023)
      return true;
    }
    delay(200);
  }
  return false;
}
