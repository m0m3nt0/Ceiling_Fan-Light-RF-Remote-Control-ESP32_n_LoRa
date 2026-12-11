#!/usr/bin/env python3
"""Decode captures/*.txt into PWM bitstrings and guess a shared device ID."""

from __future__ import annotations

import argparse
import collections
import re
from pathlib import Path

CAP_DIR = Path(__file__).resolve().parents[1] / "captures"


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


def longest_common_prefix(strs: list[str]) -> str:
    if not strs:
        return ""
    prefix = strs[0]
    for s in strs[1:]:
        while not s.startswith(prefix):
            prefix = prefix[:-1]
            if not prefix:
                return ""
    return prefix


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument(
        "--dir",
        type=Path,
        default=CAP_DIR,
        help="captures directory (default: repo captures/)",
    )
    ap.add_argument(
        "--short-max",
        type=int,
        default=700,
        help="µs threshold: shorter = S, longer = L (default 700)",
    )
    ap.add_argument(
        "--id-bits",
        type=int,
        default=20,
        help="expected device-ID length if LCP is longer (default 20)",
    )
    args = ap.parse_args()

    results: list[tuple[str, str]] = []
    for path in sorted(args.dir.glob("*.txt")):
        bits = decode(parse_pulses(path.read_text()), short_max=args.short_max)
        results.append((path.name, bits))

    clean = [b for _, b in results if b and "?" not in b]
    lcp = longest_common_prefix(clean)
    device_id = lcp
    if len(lcp) > args.id_bits:
        # Prefer fixed ID width when frames share more than ID
        counts = collections.Counter(b[: args.id_bits] for b in clean)
        if counts:
            device_id = counts.most_common(1)[0][0]

    print(f"Files: {len(results)}  clean: {len(clean)}")
    print(f"Guessed device ID ({len(device_id)} bits): {device_id or '(none)'}")
    print()
    for name, bits in results:
        if bits.startswith(device_id) and device_id:
            cmd = bits[len(device_id) :]
            print(f"{name:32s} id+cmd  cmd={cmd}  full={bits}")
        else:
            print(f"{name:32s} {bits or '(empty)'}")


if __name__ == "__main__":
    main()
