# RF Fan & Light Controller

ESP32 + Ai-Thinker **Ra-01 V4.0 (SX1278, 433 MHz)** — capture and replay an OEM ceiling fan/light remote over **OOK**.

The SX1278 natively supports OOK (as well as LoRa). The fan/light link is OOK: the transmitter turns the RF carrier on and off to encode bits. See [docs/protocol.md](docs/protocol.md) and the diagram there.

Control via **phone web UI** (home Wi‑Fi or SoftAP), **wall switches**, or **USB Serial**.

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
src/main.cpp             Serial + loop
src/tx.cpp               RadioLib dio2raw
src/wifi_mgr.cpp         Wi‑Fi manager
src/web_ui.cpp           Mobile UI + API
src/switches.cpp         Debounce + sync pairs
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
