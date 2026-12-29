#!/usr/bin/env python3
"""Check the shipped ARM save ABI and persistent IDs against the reviewed baseline."""
import argparse
import hashlib
import json
import re
import struct
import subprocess
import tempfile
from pathlib import Path

ROOTS = ("SaveBlock1", "SaveBlock2", "SaveBlock3", "PokemonStorage", "SaveSector",
         "HallofFameTeam", "SaveLayout", "TMHMPocketExtension")
HEADERS = """
#include "global.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "hall_of_fame.h"
#include "pokeball.h"
#include "constants/flags.h"
#include "constants/battle_partner.h"
#include "constants/frontier_util.h"
#include "constants/vars.h"
#include "constants/maps.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/opponents.h"
#include "constants/battle_frontier_trainers.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/region_map_sections.h"
#include "constants/pokedex.h"
#include "constants/game_stat.h"
#include "constants/trainers.h"
"""
ARM_FLAGS = ["-mthumb", "-mcpu=arm7tdmi", "-mabi=apcs-gnu", "-std=gnu17",
             "-iquote", "include", "-DTESTING=0", "-DMODERN=1", "-DEMERALD", "-DRELEASE"]


def compile_probe(prefix, tmp):
    source = HEADERS + re.search(r"struct SaveLayout\n\{.*?\n\};", Path("src/save.c").read_text(), re.S)[0]
    source += "".join(f"\nstruct {name} probe{name};" for name in ROOTS)
    gcc = [prefix + "gcc", *ARM_FLAGS, "-x", "c", "-"]
    obj = tmp / "probe.o"
    subprocess.run([*gcc, "-gdwarf-5", "-c", "-o", obj], input=source, text=True, check=True)
    return subprocess.check_output([prefix + "readelf", "--debug-dump=info", "--wide", obj], text=True)


def debug_types(dump):
    """Parse only layout attributes. Ignore build paths, DIE offsets and line numbers."""
    dies = {}
    stack = []
    for line in dump.splitlines():
        entry = re.match(r"\s*<(\d+)><([0-9a-f]+)>:.*\(DW_TAG_(\w+)\)", line)
        if entry:
            depth, address, tag = entry.groups()
            node = {"kind": tag, "children": []}
            dies[int(address, 16)] = node
            del stack[int(depth):]
            if stack:
                stack[-1]["children"].append(node)
            stack.append(node)
            continue
        attr = re.search(r"DW_AT_(\w+)\s*:\s*(?:\(\w+\)\s*)?(.*)", line)
        if not attr or not stack:
            continue
        key, raw = attr.groups()
        if key == "name":
            node[key] = raw.split("): ")[-1]
        elif key == "type":
            node[key] = int(re.search(r"<0x([0-9a-f]+)>", raw)[1], 16)
        elif key in ("byte_size", "encoding", "upper_bound", "bit_size",
                     "data_member_location", "data_bit_offset"):
            node[key] = int(raw.split()[0], 0)
    return dies


def digest(data):
    return hashlib.sha256(json.dumps(data, sort_keys=True, separators=(",", ":")).encode()).hexdigest()


def layout(dump):
    dies = debug_types(dump)
    records = {}

    def describe(node):
        kind = node["kind"]
        if kind in ("typedef", "const_type", "volatile_type"):
            return describe(dies[node["type"]])
        if kind == "array_type":
            shape = [child["upper_bound"] + 1 for child in node["children"]]
            return [shape, describe(dies[node["type"]])]
        size = node["byte_size"]
        if kind in ("base_type", "enumeration_type", "pointer_type"):
            return [kind, size, node.get("encoding")]
        if kind not in ("structure_type", "union_type"):
            raise ValueError(f"Unsupported saved type {kind}")
        fields = []
        for field in node["children"]:
            if field["kind"] != "member":
                continue
            offset = (field["data_bit_offset"] if "bit_size" in field
                      else 8 * field.get("data_member_location", 0))
            fields.append([field.get("name"), offset, field.get("bit_size"), describe(dies[field["type"]])])
        if "name" not in node:
            return [kind, size, fields]
        records[node["name"]] = [size, digest([kind, fields])]
        return node["name"]

    for node in dies.values():
        if node.get("name") in ROOTS and node["kind"] == "structure_type":
            describe(node)
    if not set(ROOTS) <= records.keys():
        raise ValueError(f"Missing layout probes: {set(ROOTS) - records.keys()}")
    return records


