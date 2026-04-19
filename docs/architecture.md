
# Radiobudzik — Architecture

A Bluetooth A2DP audio sink and alarm clock built into an old radio clock case. It receives audio over Bluetooth Classic, outputs it through I2S to an external DAC/amplifier, synchronises time via SNTP over WiFi, and exposes a 4-digit 7-segment display and physical controls through two Arduino peripheral MCUs.

---

## Hardware

Three microcontroller boards are installed in the old radio clock case:

| Board | Role | Source |
|---|---|---|
| **ESP32-CAM** | Main controller — WiFi, Bluetooth, I2S audio, UART coordination | `src/` |
| **Arduino Nano** (display) | Drives the 4-digit 7-segment LCD; receives commands over UART | `components/display-controller/` |
| **Arduino Nano** (input) | Reads 7 buttons and a rotary encoder; sends commands over UART | `components/input-controller/` |

Both Arduinos communicate with the ESP32 over a single **UART1 bus** (9600 baud, 8N1):
- **TX (GPIO13)** → Display controller (command packets)
- **RX (GPIO12)** ← Input controller (1-byte event codes)

---

## Component Interaction

```
┌──────────────────────────────────────────────────────────┐
│                      ESP32-CAM                           │
│                                                          │
│  app_main()                                              │
│    ├─ NVS init                                           │
│    ├─ UART1 setup (GPIO12=RX, GPIO13=TX, 9600 baud)      │
│    ├─ start_display_task() ─── UART1 TX ──► Display MCU  │
│    ├─ uart_aux_rx_task()   ◄── UART1 RX ── Input MCU     │
│    │    └─ 0x31/0x32 → volume_set_by_local_host()        │
│    ├─ wifi_init_sta() → SNTP → system clock              │
│    └─ Bluetooth Classic (A2DP Sink + AVRCP CT/TG)        │
│         └─ bt_app_a2d_data_cb()                          │
│              └─ write_ringbuf() (128 KB in PSRAM)        │
│                   └─ bt_i2s_task_handler()               │
│                        ├─ SW volume scaling (×vol/512)   │
│                        └─ i2s_channel_write()            │
│                             BCK=GPIO4, LRCK=GPIO14       │
│                             DATA=GPIO2, MUTE=GPIO15      │
└──────────────────────────────────────────────────────────┘
          UART 9600 8N1                  UART 9600 8N1
                │                              │
  ┌─────────────▼──────────┐    ┌──────────────▼────────────┐
  │    Display Arduino     │    │      Input Arduino        │
  │  (display-controller)  │    │   (input-controller)      │
  │  4-digit 7-seg LCD     │    │   7 buttons + rotary enc  │
  │  multiplexed direct    │    │   debounced; sends 1-byte │
  │  segment drive         │    │   command codes on event  │
  └────────────────────────┘    └───────────────────────────┘
```

---

## ESP32 Firmware (`src/`)

### `main.c` — Application Entry Point

Initialises all subsystems in sequence:

1. **NVS** (`setup_nvs`) — required by Bluetooth stack
2. **UART1** (`setup_aux_uart`) — 9600 baud, GPIO12/13
3. **Display task** (`start_display_task`)
4. **WiFi STA** (`wifi_init_sta`) — credentials from `include/wifi_credentials.h`
5. **SNTP** (`obtain_time`) — timezone `CET-1CEST`, servers `time.google.com` / `pool.ntp.org`, up to 15 retries
6. **Bluetooth Classic** — BLE memory released, SSP enabled with I/O capability `ESP_BT_IO_CAP_IO`, legacy PIN `1234`
7. **A2DP stack** — dispatches `BT_APP_EVT_STACK_UP` to start audio

The `uart_aux_rx_task` permanently reads single-byte commands from the input controller:

| Byte | Action |
|------|--------|
| `0x31` | Decrement volume |
| `0x32` | Increment volume |
| `0x20`–`0x25`, `0x30` | Received but not yet handled (logged as unknown) |

### `bt_core.c` — Bluetooth Application Task & I2S Output

- **Message dispatch**: a FreeRTOS queue accepts `bt_app_msg_t` structs; a dedicated task (priority 10, stack 3072 B) processes callbacks.
- **Audio ring buffer**: 128 KB allocated in **PSRAM** (`MALLOC_CAP_SPIRAM`). Three states:
  - `PREFETCHING` — buffer filling; I2S waits for 96 KB watermark
  - `PROCESSING` — normal playback
  - `DROPPING` — overflow; incoming data discarded
- **I2S write task** (`bt_i2s_task_handler`): reads up to 1440 bytes per chunk, applies software volume (`sample × s_volume / 512`), writes to I2S DMA.
- **Mute GPIO** (GPIO15, active-high): unmuted on startup, muted on Bluetooth shutdown.

### `bt_sink_av.c` — A2DP Sink + AVRCP Controller/Target

