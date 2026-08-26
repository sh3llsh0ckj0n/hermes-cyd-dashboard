#include <cassert>
#include <cstring>
#include <iostream>
#include "../src/status_json.h"

int main() {
  DashboardStatus s = defaultDemoStatus();
  const char* json = R"({"hermes":{"online":false,"model":"gpt-5.5"},"proxmox":{"online":1,"total":2,"guests":18},"nas":{"usage":84,"pool_online":true},"printer":{"name":"CR-10 V2","active":true,"hotend":232,"bed":78},"network":{"wan_online":true,"latency_ms":27}})";
  assert(applyStatusJson(json, s));
  assert(!s.hermesOnline);
  assert(std::strcmp(s.model, "gpt-5.5") == 0);
  assert(s.proxmoxOnline == 1 && s.proxmoxTotal == 2 && s.guestCount == 18);
  assert(s.nasUsagePercent == 84 && s.nasPoolOnline);
  assert(s.printerActive && s.hotendC == 232 && s.bedC == 78);
  assert(s.wanOnline && s.latencyMs == 27);

  DashboardStatus unchanged = defaultDemoStatus();
  assert(!applyStatusJson("not-json", unchanged));
  assert(unchanged.hermesOnline && unchanged.latencyMs == 12);
  std::cout << "status_json_test: PASS\n";
}
