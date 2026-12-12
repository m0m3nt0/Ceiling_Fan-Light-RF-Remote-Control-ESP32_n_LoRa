

# RF Fan & Light Controller

A normal-looking wall switch for an RF-remote ceiling fan with light.

**Why:** RF ceiling fans are meant to be run from their remote. If you wire a regular wall switch into the fan's mains supply, switching it off kills the receiver and the remote stops working. Leave it on, and the switch on the wall does nothing useful. This project lets you have both.

The wall switch is **not** wired to mains. It's a low-voltage contact read by an **ESP32**, which sends the same 433 MHz command the OEM remote sends, through a **Ra-01 (SX1278)** module. The fan stays permanently powered, so:

- Flipping the wall switch feels natural: it toggles the fan or light.
- The **original remote keeps working**, because the fan is never cut off.
- A phone web UI and USB Serial are extra controls.

```mermaid
flowchart LR
  W[Wall switch] -->|dry contact| E[ESP32]
  P[Phone] -->|Wi‑Fi| E
  E -->|SPI| R[Ra-01 SX1278]
  R -. 433 MHz .-> F[Ceiling fan + light]
  O[Original remote] -. 433 MHz .-> F
```

The Ra-01 is a LoRa module, but here it uses its **OOK** mode (carrier on/off), which is what the remote speaks. Each switch flip sends a **toggle**, like a remote button, so the switch position doesn't show whether the fan is on. See [docs/protocol.md](docs/protocol.md).

### Demo

https://github.com/user-attachments/assets/e81eef45-ef2a-4168-8b1d-661910311594


▶ [Download the demo (MP4, 21 s, with sound)](docs/media/RF-Demo.mp4)

### Features

- **Two wall switches:** one for the fan, one for the light. Flip both together to toggle both. Flip both 3× to reset Wi‑Fi.
- **Phone web UI:** fan on/off, 6 speeds, timers (1/2/4/8 h), breeze, direction, light.
- **Learn your own remote:** Serial capture mode plus scripts that regenerate the pulse data ([docs/capturing.md](docs/capturing.md)).
- **Wi‑Fi setup** from the phone (SoftAP first, then home network, `http://<name>.local`).

### What you need

- ESP32 DevKit + Ai-Thinker Ra-01 (SX1278, 433 MHz) with antenna. One small solder mod: DIO2 → GPIO27 ([docs/pinout.md](docs/pinout.md)).
- One or two plain on/off switches (low voltage, wired to ESP32 GPIO + GND).
- A 5 V USB supply for the ESP32.
- An RF-remote fan whose remote uses 433 MHz OOK. The included captures are for one example remote; yours will need capturing.

> Keep the switch and ESP32 wiring fully separate from mains. Any work on the fan's mains supply should be done by a qualified person.

## Documentation

| Doc | Contents |
|-----|----------|
| [docs/user-guide.md](docs/user-guide.md) | Setup, web UI, switches, Wi‑Fi reset, troubleshooting |
| [docs/capturing.md](docs/capturing.md) | **Learn a new remote** — Serial capture, decode, regenerate pulses |
| [docs/pinout.md](docs/pinout.md) | Wiring, **DIO2 solder mod**, wall switches |
| [docs/firmware.md](docs/firmware.md) | Architecture, NVS, HTTP API, switch state machine |
| [docs/protocol.md](docs/protocol.md) | RF encoding, 14 button frames (example remote), `dio2raw` TX |
| [captures/INDEX.md](captures/INDEX.md) | Example OEM captures (replace for your remote) |

## Hardware (summary)

| Item | Detail |
|------|--------|
| MCU | ESP32 DevKitC / DOIT DevKit V1 |
| Radio | Ai-Thinker Ra-01 V4.0 @ 433 MHz |
| Power | **3.3 V only** |
| Antenna | Required before TX/RX |
| DIO2 mod | Ra-01 **pin 7** → ESP32 **GPIO27** (required for TX) |
| Fan switch | GPIO32 → GND (optional) |
| Light switch | GPIO33 → GND (optional) |

DIO2 is on the module **bottom edge** (antenna side):  
`ANT, GND, 3.3V, RESET, DIO0, DIO1, DIO2, DIO3` — **7th from antenna / 2nd from the right**.  
Full steps: [docs/pinout.md](docs/pinout.md#hardware-modification-solder-dio2).

### Pins

![Wiring diagram](docs/images/wiring.svg)

| Signal | GPIO | Notes |
|--------|------|-------|
| SCK | 18 | |
| MISO | 19 | |
| MOSI | 23 | |
| NSS | 5 | SPI CS |
| RST | 14 | |
| DIO0 | 26 | optional |
| DIO2 | 27 | **required for TX** |
| Fan switch | 32 | dry contact → GND |
| Light switch | 33 | dry contact → GND |

## Quick start

```bash
pio run -t upload --upload-port /dev/cu.usbserial-10
```

1. Copy `include/secrets.h.example` → `include/secrets.h` and set your SoftAP password (gitignored)  
2. Join SoftAP **`FanLight`** / your SoftAP password → **http://192.168.4.1**  
3. Gear → hostname (optional) + home Wi‑Fi → **Save & reboot**  
4. On home Wi‑Fi → **http://FanLight.local** (or your hostname)

Full walkthrough: [docs/user-guide.md](docs/user-guide.md).

### Wall switches (short)

- One switch → RF toggle for fan or light  
- Both within ~150 ms (one finger across both works) = sync pair. Pairs up to 1 s apart chain: 1 → TX both, 2 → nothing, 3 → Wi‑Fi → SoftAP  

### Forget home Wi‑Fi

Wall **3× sync pairs**, or Settings → **Forget Wi‑Fi**, or Serial `wifi reset`.

## Serial

115200 baud: `help` · `send 1`…`14` · `send light_on_off` · `capture` / `capture off` · `wifi reset`

To clone a **different** remote: [docs/capturing.md](docs/capturing.md) (`capture` → save dumps → `decode_captures.py` / `gen_raw_pulses.py`).

## Project layout

```text
include/pins.h           GPIO
include/protocol.h       Device ID + commands
include/raw_pulses.h     dio2raw pulse arrays
include/tx.h             TX queue
include/wifi_mgr.h       SoftAP / STA / mDNS / NVS
include/web_ui.h         HTTP server
include/switches.h       Wall inputs
include/capture.h        Capture mode
src/main.cpp             Serial + loop
src/tx.cpp               RadioLib dio2raw
src/wifi_mgr.cpp         Wi‑Fi manager
src/web_ui.cpp           Mobile UI + API
src/switches.cpp         Debounce + sync pairs
src/capture.cpp          Serial capture (learn a remote)
test/                    Host tests (switch logic, pulse generator)
captures/                Example OEM captures (yours may differ)
scripts/decode_captures.py
scripts/gen_raw_pulses.py
docs/                    Full documentation
```


## Defaults

| Setting | Value |
|---------|--------|
| SoftAP / hostname | `FanLight` (configurable) |
| SoftAP password | from `include/secrets.h` (local) or public default `changeme` |
| SoftAP IP | `192.168.4.1` |
| Home URL | `http://&lt;hostname&gt;.local` |
| RF TX | `dio2raw` @ 433.92 MHz |

## License

[MIT](LICENSE). Libraries fetched by PlatformIO keep their own licenses (RadioLib: MIT; AsyncTCP, ESPAsyncWebServer: LGPL-3.0).
