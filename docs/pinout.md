# Hardware: pinout & DIO2 mod

Board: **ESP32 DevKitC / DOIT DevKit V1**. Module: **Ai-Thinker Ra-01 V4.0 (433 MHz, SX1278)**.

Related: [user-guide.md](user-guide.md) · [firmware.md](firmware.md) · [protocol.md](protocol.md)

## Critical rules

- **3.3 V only** on Ra-01 `3.3V`. Never apply 5 V to VCC or I/O.
- Attach the **antenna** (helical / spring or IPEX) before useful RX and before any TX.
- Many Ra-01 breakouts **only expose DIO0** on the pin header.
- **TX that the fan/light accepts requires DIO2** wired to ESP32 **GPIO27**. Without that fly-wire, continuous OOK DATA cannot be bit-banged and replay fails.

---

## Hardware modification: solder DIO2

Stock Ra-01 breakouts often omit DIO2 from the header. Continuous OOK TX needs the SX1278 **DIO2** pin as the DATA line (`RadioLib` `transmitDirect` + GPIO bit-bang).

### Where DIO2 is on the module

On the Ra-01 module itself, **DIO2 is pin 7**, on the **bottom edge** (the side where the antenna wire is soldered). From the antenna end it is the **7th pad**, i.e. the **second pad from the right** on that edge.

![Ra-01 V4.0 (433 MHz, SX1278) with the DIO2 pad (pin 7) circled on the bottom edge](images/ra01-dio2-pin7.jpg)

*Ra-01 V4.0 @ 433 MHz (SX1278) used in this build. Its breakout header does not expose DIO2, so the fly-wire goes straight to the circled pad on the module.*

**Bottom edge, left → right (antenna side):**

| # from ANT | Pad   | Notes |
|------------|-------|-------|
| 1          | ANT   | Where the spring antenna is soldered |
| 2          | GND   | |
| 3          | 3.3V  | |
| 4          | RESET | |
| 5          | DIO0  | Often already broken out to header |
| 6          | DIO1  | |
| 7          | **DIO2** | ← solder fly-wire here |
| 8          | DIO3  | |

```
        antenna end                          opposite end
   ┌─────────────────────────────────────────────────────┐
   │ ANT  GND  3.3V  RESET  DIO0  DIO1  DIO2  DIO3       │  ← bottom edge pads
   │  ·    ·    ·     ·      ·     ·    ★     ·          │
   │                                   (pin 7)           │
   └─────────────────────────────────────────────────────┘
```

### How to wire it

1. Identify the **DIO2** pad (7th from ANT / 2nd from the right on that edge).
2. Solder a thin fly-wire from that pad to **ESP32 GPIO27**.
3. Keep the wire short; avoid bridging to DIO1 or DIO3.
4. Do **not** tie DIO2 permanently to 3.3 V for normal use — firmware drives DATA on GPIO27.

After the mod, firmware TX style **`dio2raw`** replays exact captured pulse timings on GPIO27 while the SX1278 runs continuous OOK TX.

---

## Full wiring table

![Wiring: ESP32 to Ra-01 (SPI, reset, DIO0, DIO2 fly-wire) and wall switches to GND](images/wiring.svg)

| Ra-01 pin | Name  | ESP32 GPIO | Notes |
|-----------|-------|------------|-------|
| 3         | 3.3V  | 3V3        | Shared 3.3 V rail; keep wires short |
| 2 / 9 / 16| GND   | GND        | At least one GND; prefer short common ground near the module |
| 15        | NSS   | GPIO5      | SPI chip select (Semtech NSS = CS) |
| 14        | MOSI  | GPIO23     | VSPI MOSI |
| 13        | MISO  | GPIO19     | VSPI MISO |
| 12        | SCK   | GPIO18     | VSPI SCK |
| 4         | RESET | GPIO14     | Soft reset from firmware |
| 5         | DIO0  | GPIO26     | Optional IRQ |
| **7**     | **DIO2** | **GPIO27** | **Required for TX** — fly-wire |
| 1         | ANT   | —          | Helical / spring / IPEX only |

Not required: DIO1, DIO3–DIO5.

---

## Wall switches (dry contact)

| Role | ESP32 GPIO | Wiring |
|------|------------|--------|
| Fan on/off | **GPIO32** | One side → GPIO32, other → **ESP32 GND** |
| Light on/off | **GPIO33** | One side → GPIO33, other → **ESP32 GND** |

- Return the switch common to an **ESP32 GND pin** (same ground as the board), not a separate supply ground — the pull-ups read LOW against the ESP32 ground.
- Plain mechanical switch, relay contact, or open-collector to GND (no external voltage into the pin).
- Closed = LOW, open = HIGH (`INPUT_PULLUP`).
- OEM frames are **toggles** — ESP does not know absolute fixture on/off.
- Behavior (solo vs sync pairs / Wi‑Fi reset): [user-guide.md](user-guide.md#wall-switches) and [firmware.md](firmware.md#wall-switch-state-machine).
- Keep switch wires reasonably short; add hardware debounce only if the line is very noisy.

---

## Firmware defines (`include/pins.h`)

```cpp
#define PIN_LORA_SCK   18
#define PIN_LORA_MISO  19
#define PIN_LORA_MOSI  23
#define PIN_LORA_NSS    5
#define PIN_LORA_RST   14
#define PIN_LORA_DIO0  26
#define PIN_LORA_DIO2  27   // fly-wire from Ra-01 module pad pin 7
#define PIN_SW_FAN     32   // dry contact → GND
#define PIN_SW_LIGHT   33   // dry contact → GND
```

---

## Bring-up checklist

1. Wire power and GND; confirm 3.3 V at the module.  
2. Wire SPI (NSS, MOSI, MISO, SCK) + RESET. DIO0 optional.  
3. **Solder DIO2 (module pin 7) → GPIO27.**  
4. Wire fan/light switches to GPIO32 / GPIO33, common side → an ESP32 GND pin (optional).  
5. Attach antenna.  
6. Copy `include/secrets.h.example` → `include/secrets.h` (set SoftAP password). Flash; SoftAP = hostname (default `FanLight`) → `http://192.168.4.1`.  
7. Settings → home Wi‑Fi (+ optional hostname) → reboot → `http://&lt;hostname&gt;.local`.  
8. Test web UI / wall switch — receiver should beep / actuate.  
9. Wall Wi‑Fi reset: flip **both** together **3×**, less than 1 s apart (sync pairs).  

---

## Ra-01 module pin numbers (full reference)

| Pin | Name  |
|-----|-------|
| 1   | ANT   |
| 2   | GND   |
| 3   | 3.3V  |
| 4   | RESET |
| 5   | DIO0  |
| 6   | DIO1  |
| 7   | DIO2  |
| 8   | DIO3  |
| 9   | GND   |
| 10  | DIO4  |
| 11  | DIO5  |
| 12  | SCK   |
| 13  | MISO  |
| 14  | MOSI  |
| 15  | NSS   |
| 16  | GND   |
