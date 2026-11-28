#!/usr/bin/env python3
"""Summarize the existing DDS gap probe report (read-only; no CAT access)."""
from __future__ import annotations
import argparse
import re
from collections import defaultdict
from pathlib import Path

def parse_report(text: str):
    blocks = re.split(r"(?=\[GAP \d+:)", text)
    result = []
    for block in blocks:
        if not block.startswith("[GAP"):
            continue
        def field(name):
            m = re.search(rf"^{name}=(.+)$", block, re.M)
            if not m:
                raise ValueError(f"Missing {name} in {block.splitlines()[0]}")
            return m.group(1)
        data = {}
        for line in block.splitlines():
            m = re.match(r"^([0-9A-F]{4}): ([0-9A-F ]{47})  ", line)
            if m:
                start = int(m.group(1), 16)
                for i, token in enumerate(m.group(2).split()):
                    data[start + i] = int(token, 16)
        if not data:
            raise ValueError(f"No hex rows in {block.splitlines()[0]}")
        size = int(field("gap_bytes"))
        raw = bytes(data.get(i, 0) for i in range(size))
        ascii_text = "".join(chr(x) if 32 <= x <= 126 else "\0" for x in raw)
        names = re.findall(r"([A-Za-z][A-Za-z0-9_]{2,}),", ascii_text)
        runs, start = [], None
        for i in range(size + 1):
            active = i < size and raw[i] != 0
            if active and start is None:
                start = i
            elif not active and start is not None:
                if i - start >= 4:
                    runs.append((start, i))
                start = None
        result.append({
            "title": block.splitlines()[0],
            "size": size,
            "names": names,
            "runs": runs,
            "string_offset": raw.find(names[0].encode("ascii")) if names else -1,
        })
    if not result:
        raise ValueError("No [GAP] sections found")
    return result

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe_report", type=Path)
    parser.add_argument("-o", "--output", type=Path)
    args = parser.parse_args()
    gaps = parse_report(args.probe_report.read_text(encoding="utf-8"))
    occurrences = defaultdict(list)
    for index, gap in enumerate(gaps, 1):
        for name in set(gap["names"]):
            occurrences[name].append(index)
    lines = [
        "# DDS Gap Structure Summary", "",
        f"Gaps: {len(gaps)}",
        f"Unique identifiers: {len(occurrences)}", "",
        "| Gap | Size | String offset | Identifiers | Non-zero runs |",
        "|---:|---:|---:|---:|---|",
    ]
    for index, gap in enumerate(gaps, 1):
        runs = ", ".join(f"0x{a:X}-0x{b:X}" for a, b in gap["runs"])
        offset = "—" if gap["string_offset"] < 0 else f"0x{gap['string_offset']:X}"
        lines.append(f"| {index} | {gap['size']} | {offset} | {len(gap['names'])} | {runs} |")
    lines += ["", "## Identifier occurrence", "", "| Name | Gaps |", "|---|---|"]
    for name, indexes in sorted(occurrences.items()):
        lines.append(f"| \`{name}\` | {', '.join(map(str, indexes))} |")
    output = "\n".join(lines) + "\n"
    if args.output:
        args.output.write_text(output, encoding="utf-8")
    else:
        print(output, end="")
if __name__ == "__main__":
    main()
