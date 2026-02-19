#pragma once
#include <Preferences.h>
#include "Models.h"

class PreferencesStore {
public:
  void begin();
  int getPlanetIndex(int defValue);
  void setPlanetIndex(int value);

  bool tryGetLocation(Site& site);
  void setLocation(const Site& site);

private:
  Preferences _prefs;
};
