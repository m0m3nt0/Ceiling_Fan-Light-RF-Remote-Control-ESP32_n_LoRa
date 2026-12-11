"""Self-check for scripts/gen_raw_pulses.py. Run: python3 test/gen_raw_pulses_test.py"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "gen_raw_pulses.py"


def take(n, first=400):
    return " ".join(f"{'+' if i % 2 == 0 else '-'}{first if i == 0 else 400}" for i in range(n))


def run(files, *extra):
    with tempfile.TemporaryDirectory() as d:
        for name, text in files.items():
            (Path(d) / name).write_text(text)
        out = Path(d) / "raw.h"
        r = subprocess.run(
            [sys.executable, str(SCRIPT), "--dir", d, "--out", str(out), *extra],
            capture_output=True, text=True,
        )
        return r, (out.read_text() if out.exists() else "")


def lens(header):
    return {m[0]: len(re.findall(r"-?\d+", m[1]))
            for m in re.findall(r"int16_t RAW_(\w+)\[\] = \{(.*?)\};", header, re.S)}


# typical: noisy 80-pulse take loses to the 59-pulse take most files share
files = {"01_a.txt": take(59), "02_b.txt": take(80) + "\n" + take(59, 401), "03_c.txt": take(59)}
r, h = run(files)
assert r.returncode == 0, r.stderr
assert lens(h) == {"A": 59, "B": 59, "C": 59}, lens(h)

# longest: original behaviour kept as an option
r, h = run(files, "--pick", "longest")
assert lens(h)["B"] == 80

# a file with no usable take fails instead of shifting later buttons
r, _ = run({"01_a.txt": take(59), "02_b.txt": take(5), "03_c.txt": take(59)})
assert r.returncode != 0 and "02_b.txt" in r.stderr, r.stderr

# pulse that does not fit int16_t fails
r, _ = run({"01_a.txt": take(59, 40000)})
assert r.returncode != 0 and "int16_t" in r.stderr, r.stderr

print("gen_raw_pulses: all ok")
