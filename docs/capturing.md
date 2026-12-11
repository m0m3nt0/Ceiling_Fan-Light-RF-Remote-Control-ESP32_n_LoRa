# Capturing & adapting to your remote

The files in [`captures/`](../captures/) and [`include/raw_pulses.h`](../include/raw_pulses.h) belong to **one specific OEM fan/light remote**. To clone a different remote (or re-learn this one), capture fresh timings and regenerate the firmware tables.

Production TX (`dio2raw`) does **not** need a decoded protocol — it replays raw `+mark -space` pulse trains. Decoding is still useful to understand the remote and fill `protocol.h` for Serial/web button names.

---

## What you need

| Item | Notes |
|------|--------|
| ESP32 + Ra-01 wired | [pinout.md](pinout.md) — **antenna on** |
| DIO2 → GPIO27 | Required to **test TX**; **not** required for capture RX |
| OEM remote | Fresh battery; stand ~0.5–2 m from the antenna |
| USB Serial | 115200 baud (PlatformIO Monitor / screen / cu) |

Capture uses an **RSSI envelope** on continuous OOK RX (no DIO2 DATA needed). Replay still needs the DIO2 fly-wire.

---

## Step-by-step

### 1. Enter capture mode

Flash firmware, open Serial @ 115200, then:

```text
capture
```

You should see noise-floor calibration and `RSSI … idle`. Type `capture off` when finished.

While capture is on, wall switches / web TX are paused (loop is dedicated to sampling).

### 2. Record each button

For every button on the remote:

1. Press the OEM button once (short press).
2. Serial prints a block like:

```text
--- capture ---
+1123 -348 +1123 -354 … +1121
pulses=59
--- end ---
```

3. Save the whole block (or at least the `+/-` line) to:

```text
captures/01_fan_on_off.txt
captures/02_fan_speed_1.txt
…
```

**Tips**

- Prefer **`pulses≈59`** (or whatever length is consistent for your remote). Discard truncated / noisy dumps.
- Capture 2–3 takes per button; keep the cleanest.
- Label files with a numeric prefix so order matches the web UI (`01_…`, `02_…`).
- Name stem after the button (`light_on_off`, `timer_1h`) — `gen_raw_pulses.py` turns that into `RAW_LIGHT_ON_OFF`.

### 3. Decode (optional but recommended)

```bash
python3 scripts/decode_captures.py
```

Looks for a shared **device ID** prefix and prints each file’s command bits. Example output shape:

```text
Guessed device ID (20 bits): 11010110011010110000
01_fan_on_off.txt              id+cmd  cmd=110010001  full=…
```

Adjust `--short-max` if marks/spaces don’t land cleanly (default 700 µs).

Update [`include/protocol.h`](../include/protocol.h):

- `DEVICE_ID[]` = guessed ID  
- `REMOTE_COMMANDS[]` = names + 9-bit (or N-bit) commands in **the same order** as your capture files  

`protocol.h` keeps only `TE_GAP_US` (gap between repeats) and `TX_REPEATS`; pulse timings come from the raw captures. Keep the gap close to what you measured between repeats.

### 4. Generate `raw_pulses.h`

```bash
python3 scripts/gen_raw_pulses.py
```

Rewrites [`include/raw_pulses.h`](../include/raw_pulses.h) from every `captures/*.txt`.  
`RAW_BY_BUTTON[]` order = sorted filenames — keep `01_`, `02_`, … prefixes.

#### Which take is used

A file can hold several takes (one `+/-` line each). The script picks one per file:

| `--pick` | Rule | When to use |
|----------|------|-------------|
| `typical` (default) | Take whose pulse count is closest to the **most common count across all files** (59 for the example remote). Ties → first take in the file. | Normal use: rejects noisy takes with extra or merged pulses. |
| `longest` | Take with the most pulses (the original method). | If `typical` picks the wrong take, e.g. when most files are truncated the same way. |

- `--target-pulses N` overrides the "most common count" target for `typical`.
- The script prints the target and flags any file whose chosen take is `(!= target)`. Check those files.
- To go back to the original behaviour permanently, change the `--pick` default in [`scripts/gen_raw_pulses.py`](../scripts/gen_raw_pulses.py) to `longest`.
- With the example captures (one 59-pulse take per file) both methods produce identical pulse data.

