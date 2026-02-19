#include "PreferencesStore.h"
#include <math.h>

void PreferencesStore::begin() { _prefs.begin("itl", false); }

int PreferencesStore::getPlanetIndex(int defValue) {
  return _prefs.getInt("planetIdx", defValue);
}

void PreferencesStore::setPlanetIndex(int value) {
  _prefs.putInt("planetIdx", value);
}

bool PreferencesStore::tryGetLocation(Site& site) {
  if (!_prefs.isKey("lat") || !_prefs.isKey("lon") || !_prefs.isKey("tz")) return false;
  site.lat = _prefs.getDouble("lat", 0.0);
  site.lon = _prefs.getDouble("lon", 0.0);
  site.tz  = _prefs.getString("tz", "UTC");
  site.valid = isfinite(site.lat) && isfinite(site.lon) &&
               (site.lat >= -90.0 && site.lat <= 90.0) &&
               (site.lon >= -180.0 && site.lon <= 180.0) &&
               (site.tz.length() > 0);
  return site.valid;
}

void PreferencesStore::setLocation(const Site& site) {
  if (!site.valid) return;
  _prefs.putDouble("lat", site.lat);
  _prefs.putDouble("lon", site.lon);
  _prefs.putString("tz", site.tz);
}
