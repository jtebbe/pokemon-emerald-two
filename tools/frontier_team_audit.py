"""Summarize the production picker trace from make frontier-check FRONTIER_AUDIT=1."""

from collections import defaultdict
from pathlib import Path
import re
import sys


def report(log):
    text = Path(log).read_text().replace("GBA Debug: ", "")
    if "Specialist audit passed" not in text:
        raise SystemExit("Incomplete audit\n" + text[-400:])
    roster = re.findall(r"^=== (\w+) ===", Path("src/data/frontiertrainers.trainer").read_text(encoding="utf8"), re.M)
    teams = defaultdict(list)
    for block in text.split("Specialist\n")[1:]:
        key, result, *pairs = [int(line, 16) for line in block.splitlines()[:5]]
        profile, target, matches = key >> 16, (key >> 8) & 255, key & 255
        points, flags = result >> 16, result & 65535
        teams[target].append((profile, matches, points, flags))
        if flags or not matches:
            sets = [n for pair in pairs for n in (pair >> 16, pair & 65535)]
            print(roster[profile], target, matches, "matches, flags", flags, "sets", sets)

    if not teams:
        raise SystemExit("No specialists were exercised")
    print("Target  Teams  Profiles  Mean points  Mean matches  No match  Missing partner  Weather clash  Terrain clash  No setter")
    for target, rows in sorted(teams.items()):
        profiles, matches, points, flags = zip(*rows)
        n = len(rows)
        print(f"{target:6} {n:6} {len(set(profiles)):9} {sum(points)/(6*n):12.2f} {sum(matches)/n:13.2f}"
              f" {matches.count(0):9} {sum(bool(f & 1) for f in flags):16}"
              f" {sum(bool(f & 2) for f in flags):14} {sum(bool(f & 4) for f in flags):14}"
              f" {sum(bool(f & 8) for f in flags):10}")


if __name__ == "__main__":
    report(sys.argv[1])