#### Errors (nothing is written)

- **File with no take ≥ `--min-pulses` (20)**: the script stops and names the file. It used to skip the file, which shifted every later button by one slot in `RAW_BY_BUTTON[]`, so buttons sent the wrong command. Re-capture the button, or delete the file **and** its `REMOTE_COMMANDS` entry.
- **Pulse longer than 32767 µs**: doesn't fit `int16_t` (stuck-on noise). Re-capture that button.

Self-check: `python3 test/gen_raw_pulses_test.py`

Confirm:

```text
RAW_BY_BUTTON_COUNT == REMOTE_COMMAND_COUNT
```

### 5. Flash and verify TX

```bash
pio run -t upload
```

Serial:

```text
capture off
send 1
send 8
```

Or use the web UI. Confirm the fixture beeps / moves. If not:

- Antenna attached?  
- DIO2 → GPIO27 soldered?  
- Capture was clean (full pulse count)?  
- Try another take of that button’s capture and regenerate.

---

## Capture file format

```text
--- capture ---
+MARK -SPACE +MARK -SPACE …
pulses=N
--- end ---
```

- Times are **microseconds**
- `+` = mark (carrier on), `-` = space (carrier off)
- First symbol should be a mark for this PWM family
- Firmware dump and `gen_raw_pulses.py` both accept a bare `+/-` line without the banners

Example (truncated): see [`captures/01_fan_on_off.txt`](../captures/01_fan_on_off.txt).

---

## Scripts reference

| Script | Purpose |
|--------|---------|
| [`scripts/decode_captures.py`](../scripts/decode_captures.py) | PWM → bits, guess device ID |
| [`scripts/gen_raw_pulses.py`](../scripts/gen_raw_pulses.py) | `captures/*.txt` → `include/raw_pulses.h` |

```bash
python3 scripts/decode_captures.py --dir captures --short-max 700
python3 scripts/gen_raw_pulses.py --dir captures --out include/raw_pulses.h
python3 scripts/gen_raw_pulses.py --pick longest          # original take selection
python3 scripts/gen_raw_pulses.py --target-pulses 59      # force target count
```

---

## Firmware: Serial capture commands

| Command | Action |
|---------|--------|
| `capture` / `capture on` | Start RSSI OOK capture @ 433.92 MHz |
| `capture off` | Stop; radio idle (TX ready again) |
| `send N` | Blocked while capture is on |

Implementation: [`src/capture.cpp`](../src/capture.cpp).

---

## Checklist for a new remote

1. [ ] Wire radio + antenna ([pinout.md](pinout.md)); DIO2 for TX tests  
2. [ ] `capture on` — verify RSSI jumps when remote transmits  
3. [ ] Save one clean dump per button under `captures/`  
4. [ ] `decode_captures.py` → update `protocol.h` ID + commands + names  
5. [ ] `gen_raw_pulses.py` → refresh `raw_pulses.h`  
6. [ ] Align web UI labels in [`src/web_ui.cpp`](../src/web_ui.cpp) if button set differs  
7. [ ] Align wall-switch mapping in [`src/switches.cpp`](../src/switches.cpp) (`buttonIndex0` for fan/light)  
8. [ ] Flash, `send` / web / switches — confirm fixture response  
9. [ ] Document your remote’s ID/commands in `docs/protocol.md` (or replace the sample tables)

---

## Frequency / modulation notes

This project assumes **~433.92 MHz OOK** with **PWM** (~400 µs short / ~1100 µs long). If your remote is FSK, a different band, or a different encoding:

- Change `beginFSK(433.92, …)` frequency in [`src/tx.cpp`](../src/tx.cpp) / capture RX  
- Retune `short_max` and possibly the bit decode rules in `decode_captures.py`  
- `dio2raw` may still work if you capture good pulse trains, even when bit decode is messy  

Wall-switch **sync-pair** Wi‑Fi reset logic is independent of the RF protocol.

---

## Sample captures in this repo

[`captures/`](../captures/) are a **worked example** for one OEM remote (device ID `11010110011010110000`, 14 buttons). Treat them as a template for file naming and format — replace them when adapting to your hardware.
