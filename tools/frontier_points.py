"""Refresh Frontier Points from a cached https://vgchistory.com/data.js file.

Run python tools/frontier_points.py path/to/data.js from the project root.
Use the published top eight as a uniform cut across events. Count every eligible
event, including regulations in which the species never made the standings.
The species/form matrix is for the 2017 through December 2026 event archive.
Regional dexes: https://github.com/PokeAPI/pokeapi/tree/master/data/v2/csv
Game availability: https://github.com/smogon/pokemon-showdown/tree/master/data
Rules: https://victoryroad.pro/sv-rules-regulations/
Regional form exceptions: https://bulbapedia.bulbagarden.net/wiki/Video_Game_Championships
Champions rosters: https://vgchistory.com/regulations/m-a (also m-b and m-c).
Species absent from reported teams receive one point, except for Mythicals.
Their limited eligibility makes tournament absence a poor proxy for strength.
"""
import csv
import json
import re
import sys
from collections import Counter, defaultdict
from math import sqrt
from pathlib import Path


# Doubles ratings for the actual Frontier sets. See docs/frontier-mythical-points.md
# for the comparison picks, standalone utility and constraints behind each score.
MYTHICAL_POINTS = {
    "mew": 36,
    "celebi": 38,
    "jirachi": 33,
    "deoxys": 30,
    "deoxys-attack": 37,
    "deoxys-defense": 24,
    "deoxys-speed": 35,
    "phione": 11,
    "manaphy": 30,
    "darkrai": 35,
    "shaymin": 28,
    "shaymin-sky": 38,
    "arceus": 48,
    "arceus-fairy": 48,
    "arceus-ground": 48,
    "victini": 41,
    "keldeo": 35,
    "meloetta": 29,
    "genesect": 36,
    "diancie": 34,
    "hoopa": 27,
    "hoopa-unbound": 42,
    "volcanion": 36,
    "magearna": 46,
    "marshadow": 44,
    "zeraora": 39,
    "zarude": 34,
    "pecharunt": 33,
    "melmetal": 38,
}
MYTHICAL_MEGA_POINTS = {
    ("darkrai", "Darkranite"): 40,
    ("diancie", "Diancite"): 38,
    ("magearna", "Magearnite"): 48,
    ("zeraora", "Zeraorite"): 44,
    ("melmetal", "Melmetalite"): 40,
}


def tournaments(path):
    # Parse the data literal only. Never execute downloaded JavaScript.
    data = Path(path).read_text(encoding="utf8").split("const T = ", 1)[1].split(";\n", 1)[0]
    rows = json.loads(re.sub(r'^(\s+)(\w+): ', r'\1"\2": ', data, flags=re.M))
    for event in rows:
        if re.fullmatch(r"VGC(0[89]|1[0-6])", event["reg"]):
            continue
        if any(row.get("team") for row in event["standings"]):
            yield event


def species(name):
    slug = name.lower().replace(" ", "-").replace(".", "").replace("'", "")
    # Keep regional variants and independently selectable forms separate.
    slug = re.sub(r"-(mega(-[xyz])?|primal|gmax|crowned|terastal)$", "", slug)
    return {
        "indeedee-m": "indeedee", "gastrodon-east": "gastrodon",
        "urshifu-single-strike": "urshifu", "oinkologne-m": "oinkologne",
        "squawkabilly-green": "squawkabilly", "squawkabilly-white": "squawkabilly",
        "basculin-red-striped": "basculin", "basculin-blue-striped": "basculin",
        # Use the existing Zygarde rating for both starting forms and abilities.
        "zygarde-10-aura-break": "zygarde", "zygarde-10-power-construct": "zygarde",
        "zygarde-50-power-construct": "zygarde",
    }.get(slug, slug)


