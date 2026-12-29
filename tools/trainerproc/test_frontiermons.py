"""Run with python3 tools/trainerproc/test_frontiermons.py after building trainerproc."""
import re
import subprocess
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
from frontier_points import MYTHICAL_MEGA_POINTS, MYTHICAL_POINTS, eligibility, regulation, scores, species, update

CATALOG = TOOLS.parent / "src/data/battle_frontier/frontiermons.party"


class FrontierPointsTests(unittest.TestCase):
    def generate(self, source, mode, success=True):
        proc = subprocess.run(
            [str(TOOLS / "trainerproc/trainerproc"), mode, "-o", "-", "-i", "test.trainer", "-"],
            input=source, capture_output=True, text=True,
        )
        self.assertEqual(proc.returncode, 0 if success else 1, proc.stderr)
        return proc.stdout if success else proc.stderr

    def test_gemshot_support_in_all_trainer_variants(self):
        source = (TOOLS.parent / "src/data/trainers.party").read_text(encoding="utf8")
        for entry in re.split(r"(?m)(?=^=== TRAINER_)", source)[1:]:
            name = entry.splitlines()[0].strip("= ")
            if name in {"TRAINER_ROXANNE_1", "TRAINER_GRUNT_MUSEUM_2"}:
                continue
            # A setter elsewhere in a random pool may be omitted.
            pooled = "\nParty Size:" in entry
            for mon in entry.split("\n\n"):
                if "- Gemshot" in mon:
                    with self.subTest(trainer=name, mon=mon.splitlines()[0]):
                        self.assertIn("- Stealth Rock", mon if pooled else entry)

    def test_gemshot_support_in_random_frontier_sets(self):
        for entry in CATALOG.read_text(encoding="utf8").split("\n=== "):
            if "- Gemshot" in entry:
                self.assertIn("- Stealth Rock", entry, entry.splitlines()[0])

    def test_original_trainer_ids_are_stable(self):
        constants = (TOOLS.parent / "include/constants/battle_frontier_trainers.h").read_text()
        legacy = re.findall(r"^#define FRONTIER_TRAINER_(\w+)\s+(\d+)", constants, re.M)
        source = (TOOLS.parent / "src/data/frontiertrainers.trainer").read_text(encoding="utf8")
        names = re.findall(r"^=== (\w+) ===", source, re.M)
        for name, index in legacy:
            self.assertEqual(names[int(index)], "NPC_" + name)
        self.assertEqual(names[-7:], ["GUEST_" + name for name in
            ("ANABEL", "TUCKER", "SPENSER", "GRETA", "NOLAND", "LUCY", "BRANDON")])

    def test_frontier_tutors_and_shop_charge_the_displayed_prices(self):
        root = TOOLS.parent
        menus = (root / "src/field_specials.c").read_text(encoding="utf8")
        scripts = root / "data/maps"
        tutors = (scripts / "BattleFrontier_Lounge7/scripts.inc").read_text(encoding="utf8")
        shop = (scripts / "BattleFrontier_ExchangeServiceCorner/scripts.inc").read_text(encoding="utf8")

        def offers(menu):
            block = menus.split("[SCROLL_MULTI_BF_" + menu + "] =", 1)[1].split("gText_Exit", 1)[0]
            return [(re.sub(r"[' -]", lambda m: "" if m[0] == "'" else "_", name.upper()), price)
                    for name, price in re.findall(r'"([^"{]+)\{CLEAR_TO \w+\}(\d+)BP"', block)]

        def costs(text, kind):
            return [(name, price) for price, name in re.findall(
                r"setvar VAR_0x8008, (\d+)\s+setvar VAR_0x800[59], " + kind + r"_(\w+)", text)]

        left, right = offers("MOVE_TUTOR_1"), offers("MOVE_TUTOR_2")
        self.assertEqual((len(left), len(right)), (5, 5))
        self.assertEqual(len({move for move, _ in left + right}), 10)
        self.assertEqual(left + right, costs(tutors, "MOVE"))
        items = offers("EXCHANGE_CORNER_HOLD_ITEM_VENDOR")
        self.assertIn(("PUZZLE_BOX", "8"), items)
        self.assertEqual(items, costs(shop.split("EventScript_ChooseHoldItem::", 1)[1], "ITEM"))

    def test_starting_weather(self):
        trainer = (TOOLS.parent / "test/battle/trainer_control.party").read_text(encoding="utf8")
        for weather, constant in (("Rain", "RAIN"), ("Sun", "DROUGHT"), ("Sandstorm", "SANDSTORM"),
                                  ("Snow", "TRAINER_SNOW"), ("Hail", "TRAINER_HAIL"),
                                  ("Fog", "FOG_HORIZONTAL"), ("Rain Temporary", "RAIN | WEATHER_TRAINER_TEMPORARY"),
                                  ("Invalid", None),
                                  ("Sun\nStarting Weather: Rain", None)):
            with self.subTest(weather=weather):
                proc = subprocess.run(
                    [str(TOOLS / "trainerproc/trainerproc"), "-o", "-", "-i", "test.party", "-"],
                    input=trainer.split("\n===", 1)[0].replace("Starting Weather: Rain", "Starting Weather: " + weather),
                    capture_output=True, text=True,
                )
                if constant:
                    self.assertEqual(proc.returncode, 0, proc.stderr)
                    self.assertIn(f".startingWeather = WEATHER_{constant},", proc.stdout)
                    self.assertIn(".startingStatus = STARTING_STATUS_TRICK_ROOM,", proc.stdout)
                else:
                    self.assertNotEqual(proc.returncode, 0)

    def test_legacy_weather_spelling(self):
        trainer = (TOOLS.parent / "test/battle/trainer_control.party").read_text(encoding="utf8")
        example = trainer.split("\n===", 1)[0].replace("Starting Weather: Rain", "Starting Status: Weather Hail Temporary")
        proc = subprocess.run(
            [str(TOOLS / "trainerproc/trainerproc"), "-o", "-", "-i", "test.party", "-"],
            input=example, capture_output=True, text=True,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertIn(".startingWeather = WEATHER_TRAINER_HAIL | WEATHER_TRAINER_TEMPORARY,", proc.stdout)
        self.assertIn(".startingStatus = STARTING_STATUS_TRICK_ROOM,", proc.stdout)

    def test_brain_teams_and_draft_preferences(self):
        mon = """Pikachu @ Light Ball
Ability: Static
Timid Nature
EVs: 4 HP / 252 SpA / 252 Spe
IVs: 31 HP / 0 Atk / 31 Def / 31 SpA / 31 SpD / 31 Spe
Tera Types: Electric / Grass / Water
- Thunderbolt
- Grass Knot
- Fake Out
- Protect
"""
        fixed = "=== Anabel Multi Silver ===\n\n" + mon
        draft = "=== Spenser Gold ===\nPreference: Trick Room / Bulky Offense\n"
        output = self.generate(fixed + "\n" + draft, "-b")
        self.assertIn("struct TrainerMon sBrain_ANABEL_MULTI_SILVER[]", output)
        self.assertIn(".hasFixedIv = TRUE", output)
        self.assertIn(".teraFlex = TYPE_WATER", output)
        self.assertIn("enum FrontierTeamPreference sBrain_SPENSER_GOLD", output)
        self.assertIn("FRONTIER_TEAM_TRICK_ROOM", output)
        self.assertIn("FRONTIER_TEAM_BULKY_OFFENSE", output)
        self.generate(fixed.replace("- Protect\n", ""), "-b", success=False)
        self.generate(fixed.replace("Tera Types: Electric / Grass / Water\n", ""), "-b", success=False)
        self.generate(draft + "\n" + mon, "-b", success=False)
        self.generate(draft.replace("Trick Room", "Invalid"), "-b", success=False)

    def test_points_parser(self):
        catalog = CATALOG.read_text(encoding="utf8")
        example = catalog.split("\n\n", 1)[1].split("\n\n===", 1)[0]
        for value in ("1", "48", "0", "49", "ten", "1\nPoints: 2", ""):
            with self.subTest(value=value):
                points = "Points: " + value if value else ""
                text = re.sub(r"Points: \d+", points, example) + "\n"
                proc = subprocess.run(
                    [str(TOOLS / "trainerproc/trainerproc"), "-f", "-o", "-", "-i", "test.party", "-"],
                    input=text, capture_output=True, text=True,
                )
                if value in ("1", "48"):
                    self.assertEqual(proc.returncode, 0, proc.stderr)
                    self.assertIn(f".draftPoints = {value},", proc.stdout)
                else:
                    self.assertEqual(proc.returncode, 1)
                    self.assertIn("error:", proc.stderr)

    def test_only_count_each_species_once_per_event(self):
        event = {"reg": "G", "standings": [
            {"team": ["kyogre-primal", "groudon"], "po": 1},
            {"team": ["kyogre"], "po": 2},
            {"team": ["farigiraf"], "po": 9},
        ]}
        values = scores([event] * 50)
        self.assertEqual(values["kyogre"], values["groudon"])
        self.assertEqual(values["kyogre"], 48)
        self.assertEqual(values["farigiraf"], 2)
        self.assertEqual(scores([event])["kyogre"], scores([{
            "reg": "G", "standings": event["standings"][:1]
        }])["kyogre"])

    def test_regional_forms_and_format_changes(self):
        legal = eligibility()
        self.assertIn("S2", legal["persian"])
        self.assertNotIn("S2", legal["persian-alola"])
        self.assertNotIn("S3", legal["raichu-alola"])
        self.assertIn("S5", legal["raichu-alola"])
        self.assertNotIn("US19", legal["dialga-origin"])
        self.assertNotIn("H", legal["urshifu-rapid-strike"])
        self.assertIn("H", legal["ursaluna-bloodmoon"])
        self.assertEqual(regulation({"reg": "A-E", "id": "naic-2023", "dates": "June 30", "year": 2023}), "C")
        with self.assertRaises(ValueError):
            scores([{"reg": "H", "standings": [{"team": ["xerneas"], "po": 1}]}])

    def test_legal_absences_lower_scores_but_bans_do_not(self):
        cut = {"reg": "G", "standings": [{"team": ["kyogre"], "po": 1}]}
        missed = {"reg": "I", "standings": [{"team": ["pikachu"], "po": 1}]}
        banned = dict(missed, reg="H")
        points = scores([cut] * 20)["kyogre"]
        self.assertLess(scores([cut] * 20 + [missed] * 20)["kyogre"], points)
        self.assertEqual(scores([cut] * 20 + [banned] * 20)["kyogre"], points)

    def test_missing_eligibility_row_is_not_scored_as_absence(self):
        with self.assertRaisesRegex(ValueError, "Missing Frontier eligibility"):
            update("Missing Species @ Leftovers\nTags: Grass\n", {})

    def test_rescore_all_sets_and_preserve_other_fields(self):
        catalog = CATALOG.read_text(encoding="utf8")
        revised = update(catalog, {"incineroar": 48})
        self.assertEqual(update(revised, {"incineroar": 48}), revised)
        self.assertEqual(revised.count("\nPoints: "), catalog.count("\n=== "))
        mythicals = set()
        megas = set()
        for before, after in zip(catalog.split("\n=== ")[1:], revised.split("\n=== ")[1:]):
            name = species(re.search(r"^([^@\n]+) @ ", before, re.M)[1])
            if re.search(r"^Tags: .*\bMythical\b", before, re.M):
                mythicals.add(name)
                if re.search(r"^Tags: .*\bMega\b", before, re.M):
                    megas.add((name, re.search(r" @ (.+)$", before, re.M)[1]))
                self.assertEqual(before, after)
                self.assertGreater(int(re.search(r"Points: (\d+)", after)[1]), 2)
            else:
                self.assertIn("Points: 48\n" if name == "incineroar" else "Points: 1\n", after)
        self.assertEqual(mythicals, set(MYTHICAL_POINTS))
        self.assertEqual(megas, set(MYTHICAL_MEGA_POINTS))
        self.assertEqual(re.sub(r"Points: \d+", "", revised), re.sub(r"Points: \d+", "", catalog))


    def test_frontier_trainer_only_emits_metadata(self):
        header = self.generate("""=== TEST ===
Name: Mira
Pic: Hex Maniac
Class: Hex Maniac
Gender: Female
Items: Potion / Antidote
Battle Type: Doubles
AI: Smart Trainer
Mugshot: Purple
Starting Status: Trick Room
Specialty: Ghost
Preference: Trick Room / Tailwind / FRONTIER_TEAM_RAIN
""", mode="-t")
        for field in (
            "gFrontierTrainers[FRONTIER_TRAINER_COUNT]",
            "[FRONTIER_TRAINER_TEST] =",
            '.trainerName = _("Mira")',
            ".trainerPic = TRAINER_PIC_HEX_MANIAC",
            ".trainerClass = TRAINER_CLASS_HEX_MANIAC",
            "F_TRAINER_FEMALE |",
            ".items = { ITEM_POTION, ITEM_ANTIDOTE }",
            ".battleType = TRAINER_BATTLE_TYPE_DOUBLES",
            ".aiFlags = AI_FLAG_SMART_TRAINER",
            ".mugshotColor = MUGSHOT_COLOR_PURPLE",
            ".startingStatus = STARTING_STATUS_TRICK_ROOM",
            ".specialty = 1u << TYPE_GHOST",
            ".preferences = { FRONTIER_TEAM_TRICK_ROOM, FRONTIER_TEAM_TAILWIND, FRONTIER_TEAM_RAIN }",
        ):
            self.assertIn(field, header)
        for field in ("party", "partySize", "poolSize", "multiTeamSize", "encounterMusic"):
            self.assertNotIn(f".{field} =", header)

    def test_visitor_dialogue(self):
        header = "=== TEST ===\nName: Mira\nPic: Hex Maniac\n"
        lines = ("Greeting: Hi!\\nReady?\nVictory: Won!\nDefeat: Lost!\n"
                 "Offer: Partners?\nAccept: Great!\nDecline: Bye!\n")
        output = self.generate(header + lines, mode="-t")
        self.assertIn(r'.greeting = COMPOUND_STRING("Hi!\nReady?")', output)
        for key in ("victory", "defeat", "offer", "accept", "decline"):
            self.assertIn(f".{key} = COMPOUND_STRING", output)
        for text in [lines + "Accept: Again\n", "Victory: Yay!\n",
                     lines.replace("Hi!", "Too\\nmany"), lines.replace("Bye!", "{PLAYER}"),
                     lines.replace("Won!", 'cut"'), lines.replace("Lost!", "$")]:
            self.assertIn("Frontier dialogue", self.generate(header + text, mode="-t", success=False))

    def test_frontier_trainer_rejects_party_data(self):
        source = "=== TEST ===\nName: Mira\nPic: Hex Maniac\n"
        for extra, message in (
            ("\nWobbuffet\n", "Frontier trainers cannot contain Pokemon"),
            ("Party Size: 3\n", "unsupported Frontier trainer attribute"),
        ):
            with self.subTest(extra=extra):
                self.assertIn(message, self.generate(source + extra, mode="-t", success=False))

    def test_frontier_trainer_rejects_invalid_preferences(self):
        source = "=== TEST ===\nName: Mira\nPic: Hex Maniac\nPreference: "
        for value, message in (
            ("Trick Room / Tailwind / Rain / Sun", "too many identifiers"),
            ("Rain / FRONTIER_TEAM_RAIN", "duplicate Frontier team preference"),
            ("Trick Rom", "unknown Frontier team preference"),
        ):
            with self.subTest(value=value):
                self.assertIn(message, self.generate(source + value + "\n", mode="-t", success=False))

if __name__ == "__main__":
    unittest.main()
