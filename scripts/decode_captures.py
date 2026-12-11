#!/usr/bin/env python3
"""Decode labeled capture *.txt files into PWM bitstrings."""

from __future__ import annotations

import re
from pathlib import Path

CAP_DIR = Path(__file__).resolve().parents[1] / "captures"
PREFIX = "11010110011010110000"


def parse_pulses(text: str) -> list[tuple[int, int]]:
    for ln in text.splitlines():
        toks = re.findall(r"[+-]\d+", ln)
        if len(toks) >= 8:
            return [(1 if t[0] == "+" else 0, int(t[1:])) for t in toks]
    return []


def decode(pulses: list[tuple[int, int]], short_max: int = 700) -> str:
    i = 0
    while i < len(pulses) and pulses[i][0] == 0:
        i += 1
    bits: list[str] = []
    while i + 1 < len(pulses):
        lvl0, d0 = pulses[i]
        lvl1, d1 = pulses[i + 1]
        if lvl0 == 1 and lvl1 == 0:
            mark = "S" if d0 < short_max else "L"
            space = "S" if d1 < short_max else "L"
            if mark == "L" and space == "S":
                bits.append("1")
            elif mark == "S" and space == "L":
                bits.append("0")
            else:
                bits.append("?")
            i += 2
        else:
            i += 1
    return "".join(bits)


def main() -> None:
    print(f"Device ID prefix: {PREFIX}\n")
    for path in sorted(CAP_DIR.glob("*.txt")):
        bits = decode(parse_pulses(path.read_text()))
        cmd = bits[len(PREFIX) :] if bits.startswith(PREFIX) else f"? {bits}"
        print(f"{path.name:28s} {bits}  cmd={cmd}")


if __name__ == "__main__":
    main()
