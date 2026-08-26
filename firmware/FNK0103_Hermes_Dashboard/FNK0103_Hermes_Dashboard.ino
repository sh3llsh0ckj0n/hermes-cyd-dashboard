#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "config.h"
#include "status_model.h"
#include "status_json.h"

TFT_eSPI tft = TFT_eSPI(240, 320);
DashboardStatus status = defaultDemoStatus();
Page currentPage = Page::Overview;
unsigned long lastRefresh = 0;
uint16_t touchX = 0, touchY = 0;

static const uint16_t C_BG = 0x0844;
static const uint16_t C_HEADER = 0x10C7;
static const uint16_t C_PANEL = 0x10E8;
static const uint16_t C_PANEL2 = 0x194A;
static const uint16_t C_LINE = 0x2A0C;
static const uint16_t C_TEXT = 0xEFFF;
static const uint16_t C_MUTED = 0x8492;
static const uint16_t C_CYAN = 0x363E;
static const uint16_t C_GREEN = 0x36D1;
static const uint16_t C_YELLOW = 0xFE6C;
static const uint16_t C_RED = 0xFB2F;

uint16_t statusColor(bool ok) { return ok ? C_GREEN : C_RED; }
uint16_t severityColor(Severity severity) {
  if (severity == Severity::Critical) return C_RED;
  if (severity == Severity::Warning) return C_YELLOW;
  return C_GREEN;
}

void label(const char* text, int x, int y, uint8_t size, uint16_t color) {
  tft.setTextFont(size);
  tft.setTextColor(color, C_PANEL);
  tft.setCursor(x, y);
  tft.print(text);
}

void dot(int x, int y, uint16_t color) { tft.fillCircle(x, y, 5, color); }

void panel(int x, int y, int w, int h) {
  tft.fillRoundRect(x, y, w, h, 6, C_PANEL);
  tft.drawRoundRect(x, y, w, h, 6, C_LINE);
}

void drawHeader() {
  tft.fillRect(0, 0, 320, 32, C_HEADER);
  tft.drawFastHLine(0, 31, 320, C_CYAN);
  tft.setTextColor(C_TEXT, C_HEADER);
  tft.setTextFont(4);
  tft.setCursor(9, 3);
  tft.print("HERMES");
  tft.setTextFont(2);
  tft.setTextColor(C_CYAN, C_HEADER);
  tft.setCursor(91, 10);
  tft.print("HOMELAB");
  dot(282, 15, statusColor(status.hermesOnline));
  tft.setTextColor(statusColor(status.hermesOnline), C_HEADER);
  tft.setCursor(291, 9);
  tft.print(status.hermesOnline ? "LIVE" : "OFF");
}

void drawNavigation() {
  static const char* names[] = {"OVERVIEW", "SERVERS", "STORAGE", "PRINTER", "NET"};
  tft.fillRect(0, 221, 320, 19, C_HEADER);
  for (int i = 0; i < 5; ++i) {
    int x = i * 64;
    tft.setTextFont(1);
    tft.setTextColor(static_cast<int>(currentPage) == i ? C_CYAN : C_MUTED, C_HEADER);
    tft.setCursor(x + 5, 227);
    tft.print(names[i]);
  }
  tft.fillRect(static_cast<int>(currentPage) * 64, 237, 64, 3, C_CYAN);
}

void drawCard(int x, int y, int w, int h, const char* title, const String& value,
              const String& sub, uint16_t color) {
  panel(x, y, w, h);
  label(title, x + 8, y + 7, 1, C_MUTED);
  dot(x + w - 16, y + 14, color);
  label(value.c_str(), x + 8, y + 21, 2, C_TEXT);
  label(sub.c_str(), x + 8, y + h - 15, 1, color);
}

