"""Host-side regression checks for trainerproc's Frontier data."""

import pathlib
import re
import subprocess
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools/trainerproc/trainerproc"


class FrontierMonTests(unittest.TestCase):
    def generate(self, source, mode="-f", success=True):
        with tempfile.TemporaryDirectory() as directory:
            output = pathlib.Path(directory) / "frontiermons.h"
            result = subprocess.run(
                [str(TOOL), mode, "-i", "fixture.party", "-o", str(output), "-"],
                input=source, text=True, capture_output=True, timeout=15,
            )
            if success:
                self.assertEqual(result.returncode, 0, result.stderr)
                return output.read_text()
            self.assertNotEqual(result.returncode, 0)
            return result.stderr

    def test_preserves_all_individual_set_fields(self):
        header = self.generate("""=== WOBBUFFET_1 ===

Testmon (Wobbuffet) (F) @ Leftovers
Level: 50
Ability: Shadow Tag
Ball: Cherish
Bold Nature
Shiny: Yes
Tera Type: Water
EVs: 252 HP / 252 Def / 4 SpD
Tags: Nonrestricted / Nonlegendary / Psychic
Points: 42
- Counter
- Mirror Coat
- Encore
- Safeguard
""")
        for field in (
            '.nickname = COMPOUND_STRING("Testmon")',
            ".species = SPECIES_WOBBUFFET", ".gender = TRAINER_MON_FEMALE",
            ".heldItem = ITEM_LEFTOVERS", ".ability = ABILITY_SHADOW_TAG",
            ".lvl = 50", ".ball = BALL_CHERISH", ".nature = NATURE_BOLD",
            ".isShiny = TRUE", ".teraType = TYPE_WATER",
            ".ev = TRAINER_PARTY_EVS(252, 0, 252, 0, 0, 4)",
            "MOVE_COUNTER", "MOVE_MIRROR_COAT", "MOVE_ENCORE", "MOVE_SAFEGUARD",
            ".tags = FRONTIER_MON_TAG_NONRESTRICTED | FRONTIER_MON_TAG_NONLEGENDARY | FRONTIER_MON_TAG_PSYCHIC",
            "[FRONTIER_MON_WOBBUFFET_1] =",
            "[FRONTIER_MON_WOBBUFFET_1] = 42,",
        ):
            self.assertIn(field, header)
        self.assertNotIn(".party =", header)
        self.assertNotIn(".trainerName", header)

    def test_all_shared_tags_and_high_bits(self):
        data = (ROOT / "src/data/frontiermons_data.h").read_text()
        tags = re.findall(r"F\(([A-Z_]+), (\d+)\)", data)
        self.assertEqual(len(tags), 22)
        self.assertEqual(len({int(bit) for _, bit in tags}), 22)
        self.assertTrue(all(int(bit) < 32 for _, bit in tags))
        names = " / ".join(name.replace("_", " ").title() for name, _ in tags)
        header = self.generate(f"=== ALL_TAGS ===\n\nWobbuffet\nTags: {names}\n")
        for name, _ in tags:
            self.assertIn(f"FRONTIER_MON_TAG_{name}", header)

    def test_prefixed_tag_constants(self):
        header = self.generate("=== TEST ===\n\nWobbuffet\nTags: FRONTIER_MON_TAG_STEEL\n")
        self.assertIn(".tags = FRONTIER_MON_TAG_STEEL", header)

    def test_unknown_tags_are_rejected(self):
        error = self.generate("=== TEST ===\n\nWobbuffet\nTags: Steeel\n", success=False)
        self.assertIn("unknown Frontier tag", error)

    def test_invalid_points_are_rejected(self):
        source = "=== TEST ===\n\nWobbuffet\nPoints: "
        for value in ("-65536", "65536"):
            with self.subTest(value=value):
                self.assertIn("out of the supported signed range", self.generate(source + value + "\n", success=False))
        self.assertIn("invalid integer", self.generate(source + "high\n", success=False))
        self.assertIn("duplicate 'Points'", self.generate(source + "1\nPoints: 2\n", success=False))
        self.assertIn("only supported for Frontier mons", self.generate(source + "1\n", mode="-p", success=False))

    def test_points_are_signed(self):
        for value in (-65535, -1, 0, 65535):
            with self.subTest(value=value):
                header = self.generate(f"=== TEST ===\n\nWobbuffet\nPoints: {value}\n")
                self.assertIn("const s32 gFrontierMonPoints", header)
                self.assertIn(f"[FRONTIER_MON_TEST] = {value},", header)

    def test_frontier_draft_tags_emit_additions_and_suppressions(self):
        header = self.generate("""=== TEST ===

Pelipper
Tags: Water / Flying
Draft Tags: Rain Setter / Tailwind Setter / !FRONTIER_DRAFT_TAG_RAIN_PAYOFF
""")
        self.assertIn(".tags = FRONTIER_MON_TAG_WATER | FRONTIER_MON_TAG_FLYING", header)
        self.assertIn("gFrontierMonDraftTags[FRONTIER_MON_COUNT]", header)
        self.assertIn(".add = FRONTIER_DRAFT_TAG(RAIN_SETTER) | FRONTIER_DRAFT_TAG(TAILWIND_SETTER)", header)
        self.assertIn(".remove = FRONTIER_DRAFT_TAG(RAIN_PAYOFF)", header)

    def test_frontier_draft_tags_reject_unknown_duplicates_and_non_frontier_sets(self):
        source = "=== TEST ===\n\nPelipper\nDraft Tags: "
        for value, message in (
            ("Rainy Setter", "unknown Frontier draft tag"),
            ("Rain Setter / !Rain Setter", "duplicate Frontier draft tag"),
            ("Rain Setter /", "expected a Frontier draft tag"),
        ):
            with self.subTest(value=value):
                self.assertIn(message, self.generate(source + value + "\n", success=False))
        self.assertIn("only supported for Frontier mons",
                      self.generate(source + "Rain Setter\n", mode="-p", success=False))

    def test_trainer_fields_are_rejected(self):
        error = self.generate("=== TEST ===\nName: Trainer\n\nWobbuffet\n", success=False)
        self.assertIn("cannot contain trainer attributes", error)

    def test_only_one_mon_per_entry(self):
        error = self.generate("=== TEST ===\n\nWobbuffet\n\nWynaut\n", success=False)
        self.assertIn("exactly one Pokemon", error)

    def test_empty_roster_is_valid(self):
        header = self.generate("")
        self.assertIn("FRONTIER_MON_COUNT", header)
        self.assertIn('"frontiermons_data.h"', header)
        self.assertNotIn(".species", header)

    def test_defaults_match_trainer_sets(self):
        header = self.generate("=== DEFAULTS ===\n\nWobbuffet\n")
        self.assertIn(".lvl = 100", header)
        self.assertIn(".nature = NATURE_HARDY", header)
        self.assertIn(".ball = POKEBALL_COUNT", header)
        self.assertIn(".gender = TRAINER_MON_RANDOM_GENDER", header)
        self.assertNotIn(".teraType", header)

    def test_tag_parser_enforces_its_capacity(self):
        source = "=== TEST ===\n\nWobbuffet\nTags: "
        self.generate(source + " / ".join(["Normal"] * 32) + "\n")
        error = self.generate(source + " / ".join(["Normal"] * 33) + "\n", success=False)
        self.assertIn("too many identifiers", error)

    def test_roster_is_not_limited_to_a_trainer_party(self):
        header = self.generate("\n".join(f"=== SET_{i} ===\n\nWobbuffet\n" for i in range(300)))
        self.assertEqual(header.count(".species = SPECIES_WOBBUFFET"), 300)
        self.assertIn("[FRONTIER_MON_SET_299]", header)

    def test_player_party_mode_keeps_existing_tags(self):
        header = self.generate("=== PREMADE_TEST ===\n\nWobbuffet\nTags: Lead\n", mode="-p")
        self.assertIn(".tags = MON_POOL_TAG_LEAD", header)
        self.assertIn(".partySize = 1", header)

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
Preference: Trick Room / Tailwind / FRONTIER_TEAM_RAIN
""", mode="-t")
        for field in (
            "gFrontierTrainers[FRONTIER_TRAINER_COUNT]",
            "[FRONTIER_TRAINER_TEST] =",
            '.trainerName = _("Mira")',
            ".trainerPic = TRAINER_PIC_HEX_MANIAC",
            ".trainerClass = TRAINER_CLASS_HEX_MANIAC",
            ".gender = TRAINER_GENDER_FEMALE",
            ".items = { ITEM_POTION, ITEM_ANTIDOTE }",
            ".battleType = TRAINER_BATTLE_TYPE_DOUBLES",
            ".aiFlags = AI_FLAG_SMART_TRAINER",
            ".mugshotColor = MUGSHOT_COLOR_PURPLE",
            ".startingStatus = { .trickRoom = TRUE, }",
            ".preferences = { FRONTIER_TEAM_TRICK_ROOM, FRONTIER_TEAM_TAILWIND, FRONTIER_TEAM_RAIN }",
        ):
            self.assertIn(field, header)
        for field in ("party", "partySize", "poolSize", "multiTeamSize", "encounterMusic"):
            self.assertNotIn(f".{field} =", header)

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
