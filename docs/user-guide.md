# User guide

How to install, connect, and control the fan/light cloner day-to-day.

## What it does

The ESP32 replays your OEM ceiling-fan remote over **433.92 MHz OOK**. You can control it from:

1. **Phone / browser** (SoftAP or home Wi‑Fi)
2. **Two wall switches** (fan + light toggles)
3. **USB Serial** (debug / install)

Fan on/off and light on/off are **toggles** on the fixture — the controller does not know whether the light is currently on.

---

## First-time setup

### 1. Hardware

Follow [pinout.md](pinout.md): 3.3 V only, antenna on, **DIO2 soldered to GPIO27**, optional switches on GPIO32 / GPIO33.

### 2. Flash

```bash
pio run -t upload --upload-port /dev/cu.usbserial-10
```

Serial Monitor @ **115200**.

### 3. SoftAP (first boot)

1. Ensure `include/secrets.h` exists (copy from `secrets.h.example`) with your SoftAP password.
2. On your phone, join Wi‑Fi:
   - **SSID:** device hostname (default **`FanLight`**)
   - **Password:** whatever you set in `secrets.h` (public default without secrets: `changeme`)
3. Open **http://192.168.4.1**
4. Tap the **gear** (top right) → Settings
5. Optionally set a unique **Hostname** (e.g. `FanLight-Bed`) if you have more than one unit
6. Enter home **SSID** + **password** → **Save & reboot**

### 4. Home Wi‑Fi

1. Rejoin your home network on the phone
2. Open **http://&lt;hostname&gt;.local**  
   Example: `http://FanLight.local` or `http://FanLight-Bed.local`

If home Wi‑Fi fails, the device stays in SoftAP so you can fix credentials.

---

## Web UI

### Main screen

- **Fan on/off** / **Light on/off** — large buttons
- Speeds 1–6, timers, breeze, direction
- Wall-switch status: **Open** / **Closed** (contact state, not fixture power)
- Tap feedback: Sending… / Sent · name

### Settings (gear)

| Field | Purpose |
|-------|---------|
| Network card | Mode (SoftAP / Home Wi‑Fi), host, IP, current SSID |
| Hostname | SoftAP name + mDNS `http://&lt;name&gt;.local` (letters, numbers, hyphen; start with a letter) |
| Home SSID / password | Join home Wi‑Fi (SSID optional if only changing hostname) |
| Save & reboot | Persist and restart |
| Forget Wi‑Fi | Clear home credentials only (hostname kept) → SoftAP |

---

## Wall switches

| Switch | GPIO | RF command |
|--------|------|------------|
| Fan | 32 → GND | Fan on/off (button 1) |
| Light | 33 → GND | Light on/off (button 8) |

### Solo press

Change **one** switch → after ~150 ms (to check for a sync partner) → send that RF toggle.

The same switch can't register another flip for **400 ms**, so a flickering contact doesn't send twice. A fast flip back is just delayed, not lost.

### Sync pairs (both nearly together)

Both switches change within **~150 ms** of each other = one **sync pair**. The switches sit side by side, so one finger sweeping across both counts.

Each pair starts a **1 s** wait for another pair. When 1 s passes with no new pair:

| Pairs in a row | Result |
|----------------|--------|
| 1 | Send **fan + light** RF (≈1 s after the flip) |
| 2 | Nothing (on then off) |
| 3 | **Wi‑Fi reset** → SoftAP (immediately on the 3rd) |

Turning fan, then light a second later, is **not** a sync pair — both commands send normally.

---

## Forget home Wi‑Fi (device in the wall)

1. **Wall:** flip **both** switches together **3 times**, less than 1 s between flips  
2. **Web:** Settings → **Forget Wi‑Fi**  
3. **Serial:** `wifi reset`

Then join SoftAP (hostname / your SoftAP password from `secrets.h`) at **http://192.168.4.1**.

---

## Multiple units

Give each a different **hostname** in Settings (e.g. `FanLight-Bed`, `FanLight-LR`).

- SoftAP SSID = hostname (easy to tell apart during setup)
- Home access: `http://FanLight-Bed.local`, etc.
- SoftAP password comes from each unit’s `secrets.h` (same or different per device)

---

## Serial (USB)

| Command | Action |
|---------|--------|
| `help` | List buttons |
| `send 1` … `send 14` | Queue RF (`dio2raw`) |
| `send light_on_off` | Same by name |
| `capture` / `capture off` | Learn OEM remote pulses ([capturing.md](capturing.md)) |
| `wifi reset` | Clear home Wi‑Fi → SoftAP |

Button numbers (example remote): [protocol.md](protocol.md) / [captures/INDEX.md](../captures/INDEX.md).  
Different remote? Follow [capturing.md](capturing.md).

---

## Troubleshooting

| Symptom | Check |
|---------|--------|
| No beep / no action | Antenna on? DIO2→GPIO27 soldered? |
| Can’t find SoftAP | SSID = hostname (default `FanLight`); password from `secrets.h` |
| `*.local` doesn’t open | mDNS: try the IP from Settings while on SoftAP, or check router client list after STA join |
| STA fails | Wrong password; device falls back to SoftAP automatically |
| Accidental Wi‑Fi reset | Only happens on **3 sync pairs**; solo toggles are safe |
| Two beeps from one flip | Watch Serial: two `TX` lines = switch reported two flips (check wiring/switch); one `TX` line = RF burst split (report it) |
| Web shows Closed but light is off | Status is **switch contact**, not fixture state |
