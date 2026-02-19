// ItlClient.cpp
#include "ItlClient.h"

#include "Config.h"
#include "NetUtils.h"
#include "TimeUtils.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

#include <time.h>
#include <cstring>

// Keep stack usage predictable.
static const int ITL_MAX_PLANETS = 16;

// Forward decl
static bool TryParseSnapshotUtcEpoch(const char* iso, time_t& outEpoch);

static int FindPlanetIndexByBodyIdLower(const String& bodyIdLower, Planet* planets, int planetCount) {
  const int n = (planetCount > ITL_MAX_PLANETS) ? ITL_MAX_PLANETS : planetCount;
  for (int i = 0; i < n; ++i) {
    // planets[i].idLower is const char*; bodyIdLower is already lowercase
    if (bodyIdLower.equalsIgnoreCase(planets[i].idLower)) {
      return i;
    }
  }
  return -1;
}

static void ConfigureTls(WiFiClientSecure& client) {
  client.setTimeout(12000);

  if (ITL_TLS_INSECURE) {
    client.setInsecure();
    return;
  }

  // CA bundle should be a PEM string in PROGMEM:
  // static const char ITL_CA_BUNDLE[] PROGMEM = R"PEM(... )PEM";
  client.setCACert(ITL_CA_BUNDLE);
}

static bool ReadHttpBody(WiFiClientSecure& client, int contentLength, bool isChunked, String& outBody) {
  outBody = "";
  outBody.reserve(8192);

  if (isChunked) {
    while (client.connected()) {
      String lenLine = client.readStringUntil('\n');
      lenLine.trim();
      if (lenLine.length() == 0) {
        continue;
      }

      const int chunkLen = (int)strtol(lenLine.c_str(), nullptr, 16);
      if (chunkLen <= 0) {
        // Consume trailing CRLF / possible trailer line.
        client.readStringUntil('\n');
        break;
      }

      int remaining = chunkLen;
      while (remaining > 0) {
        char buf[257]; // +1 for null
        const int toRead = (remaining > 256) ? 256 : remaining;
        const int n = (int)client.readBytes((uint8_t*)buf, (size_t)toRead);
        if (n <= 0) {
          break;
        }
        buf[n] = '\0';          // IMPORTANT: null-terminate before treating as C-string
        outBody += buf;
        remaining -= n;
      }

      // Consume CRLF after chunk data
      client.readStringUntil('\n');
    }
  } else if (contentLength >= 0) {
    int remaining = contentLength;
    while (remaining > 0) {
      char buf[257];
      const int toRead = (remaining > 256) ? 256 : remaining;
      const int n = (int)client.readBytes((uint8_t*)buf, (size_t)toRead);
      if (n <= 0) {
        break;
      }
      buf[n] = '\0';
      outBody += buf;
      remaining -= n;
    }
  } else {
    outBody = client.readString();
  }

  // Quick sanity: some proxies prepend junk, so strip to first JSON object.
  const int brace = outBody.indexOf('{');
  if (brace > 0) {
    outBody = outBody.substring(brace);
  }

  return outBody.length() > 0;
}

static bool HttpsGetJson(const IPAddress& ip, const String& uri, String& outBody) {
  WiFiClientSecure client;
  ConfigureTls(client);

  // Prefer hostname connect (SNI / cert verification).
  bool connected = client.connect(ITL_HOST, ITL_PORT);
  if (!connected) {
    Serial.print("[ITL] host connect failed, trying IPv4 ");
    Serial.print(ip);
    Serial.print(":");
    Serial.println(ITL_PORT);

    // In secure mode, connecting by IP can fail hostname verification.
    if (!ITL_TLS_INSECURE) {
      Serial.println("[ITL] Secure mode: skipping IP fallback (hostname verification).");
      return false;
    }

    connected = client.connect(ip, ITL_PORT);
    if (!connected) {
      Serial.println("[ITL] connect() failed");
      return false;
    }
  }

  // Request
  client.print(String("GET ") + uri + " HTTP/1.1\r\n");
  client.print(String("Host: ") + ITL_HOST + "\r\n");
  client.print("Accept: application/json\r\n");
  client.print("Accept-Encoding: identity\r\n"); // avoid gzip/br
  client.print("Connection: close\r\n\r\n");

  // Status line
  String statusLine = client.readStringUntil('\n');
  statusLine.trim();

  if (!statusLine.startsWith("HTTP/1.1 200") && !statusLine.startsWith("HTTP/2 200")) {
    // Drain headers then read a little body for debugging
    while (client.connected()) {
      String line = client.readStringUntil('\n');
      if (line == "\r" || line.length() == 0) break;
    }
    outBody = client.readString();
    Serial.print("[ITL] Non-200: ");
    Serial.println(statusLine);
    Serial.println("[ITL] Body head:");
    Serial.println(outBody.substring(0, 200));
    return false;
  }

  // Headers
  int contentLength = -1;
  bool isChunked = false;

  while (client.connected()) {
    String line = client.readStringUntil('\n');
    if (line == "\r" || line.length() == 0) break;

    String lower = line;
    lower.toLowerCase();

    if (lower.startsWith("content-length:")) {
      contentLength = lower.substring((int)strlen("content-length:")).toInt();
    } else if (lower.startsWith("transfer-encoding:") && lower.indexOf("chunked") >= 0) {
      isChunked = true;
    }
  }

  return ReadHttpBody(client, contentLength, isChunked, outBody);
}

