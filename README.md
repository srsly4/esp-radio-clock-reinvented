# Radiobudzik — ESP32 firmware

ESP32-based Bluetooth A2DP audio sink and alarm clock, built into an old radio clock case. Receives audio over Bluetooth Classic, outputs it via I2S to an external DAC/amplifier, syncs time over NTP, and drives a 4-digit 7-segment display and physical buttons through two Arduino Nano peripheral MCUs.

See [docs/architecture.md](docs/architecture.md) for a full description of the system architecture.

## Hardware

| Board | Role |
|---|---|
| ESP32-CAM | Main controller — Bluetooth A2DP sink, AVRCP, WiFi/NTP, I2S, UART |
| Arduino Nano (display) | Drives the 4-digit 7-segment LCD; receives 10-byte packets over UART |
| Arduino Nano (input) | Reads 7 buttons + rotary encoder; sends 1-byte event codes over UART |

**Key pin assignments (ESP32):**

| Signal | GPIO |
|--------|------|
| UART TX → display MCU | 13 |
| UART RX ← input MCU | 12 |
| I2S BCK | 4 |
| I2S LRCK/WS | 14 |
| I2S DATA | 2 |
| Amplifier mute | 15 |

## Setup

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Clone the repo and open the project folder.
3. Copy `include/wifi_credentials.h.example` to `include/wifi_credentials.h` and fill in your Wi-Fi credentials:
   ```c
   #define WIFI_AP_NAME "your_ssid"
   #define WIFI_AP_PASS "your_password"
   ```
   This file is gitignored and will never be committed.
4. Build and flash:
   ```sh
   pio run -e esp32cam -t upload
   ```
5. Flash the Arduino sketches separately:
   - `components/display-controller/` → display Arduino Nano
   - `components/input-controller/` → input Arduino Nano

## Development Notes

- Target board: `esp32cam` (4 MB flash, 4 MB PSRAM, custom partition table in `partitions.csv`).
- PSRAM is required — the audio ring buffer (128 KB) is allocated there.
- Monitor: `pio device monitor` at 115200 baud.
- All UART communication (both Arduinos) runs on UART1 at 9600 baud, 8N1.
- WiFi is used only for NTP time sync (timezone: `CET-1CEST`).
