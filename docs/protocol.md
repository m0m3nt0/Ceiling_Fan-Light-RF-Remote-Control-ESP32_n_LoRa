# OEM remote protocol (example)

Decoded from the **sample** captures in [`captures/`](../captures/) for one specific fan/light remote.  
Your remote will differ — see [capturing.md](capturing.md) to learn a new one.

Button map: [`captures/INDEX.md`](../captures/INDEX.md).

## Why OOK (and why SX1278)

The **SX1276 / SX1278** (used on the Ai-Thinker Ra-01) natively support **OOK** modulation in addition to LoRa (Semtech datasheet). This project uses that OOK path — not LoRa — because the ceiling fan/light OEM link is classic 433 MHz OOK/ASK.

### How OOK transmission works

The transmitter switches the RF carrier **on and off** for different periods of time to represent data (marks = carrier on, spaces = carrier off).

![OOK: digital bits vs 433.92 MHz RF carrier](images/ook.svg)

In this remote’s encoding, bit values are carried by **pulse width** (PWM): a long mark + short space vs a short mark + long space (see table below). Firmware TX (`dio2raw`) replays the captured on/off timings on **DIO2** while the SX1278 holds a continuous OOK carrier.

## Physical layer

| Parameter | Value |
|-----------|-------|
| Frequency | 433.92 MHz |
| Modulation | OOK / ASK |
| Encoding | PWM (pulse width) |
| Short (S) | ~350–400 µs |
| Long (L) | ~1050–1120 µs (~3×S) |
| Bit `1` | mark L, space S (`+L -S`) |
| Bit `0` | mark S, space L (`+S -L`) |
| Frame | 29 bits |
| Repeat gap | ~6 ms while button held |
| Firmware TX repeats | 15 (`TX_REPEATS` in `protocol.h`) |
| Captured raw | Prefer ~59-pulse frames (`+mark -space` µs) |

## Frame layout

```
[ 20-bit device ID ][ 9-bit command ]
 11010110011010110000  xxxxxxxxx
```

Device ID (this remote): `11010110011010110000`

## Commands

| # | Button | Name (`protocol.h`) | Command (9 bits) | Full frame (29 bits) |
|---|--------|---------------------|------------------|----------------------|
| 1 | Fan on/off | `fan_on_off` | `110010001` | `11010110011010110000110010001` |
| 2 | Fan speed 1 | `fan_speed_1` | `111101000` | `11010110011010110000111101000` |
| 3 | Fan speed 2 | `fan_speed_2` | `111001000` | `11010110011010110000111001000` |
| 4 | Fan speed 3 | `fan_speed_3` | `110101001` | `11010110011010110000110101001` |
| 5 | Fan speed 4 | `fan_speed_4` | `110001001` | `11010110011010110000110001001` |
| 6 | Fan speed 5 | `fan_speed_5` | `101101010` | `11010110011010110000101101010` |
| 7 | Fan speed 6 | `fan_speed_6` | `101001010` | `11010110011010110000101001010` |
| 8 | Light on/off | `light_on_off` | `010110101` | `11010110011010110000010110101` |
| 9 | 1h timer | `timer_1h` | `010010101` | `11010110011010110000010010101` |
| 10 | 2h timer | `timer_2h` | `000110111` | `11010110011010110000000110111` |
| 11 | 4h timer | `timer_4h` | `001110110` | `11010110011010110000001110110` |
| 12 | 8h timer | `timer_8h` | `101010010` | `11010110011010110000101010010` |
| 13 | Breeze | `breeze` | `100001011` | `11010110011010110000100001011` |
| 14 | Switch directions | `switch_directions` | `100101011` | `11010110011010110000100101011` |

Fan on/off and light on/off are **toggles** on the receiver (same RF frame flips state).

## Capture → decode

Use Serial **`capture`** mode (RSSI envelope), then:

1. Save dumps under `captures/`  
2. `python3 scripts/decode_captures.py` → device ID + commands  
3. `python3 scripts/gen_raw_pulses.py` → [`include/raw_pulses.h`](../include/raw_pulses.h)  

Full guide: [capturing.md](capturing.md).

## TX method (production)

**Requires DIO2 → GPIO27** — see [pinout.md](pinout.md#hardware-modification-solder-dio2).

| Style | How | Used by |
|-------|-----|---------|
| **`dio2raw`** | RadioLib continuous OOK + bit-bang exact capture timings on GPIO27 | Web UI, wall switches, Serial `send` |

Without DIO2, continuous DATA cannot be driven; this receiver does not accept TX↔standby gating reliably.

Web, switches, and Serial all call the same TX queue — see [firmware.md](firmware.md).