def frontier_ids():
    """The .party entry order is immaterial. Each saved number has exactly one owner."""
    constants = Path("include/constants/battle_frontier_custom_mons.h").read_text()
    output = Path("src/data/battle_frontier/frontiermons.h").read_text()
    count = int(re.search(r"#define NUM_CUSTOM_FRONTIER_MONS\s+(\d+)", constants)[1])
    ids = [(key, int(value)) for key, value in re.findall(
        r"^#define\s+(CUSTOM_FRONTIER_MON_\w+)\s+(\d+)", constants, re.M)
        if key not in ("CUSTOM_FRONTIER_MON_GENERIC_START", "CUSTOM_FRONTIER_MON_GENERIC_END")]
    pairs = re.findall(r"\[(CUSTOM_FRONTIER_MON_\w+)\]\s*=\s*\{[^}]*?\.species\s*=\s*(SPECIES_\w+),", output)
    # Retired slots retain their original save identity and must stay empty in the ROM.
    retired = dict(re.findall(
        r"^#define\s+(CUSTOM_FRONTIER_MON_\w+)\s+\d+\s+// Retired: (SPECIES_\w+)$", constants, re.M))
    species = dict(pairs)
    if retired.keys() & species.keys():
        raise ValueError("Retired Frontier set ID reused")
    species.update(retired)
    if (sorted(i for _, i in ids) != list(range(count)) or len(dict(ids)) != count
            or len(pairs) + len(retired) != count or set(dict(ids)) != set(species)):
        raise ValueError("Duplicate, missing or unassigned Frontier set ID")
    return sorted((i, key, species[key]) for key, i in ids)


