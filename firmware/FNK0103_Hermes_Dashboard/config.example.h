#pragma once

// Start in safe demo mode: no Wi-Fi credentials are needed.
#define DEMO_MODE true

// To enable live mode later, change DEMO_MODE to false, then fill these in.
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define STATUS_URL "http://192.168.4.11:8088/status.json"

#define STATUS_REFRESH_MS 15000
