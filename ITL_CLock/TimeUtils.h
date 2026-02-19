#pragma once
#include <Arduino.h>

static String urlEncodeTz(const String& tz) {
  String out;
  for (size_t i = 0; i < tz.length(); ++i) {
    char c = tz[i];
    if (isalnum((unsigned char)c) || c=='-' || c=='_' || c=='.') out += c;
    else if (c == '/') out += "%2F";
    else if (c == ' ') out += "%20";
    else {
      const char* hex = "0123456789ABCDEF";
      out += '%';
      out += hex[(c >> 4) & 0xF];
      out += hex[c & 0xF];
    }
  }
  return out;
}

static int ticksToSecondsOfDay(int64_t ticks) {
  const int64_t TICKS_PER_SECOND = 10000000LL;
  const int64_t SECONDS_PER_DAY = 86400LL;
  int64_t sec = (ticks / TICKS_PER_SECOND) % SECONDS_PER_DAY;
  if (sec < 0) sec += SECONDS_PER_DAY;
  return (int)sec;
}

static String formatHms(int seconds) {
  int hh = (seconds / 3600) % 24;
  int mm = (seconds / 60) % 60;
  int ss = seconds % 60;
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hh, mm, ss);
  return String(buf);
}

static int WrapDay(int sec)
{
  sec %= 86400;
  if (sec < 0) sec += 86400;
  return sec;
}

static int SignedDayDiff(int a, int b)
{
  // returns a-b in range [-43200, +43200]
  int d = WrapDay(a - b);
  if (d > 43200) d -= 86400;
  return d;
}