def persistent_ids(prefix, tmp):
    """Use the ARM compiler to evaluate expressions and implicit enum values."""
    groups = {
        "flags": "FLAG_", "vars": "VAR_", "opponents": "TRAINER_", "species": "SPECIES_",
        "items": "ITEM_", "moves": "MOVE_", "game_stat": "GAME_STAT_", "battle_partner": "PARTNER_",
        "battle_frontier_trainers": "FRONTIER_TRAINER_", "pokedex": "NATIONAL_DEX_",
        "battle_frontier": "(?:FRONTIER_FACILITY_|FRONTIER_MODE_|CHALLENGE_STATUS_)",
        "frontier_util": "FRONTIER_DIFFICULTY_", "region_map_sections": "(?:MAPSEC_|METLOC_)",
        "map_groups": "MAP_",
        "pokemon": "(?:TYPE_|NATURE_)", "pokeball": "BALL_",
        "trainers": "(?:FACILITY_CLASS_|TRAINER_(?:FRONTIER_BRAIN|PLAYER|PREPARED_FACILITY|SECRET_BASE|RECORD_MIXING_|EREADER))",
    }
    gcc = [prefix + "gcc", *ARM_FLAGS, "-x", "c", "-"]
    defined = subprocess.check_output([*gcc, "-dM", "-E"], input=HEADERS, text=True)
    active = set(re.findall(r"^#define (\w+) ", defined, re.M))
    names = {}
    for header, pattern in groups.items():
        path = "pokeball.h" if header == "pokeball" else f"constants/{header}.h"
        source = (Path("include") / path).read_text()
        macros = set(re.findall(r"^#define\s+(" + pattern + r"\w*)[ \t]+", source, re.M))
        enums = set(re.findall(r"^\s*(" + pattern + r"\w*)\s*[,=]", source, re.M))
        names[header] = sorted((macros & active) | enums)
        if not names[header]:
            raise ValueError(f"No IDs found in {header}")
    names["flash"] = ["SAVE_FORMAT_VERSION", "SECTOR_SIGNATURE", "SECTOR_SIZE", "SECTOR_DATA_SIZE",
                      "NUM_CORE_SAVE_SECTORS", "NUM_PC_SAVE_SECTORS", "SECTOR_LOG_FIRST", "SECTOR_LOG_LAST",
                      "SECTOR_SCRATCH", "SECTOR_ID_HOF_1", "SECTOR_ID_HOF_2", "TOTAL_BOXES_COUNT", "IN_BOX_COUNT"]
    source = HEADERS + '\nconst u32 ids[] __attribute__((section(".ids"))) = {\n'
    source += ",\n".join(name for group in names.values() for name in group) + "\n};\n"
    obj, data = tmp / "ids.o", tmp / "ids.bin"
    subprocess.run([*gcc, "-c", "-o", obj], input=source, check=True, text=True)
    subprocess.run([prefix + "objcopy", "-O", "binary", "-j", ".ids", obj, data], check=True)
    values = iter(struct.iter_unpack("<I", data.read_bytes()))
    return {key: {name: next(values)[0] for name in group} for key, group in names.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", nargs="?", default="arm-none-eabi-")
    parser.add_argument("--capture", type=Path, help="capture a new version from a private mGBA log")
    parser.add_argument("--write", action="store_true", help="record a reviewed baseline")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        records = layout(compile_probe(args.prefix, Path(tmp)))
        ids = persistent_ids(args.prefix, Path(tmp))
    flash = ids.pop("flash")
    version = flash["SAVE_FORMAT_VERSION"]
    fixture_path = Path(f"test/fixtures/save-v{version}-postgame.bin")
    if args.capture:
        rows = re.findall(r"GBA Debug: V([0-9a-f]{128})", args.capture.read_text())
        fixture = bytes.fromhex("".join(rows))
    else:
        fixture = fixture_path.read_bytes()
    header = [version, *(records[name][0] for name in
               ("SaveBlock2", "SaveBlock1", "SaveBlock3", "PokemonStorage", "BoxPokemon")),
              flash["TOTAL_BOXES_COUNT"], flash["IN_BOX_COUNT"]]
    # This extension occupies the zeroed tail of the last v2 core sector.
    # It follows the four original blocks, outside the frozen layout header.
    machines = records.pop("TMHMPocketExtension")
    used = records["SaveLayout"][0] + sum(header[1:5]) + machines[0]
    available = flash["NUM_CORE_SAVE_SECTORS"] * flash["SECTOR_DATA_SIZE"]
    if len(fixture) != 128 * 1024 or list(struct.unpack_from("<8H", fixture)) != header or used > available:
        raise SystemExit("Save space exceeded or reference save does not match the release header")
    if args.capture:
        with fixture_path.open("xb") as output:
            output.write(fixture)
    sets = frontier_ids()
    baseline = Path(f"test/fixtures/save-v{version}-layout.json")
    current = {"flash": flash, "records": records, "machine_extension": machines, "frontier": [len(sets), digest(sets)],
               "ids": {group: [len(values), digest(values)] for group, values in ids.items()},
               "fixture": hashlib.sha256(fixture).hexdigest()}
    expected = json.loads(baseline.read_text()) if baseline.exists() else {}
    if expected:
        count, checksum = expected["frontier"]
        if digest(sets[:count]) != checksum:
            raise SystemExit("Saved Frontier set IDs changed. Keep old numbers, names and species and append new IDs.")
    if args.write:
        if expected and "machine_extension" not in expected:
            page, start = divmod(used - machines[0], flash["SECTOR_DATA_SIZE"])
            offset = page * flash["SECTOR_SIZE"] + start
            if any(fixture[offset:offset + machines[0]]):
                raise SystemExit("Reference save uses the machine extension bytes")
        if expected.get("machine_extension", machines) != machines:
            raise SystemExit("Frozen machine extension changed. Preserve this version and create a new one.")
        if expected and any(expected[key] != current[key] for key in ("records", "flash", "fixture")):
            raise SystemExit("Frozen layout or fixture changed. Preserve this version and create a new one.")
        baseline.write_text(json.dumps(current, indent=2, sort_keys=True) + "\n")
    elif current != expected:
        for key, value in current.items():
            if isinstance(value, dict):
                old = expected.get(key, {})
                changed = [name for name in sorted(value.keys() | old.keys()) if old.get(name) != value.get(name)]
                if changed:
                    print(f"Changed {key}: {', '.join(changed)}")
            elif expected.get(key) != value:
                print(f"Changed {key}")
        raise SystemExit("Save compatibility check failed. Review docs/save_storage.md before updating the baseline.")
    print(f"Save v{version}: {used}/{available} core bytes, {len(records)} records, {len(sets)} Frontier set IDs")


if __name__ == "__main__":
    main()
