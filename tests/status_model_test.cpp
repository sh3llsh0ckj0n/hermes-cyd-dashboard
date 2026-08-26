#include <cassert>
#include <cstring>
#include <iostream>
#include "../src/status_model.h"

int main() {
  assert(storageSeverity(77) == Severity::Healthy);
  assert(storageSeverity(78) == Severity::Warning);
  assert(storageSeverity(90) == Severity::Critical);

  DashboardStatus s = defaultDemoStatus();
  assert(s.hermesOnline);
  assert(s.proxmoxOnline == 2);
  assert(s.proxmoxTotal == 2);
  assert(s.nasUsagePercent == 78);
  assert(std::strcmp(s.printerName, "CR-10 V2") == 0);
  assert(s.wanOnline);
  assert(s.latencyMs == 12);

  assert(navPageForX(0, 320) == Page::Overview);
  assert(navPageForX(63, 320) == Page::Overview);
  assert(navPageForX(64, 320) == Page::Servers);
  assert(navPageForX(319, 320) == Page::Network);
  assert(navPageForX(500, 320) == Page::Network);

  std::cout << "status_model_test: PASS\n";
  return 0;
}
