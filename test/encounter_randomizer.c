#include "global.h"
#include "encounter_randomizer.h"
#include "event_data.h"
#include "pokemon.h"
#include "starter_choose.h"
#include "wild_encounter.h"
#include "test/test.h"
#include "constants/layouts.h"
#include "constants/maps.h"
#include "constants/vars.h"

static u16 FindMappableSeedForSlot(u16 species, u16 settings, u32 slotSalt)
{
    u16 seed;

    for (seed = 1; seed < 512; seed++)
    {
        if (GetRandomizedWildEncounterSpeciesForSeedAndSlot(species, seed, settings, slotSalt) != species)
            return seed;
    }

    return 0;
}

static u16 FindMappableGiftSeedForSlot(u16 species, u16 settings, u32 giftSlot)
{
    u16 seed;

    for (seed = 1; seed < 512; seed++)
    {
        if (GetRandomizedGiftSpeciesForSeedAndSlot(species, seed, settings, giftSlot) != species)
            return seed;
    }

    return 0;
}

static u16 FindMappableGiftEggSeedForSlot(u16 species, u16 settings, u32 giftSlot)
{
    u16 seed;

    for (seed = 1; seed < 4096; seed++)
    {
        if (GetRandomizedGiftEggSpeciesForSeedAndSlot(species, seed, settings, giftSlot) != species)
            return seed;
    }

    return 0;
}

static u16 FindGiftSeedWithDifferentSlotResults(u16 species, u16 settings, u32 slotA, u32 slotB)
{
    u16 seed;

    for (seed = 1; seed < 4096; seed++)
    {
        u16 speciesA = GetRandomizedGiftSpeciesForSeedAndSlot(species, seed, settings, slotA);
        u16 speciesB = GetRandomizedGiftSpeciesForSeedAndSlot(species, seed, settings, slotB);

        if (speciesA != species && speciesB != species && speciesA != speciesB)
            return seed;
    }

    return 0;
}

static u16 FindMappableSeed(u16 species, u16 settings)
{
    return FindMappableSeedForSlot(species, settings, 0);
}

static u16 FindSeedWithDifferentSlotResults(u16 species, u16 settings, u32 slotSaltA, u32 slotSaltB)
{
    u16 seed;

    for (seed = 1; seed < 4096; seed++)
    {
        u16 speciesA = GetRandomizedWildEncounterSpeciesForSeedAndSlot(species, seed, settings, slotSaltA);
        u16 speciesB = GetRandomizedWildEncounterSpeciesForSeedAndSlot(species, seed, settings, slotSaltB);

        if (speciesA != species && speciesB != species && speciesA != speciesB)
            return seed;
    }

    return 0;
}

static u16 FindSeedThatMapsSlotToType(u16 species, u16 settings, u32 slotSalt, enum Type type, bool32 shouldMatch)
{
    u16 seed;

    for (seed = 1; seed < 4096; seed++)
    {
        u16 randomized = GetRandomizedWildEncounterSpeciesForSeedAndSlot(species, seed, settings, slotSalt);
        bool32 matches = GetSpeciesType(randomized, 0) == type || GetSpeciesType(randomized, 1) == type;

        if (randomized != species && matches == shouldMatch)
            return seed;
    }

    return 0;
}

static u16 GetTotalBST_(u16 species)
{
    return GetSpeciesBaseHP(species)
         + GetSpeciesBaseAttack(species)
         + GetSpeciesBaseDefense(species)
         + GetSpeciesBaseSpeed(species)
         + GetSpeciesBaseSpAttack(species)
         + GetSpeciesBaseSpDefense(species);
}

static s32 Abs32(s32 value)
{
    return value < 0 ? -value : value;
}

static u16 FindValidSpeciesWithFlag(u32 flag)
{
    u16 species;

    for (species = SPECIES_NONE + 1; species < NUM_SPECIES; species++)
    {
        bool32 matches = FALSE;
        u16 settings = ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS
                     | ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS
                     | ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS;

        switch (flag)
        {
        case ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS:
            matches = gSpeciesInfo[species].isRestrictedLegendary;
            break;
        case ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS:
            matches = gSpeciesInfo[species].isSubLegendary;
            break;
        case ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS:
            matches = gSpeciesInfo[species].isMythical;
            break;
        }

        if (matches && IsValidEncounterRandomizerSpecies(species, SPECIES_POOCHYENA, settings))
            return species;
    }

    return SPECIES_NONE;
}

