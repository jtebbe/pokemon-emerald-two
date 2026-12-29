#include "global.h"
#include "battle.h"
#include "battle_pike.h"
#include "battle_factory.h"
#include "battle_tower.h"
#include "battle_util.h"
#include "event_data.h"
#include "cable_club.h"
#include "frontier_facility.h"
#include "item_use.h"
#include "malloc.h"
#include "pokemon.h"
#include "random.h"
#include "test/test.h"
#include "constants/battle_frontier.h"
#include "constants/items.h"
#include "constants/layouts.h"
#include "constants/moves.h"
#include "constants/trainers.h"
#include "constants/vars.h"

static void SetPikeLayout(void)
{
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;
}

static void SetPyramidLayout(void)
{
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
    gSaveBlock2Ptr->frontier.curChallengeBattleNum = 0;
    gSaveBlock2Ptr->frontier.pyramidRandoms[3] = 0;
}

static bool32 TryRunWithSlowGhostInCurrentLocation(void)
{
    struct BattleStruct *oldBattleStruct = gBattleStruct;
    struct BattleStruct *battleStruct = AllocZeroed(sizeof(*battleStruct));
    bool32 result;

    gBattleStruct = battleStruct;
    memset(gBattleMons, 0, sizeof(gBattleMons));
    gBattlersCount = 2;
    gBattleTypeFlags = 0;
    gBattleMons[B_POSITION_PLAYER_LEFT].hp = 1;
    gBattleMons[B_POSITION_PLAYER_LEFT].speed = 0;
    gBattleMons[B_POSITION_PLAYER_LEFT].types[0] = TYPE_GHOST;
    gBattleMons[B_POSITION_PLAYER_LEFT].types[1] = TYPE_GHOST;
    gBattleMons[B_POSITION_PLAYER_LEFT].types[2] = TYPE_MYSTERY;
    gBattleMons[B_POSITION_OPPONENT_LEFT].hp = 1;
    gBattleMons[B_POSITION_OPPONENT_LEFT].speed = 255;

    result = TryRunFromBattle(B_POSITION_PLAYER_LEFT);

    Free(battleStruct);
    gBattleStruct = oldBattleStruct;

    return result;
}

static bool32 CanEscapePreventedGhostEscapeInCurrentLocation(void)
{
    struct BattleStruct *oldBattleStruct = gBattleStruct;
    struct BattleStruct *battleStruct = AllocZeroed(sizeof(*battleStruct));
    bool32 result;

    gBattleStruct = battleStruct;
    memset(gBattleMons, 0, sizeof(gBattleMons));
    gBattleMons[B_POSITION_PLAYER_LEFT].types[0] = TYPE_GHOST;
    gBattleMons[B_POSITION_PLAYER_LEFT].types[1] = TYPE_GHOST;
    gBattleMons[B_POSITION_PLAYER_LEFT].types[2] = TYPE_MYSTERY;
    gBattleMons[B_POSITION_PLAYER_LEFT].volatiles.escapePrevention = TRUE;

    result = CanBattlerEscape(B_POSITION_PLAYER_LEFT);

    Free(battleStruct);
    gBattleStruct = oldBattleStruct;

    return result;
}

TEST("Infinite Repel cannot be used in the Battle Pike")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    bool8 canUse;

    SetPikeLayout();
    canUse = CanUseInfiniteRepel();
    gMapHeader.mapLayoutId = oldLayoutId;

    EXPECT(!canUse);
}

TEST("Ghost types do not always flee in the Battle Pike")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    SetPikeLayout();

    EXPECT(!TryRunWithSlowGhostInCurrentLocation());
    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Ghost types do not always flee in the Battle Pyramid")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    SetPyramidLayout();

    EXPECT(!TryRunWithSlowGhostInCurrentLocation());
    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Ghost types still always flee outside the Battle Pyramid and Battle Pike")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;

    EXPECT(TryRunWithSlowGhostInCurrentLocation());
    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("Ghost types cannot ignore escape prevention in the Battle Pike or Battle Pyramid")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    SetPikeLayout();
    EXPECT(!CanEscapePreventedGhostEscapeInCurrentLocation());

    SetPyramidLayout();
    EXPECT(!CanEscapePreventedGhostEscapeInCurrentLocation());

    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;
    EXPECT(CanEscapePreventedGhostEscapeInCurrentLocation());
    gMapHeader.mapLayoutId = oldLayoutId;
}

