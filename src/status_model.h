#pragma once
#include <cstdint>

enum class Severity : uint8_t { Healthy, Warning, Critical };
enum class Page : uint8_t { Overview, Servers, Storage, Printer, Network };

struct DashboardStatus {
  bool hermesOnline;
  char model[20];
  uint8_t proxmoxOnline;
  uint8_t proxmoxTotal;
  uint8_t guestCount;
  uint8_t nasUsagePercent;
  bool nasPoolOnline;
  char printerName[24];
  bool printerActive;
  int hotendC;
  int bedC;
  bool wanOnline;
  uint16_t latencyMs;
};

inline Severity storageSeverity(uint8_t usagePercent) {
  if (usagePercent >= 90) return Severity::Critical;
  if (usagePercent >= 78) return Severity::Warning;
  return Severity::Healthy;
}

inline DashboardStatus defaultDemoStatus() {
  return {true, "GPT-5.6", 2, 2, 21, 78, true, "CR-10 V2", false, 24, 23, true, 12};
}

inline Page navPageForX(int x, int screenWidth) {
  if (x < 0) x = 0;
  if (x >= screenWidth) x = screenWidth - 1;
  int slot = (x * 5) / screenWidth;
  return static_cast<Page>(slot);
}