TEST("Encounter randomizer special disables wild randomization")
{
    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0xFFFF);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, 123);
    VarSet(VAR_0x8004, FALSE);
    VarSet(VAR_0x8005, TRUE);
    VarSet(VAR_0x8006, TRUE);
    VarSet(VAR_0x8007, TRUE);
    VarSet(VAR_0x8008, TRUE);

    EncounterRandomizer();

    EXPECT(!IsEncounterRandomizerEnabled());
    EXPECT_EQ(VarGet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS), 0);
    EXPECT_EQ(VarGet(VAR_ENCOUNTER_RANDOMIZER_SEED), 0);
}

TEST("Encounter randomizer special stores settings from temp vars")
{
    VarSet(VAR_0x8004, TRUE);
    VarSet(VAR_0x8005, TRUE);
    VarSet(VAR_0x8006, FALSE);
    VarSet(VAR_0x8007, TRUE);
    VarSet(VAR_0x8008, FALSE);

    EncounterRandomizer();

    EXPECT(IsEncounterRandomizerEnabled());
    EXPECT_EQ(VarGet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS),
              ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED | ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS);
    EXPECT_NE(VarGet(VAR_ENCOUNTER_RANDOMIZER_SEED), 0);
}

TEST("Encounter randomizer is deterministic and never maps to invalid species")
{
    u16 seed = FindMappableSeed(SPECIES_POOCHYENA, 0);
    u16 speciesA;
    u16 speciesB;

    ASSUME(seed != 0);

    speciesA = GetRandomizedWildEncounterSpeciesForSeed(SPECIES_POOCHYENA, seed, 0);
    speciesB = GetRandomizedWildEncounterSpeciesForSeed(SPECIES_POOCHYENA, seed, 0);

    EXPECT_EQ(speciesA, speciesB);
    EXPECT_NE(speciesA, SPECIES_NONE);
    EXPECT_NE(speciesA, SPECIES_EGG);
    EXPECT(IsSpeciesEnabled(speciesA));
    EXPECT(!gSpeciesInfo[speciesA].isWonderTradeBanned);
}

TEST("Encounter randomizer can map the same original species differently per encounter slot")
{
    u16 seed = FindSeedWithDifferentSlotResults(SPECIES_POOCHYENA, 0, 1, 2);
    u16 speciesA;
    u16 speciesB;

    ASSUME(seed != 0);

    speciesA = GetRandomizedWildEncounterSpeciesForSeedAndSlot(SPECIES_POOCHYENA, seed, 0, 1);
    speciesB = GetRandomizedWildEncounterSpeciesForSeedAndSlot(SPECIES_POOCHYENA, seed, 0, 2);

    EXPECT_EQ(speciesA, GetRandomizedWildEncounterSpeciesForSeedAndSlot(SPECIES_POOCHYENA, seed, 0, 1));
    EXPECT_NE(speciesA, speciesB);
}

TEST("Encounter randomizer uses the same table slot mapping DexNav reads")
{
    static const struct WildPokemon wildPokemon[] =
    {
        { 2, 4, SPECIES_POOCHYENA },
        { 3, 5, SPECIES_POOCHYENA },
    };
    u32 slotSalt = ((u32)wildPokemon >> 2) ^ ((u32)WILD_AREA_LAND << 24) ^ 1;
    u16 seed = FindMappableSeedForSlot(SPECIES_POOCHYENA, 0, slotSalt);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);

    EXPECT_EQ(GetRandomizedWildEncounterSlotSpecies(wildPokemon, 1, WILD_AREA_LAND),
              GetRandomizedWildEncounterSpeciesForSlot(SPECIES_POOCHYENA, slotSalt));
    EXPECT_NE(GetRandomizedWildEncounterSlotSpecies(wildPokemon, 1, WILD_AREA_LAND), SPECIES_POOCHYENA);
}

TEST("Encounter randomizer makes overworld ability attraction use randomized species types")
{
    static const struct WildPokemon wildPokemon[] =
    {
        { 2, 4, SPECIES_POOCHYENA },
        { 3, 5, SPECIES_TREECKO },
    };
    u32 slotSalt = ((u32)wildPokemon >> 2) ^ ((u32)WILD_AREA_LAND << 24);
    u16 seed = FindSeedThatMapsSlotToType(SPECIES_POOCHYENA, 0, slotSalt, TYPE_GRASS, TRUE);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);

    EXPECT(IsWildEncounterSlotType(wildPokemon, 0, WILD_AREA_LAND, TYPE_GRASS));
    EXPECT_NE(GetSpeciesType(wildPokemon[0].species, 0), TYPE_GRASS);
    EXPECT_NE(GetSpeciesType(wildPokemon[0].species, 1), TYPE_GRASS);
}

