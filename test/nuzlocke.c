#include "global.h"
#include "battle.h"
#include "battle_interface.h"
#include "difficulty.h"
#include "event_data.h"
#include "item_use.h"
#include "item.h"
#include "main.h"
#include "main_menu.h"
#include "menu.h"
#include "new_game.h"
#include "nuzlocke.h"
#include "pokemon.h"
#include "test/overworld_script.h"
#include "test/test.h"
#include "constants/difficulty.h"
#include "constants/flags.h"
#include "constants/global.h"
#include "constants/item_effects.h"
#include "constants/items.h"
#include "constants/map_groups.h"
#include "constants/region_map_sections.h"
#include "constants/species.h"
#include "constants/vars.h"

static void ResetNuzlockeTestState(void)
{
    ClearBag();
    ResetHardcoreNuzlocke();
    ResetNewGameIntroOptions();
    memset(gPlayerParty, 0, sizeof(gPlayerParty));
    memset(gEnemyParty, 0, sizeof(gEnemyParty));
    memset(gBattleMons, 0, sizeof(gBattleMons));
    gBattleTypeFlags = 0;
    gBattlersCount = 0;
    gAbsentBattlerFlags = 0;
    gSaveBlock2Ptr->optionsBattleStyle = OPTIONS_BATTLE_STYLE_SHIFT;
    FlagClear(FLAG_ADVENTURE_STARTED);
    VarSet(VAR_BIRCH_LAB_STATE, 0);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ROUTE101);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ROUTE101);
}

static void SetUpSingleWildBattleForBallCheck(u16 species)
{
    gBattlersCount = 2;
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPartyIndexes[0] = 0;
    gBattlerPartyIndexes[1] = 0;
    gBattleMons[1].species = species;
    gBattleMons[1].hp = 1;
    gBattleMons[1].maxHP = 1;
}

TEST("Hardcore nuzlocke opt-in is one-way and forces Set mode")
{
    ResetNuzlockeTestState();

    EXPECT(!IsHardcoreNuzlockeEnabled());

    SetHardcoreNuzlockeEnabled(TRUE);
    EXPECT(IsHardcoreNuzlockeEnabled());
    EXPECT_EQ((u32)gSaveBlock2Ptr->optionsBattleStyle, OPTIONS_BATTLE_STYLE_SET);

    SetHardcoreNuzlockeEnabled(FALSE);
    EXPECT(IsHardcoreNuzlockeEnabled());
}

TEST("Hardcore nuzlocke new game intro preserves choices through save initialization")
{
    ResetNuzlockeTestState();

    SetNewGameIntroDifficulty(DIFFICULTY_HELL);
    SetNewGameIntroHardcoreNuzlocke(TRUE);
    ResetHardcoreNuzlocke();
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);

    ApplyNewGameIntroOptions();

    EXPECT_EQ(GetCurrentDifficultyLevel(), DIFFICULTY_HELL);
    EXPECT(IsHardcoreNuzlockeEnabled());
    EXPECT(!IsHardcoreNuzlockeStarted());
}

TEST("Hardcore nuzlocke intro selection is visible to Birch lab after new game init")
{
    ResetNuzlockeTestState();
    SetNewGameIntroDifficulty(DIFFICULTY_HELL);
    SetNewGameIntroHardcoreNuzlocke(TRUE);

    NewGameInitData();
    VarSet(VAR_BIRCH_LAB_STATE, 2);

    RUN_OVERWORLD_SCRIPT(
        specialvar VAR_TEMP_0, Script_IsHardcoreNuzlockeEnabled;
    );

    EXPECT_EQ(GetCurrentDifficultyLevel(), DIFFICULTY_HELL);
    EXPECT_EQ(VarGet(VAR_TEMP_0), TRUE);
    EXPECT(IsHardcoreNuzlockeEnabled());
    EXPECT(!IsHardcoreNuzlockeStarted());
}

TEST("Hardcore nuzlocke pending intro choice forces starter nickname in Birch lab")
{
    ResetNuzlockeTestState();
    VarSet(VAR_BIRCH_LAB_STATE, 2);
    SetNewGameIntroHardcoreNuzlocke(TRUE);

    EXPECT(IsHardcoreNuzlockeEnabled());
    EXPECT(!IsHardcoreNuzlockeStarted());

    ResetHardcoreNuzlocke();
    EXPECT(IsHardcoreNuzlockeEnabled());

    VarSet(VAR_BIRCH_LAB_STATE, 3);
    EXPECT(!IsHardcoreNuzlockeEnabled());
}