TEST("CreateFacilityMon sets the real nature from the Frontier set")
{
    u32 i;
    u32 nature = NATURE_HARDY;
    struct Pokemon mon;
    struct TrainerMon fmon =
    {
        .species = SPECIES_WOBBUFFET,
        .moves = { MOVE_SPLASH, MOVE_NONE, MOVE_NONE, MOVE_NONE },
        .nature = NATURE_HARDY,
        .gender = TRAINER_MON_RANDOM_GENDER,
    };

    for (i = 0; i < NUM_NATURES; i++)
    {
        PARAMETRIZE
        {
            nature = i;
        }
    }

    fmon.nature = nature;
    CreateFacilityMon(&fmon, 50, 0, 0, 0, &mon);

    EXPECT_EQ(GetNature(&mon), nature);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HIDDEN_NATURE), nature);
}

TEST("Battle Arena bans trainer sets with switch-out moves")
{
    struct TrainerMon fmon =
    {
        .species = SPECIES_WOBBUFFET,
        .moves = { MOVE_U_TURN, MOVE_PARTING_SHOT, MOVE_BATON_PASS, MOVE_SHED_TAIL },
        .nature = NATURE_HARDY,
    };

    EXPECT(IsBattleArenaBannedTrainerMon(&fmon));

    fmon.moves[0] = MOVE_SCRATCH;
    fmon.moves[1] = MOVE_SPLASH;
    fmon.moves[2] = MOVE_CELEBRATE;
    fmon.moves[3] = MOVE_NONE;

    EXPECT(!IsBattleArenaBannedTrainerMon(&fmon));
}

TEST("Frontier treats Mythicals as restricted and groups Paradox and Ultra Beasts with sublegendaries")
{
    EXPECT(FrontierIsRestricted(SPECIES_MEW));
    EXPECT(FrontierIsRestricted(SPECIES_KORAIDON));
    EXPECT(!FrontierIsSublegendary(SPECIES_KORAIDON));
    const u16 species[] = {SPECIES_ZAPDOS, SPECIES_FLUTTER_MANE, SPECIES_NIHILEGO};
    for (u32 i = 0; i < ARRAY_COUNT(species); i++)
    {
        EXPECT(FrontierIsSublegendary(species[i]));
        EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_SINGLES, species[i]));
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_DOUBLES, species[i]));
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, FRONTIER_MODE_SINGLES, species[i]));
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, FRONTIER_MODE_DOUBLES, species[i]));
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, species[i]));
    }
    EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, FRONTIER_MODE_SINGLES, SPECIES_MEW));
    EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, FRONTIER_MODE_DOUBLES, SPECIES_MEW));
    EXPECT_EQ(FrontierRestrictedLimit(FRONTIER_FACILITY_PALACE, FRONTIER_MODE_DOUBLES), PARTY_SIZE);
    EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_DOUBLES, SPECIES_MEW));
}

TEST("Frontier registration counts restricted picks per trainer at each desk")
{
    const u8 order[] = {3, 1, 2};
    CreateMon(&gPlayerParty[0], SPECIES_MEW, 5, 31, FALSE, 0, OT_ID_PRESET, 1);
    CreateMon(&gPlayerParty[1], SPECIES_KYOGRE, 90, 31, FALSE, 0, OT_ID_PRESET, 1);
    CreateMon(&gPlayerParty[2], SPECIES_ZAPDOS, 50, 31, FALSE, 0, OT_ID_PRESET, 1);
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_SINGLES, order, 2));
    EXPECT(FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_DOUBLES, order, 3));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, order, 2));
    EXPECT(FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MULTI_RESTRICTED, order, 2));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MULTI_RESTRICTED, order, 3));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_DOME, FRONTIER_MODE_SINGLES, order, 3));
    EXPECT(FrontierRosterAllowed(FRONTIER_FACILITY_DOME, FRONTIER_MODE_DOUBLES, order, 3));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_PIKE, 0, order, 3));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_PYRAMID, 0, order, 3));
    FrontierNormalizeParty();
    for (u32 i = 0; i < ARRAY_COUNT(order); i++)
    {
        EXPECT_EQ(gPlayerParty[i].level, 50);
        EXPECT_EQ(gPlayerParty[i].hp, gPlayerParty[i].maxHP);
    }
}

