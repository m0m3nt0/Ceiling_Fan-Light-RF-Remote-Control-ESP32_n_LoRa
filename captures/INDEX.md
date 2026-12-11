# Labeled RF captures

OEM ceiling fan/light remote @ ~433.92 MHz OOK (RSSI envelope).
Timings in microseconds: `+mark -space`. Prefer ~59-pulse frames.

These files were used to decode the protocol and to build [`include/raw_pulses.h`](../include/raw_pulses.h) for production `dio2raw` TX.

| Doc | Link |
|-----|------|
| Protocol | [docs/protocol.md](../docs/protocol.md) |
| Hardware / DIO2 | [docs/pinout.md](../docs/pinout.md) |
| User guide | [docs/user-guide.md](../docs/user-guide.md) |
| Firmware | [docs/firmware.md](../docs/firmware.md) |

| # | Button | File |
|---|--------|------|
| 1 | Fan on/off | `01_fan_on_off.txt` |
| 2 | Fan speed-1 | `02_fan_speed_1.txt` |
| 3 | Fan speed-2 | `03_fan_speed_2.txt` |
| 4 | Fan speed-3 | `04_fan_speed_3.txt` |
| 5 | Fan speed-4 | `05_fan_speed_4.txt` |
| 6 | Fan speed-5 | `06_fan_speed_5.txt` |
| 7 | Fan speed-6 | `07_fan_speed_6.txt` |
| 8 | Light on/off | `08_light_on_off.txt` |
| 9 | 1h timer | `09_timer_1h.txt` |
| 10 | 2h timer | `10_timer_2h.txt` |
| 11 | 4h timer | `11_timer_4h.txt` |
| 12 | 8h timer | `12_timer_8h.txt` |
| 13 | Breeze | `13_breeze.txt` |
| 14 | Switch directions | `14_switch_directions.txt` |