TEST("Hardcore nuzlocke enabled predicate returns a value for specialvar")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);

    RUN_OVERWORLD_SCRIPT(
        specialvar VAR_TEMP_0, Script_IsHardcoreNuzlockeEnabled;
    );

    EXPECT_EQ(VarGet(VAR_TEMP_0), TRUE);
}

TEST("Hardcore nuzlocke new game intro no clears stale nuzlocke state")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    VarSet(VAR_BIRCH_LAB_STATE, 2);

    EXPECT(IsHardcoreNuzlockeEnabled());

    SetNewGameIntroHardcoreNuzlocke(FALSE);

    EXPECT(!IsHardcoreNuzlockeEnabled());
    EXPECT(!IsHardcoreNuzlockeStarted());
    EXPECT(IsHardcoreNuzlockeBattleItemAllowed(ITEM_POTION));
}

TEST("Hardcore nuzlocke intro prompt ignores B instead of selecting No")
{
    ResetNuzlockeTestState();

    gMain.newKeys = B_BUTTON;

    EXPECT_EQ(NewGameBirchSpeech_ProcessNuzlockeYesNoInput(), MENU_NOTHING_CHOSEN);
    EXPECT(!IsHardcoreNuzlockeEnabled());

    gMain.newKeys = 0;
}

TEST("Hardcore nuzlocke starts catch tracking only after the player receives Poke Balls")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    HardcoreNuzlockePrepareWildBattle(FALSE);
    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_101));
    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));

    StartHardcoreNuzlocke();
    HardcoreNuzlockePrepareWildBattle(FALSE);
    EXPECT(HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_101));
    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));

    HardcoreNuzlockeClearBattleState();
    EXPECT(!HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));
}

TEST("Hardcore nuzlocke intro opt-in does not enforce death or encounters before the Poke Ball handoff")
{
    u32 hp = 0;
    u32 item = ITEM_LEFTOVERS;

    ResetNuzlockeTestState();
    SetNewGameIntroHardcoreNuzlocke(TRUE);
    VarSet(VAR_BIRCH_LAB_STATE, 4);
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    SetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM, &item);

    HardcoreNuzlockePrepareWildBattle(FALSE);

    EXPECT(IsHardcoreNuzlockeEnabled());
    EXPECT(!IsHardcoreNuzlockeStarted());
    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_101));
    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));
    EXPECT(IsHardcoreNuzlockeBattleItemAllowed(ITEM_POTION));
    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT(!HardcoreNuzlockePartyWiped());
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT(!CheckBagHasItem(ITEM_LEFTOVERS, 1));
}

TEST("Hardcore nuzlocke enabled saves past the Poke Ball handoff auto-start")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);

    EXPECT(!IsHardcoreNuzlockeStarted());

    FlagSet(FLAG_ADVENTURE_STARTED);

    EXPECT(IsHardcoreNuzlockeStarted());
}

TEST("Hardcore nuzlocke blocks the last-used-ball shortcut after a route encounter is spent")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    AddBagItem(ITEM_POKE_BALL, 1);
    gBallToDisplay = ITEM_POKE_BALL;
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetUpSingleWildBattleForBallCheck(SPECIES_POOCHYENA);

    HardcoreNuzlockePrepareWildBattle(FALSE);
    EXPECT(CanThrowLastUsedBall());

    HardcoreNuzlockeClearBattleState();
    EXPECT(!CanThrowLastUsedBall());
}

TEST("Hardcore nuzlocke allows either eligible mon from a double wild encounter, but only one catch")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[1], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    HardcoreNuzlockePrepareWildBattle(TRUE);
    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));
    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_ZIGZAGOON));

    HardcoreNuzlockeRegisterCaughtSpecies(SPECIES_POOCHYENA);
    EXPECT(!HardcoreNuzlockeCanThrowBallAt(SPECIES_ZIGZAGOON));
}

TEST("Hardcore nuzlocke species clause does not spend a route on a duplicate family")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[0], SPECIES_WYNAUT, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    HardcoreNuzlockePrepareWildBattle(FALSE);

    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_101));
    EXPECT(!HardcoreNuzlockeCanThrowBallAt(SPECIES_WYNAUT));
}

TEST("Hardcore nuzlocke species clause remembers registered dead families")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    HardcoreNuzlockeRegisterCaughtSpecies(SPECIES_WOBBUFFET);
    HardcoreNuzlockeClearBattleState();
    CreateMon(&gEnemyParty[0], SPECIES_WYNAUT, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    HardcoreNuzlockePrepareWildBattle(FALSE);

    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_101));
    EXPECT(!HardcoreNuzlockeCanThrowBallAt(SPECIES_WYNAUT));
}