TEST("Encounter randomizer weighted mode stays within the configured BST range")
{
    u16 settings = ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED;
    u16 seed = FindMappableSeed(SPECIES_POOCHYENA, settings);
    u16 randomized;

    ASSUME(seed != 0);

    randomized = GetRandomizedWildEncounterSpeciesForSeed(SPECIES_POOCHYENA, seed, settings);
    EXPECT_LE(Abs32(GetTotalBST_(SPECIES_POOCHYENA) - GetTotalBST_(randomized)), 100);
}

TEST("Encounter randomizer weighted mode allows 150 BST variance for strong originals")
{
    u16 settings = ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED
                 | ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS
                 | ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS
                 | ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS;
    u16 seed = FindMappableSeed(SPECIES_GROUDON, settings);
    u16 randomized;

    ASSUME(seed != 0);

    randomized = GetRandomizedWildEncounterSpeciesForSeed(SPECIES_GROUDON, seed, settings);
    EXPECT_LE(Abs32(GetTotalBST_(SPECIES_GROUDON) - GetTotalBST_(randomized)), 150);
}

TEST("Encounter randomizer category levers exclude restricted legends sublegends and mythicals")
{
    u16 restricted = FindValidSpeciesWithFlag(ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS);
    u16 sublegend = FindValidSpeciesWithFlag(ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS);
    u16 mythical = FindValidSpeciesWithFlag(ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS);

    ASSUME(restricted != SPECIES_NONE);
    ASSUME(sublegend != SPECIES_NONE);
    ASSUME(mythical != SPECIES_NONE);

    EXPECT(!IsValidEncounterRandomizerSpecies(restricted, SPECIES_POOCHYENA, 0));
    EXPECT(!IsValidEncounterRandomizerSpecies(sublegend, SPECIES_POOCHYENA, 0));
    EXPECT(!IsValidEncounterRandomizerSpecies(mythical, SPECIES_POOCHYENA, 0));
    EXPECT(IsValidEncounterRandomizerSpecies(restricted, SPECIES_POOCHYENA, ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS));
    EXPECT(IsValidEncounterRandomizerSpecies(sublegend, SPECIES_POOCHYENA, ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS));
    EXPECT(IsValidEncounterRandomizerSpecies(mythical, SPECIES_POOCHYENA, ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS));
}

TEST("Encounter randomizer rejects banned and battle-only forms")
{
    u16 species;
    bool32 foundBanned = FALSE;
    bool32 foundBattleOnly = FALSE;

    for (species = SPECIES_NONE + 1; species < NUM_SPECIES; species++)
    {
        if (gSpeciesInfo[species].isWonderTradeBanned)
        {
            foundBanned = TRUE;
            EXPECT(!IsValidEncounterRandomizerSpecies(species, SPECIES_POOCHYENA, 0));
            break;
        }
    }

    for (species = SPECIES_NONE + 1; species < NUM_SPECIES; species++)
    {
        if (gSpeciesInfo[species].isMegaEvolution
            || gSpeciesInfo[species].isGigantamax
            || gSpeciesInfo[species].isTotem
            || gSpeciesInfo[species].isUltraBurst
            || gSpeciesInfo[species].isTeraForm
            || gSpeciesInfo[species].isPrimalReversion)
        {
            foundBattleOnly = TRUE;
            EXPECT(!IsValidEncounterRandomizerSpecies(species, SPECIES_POOCHYENA, 0));
            break;
        }
    }

    ASSUME(foundBanned);
    ASSUME(foundBattleOnly);
}

TEST("Altering Cave lists only Zubat even with an old cave set and the randomizer enabled")
{
    struct WarpData oldLocation = gSaveBlock1Ptr->location;
    u16 oldLayout = gMapHeader.mapLayoutId;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ALTERING_CAVE);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ALTERING_CAVE);
    gMapHeader.mapLayoutId = LAYOUT_ALTERING_CAVE;
    VarSet(VAR_ALTERING_CAVE_WILD_SET, 8);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, 123);

    u16 header = GetCurrentMapWildMonHeaderId();
    ASSUME(header != HEADER_NONE);
    const struct WildPokemonInfo *land = gWildMonHeaders[header].encounterTypes[TIME_MORNING].landMonsInfo;
    ASSUME(land != NULL);
    EXPECT_EQ(land->encounterRate, 14);
    for (u32 i = 0; i < LAND_WILD_COUNT; i++)
    {
        EXPECT_EQ(land->wildPokemon[i].species, SPECIES_ZUBAT);
        EXPECT_EQ(GetRandomizedWildEncounterSlotSpecies(land->wildPokemon, i, WILD_AREA_LAND), SPECIES_ZUBAT);
        EXPECT_EQ(land->wildPokemon[i].minLevel, 50);
        EXPECT_EQ(land->wildPokemon[i].maxLevel, 70);
    }
    gSaveBlock1Ptr->location = oldLocation;
    gMapHeader.mapLayoutId = oldLayout;
}