bool FetchItlSnapshot(
  const Site& site,
  Planet* planets,
  int planetCount,
  bool& outShiftApplied,
  uint32_t& inOutSnapshotMs)
{
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  IPAddress ip;
  if (!resolveHostIPv4(ITL_HOST, ip)) {
    return false;
  }

  // Build URI
  String uri = "/api/clock/snapshot";
  uri += "?lat=" + String(site.lat, 6);
  uri += "&lon=" + String(site.lon, 6);
  uri += "&tz=" + urlEncodeTz(site.tz);
  uri += "&shiftWithObserverLongitude=true";

  String payload;
  if (!HttpsGetJson(ip, uri, payload)) {
    return false;
  }

  JsonDocument doc;
  const auto err = deserializeJson(doc, payload);
  if (err) {
    Serial.print("[ITL] JSON parse error: ");
    Serial.println(err.c_str());
    Serial.println("[ITL] payload head:");
    Serial.println(payload.substring(0, 200));
    return false;
  }

  // Age snapshot forward to "now" (if device time is synced).
  time_t snapEpoch = 0;
  time_t nowEpoch  = time(nullptr);

  int ageSec = 0;
  const char* snapUtc = doc["snapshotUtc"] | nullptr;
  if (TryParseSnapshotUtcEpoch(snapUtc, snapEpoch) && nowEpoch > 0) {
    long d = (long)difftime(nowEpoch, snapEpoch);
    ageSec = (d > 0) ? (int)d : 0; // never allow negative
  }

  outShiftApplied = doc["isObserverLongitudeShiftApplied"] | false;

  const uint32_t nowMs = millis();
  const uint32_t prevSnapshotMs = inOutSnapshotMs;

  const int n = (planetCount > ITL_MAX_PLANETS) ? ITL_MAX_PLANETS : planetCount;
  bool seen[ITL_MAX_PLANETS] = { false };

  JsonArray bodies = doc["bodies"].as<JsonArray>();
  for (JsonObject b : bodies) {
    String category = String((const char*)(b["category"] | ""));
    category.toLowerCase();
    if (category != "planet") {
      continue;
    }

    String bodyId = String((const char*)(b["bodyId"] | ""));
    bodyId.toLowerCase();

    const int idx = FindPlanetIndexByBodyIdLower(bodyId, planets, n);
    if (idx < 0 || idx >= n) {
      continue;
    }

    const int64_t ticks = b["localSolarTicks"] | 0LL;
    int newNowSec = WrapDay(ticksToSecondsOfDay(ticks) + ageSec);

    // Monotonic clamp: do not step backwards if we already displayed ahead.
    if (planets[idx].present && prevSnapshotMs != 0) {
      const uint32_t elapsedMs = (uint32_t)(nowMs - prevSnapshotMs);
      const int elapsedSec = (int)(elapsedMs / 1000);

      const int prevNow = WrapDay(planets[idx].baseSeconds + elapsedSec);
      const int diff = SignedDayDiff(newNowSec, prevNow);

      // If new snapshot is behind by > 1 sec, clamp.
      if (diff < -1) {
        newNowSec = prevNow;
      }
    }

    planets[idx].baseSeconds = newNowSec;
    planets[idx].present = true;
    seen[idx] = true;
  }

  // Mark anything not in this snapshot as absent (but keep their last baseSeconds).
  for (int i = 0; i < n; ++i) {
    if (!seen[i]) {
      planets[i].present = false;
    }
  }

  // Treat this as in/out: caller passes previous snapshot ms, we update on success.
  inOutSnapshotMs = nowMs;
  return true;
}

// ---- ISO8601 snapshotUtc parsing (UTC) ----
static bool IsLeapYear(int y) {
  return ((y % 4) == 0) && (((y % 100) != 0) || ((y % 400) == 0));
}

static int DaysInMonth(int y, int m) {
  static const int d[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m == 2 && IsLeapYear(y)) return 29;
  return d[m - 1];
}

// Convert a UTC Y-M-D h:m:s to Unix epoch without relying on timegm()
static bool TryUtcToEpoch(int Y, int M, int D, int h, int m, int s, time_t& outEpoch) {
  if (Y < 1970 || M < 1 || M > 12 || D < 1 || D > 31) return false;
  if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 60) return false;
  if (D > DaysInMonth(Y, M)) return false;

  // Days since 1970-01-01
  long days = 0;
  for (int y = 1970; y < Y; ++y) days += IsLeapYear(y) ? 366 : 365;
  for (int mm = 1; mm < M; ++mm) days += DaysInMonth(Y, mm);
  days += (D - 1);

  const long total = days * 86400L + (long)h * 3600L + (long)m * 60L + (long)s;
  outEpoch = (time_t)total;
  return true;
}

static bool TryParseSnapshotUtcEpoch(const char* iso, time_t& outEpoch) {
  // Accepts: 2026-02-09T16:58:02.3419942+00:00  (we ignore fractional + offset)
  int Y = 0, M = 0, D = 0, h = 0, m = 0, s = 0;
  if (!iso) return false;
  if (sscanf(iso, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &s) != 6) return false;
  return TryUtcToEpoch(Y, M, D, h, m, s, outEpoch);
}