TEST("Frontier registration and Multi partners count alternate forms as one species")
{
    const u8 order[] = {2, 1};
    const u32 facilities[] = {FRONTIER_FACILITY_TOWER, FRONTIER_FACILITY_DOME, FRONTIER_FACILITY_PIKE, FRONTIER_FACILITY_PYRAMID};
    u16 first[MULTI_PARTY_SIZE] = {SPECIES_ROTOM_HEAT};
    u16 second[MULTI_PARTY_SIZE] = {SPECIES_ROTOM_WASH};
    CreateMon(&gPlayerParty[0], first[0], 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gPlayerParty[1], second[0], 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    EXPECT(AreBattleTowerLinkSpeciesSame(first, second));
    for (u32 i = 0; i < ARRAY_COUNT(facilities); i++)
    {
        EXPECT(FrontierRosterAllowed(facilities[i], FRONTIER_MODE_SINGLES, order, 1));
        EXPECT(!FrontierRosterAllowed(facilities[i], FRONTIER_MODE_SINGLES, order, 2));
    }
}

TEST("Frontier Factory excludes all four possible trades when scouting the next opponent")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_FACTORY);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    frontier->lvlMode = FRONTIER_LVL_50;
    frontier->curChallengeBattleNum = 1;
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        frontier->rentalMons[i].monId = i;
        frontier->trainerIds[FACTORY_SET_INDEX(i)] = UINT16_MAX;
    }
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u16 picks[FACTORY_TEAM_SIZE];
    for (u32 slot = 0; slot < FACTORY_TEAM_SIZE; slot++)
    {
        rng_value_t old = PushRandomSeed(17);
        u16 original = ChooseFrontierTrainerSet(0, picks, 0);
        PopRandomSeed(old);
        frontier->trainerIds[FACTORY_SET_INDEX(slot)] = original;
        old = PushRandomSeed(17);
        for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
        {
            picks[i] = ChooseFrontierTrainerSet(0, picks, i);
            EXPECT(!FrontierSameSpecies(sets[picks[i]].species, sets[original].species));
        }
        PopRandomSeed(old);
        frontier->trainerIds[FACTORY_SET_INDEX(slot)] = UINT16_MAX;
    }
}

TEST("Frontier Factory swaps check only retained rentals for duplicate species and items")
{
    ZeroPlayerPartyMons();
    CreateMon(&gPlayerParty[0], SPECIES_ROTOM_HEAT, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gPlayerParty[1], SPECIES_PIKACHU, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[3], SPECIES_ROTOM_WASH, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    EXPECT_EQ(CheckFactorySwap(1, 3), FACTORY_SWAP_DUPLICATE_SPECIES);
    EXPECT_EQ(CheckFactorySwap(0, 3), FACTORY_SWAP_OK);
    CreateMon(&gEnemyParty[3], SPECIES_MILOTIC, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gPlayerParty[0].box.heldItem = ITEM_LEFTOVERS;
    gEnemyParty[3].box.heldItem = ITEM_LEFTOVERS;
    EXPECT_EQ(CheckFactorySwap(1, 3), FACTORY_SWAP_DUPLICATE_ITEM);
    SwapFactoryRental(1, 3);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(CheckFactorySwap(0, 3), FACTORY_SWAP_OK);
    EXPECT_EQ(CheckFactorySwap(0, FACTORY_TEAM_SIZE), FACTORY_SWAP_INVALID);
}

TEST("Frontier separates registration, rental and team preview sizes")
{
    for (u32 mode = FRONTIER_MODE_SINGLES; mode < FRONTIER_MODE_COUNT; mode++)
    {
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_TOWER, mode), mode >= FRONTIER_MODE_MULTIS ? 3 : 6);
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_DOME, mode), 6);
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_ARENA, mode), 6);
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_PIKE, mode), 6);
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_PYRAMID, mode), 4);
        EXPECT_EQ(FrontierBringSize(FRONTIER_FACILITY_FACTORY, mode), 0);
    }
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_SINGLES, 6, FALSE), 4);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_DOME, FRONTIER_MODE_DOUBLES, 6, FALSE), 4);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, 3, FALSE), 2);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_LINK_MULTIS, 3, FALSE), 2);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PIKE, FRONTIER_MODE_SINGLES, 1, FALSE), 1);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PIKE, FRONTIER_MODE_SINGLES, 6, FALSE), 3);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PIKE, FRONTIER_MODE_DOUBLES, 6, FALSE), 3);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PIKE, FRONTIER_MODE_SINGLES, 6, TRUE), 4);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PIKE, FRONTIER_MODE_SINGLES, 2, TRUE), 2);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_DOUBLES, 4, FALSE), 4);
    EXPECT_EQ(FrontierPickSize(FRONTIER_FACILITY_PYRAMID, FRONTIER_MODE_SINGLES, 4, TRUE), 4);
}