TEST("Altering Cave rolls eligible first stages only when an encounter is generated")
{
    static const u16 species[] = {SPECIES_PICHU, SPECIES_RATTATA_ALOLA, SPECIES_DITTO, SPECIES_COSMOG, SPECIES_MEWTWO, SPECIES_MEW};
    u16 oldLayout = gMapHeader.mapLayoutId;
    gMapHeader.mapLayoutId = LAYOUT_ALTERING_CAVE;
    for (u32 i = 0; i < ARRAY_COUNT(species); i++)
    {
        SET_RNG(RNG_ALTERING_CAVE_SPECIES, species[i]);
        EXPECT_EQ(ResolveWildEncounterSpecies(SPECIES_ZUBAT), species[i]);
        SET_RNG(RNG_ALTERING_CAVE_SHINY, i % 2);
        CreateWildMon(species[i], 50);
        EXPECT_EQ(IsMonShiny(&gEnemyParty[0]), i % 2);
    }
    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;
    EXPECT_EQ(ResolveWildEncounterSpecies(SPECIES_ZUBAT), SPECIES_ZUBAT);
    gMapHeader.mapLayoutId = oldLayout;
}

TEST("Abandoned Ship has the same nine distinct Water types in both rooms")
{
    struct WarpData oldLocation = gSaveBlock1Ptr->location;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ABANDONED_SHIP_ROOMS_B1F);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ABANDONED_SHIP_ROOMS_B1F);
    u16 rooms = GetCurrentMapWildMonHeaderId();
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ABANDONED_SHIP_HIDDEN_FLOOR_CORRIDORS);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ABANDONED_SHIP_HIDDEN_FLOOR_CORRIDORS);
    u16 corridors = GetCurrentMapWildMonHeaderId();
    gSaveBlock1Ptr->location = oldLocation;
    ASSUME(rooms != HEADER_NONE && corridors != HEADER_NONE);
    const struct WildPokemonInfo *a = gWildMonHeaders[rooms].encounterTypes[TIME_MORNING].waterMonsInfo;
    const struct WildPokemonInfo *b = gWildMonHeaders[corridors].encounterTypes[TIME_MORNING].waterMonsInfo;
    ASSUME(a != NULL && b != NULL);
    EXPECT_EQ(a->encounterRate, 4);
    EXPECT_EQ(b->encounterRate, 0);
    for (u32 i = 0; i < 9; i++)
    {
        EXPECT_EQ(a->wildPokemon[i].species, b->wildPokemon[i].species);
        EXPECT(IsSpeciesOfType(a->wildPokemon[i].species, TYPE_WATER));
        for (u32 j = 0; j < i; j++)
            EXPECT_NE(a->wildPokemon[i].species, a->wildPokemon[j].species);
    }
}

TEST("Encounter randomizer does not change direct CreateWildMon calls")
{
    u16 seed = FindMappableSeed(SPECIES_POOCHYENA, 0);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, FALSE);
    CreateWildMon(SPECIES_POOCHYENA, 5);
    EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_SPECIES), SPECIES_POOCHYENA);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);

    CreateWildMon(SPECIES_POOCHYENA, 5);
    EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_SPECIES), SPECIES_POOCHYENA);
}

TEST("Encounter randomizer does not randomize Battle Pike wild encounters")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    u16 seed = FindMappableSeed(SPECIES_POOCHYENA, 0);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;

    EXPECT(!IsEncounterRandomizerAllowedInCurrentMap());
    EXPECT_EQ(GetRandomizedWildEncounterSpeciesForSlot(SPECIES_POOCHYENA, 1), SPECIES_POOCHYENA);

    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Encounter randomizer does not randomize Battle Pyramid wild encounters")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    u16 seed = FindMappableSeed(SPECIES_POOCHYENA, 0);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;

    EXPECT(!IsEncounterRandomizerAllowedInCurrentMap());
    EXPECT_EQ(GetRandomizedWildEncounterSpeciesForSlot(SPECIES_POOCHYENA, 1), SPECIES_POOCHYENA);

    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Encounter randomizer still randomizes wild encounters outside Battle Frontier facilities")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    u16 seed = FindMappableSeedForSlot(SPECIES_POOCHYENA, 0, 1);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;

    EXPECT(IsEncounterRandomizerAllowedInCurrentMap());
    EXPECT_NE(GetRandomizedWildEncounterSpeciesForSlot(SPECIES_POOCHYENA, 1), SPECIES_POOCHYENA);

    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Encounter randomizer leaves gift species unchanged while disabled")
{
    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, FALSE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, 123);

    EXPECT_EQ(GetRandomizedGiftSpecies(SPECIES_CASTFORM_NORMAL, GIFT_RANDOMIZER_CASTFORM), SPECIES_CASTFORM_NORMAL);
    EXPECT_EQ(GetRandomizedGiftEggSpecies(SPECIES_WYNAUT, GIFT_RANDOMIZER_LAVARIDGE_EGG), SPECIES_WYNAUT);
}

