#pragma once
#include <Arduino.h>
#include <time.h>
#include "Models.h"

bool FetchItlSnapshot(
  const Site& site,
  Planet* planets,
  int planetCount,
  bool& outShiftApplied,
  uint32_t& inOutSnapshotMs);

static bool TryParseSnapshotUtcEpoch(const char* iso, time_t& outEpoch);