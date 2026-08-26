# FNK0103 Hermes Homelab Dashboard

Custom touchscreen firmware for Jonny's **Freenove FNK0103, 3.2-inch 240×320 ST7789 ESP32 display**.

## Current state

- Compiles for `ESP32 Dev Module` with Espressif core **3.2.0**.
- Uses Freenove's supplied TFT_eSPI **2.5.43** and 3.2-inch ST7789 setup.
- Boots in **DEMO_MODE**: no Wi-Fi credentials, servers, or infrastructure changes required.
- Renders Overview, Servers, Storage, Printer, and Network pages.
- Bottom touchscreen navigation is implemented.
- Live JSON fetching is implemented but deliberately disabled until a read-only status endpoint is approved and deployed.

## Safest first flash (Arduino IDE)

1. Follow the existing beginner guide to install ESP32 core 3.2.0 and Freenove's two 3.2-inch libraries.
2. Open:

   `firmware/FNK0103_Hermes_Dashboard/FNK0103_Hermes_Dashboard.ino`

3. Select **Tools → Board → ESP32 Dev Module**.
4. Select the board's CH340 COM port.
5. Click **Verify**.
6. Optionally back up the original miner firmware.
7. Click **Upload**.
8. If upload stalls at `Connecting...`, hold BOOT until writing starts.

No passwords need to be entered for the demo build.

## Precompiled demo image

`build/FNK0103_Hermes_Dashboard.ino.merged.bin`

This merged image contains bootloader, partition table, and application. It is intended to be written at address `0x0` with Espressif's esptool. Arduino IDE upload remains the recommended beginner path because it performs the correct board-specific sequence automatically.

## Live status JSON contract

When live mode is enabled, `STATUS_URL` must return:

```json
{
  "hermes": {"online": true, "model": "GPT-5.6"},
  "proxmox": {"online": 2, "total": 2, "guests": 21},
  "nas": {"usage": 78, "pool_online": true},
  "printer": {"name": "CR-10 V2", "active": false, "hotend": 24, "bed": 23},
  "network": {"wan_online": true, "latency_ms": 12}
}
```

To use it later:

1. Copy/edit `config.h`.
2. Set `DEMO_MODE false`.
3. Fill `WIFI_SSID`, `WIFI_PASSWORD`, and `STATUS_URL` locally.
4. Do not commit or share the credential-bearing `config.h`.
5. Recompile and upload.

The endpoint should be read-only, LAN-only, contain no secrets, and expose only the fields above.

## Development verification

Host tests:

```bash
g++ -std=c++17 -Wall -Wextra -Werror tests/status_model_test.cpp -o /tmp/status_model_test
/tmp/status_model_test
g++ -std=c++17 -Wall -Wextra -Werror tests/status_json_test.cpp -o /tmp/status_json_test
/tmp/status_json_test
```

Firmware compile:

```bash
/home/jonny/hermes/tools/arduino-cli/arduino-cli compile \
  --config-file toolchain/arduino-cli.yaml \
  --fqbn esp32:esp32:esp32 \
  --output-dir build \
  firmware/FNK0103_Hermes_Dashboard
```

## What remains hardware-unverified

Compilation proves source/toolchain compatibility. It does **not** yet prove:

- USB upload to this physical board
- Correct display color/order/rotation on this exact unit
- Touchscreen calibration and navigation coordinates
- Live Wi-Fi/status endpoint behavior

The first physical flash is therefore intentionally demo-only and reversible by reflashing the backup or another sketch.
