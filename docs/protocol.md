# OEM remote protocol

Decoded from labeled captures in [`captures/`](../captures/). Button map: [`captures/INDEX.md`](../captures/INDEX.md).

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

## Capture → decode (lab / original bring-up)

Historical RSSI-envelope capture path (not used in the production loop anymore):

1. SX1278 continuous OOK RX, sample RSSI  
2. Above threshold → record pulse widths  
3. Dump `+mark -space` µs → `captures/*.txt`  
4. `scripts/decode_captures.py` → 29-bit frames  

Production TX uses baked-in raw timings: [`include/raw_pulses.h`](../include/raw_pulses.h) (`RAW_BY_BUTTON[]`).

## TX method (production)

**Requires DIO2 → GPIO27** — see [pinout.md](pinout.md#hardware-modification-solder-dio2).

| Style | How | Used by |
|-------|-----|---------|
| **`dio2raw`** | RadioLib continuous OOK + bit-bang exact capture timings on GPIO27 | Web UI, wall switches, Serial `send` |

Without DIO2, continuous DATA cannot be driven; this receiver does not accept TX↔standby gating reliably.

Web, switches, and Serial all call the same TX queue — see [firmware.md](firmware.md).
