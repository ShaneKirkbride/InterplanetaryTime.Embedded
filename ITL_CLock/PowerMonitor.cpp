#include "PowerMonitor.h"

#include <Wire.h>
#include <Adafruit_MAX1704X.h>

static Adafruit_MAX17048 s_fuelGauge;

Max17048PowerMonitor::Max17048PowerMonitor(uint32_t pollIntervalMs)
  : _pollIntervalMs(pollIntervalMs),
    _lastPollMs(0),
    _status()
{
}

void Max17048PowerMonitor::begin()
{
  // NOTE: On this Feather, the I2C power domain is often enabled via TFT_I2C_POWER.
  // Your displayInit(tft) likely already does this. If not, enable it there (preferred),
  // or here (but that couples power monitor to display pins).
  Wire.begin();

  _status.ok = s_fuelGauge.begin(&Wire);
  _lastPollMs = millis();

  if (_status.ok)
  {
    _status.percent = s_fuelGauge.cellPercent();
    _status.volts = s_fuelGauge.cellVoltage();
  }
  else
  {
    _status.percent = -1.0f;
    _status.volts = -1.0f;
  }
}

void Max17048PowerMonitor::poll()
{
  if (!_status.ok)
  {
    // If it failed at startup, don’t spam I2C. You can re-try occasionally if you want.
    return;
  }

  const uint32_t now = millis();
  if ((now - _lastPollMs) < _pollIntervalMs)
  {
    return;
  }

  _lastPollMs = now;

  // Cached reads
  _status.percent = s_fuelGauge.cellPercent();
  _status.volts = s_fuelGauge.cellVoltage();
}

BatteryStatus Max17048PowerMonitor::getStatus() const
{
  return _status;
}