void drawOverview() {
  panel(8, 39, 304, 28);
  bool overall = status.hermesOnline && status.proxmoxOnline == status.proxmoxTotal &&
                 status.nasPoolOnline && status.wanOnline;
  dot(22, 53, statusColor(overall));
  label(overall ? "ALL SYSTEMS NOMINAL" : "ATTENTION NEEDED", 36, 44, 2, C_TEXT);
  label((String(status.proxmoxOnline + 4) + " services online").c_str(), 36, 57, 1, C_MUTED);
  label((String(status.latencyMs) + " ms").c_str(), 264, 48, 1, statusColor(status.wanOnline));

  drawCard(8, 75, 98, 57, "HERMES", status.hermesOnline ? "ONLINE" : "OFFLINE",
           String(status.model) + " - Ready", statusColor(status.hermesOnline));
  drawCard(111, 75, 98, 57, "PROXMOX", String(status.proxmoxOnline) + " / " + status.proxmoxTotal,
           String(status.guestCount) + " guests running", statusColor(status.proxmoxOnline == status.proxmoxTotal));
  drawCard(214, 75, 98, 57, "TRUENAS", String(status.nasUsagePercent) + "%",
           status.nasPoolOnline ? "Pool online" : "Pool offline", severityColor(storageSeverity(status.nasUsagePercent)));

  panel(8, 140, 139, 74);
  label("3D PRINTER", 17, 148, 1, C_MUTED);
  dot(126, 154, statusColor(true));
  label(status.printerName, 17, 166, 2, C_TEXT);
  label(status.printerActive ? "Printing" : "No active print", 17, 186, 1, C_MUTED);
  label((String("Hotend ") + status.hotendC + "C  Bed " + status.bedC + "C").c_str(), 17, 201, 1, C_CYAN);

  panel(154, 140, 158, 74);
  label("NETWORK", 163, 148, 1, C_MUTED);
  dot(290, 154, statusColor(status.wanOnline));
  label(status.wanOnline ? "WAN ONLINE" : "WAN OFFLINE", 163, 166, 2, C_TEXT);
  label((String("pfSense - ") + status.latencyMs + " ms").c_str(), 163, 186, 1, C_MUTED);
  const uint8_t graph[] = {10, 12, 11, 18, 14, 22, 16, 20, 19, 26};
  for (int i = 0; i < 9; ++i)
    tft.drawLine(164 + i * 14, 211 - graph[i] / 2, 164 + (i + 1) * 14, 211 - graph[i + 1] / 2, C_CYAN);
}

void drawDetailPage(const char* title, const char* line1, const char* line2, uint16_t color) {
  panel(8, 42, 304, 166);
  label(title, 20, 55, 4, C_TEXT);
  dot(290, 61, color);
  label(line1, 20, 103, 2, color);
  label(line2, 20, 135, 2, C_MUTED);
  label("Touch OVERVIEW to return", 20, 185, 1, C_CYAN);
}

void redraw() {
  tft.fillScreen(C_BG);
  drawHeader();
  if (currentPage == Page::Overview) drawOverview();
  else if (currentPage == Page::Servers)
    drawDetailPage("SERVERS", (String(status.proxmoxOnline) + " of " + status.proxmoxTotal + " hosts online").c_str(),
                   (String(status.guestCount) + " guests running").c_str(), statusColor(status.proxmoxOnline == status.proxmoxTotal));
  else if (currentPage == Page::Storage)
    drawDetailPage("STORAGE", (String("TrueNAS ") + status.nasUsagePercent + "% used").c_str(),
                   status.nasPoolOnline ? "Pool reports online" : "Pool reports offline", severityColor(storageSeverity(status.nasUsagePercent)));
  else if (currentPage == Page::Printer)
    drawDetailPage("PRINTER", status.printerName, status.printerActive ? "Active print" : "Printer idle", C_GREEN);
  else
    drawDetailPage("NETWORK", status.wanOnline ? "WAN online" : "WAN offline",
                   (String("Latency ") + status.latencyMs + " ms").c_str(), statusColor(status.wanOnline));
  drawNavigation();
}

bool refreshLiveStatus() {
#if DEMO_MODE
  return false;
#else
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  http.begin(STATUS_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) { http.end(); return false; }
  String body = http.getString();
  http.end();
  return applyStatusJson(body.c_str(), status);
#endif
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(C_BG);
#if !DEMO_MODE
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; ++i) delay(250);
  refreshLiveStatus();
#endif
  redraw();
}

void loop() {
  if (tft.getTouch(&touchX, &touchY, 600) && touchY >= 215) {
    Page selected = navPageForX(touchX, 320);
    if (selected != currentPage) {
      currentPage = selected;
      redraw();
    }
    delay(180);
  }
#if !DEMO_MODE
  if (millis() - lastRefresh >= STATUS_REFRESH_MS) {
    lastRefresh = millis();
    if (refreshLiveStatus()) redraw();
  }
#endif
}