TEST("Hardcore nuzlocke species clause remembers registered gift families without consuming the active encounter")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    HardcoreNuzlockePrepareWildBattle(FALSE);
    HardcoreNuzlockeRegisterOwnedSpecies(SPECIES_WOBBUFFET);

    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_POOCHYENA));

    HardcoreNuzlockeClearBattleState();
    CreateMon(&gEnemyParty[0], SPECIES_WYNAUT, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ROUTE102);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ROUTE102);
    HardcoreNuzlockePrepareWildBattle(FALSE);

    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_102));
    EXPECT(!HardcoreNuzlockeCanThrowBallAt(SPECIES_WYNAUT));
}

TEST("Hardcore nuzlocke treats Petalburg Woods separately from Route 104")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_ROUTE104);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_ROUTE104);
    HardcoreNuzlockePrepareWildBattle(FALSE);
    EXPECT(HardcoreNuzlockeHasMapSecEncounter(MAPSEC_ROUTE_104));
    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_PETALBURG_WOODS));

    HardcoreNuzlockeClearBattleState();
    CreateMon(&gEnemyParty[0], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_PETALBURG_WOODS);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_PETALBURG_WOODS);
    HardcoreNuzlockePrepareWildBattle(FALSE);

    EXPECT(HardcoreNuzlockeCanThrowBallAt(SPECIES_ZIGZAGOON));
    EXPECT(HardcoreNuzlockeHasMapSecEncounter(MAPSEC_PETALBURG_WOODS));
}

TEST("Hardcore nuzlocke battle items only allow Poke Balls")
{
    ResetNuzlockeTestState();

    EXPECT(IsHardcoreNuzlockeBattleItemAllowed(ITEM_POTION));

    SetHardcoreNuzlockeEnabled(TRUE);
    EXPECT(IsHardcoreNuzlockeBattleItemAllowed(ITEM_POTION));

    StartHardcoreNuzlocke();
    EXPECT(!IsHardcoreNuzlockeBattleItemAllowed(ITEM_POTION));
    EXPECT(IsHardcoreNuzlockeBattleItemAllowed(ITEM_POKE_BALL));
}

TEST("Hardcore nuzlocke nicknames cannot be blank or the species name")
{
    ResetNuzlockeTestState();

    EXPECT(!IsNuzlockeNicknameValid(SPECIES_WOBBUFFET, COMPOUND_STRING("")));
    EXPECT(!IsNuzlockeNicknameValid(SPECIES_WOBBUFFET, COMPOUND_STRING("Wobbuffet")));
    EXPECT(IsNuzlockeNicknameValid(SPECIES_WOBBUFFET, COMPOUND_STRING("Bouncer")));
}

TEST("Hardcore nuzlocke does not force nickname handling in non-nuzlocke runs")
{
    ResetNuzlockeTestState();

    EXPECT(!ShouldForceNuzlockeNickname(SPECIES_WOBBUFFET, COMPOUND_STRING("")));
    EXPECT(!ShouldForceNuzlockeNickname(SPECIES_WOBBUFFET, COMPOUND_STRING("Wobbuffet")));

    SetHardcoreNuzlockeEnabled(TRUE);
    EXPECT(ShouldForceNuzlockeNickname(SPECIES_WOBBUFFET, COMPOUND_STRING("")));
    EXPECT(ShouldForceNuzlockeNickname(SPECIES_WOBBUFFET, COMPOUND_STRING("Wobbuffet")));
    EXPECT(!ShouldForceNuzlockeNickname(SPECIES_WOBBUFFET, COMPOUND_STRING("Bouncer")));
}

TEST("Hardcore nuzlocke deletes fainted party mons and returns their held items")
{
    u32 hp = 0;
    u32 item = ITEM_LEFTOVERS;

    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gPlayerParty[1], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    SetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM, &item);

    HardcoreNuzlockeDeleteFaintedPartyMons();

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_ZIGZAGOON);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
}

TEST("Hardcore nuzlocke battle-end cleanup deletes fainted party mons without wiping if another mon lives")
{
    u32 hp = 0;
    u32 item = ITEM_LEFTOVERS;

    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gPlayerParty[1], SPECIES_ZIGZAGOON, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    SetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM, &item);

    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_ZIGZAGOON);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
}