Configures the I2S driver (I2S0, Philips standard, pins above) and registers callbacks for:

- **A2DP events**: installs/uninstalls the I2S driver on connect/disconnect; reconfigures sample rate (16000 / 32000 / 44100 / 48000 Hz) from SBC codec negotiation; becomes non-discoverable while connected.
- **A2DP data callback**: funnels received PCM into the ring buffer via `write_ringbuf()`.
- **AVRCP Controller**: queries peer capabilities, requests track metadata (title, artist, album, genre), registers for playback status and position notifications.
- **AVRCP Target**: handles absolute volume commands from the remote (`volume_set_by_controller`), responds to volume change registration and passthrough commands.

Volume is stored in `s_volume` (0–127, `0x7F` = 100%) and exported to `display.c`.

### `display.c` — Display Task

A FreeRTOS task (priority 7, stack 4096 B) that periodically sends **10-byte packets** over UART1 to the display controller.

**Display modes:**

| Constant | Value | Behaviour | Update interval |
|---|---|---|---|
| `DISPLAY_MODE_BOOT` | `0x00` | Boot animation | 500 ms |
| `DISPLAY_MODE_CLOCK` | `0x01` | Current time (HH:MM) | 5 s |
| `DISPLAY_MODE_BT_PAIR` | `0x02` | Pairing indication | — (defined, unused) |
| `DISPLAY_MODE_VOLUME` | `0x03` | Volume percentage | 100 ms; reverts to clock 2 s after last change |

**UART Display Packet (10 bytes, 5 × [command, argument] pairs):**

| Bytes | Command | Argument |
|-------|---------|----------|
| 0–1 | `0x01` | 7-seg bitmask for digit 1 |
| 2–3 | `0x02` | 7-seg bitmask for digit 2 |
| 4–5 | `0x03` | 7-seg bitmask for digit 3 |
| 6–7 | `0x04` | 7-seg bitmask for digit 4 |
| 8–9 | `0x10` | `0x00` colon off / `0x01` colon on |

7-segment encoding (index = digit 0–9): `0x3F 0x06 0x5B 0x4F 0x66 0x6D 0x7D 0x07 0x7F 0x6F`

Special glyphs used: `c` = `0x58`, `o` = `0x5C`, `n` = `0x37`, `v/u` = `0x1C`

---

## Arduino Components

### `components/display-controller/` — Display Arduino

- Drives a **4-digit 7-segment LCD** via direct multiplexed segment/cathode drive (no shift register).
- Two cathode groups: G1 (pin 11) and G2 (pin 12); 14 anode pins mapped through `get_cathode_port()` / `get_anode_port()`.
- Main loop alternates between the two cathode groups with a 10 ms delay (software multiplexing).
- Receives 2-byte `[command, argument]` pairs from the ESP32 at 9600 baud. Commands `0x01`–`0x04` set the segment bitmask for each digit; `0x10` controls the colon separator.

### `components/input-controller/` — Input Arduino

- Reads **7 buttons** (with debouncing) and a **rotary encoder**.
- Sends a single command byte to the ESP32 at 9600 baud on each event.

| Input | Pin | Code |
|-------|-----|------|
| ALARM button | 7 | `0x20` |
| SLEEP button | 3 | `0x21` |
| TIME button | 6 | `0x22` |
| HOUR button | 4 | `0x23` |
| MINUTE button | 5 | `0x24` |
| SNOOZE button | 2 | `0x25` |
| MUTE button | 12 | `0x30` |
| Rotary encoder CW | 10/11 | `0x32` |
| Rotary encoder CCW | 10/11 | `0x31` |

---

## Build Configuration

- **Platform**: Espressif ESP32, `espressif32 @ 6.10.0`
- **Board**: `esp32cam` (4 MB flash, 4 MB PSRAM)
- **Framework**: ESP-IDF
- **Partition table** (`partitions.csv`):

| Partition | Type | Size |
|-----------|------|------|
| nvs | data/nvs | 24 KB |
| phy_init | data/phy | 4 KB |
| factory | app | 2 MB |

No OTA partitions — factory only.

---

## Known Gaps & Notes

- **Button commands 0x20–0x30** (alarm, sleep, time-set, snooze, mute) are received but not yet handled on the ESP32 side — alarm/timer features are not implemented.
- **`DISPLAY_MODE_BT_PAIR`** (`0x02`) is defined but never activated by any code path.
- **Volume range**: AVRCP uses 0–127 but `uart_aux_rx_task` increments a raw `uint8_t` up to 255. Values above 127 will produce unexpected levels with the `×vol/512` scaling formula.
- **WiFi credentials** are compile-time `#define` macros in `include/wifi_credentials.h` — this file is gitignored (see `wifi_credentials.h.example`). Never commit it.
- **PSRAM is required**: the 128 KB audio ring buffer is allocated in PSRAM. The firmware will not function correctly without it.


