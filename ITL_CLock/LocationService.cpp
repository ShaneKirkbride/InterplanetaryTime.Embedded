#include "LocationService.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>

bool TryResolveLocationFromIpApi(Site& siteOut) {
  if (WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  http.setTimeout(6000);
  http.begin("http://ip-api.com/json/?fields=status,message,lat,lon,timezone");
  int code = http.GET();
  if (code != 200) { http.end(); return false; }

  String payload = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) return false;

  const char* status = doc["status"] | "fail";
  if (strcmp(status, "success") != 0) return false;

  siteOut.lat = doc["lat"].as<double>();
  siteOut.lon = doc["lon"].as<double>();
  siteOut.tz  = String((const char*)doc["timezone"]);
  siteOut.valid = isfinite(siteOut.lat) && isfinite(siteOut.lon) &&
                  (siteOut.lat >= -90.0 && siteOut.lat <= 90.0) &&
                  (siteOut.lon >= -180.0 && siteOut.lon <= 180.0) &&
                  (siteOut.tz.length() > 0);

  return siteOut.valid;
}
