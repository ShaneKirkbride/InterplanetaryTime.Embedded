#pragma once

#include <Arduino.h>

struct BatteryStatus
{
  bool ok = false;
  float percent = -1.0f;  // 0..100
  float volts = -1.0f;    // e.g. 4.12
};

class IPowerMonitor
{
public:
  virtual ~IPowerMonitor() = default;

  virtual void begin() = 0;
  virtual void poll() = 0;                 // non-blocking; updates cached status on an interval
  virtual BatteryStatus getStatus() const = 0;
};

class Max17048PowerMonitor final : public IPowerMonitor
{
public:
  explicit Max17048PowerMonitor(uint32_t pollIntervalMs = 5000);

  void begin() override;
  void poll() override;
  BatteryStatus getStatus() const override;

private:
  uint32_t _pollIntervalMs;
  uint32_t _lastPollMs;
  BatteryStatus _status;
};