TEST("Frontier advances Tower, Dome and Draft House only after two wins")
{
    for (u32 facility = FRONTIER_FACILITY_TOWER; facility <= FRONTIER_FACILITY_PYRAMID; facility++)
    {
        struct FrontierScore score = {0};
        bool32 series = facility == FRONTIER_FACILITY_TOWER || facility == FRONTIER_FACILITY_DOME || facility == FRONTIER_FACILITY_PALACE;
        EXPECT_EQ(FrontierRecordGame(&score, facility, 0), FRONTIER_MATCH_ABORTED);
        EXPECT_EQ(score.player + score.opponent, 0);
        EXPECT_EQ(FrontierRecordGame(&score, facility, B_OUTCOME_WON), series ? FRONTIER_MATCH_NEXT_GAME : FRONTIER_MATCH_WON);
        if (series)
        {
            EXPECT_EQ(FrontierRecordGame(&score, facility, B_OUTCOME_LOST), FRONTIER_MATCH_NEXT_GAME);
            EXPECT_EQ(FrontierRecordGame(&score, facility, B_OUTCOME_WON), FRONTIER_MATCH_WON);
            EXPECT_EQ(score.player, 2);
            EXPECT_EQ(score.opponent, 1);
        }
        score = (struct FrontierScore){0};
        if (series)
            EXPECT_EQ(FrontierRecordGame(&score, facility, B_OUTCOME_LOST), FRONTIER_MATCH_NEXT_GAME);
        EXPECT_EQ(FrontierRecordGame(&score, facility, B_OUTCOME_FORFEITED), FRONTIER_MATCH_LOST);
    }
}

TEST("Frontier Link Multi checks all three entrants and ignores unregistered reserves")
{
    u16 first[PARTY_SIZE] = {SPECIES_PIKACHU, SPECIES_BULBASAUR, SPECIES_SQUIRTLE, SPECIES_TORCHIC, SPECIES_ABRA, SPECIES_RALTS};
    u16 second[PARTY_SIZE] = {SPECIES_MUDKIP, SPECIES_TREECKO, SPECIES_CHARMANDER, SPECIES_KADABRA, SPECIES_KIRLIA, SPECIES_RAICHU};
    second[5] = first[0];
    EXPECT(!AreBattleTowerLinkSpeciesSame(first, second));
    second[2] = first[2];
    EXPECT(AreBattleTowerLinkSpeciesSame(first, second));
    EXPECT_EQ(gSpecialVar_0x8005, 1);
    second[1] = first[1];
    second[0] = first[0];
    EXPECT(AreBattleTowerLinkSpeciesSame(first, second));
    EXPECT_EQ(gSpecialVar_0x8005, 2);
}

TEST("Frontier seeded teams ignore VBlank RNG advances and restore the caller's stream")
{
    rng_value_t before = gRngValue;
    SeedRng(3);
    rng_value_t field = LocalRandomSeed(3);
    rng_value_t roster = LocalRandomSeed(17);
    rng_value_t outer = PushRandomSeed(17);
    AdvanceRandom();
    u32 first = Random32();
    rng_value_t inner = PushRandomSeed(29);
    AdvanceRandom();
    PopRandomSeed(inner);
    AdvanceRandom();
    u32 second = Random32();
    PopRandomSeed(outer);
    AdvanceRandom();
    u32 resumed = Random32();
    gRngValue = before;

    u32 expectedFirst = LocalRandom32(&roster);
    u32 expectedSecond = LocalRandom32(&roster);
    LocalRandom32(&field);
    u32 expectedResumed = LocalRandom32(&field);
    EXPECT_EQ(first, expectedFirst);
    EXPECT_EQ(second, expectedSecond);
    EXPECT_EQ(resumed, expectedResumed);
}
