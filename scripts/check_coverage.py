#!/usr/bin/env python3
"""Check lcov summary line and branch coverage floors."""

import argparse
import re
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("info")
    parser.add_argument("--line", type=float, default=80.0)
    parser.add_argument("--branch", type=float, default=70.0)
    args = parser.parse_args()

    text = open(args.info, "r", encoding="utf-8", errors="replace").read()
    lf = sum(int(value) for value in re.findall(r"^LF:(\d+)$", text, re.M))
    lh = sum(int(value) for value in re.findall(r"^LH:(\d+)$", text, re.M))
    brf = sum(int(value) for value in re.findall(r"^BRF:(\d+)$", text, re.M))
    brh = sum(int(value) for value in re.findall(r"^BRH:(\d+)$", text, re.M))
    line = 100.0 * lh / lf if lf else 100.0
    branch = 100.0 * brh / brf if brf else 100.0
    print(f"line coverage: {line:.2f}% ({lh}/{lf}), floor {args.line:.2f}%")
    print(f"branch coverage: {branch:.2f}% ({brh}/{brf}), floor {args.branch:.2f}%")
    if line < args.line or branch < args.branch:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
