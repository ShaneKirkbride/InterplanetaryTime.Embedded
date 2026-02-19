#pragma once
#include <WiFi.h>

bool wifiEnsureConnected(const char* ssid, const char* pass);
bool resolveHostIPv4(const char* host, IPAddress& outIp);
bool SyncTimeOnce();
bool EnsureTimeSyncedUtc(uint32_t timeoutMs);