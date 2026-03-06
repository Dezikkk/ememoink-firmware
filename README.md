# eMemo.ink — Firmware

Firmware for the **eMemo.ink** device based on ESP32 with an 800×480 tricolor e-ink display. The device fetches upcoming Google Calendar events via a self-hosted backend, displays them on screen, then enters deep sleep.

## Requirements

- [PlatformIO](https://platformio.org/) (CLI or VSCode extension)
- Board: `esp32dev`
- Framework: Arduino

## Configuration

All parameters are defined in [include/config.h](include/config.h).
*Copy `config.h.example` to `config.h` and fill in your values.*

| Constant | Default | Description |
|---|---|---|
| `APP_VERSION` | `"0.1"` | Application version |
| `BACKEND_BASE_URL` | — | Backend server URL |
| `SLEEP_DURATION_MIN` | `1` | Deep sleep duration in minutes |
| `MAX_EVENTS` | `15` | Maximum number of events to display |
| `NTP_SERVER_1` | `pool.ntp.org` | Primary NTP server |
| `NTP_SERVER_2` | `time.google.com` | Fallback NTP server |
| `WIFI_AP_SSID` | `eMemo.ink-01` | SSID used in AP configuration mode |

## Hardware

| Pin | Function |
|---|---|
| GPIO 27 | e-ink CS |
| GPIO 14 | e-ink DC |
| GPIO 12 | e-ink RST |
| GPIO 13 | e-ink BUSY |
| GPIO 18 | SPI SCK |
| GPIO 23 | SPI MOSI |

Display: **GDEW075Z08** (800×480, tricolor B/W/R), driver GxEPD2_750c_Z08.

## Build & Flash

```bash
# Compile
pio run

# Upload to device
pio run --target upload

# Serial monitor (115200 baud)
pio device monitor
```

## Application Flow

```
INITIALIZING
    → CONNECTING_WIFI
    → CHECKING_API_HEALTH
    → CHECKING_AUTH
        ├── not paired → PAIRING (polling every X seconds)
        └── paired     → FETCHING_DATA
    → DISPLAYING
    → SLEEPING (deep sleep, wakes after SLEEP_DURATION_MIN)
```

### Pairing (first boot)

1. Device initiates pairing via the backend using Google Device Flow.
2. A URL and code are shown on screen — enter them in your Google account.
3. After authorization, the `auth_blob` (encrypted token) is saved to NVS.
4. On subsequent boots the device uses the stored token — no re-pairing needed.

### Token Refresh

The backend automatically refreshes the Google token when it is about to expire (5-minute buffer) and returns a new `auth_blob`, which the device saves to NVS.
