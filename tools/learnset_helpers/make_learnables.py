#!/usr/bin/env python3
"""Build the sorted per-species compatibility pool from the single SV catalog."""

import json
from pathlib import Path
import sys


def load_learnables(source):
    with Path(source).open(encoding="utf-8") as fp:
        catalog = json.load(fp)
    result = {}
    for species, entry in catalog.items():
        # Preserve historical compatibility if a move becomes a TM or tutor later.
        moves = set(entry["TMMoves"]) | set(entry["TutorMoves"]) | set(entry["OtherMoves"])
        if not all(move.startswith("MOVE_") for move in moves):
            raise ValueError(f"Invalid move in {species}")
        result[species] = sorted(moves)
    return result


if __name__ == "__main__":
    source, output = map(Path, sys.argv[1:])
    if source.is_dir():
        source /= "sv.json"
    Path(output).write_text(json.dumps(load_learnables(source), sort_keys=True, indent=2) + "\n", encoding="utf-8")