def regulation(event):
    # History groups the early years of SwSh and SV into multi-format buckets.
    reg = event["reg"]
    if reg not in ("S1-7", "S8-13", "A-E"):
        return reg
    month = event["dates"][:3]
    if reg == "S1-7":
        return {"Jan": "S2", "Feb": "S2", "Mar": "S3", "Aug": "S5", "Dec": "S7"}[month]
    if reg == "S8-13":
        if event["year"] == 2022:
            return {"Jan": "S11", "Oct": "S13"}.get(month, "S12")
        # Asia Players Cup ran Series 9 despite its September final.
        return {"Apr": "S8", "Jul": "S9", "Sep": "S9", "Oct": "S10", "Nov": "S11"}[month]
    if event["id"] in ("regional-fort-wayne-in-2023", "naic-2023"):
        return "C"  # Weekends spanning a regulation change.
    if event["year"] == 2022:
        return "A"
    return next(code for code, months in [
        ("A", "Jan"), ("B", "Feb Mar"), ("C", "Apr May Jun"),
        ("D", "Jul Aug Sep"), ("E", "Oct Nov Dec"),
    ] if month in months.split())


def eligibility():
    with Path(__file__).with_name("frontier_eligibility.csv").open(encoding="utf8") as table:
        return {row["species"]: set(row["regulations"].split()) for row in csv.DictReader(table)}


def scores(events):
    total = Counter()
    allowed = eligibility()
    appearances = set()
    cuts = defaultdict(Counter)
    for event in events:
        reg = regulation(event)
        total[reg] += 1
        top = set()
        for row in event["standings"]:
            for entry in row["team"]:
                name = species(entry)
                if name == "floette" and reg.startswith("M-"):
                    name = "floette-eternal"
                if reg not in allowed.get(name, set()):
                    raise ValueError(f"Check {name} eligibility at {event.get('id', reg)}")
                appearances.add(name)
                if row.get("pl", [row["po"], row["po"]])[1] <= 8:
                    top.add(name)
        for name in top:
            cuts[name][reg] += 1

    result = {}
    for name in appearances:
        regs = allowed[name] & total.keys()
        # Reward frequent cuts when available, peak performance and longevity.
        # Shrink short samples so a single win cannot earn maximum points.
        n = sum(cuts[name].values())
        rate = n / (sum(total[r] for r in regs) + 10)
        peak = max(cuts[name][r] / (total[r] + 10) for r in regs)
        longevity = min(1, n / 100)
        value = 0.5 * rate + 0.3 * peak + 0.2 * longevity
        # A staple can dominate a restricted window or persist across eras.
        frequent = sum(cuts[name][r] * 2 >= total[r] for r in regs if total[r] >= 8)
        if rate >= 0.70 or (rate >= 0.55 and peak >= 0.80) or (frequent >= 4 and n >= 150):
            result[name] = 48
        else:
            result[name] = min(47, 2 + round(45 * sqrt(value / 0.80)))
    return result


def update(text, points):
    names = {species(name) for name in re.findall(r"^([^@\n]+) @ ", text, flags=re.M)}
    missing = names - eligibility().keys()
    if missing:
        raise ValueError("Missing Frontier eligibility rows: " + ", ".join(sorted(missing)))

    def assign(match):
        header, name = match.groups()
        key = species(name)
        if re.search(r"^Tags: .*\bMythical\b", header, re.M):
            item = header.split("\n", 1)[0].split(" @ ", 1)[1]
            value = MYTHICAL_MEGA_POINTS.get((key, item), MYTHICAL_POINTS[key])
        else:
            value = points.get(key, 1)
        return header + "Points: " + str(value) + "\n"

    return re.sub(r"^(([^@\n]+) @ [^\n]+\n(?:[^\n]+\n)*?Tags: [^\n]+\n)(?:Points: \d+\n)?",
                  assign, text, flags=re.M)


if __name__ == "__main__":
    catalog = Path("src/data/battle_frontier/frontiermons.party")
    text = catalog.read_text(encoding="utf8")
    events = list(tournaments(sys.argv[1]))
    points = scores(events)
    updated = update(text, points)
    if len(events) < 400 or updated.count("\nPoints: ") != updated.count("\n=== "):
        raise ValueError("Incomplete results or incomplete Frontier catalog")
    catalog.write_text(updated, encoding="utf8", newline="\n")
    print(f"Scored {updated.count('Points: ')} sets using {len(events)} events")
