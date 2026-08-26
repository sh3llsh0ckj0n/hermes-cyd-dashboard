#pragma once
#include <cctype>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "status_model.h"

inline const char* jsonValue(const char* json, const char* key) {
  static char pattern[48];
  std::snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  const char* p = std::strstr(json, pattern);
  if (!p) return nullptr;
  p = std::strchr(p + std::strlen(pattern), ':');
  if (!p) return nullptr;
  do { ++p; } while (*p && std::isspace(static_cast<unsigned char>(*p)));
  return p;
}

inline bool jsonBool(const char* json, const char* key, bool& value) {
  const char* p = jsonValue(json, key);
  if (!p) return false;
  if (std::strncmp(p, "true", 4) == 0) { value = true; return true; }
  if (std::strncmp(p, "false", 5) == 0) { value = false; return true; }
  return false;
}

inline bool jsonInt(const char* json, const char* key, int& value) {
  const char* p = jsonValue(json, key);
  if (!p || (!std::isdigit(static_cast<unsigned char>(*p)) && *p != '-')) return false;
  value = std::atoi(p);
  return true;
}

inline bool jsonString(const char* json, const char* key, char* out, size_t outSize) {
  const char* p = jsonValue(json, key);
  if (!p || *p != '"' || outSize == 0) return false;
  ++p;
  const char* end = std::strchr(p, '"');
  if (!end) return false;
  size_t n = static_cast<size_t>(end - p);
  if (n >= outSize) n = outSize - 1;
  std::memcpy(out, p, n);
  out[n] = '\0';
  return true;
}

inline const char* jsonObject(const char* json, const char* objectName) {
  const char* p = jsonValue(json, objectName);
  return (p && *p == '{') ? p : nullptr;
}

inline bool applyStatusJson(const char* json, DashboardStatus& status) {
  if (!json || *json != '{' || !std::strchr(json, '}')) return false;
  DashboardStatus next = status;
  const char* section;
  int value;

  section = jsonObject(json, "hermes");
  if (!section || !jsonBool(section, "online", next.hermesOnline) ||
      !jsonString(section, "model", next.model, sizeof(next.model))) return false;

  section = jsonObject(json, "proxmox");
  if (!section || !jsonInt(section, "online", value)) return false;
  next.proxmoxOnline = static_cast<uint8_t>(value);
  if (!jsonInt(section, "total", value)) return false;
  next.proxmoxTotal = static_cast<uint8_t>(value);
  if (!jsonInt(section, "guests", value)) return false;
  next.guestCount = static_cast<uint8_t>(value);

  section = jsonObject(json, "nas");
  if (!section || !jsonInt(section, "usage", value)) return false;
  next.nasUsagePercent = static_cast<uint8_t>(value);
  if (!jsonBool(section, "pool_online", next.nasPoolOnline)) return false;

  section = jsonObject(json, "printer");
  if (!section || !jsonString(section, "name", next.printerName, sizeof(next.printerName)) ||
      !jsonBool(section, "active", next.printerActive) || !jsonInt(section, "hotend", next.hotendC) ||
      !jsonInt(section, "bed", next.bedC)) return false;

  section = jsonObject(json, "network");
  if (!section || !jsonBool(section, "wan_online", next.wanOnline) ||
      !jsonInt(section, "latency_ms", value)) return false;
  next.latencyMs = static_cast<uint16_t>(value);

  status = next;
  return true;
}