TEST("Encounter randomizer randomizes gifts using the stored randomizer options")
{
    u16 seed = FindMappableGiftSeedForSlot(SPECIES_CASTFORM_NORMAL, 0, GIFT_RANDOMIZER_CASTFORM);
    u16 expected;

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);

    expected = GetRandomizedGiftSpeciesForSeedAndSlot(SPECIES_CASTFORM_NORMAL, seed, 0, GIFT_RANDOMIZER_CASTFORM);
    EXPECT_EQ(GetRandomizedGiftSpecies(SPECIES_CASTFORM_NORMAL, GIFT_RANDOMIZER_CASTFORM), expected);
    EXPECT_NE(expected, SPECIES_CASTFORM_NORMAL);
}

TEST("Encounter randomizer gift species are not blocked by wild encounter map exclusions")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    u16 seed = FindMappableGiftSeedForSlot(SPECIES_BELDUM, 0, GIFT_RANDOMIZER_BELDUM);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;

    EXPECT(!IsEncounterRandomizerAllowedInCurrentMap());
    EXPECT_NE(GetRandomizedGiftSpecies(SPECIES_BELDUM, GIFT_RANDOMIZER_BELDUM), SPECIES_BELDUM);

    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Encounter randomizer can map the same gift species differently per gift slot")
{
    u16 seed = FindGiftSeedWithDifferentSlotResults(
        SPECIES_TREECKO,
        0,
        GIFT_RANDOMIZER_STARTER_BRIEFCASE_GRASS,
        GIFT_RANDOMIZER_BIRCH_SECOND_MON);
    u16 speciesA;
    u16 speciesB;

    ASSUME(seed != 0);

    speciesA = GetRandomizedGiftSpeciesForSeedAndSlot(SPECIES_TREECKO, seed, 0, GIFT_RANDOMIZER_STARTER_BRIEFCASE_GRASS);
    speciesB = GetRandomizedGiftSpeciesForSeedAndSlot(SPECIES_TREECKO, seed, 0, GIFT_RANDOMIZER_BIRCH_SECOND_MON);

    EXPECT_NE(speciesA, speciesB);
}

TEST("Encounter randomizer gift eggs only choose species that can exist as eggs")
{
    u16 seed = FindMappableGiftEggSeedForSlot(SPECIES_WYNAUT, 0, GIFT_RANDOMIZER_LAVARIDGE_EGG);
    u16 randomized;

    ASSUME(seed != 0);

    randomized = GetRandomizedGiftEggSpeciesForSeedAndSlot(SPECIES_WYNAUT, seed, 0, GIFT_RANDOMIZER_LAVARIDGE_EGG);
    EXPECT(IsValidGiftEggRandomizerSpecies(randomized, SPECIES_WYNAUT, 0));
    EXPECT_NE(gSpeciesInfo[randomized].eggGroups[0], EGG_GROUP_NO_EGGS_DISCOVERED);
}

TEST("Encounter randomizer gift species script special reads species and slot vars")
{
    u16 seed = FindMappableGiftSeedForSlot(SPECIES_BELDUM, 0, GIFT_RANDOMIZER_BELDUM);

    ASSUME(seed != 0);

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
    gSpecialVar_0x8004 = SPECIES_BELDUM;
    gSpecialVar_0x8005 = GIFT_RANDOMIZER_BELDUM;

    EXPECT_EQ(ScriptGetRandomizedGiftSpecies(),
              GetRandomizedGiftSpeciesForSeedAndSlot(SPECIES_BELDUM, seed, 0, GIFT_RANDOMIZER_BELDUM));
}

TEST("Encounter randomizer briefcase starter uses saved species after it has been given")
{
    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_STARTER_MON, 1);
    VarSet(VAR_STARTER_SPECIES, SPECIES_BELDUM);

    EXPECT_EQ(GetStarterPokemon(1), SPECIES_BELDUM);

    VarSet(VAR_STARTER_SPECIES, SPECIES_NONE);
}
