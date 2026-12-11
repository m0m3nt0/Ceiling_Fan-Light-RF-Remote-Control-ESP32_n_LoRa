# Firmware architecture

PlatformIO / Arduino-ESP32 project. Build: `pio run` · Upload: `pio run -t upload`.

## Modules

| File | Role |
|------|------|
| [`src/main.cpp`](../src/main.cpp) | `setup`/`loop`, Serial commands |
| [`src/tx.cpp`](../src/tx.cpp) | RadioLib OOK continuous TX (`dio2raw`), TX queue |
| [`src/wifi_mgr.cpp`](../src/wifi_mgr.cpp) | SoftAP / STA, NVS Preferences, mDNS |
| [`src/web_ui.cpp`](../src/web_ui.cpp) | Async HTTP UI + JSON API |
| [`src/switches.cpp`](../src/switches.cpp) | Debounce, solo TX, sync-pair / Wi‑Fi reset |
| [`include/pins.h`](../include/pins.h) | GPIO map |
| [`include/protocol.h`](../include/protocol.h) | Device ID + 9-bit commands |
| [`include/raw_pulses.h`](../include/raw_pulses.h) | Raw µs captures for each button |

### Libraries (`platformio.ini`)

- `jgromes/RadioLib`
- `ESP32Async/AsyncTCP`
- `ESP32Async/ESPAsyncWebServer`

---

## Boot sequence

```mermaid
flowchart TD
  boot[Boot] --> radio[radioBegin SPI + standby]
  radio --> sw[switchesBegin]
  sw --> wifi[wifiMgrBegin]
  wifi --> creds{NVS has SSID?}
  creds -->|yes| sta[Try STA 20s]
  sta -->|OK| mdns[mDNS hostname.local]
  sta -->|fail| ap[SoftAP hostname]
  creds -->|no| ap
  ap --> mdns2[mDNS + 192.168.4.1]
  mdns --> http[webUiBegin :80]
  mdns2 --> http
  http --> loop[loop: Serial / switches / TX queue]
```

---

## RF TX (`dio2raw`)

1. `prepareOokTxDirect()` — FSK/OOK @ 433.92 MHz, `transmitDirect()`, DATA on GPIO27  
2. Replay `RAW_BY_BUTTON[index]` pulse array (`+mark` / `-space` µs) × `TX_REPEATS`  
3. `radioIdle()` — standby, DIO2 as input  

All sources share **`requestTransmit(index0)`** → small queue (depth 4) → `serviceTxQueue()` → `transmitButton()`.

Web / Serial / switches never call RadioLib concurrently.

---

## Wi‑Fi & NVS

**Namespace:** `wifi` (Preferences)

| Key | Meaning |
|-----|---------|
| `ssid` | Home network |
| `pass` | Home password |
| `host` | Hostname (default `FanLight`) |

### SoftAP

- SSID = **hostname**
- Password = `WIFI_AP_PASS` from [`include/secrets.h`](../include/secrets.h) (gitignored) or public default `changeme`
- IP = `192.168.4.1`

### Station

- `WiFi.setHostname(hostname)`
- mDNS: `http://&lt;hostname&gt;.local` (HTTP service on port 80)

### APIs

- `wifiMgrSaveConfig(ssid, pass, hostname)` — empty SSID = hostname-only; blank pass with same SSID keeps old pass; then reboot  
- `wifiMgrClearAndReboot()` — removes `ssid`/`pass`, **keeps** `host`

Hostname rules: 1–31 chars, start with letter, `[A-Za-z0-9-]`, no trailing hyphen.

---

## HTTP API

| Method | Path | Body / notes |
|--------|------|----------------|
| GET | `/` | Mobile control UI |
| GET | `/setup` | Redirects to `/?settings=1` |
| GET | `/api/status` | JSON: switch + network |
| POST | `/api/send` | `id=1`…`14` (form) → queue TX |
| POST | `/api/wifi` | `hostname`, `ssid`, `pass` → save + reboot |
| POST | `/api/wifi/reset` | Clear home Wi‑Fi + reboot |

### `/api/status` example

```json
{
  "fan_closed": false,
  "light_closed": true,
  "mode": "sta",
  "ip": "192.168.1.42",
  "hostname": "FanLight",
  "ssid": "HomeNet",
  "configured_ssid": "HomeNet",
  "has_credentials": true
}
```

`mode` is `sta` or `ap`. `fan_closed` / `light_closed` are dry-contact states (LOW = closed).

---

## Wall-switch state machine

```mermaid
stateDiagram-v2
  [*] --> Idle
  Idle --> SoloWait: one edge
  SoloWait --> Idle: other joins within 50ms / sync
  SoloWait --> TxSolo: 50ms alone
  Idle --> Sync1: both within 50ms
  Sync1 --> TxBoth: 250ms no more sync
  Sync1 --> Sync2: 2nd sync pair
  Sync2 --> Sync3: 3rd sync pair
  Sync2 --> Idle: gesture timeout 6s
  Sync3 --> SoftAP: clear WiFi reboot
  TxSolo --> Idle
  TxBoth --> Idle
```

Constants ([`src/switches.cpp`](../src/switches.cpp)):

| Name | Value | Role |
|------|-------|------|
| `DEBOUNCE_MS` | 50 | Mechanical debounce |
| `SYNC_PAIR_MS` | 50 | Max gap between edges to count as one sync pair |
| `SYNC_RF_DELAY_MS` | 250 | Delay after 1st sync before TX both |
| `GESTURE_WINDOW_MS` | 6000 | Max time to complete 2nd/3rd sync |
| `RESET_SYNC_PAIRS` | 3 | Sync pairs needed for Wi‑Fi reset |

---

## Serial protocol

Line-based, 115200 8N1, case-insensitive:

- `help` / `list` / `?`
- `send <1-14>` or `send <name>`
- `wifi reset` / `wifi clear`
- Bare digit `1`…`14` also works

---

## Security notes

- SoftAP password: local [`include/secrets.h`](../include/secrets.h.example) (not in git); public fallback `changeme`  
- No HTTP auth on the control UI — anyone on the SoftAP or LAN can send RF  
- Wall Wi‑Fi reset does not require the web UI (by design for in-wall installs)

### Local secrets

```bash
cp include/secrets.h.example include/secrets.h
# edit WIFI_AP_PASS in secrets.h — this file is gitignored
```
