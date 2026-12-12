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
| [`src/capture.cpp`](../src/capture.cpp) | Serial `capture` RSSI OOK pulse dump |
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
2. Replay `RAW_BY_BUTTON[index]` pulse array (`+mark` / `-space` µs) × `TX_REPEATS`, loop task at max priority so no gap splits the burst (a gap = fan sees two presses)  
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

`/api/*` rejects requests whose `Host` is not the device IP, `<hostname>` or `<hostname>.local` (DNS rebinding), and POSTs with a cross-site `Origin` (CSRF). Bad input to `/api/wifi` gets a 400 before anything is saved.

Gesture logic host test: `c++ -std=c++17 -Itest/stubs -Iinclude test/switches_host_test.cpp src/switches.cpp -o /tmp/sw && /tmp/sw`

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
  SoloWait --> Sync1: other joins within 150ms
  SoloWait --> TxSolo: 150ms alone
  Sync1 --> TxBoth: 1s no more pairs
  Sync1 --> Sync2: 2nd sync pair within 1s
  Sync2 --> Sync3: 3rd sync pair within 1s
  Sync2 --> Idle: 1s no more pairs (no RF)
  Sync3 --> SoftAP: clear WiFi reboot
  TxSolo --> Idle
  TxBoth --> Idle
```

Constants ([`src/switches.cpp`](../src/switches.cpp)):

| Name | Value | Role |
|------|-------|------|
| `DEBOUNCE_MS` | 50 | Mechanical debounce |
| `LOCKOUT_MS` | 400 | Min time between accepted edges on one switch (late contact chatter) |
| `SYNC_PAIR_MS` | 150 | Max gap between edges to count as one sync pair; also solo TX delay |
| `SYNC_SETTLE_MS` | 1000 | Quiet time after last pair before acting; max gap between pairs |
| `RESET_SYNC_PAIRS` | 3 | Sync pairs needed for Wi‑Fi reset |

---

## Serial protocol

Line-based, 115200 8N1, case-insensitive:

- `help` / `list` / `?`
- `send <1-14>` or `send <name>`
- `capture` / `capture on` / `capture off` — learn a remote ([capturing.md](capturing.md))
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