TEST("Hardcore nuzlocke death rules do not start before the player receives Poke Balls")
{
    u32 hp = 0;
    u32 item = ITEM_LEFTOVERS;

    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    SetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM, &item);

    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT(!HardcoreNuzlockePartyWiped());
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT(!CheckBagHasItem(ITEM_LEFTOVERS, 1));
}

TEST("Hardcore nuzlocke does not delete fainted party mons in non-nuzlocke runs")
{
    u32 hp = 0;
    u32 item = ITEM_LEFTOVERS;

    ResetNuzlockeTestState();
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    SetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM, &item);

    HardcoreNuzlockeDeleteFaintedPartyMons();

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT(!CheckBagHasItem(ITEM_LEFTOVERS, 1));
    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
}

TEST("Hardcore nuzlocke leaves Frontier parties, items and wipes to the challenge")
{
    u32 flags = 0;
    PARAMETRIZE { flags = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TRAINER | BATTLE_TYPE_TWO_OPPONENTS; }
    PARAMETRIZE { flags = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TRAINER | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS; }
    PARAMETRIZE { flags = BATTLE_TYPE_TOWER_LINK_MULTI | BATTLE_TYPE_LINK | BATTLE_TYPE_MULTI; }
    PARAMETRIZE { flags = BATTLE_TYPE_DOME | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_FACTORY | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_ARENA | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_PALACE | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_DRAFT_HOUSE | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_PYRAMID | BATTLE_TYPE_TRAINER; }
    PARAMETRIZE { flags = BATTLE_TYPE_PYRAMID | BATTLE_TYPE_TRAINER | BATTLE_TYPE_TWO_OPPONENTS; }
    PARAMETRIZE { flags = BATTLE_TYPE_PYRAMID; }
    PARAMETRIZE { flags = BATTLE_TYPE_PIKE; }

    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    gBattleTypeFlags = flags | BATTLE_TYPE_DOUBLE;
    CreateMon(&gPlayerParty[0], SPECIES_PIKACHU, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gPlayerParty[1], SPECIES_RAICHU, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gPlayerParty[0].hp = 0;
    gPlayerParty[0].box.heldItem = ITEM_LEFTOVERS;
    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    HardcoreNuzlockeDeleteFaintedPartyMons();
    EXPECT_EQ(gPlayerParty[0].hp, 0);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT(!CheckBagHasItem(ITEM_LEFTOVERS, 1));

    gPlayerParty[1].hp = 0;
    gSpecialVar_Result = FALSE;
    EXPECT(!HardcoreNuzlockePartyWiped());
    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT(!gSpecialVar_Result);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_RAICHU);

    // Ordinary trainer battles must still enforce deaths after a challenge.
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    gPlayerParty[1].hp = 1;
    EXPECT(!HardcoreNuzlockeHandleBattleEnd());
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_RAICHU);
    EXPECT(CheckBagHasItem(ITEM_LEFTOVERS, 1));
    gPlayerParty[0].hp = 0;
    EXPECT(HardcoreNuzlockePartyWiped());
    EXPECT(HardcoreNuzlockeHandleBattleEnd());
    EXPECT(gSpecialVar_Result);
}

TEST("Hardcore nuzlocke Frontier wild pairs do not use the outdoor encounter")
{
    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gEnemyParty[0], SPECIES_POOCHYENA, 45, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[1], SPECIES_ZIGZAGOON, 45, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS);
    gBattleTypeFlags = BATTLE_TYPE_PIKE | BATTLE_TYPE_DOUBLE;
    HardcoreNuzlockePrepareWildBattle(TRUE);
    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_BATTLE_FRONTIER));
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR);
    gBattleTypeFlags = BATTLE_TYPE_PYRAMID | BATTLE_TYPE_DOUBLE;
    HardcoreNuzlockePrepareWildBattle(TRUE);
    EXPECT(!HardcoreNuzlockeHasMapSecEncounter(MAPSEC_BATTLE_FRONTIER));
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_BATTLE_FRONTIER_OUTSIDE_EAST);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_BATTLE_FRONTIER_OUTSIDE_EAST);
    gBattleTypeFlags = 0;
    HardcoreNuzlockePrepareWildBattle(FALSE);
    EXPECT(HardcoreNuzlockeHasMapSecEncounter(MAPSEC_BATTLE_FRONTIER));
}

TEST("Hardcore nuzlocke detects a full party wipe")
{
    u32 hp = 0;

    ResetNuzlockeTestState();
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);

    EXPECT(HardcoreNuzlockePartyWiped());
}
