#include "global.h"
#include "battle_factory.h"
#include "battle_setup.h"
#include "pokedex.h"
#include "constants/trainers.h"
#include "battle_tower.h"
#include "constants/battle_factory.h"
#include "constants/battle_tower.h"
#include "constants/frontier_util.h"
#include "constants/moves.h"
#include "constants/items.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/battle_frontier_trainers.h"
#include "event_data.h"
#include "pokeball.h"
#include "frontier_facility.h"
#include "frontier_rest.h"
#include "frontier_util.h"
#include "pokemon_storage_system.h"
#include "test/test.h"
#include "malloc.h"
#include "pc_storage.h"
#include "save.h"
#include "load_save.h"
#include "item.h"
#include "new_game.h"
#include "hall_of_fame.h"
#include <stddef.h>

TEST("SaveBlock1 registered key item slots do not shift object events")
{
    EXPECT_EQ(offsetof(struct SaveBlock1, registeredItem), offsetof(struct SaveBlock1, playerParty) + sizeof(gSaveBlock1Ptr->playerParty) + sizeof(u32) + sizeof(u16));
    EXPECT_EQ(sizeof(gSaveBlock1Ptr->registeredItemsExtra), sizeof(u16) * (MAX_REGISTERED_ITEMS - 1));
#if FREE_MATCH_CALL
    EXPECT_EQ(offsetof(struct SaveBlock1, registeredItemsExtra) + sizeof(gSaveBlock1Ptr->registeredItemsExtra),
              offsetof(struct SaveBlock1, objectEvents));
#else
    EXPECT_EQ(offsetof(struct SaveBlock1, registeredItemsExtra) + sizeof(gSaveBlock1Ptr->registeredItemsExtra),
              offsetof(struct SaveBlock1, trainerRematchStepCounter));
#endif
}

static u8 *StartStorageTest(void)
{
    u8 *flash = Alloc(SECTOR_SIZE * SECTORS_COUNT);
    EXPECT(flash != NULL);
    memset(flash, 0xFF, SECTOR_SIZE * SECTORS_COUNT);
    PCStorageTestFlash(flash, -1);
    SetSaveBlocksPointers(0);
    ClearSav1();
    ClearSav2();
    ClearSav3();
    ZeroPlayerPartyMons();
    gPlayerPartyCount = 0;
    Save_ResetSaveCounters();
    ResetPokemonStorageSystem();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_EMPTY);
    EXPECT_EQ(HandleSavingData(SAVE_OVERWRITE_DIFFERENT_FILE), SAVE_STATUS_OK);
    return flash;
}

static void EndStorageTest(u8 *flash)
{
    PCStorageTestFlash(NULL, -1);
    Free(flash);
    ResetPokemonStorageSystem();
    Save_ResetSaveCounters();
    gSaveFileStatus = SAVE_STATUS_EMPTY;
}

TEST("Machine pocket preserves all 281 slots through a journal save and reload")
{
    u8 *flash = StartStorageTest();
    for (u32 i = 1; i <= NUM_ALL_MACHINES; i++)
        EXPECT(AddBagItem(GetTMHMItemId(i), i));
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ClearBag();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    for (u32 i = 1; i <= NUM_ALL_MACHINES; i++)
    {
        EXPECT_EQ(GetBagItemId(POCKET_TM_HM, i - 1), GetTMHMItemId(i));
        EXPECT_EQ(GetBagItemQuantity(POCKET_TM_HM, i - 1), i);
    }
    EXPECT(RemoveBagItem(ITEM_HM08, NUM_ALL_MACHINES));
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(!CheckBagHasItem(ITEM_HM08, 1));
    EXPECT(CheckBagHasItem(ITEM_HM07, NUM_ALL_MACHINES - 1));
    EndStorageTest(flash);
}

TEST("PC streaming stores all 1200 slots and scans without writing")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = { .species = SPECIES_PIKACHU, .hasSpecies = TRUE, .hpIV = 28, .coolRibbon = 4 };
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (u32 pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            mon.otId = box * IN_BOX_COUNT + pos + 1;
            SetBoxMonAt(box, pos, &mon);
        }
        if (PCStorageNeedsCheckpoint())
            EXPECT(SaveStorageCheckpoint());
    }
    gPokemonStoragePtr->currentBox = 39;
    gPokemonStoragePtr->boxNames[39][0] = 0xBB;
    gPokemonStoragePtr->boxWallpapers[39] = 7;
    gPokemonStoragePtr->fusions[3].box = mon;
    gSaveBlock3Ptr->nuzlockeMode = 1;
    gSaveBlock2Ptr->frontier.battlePoints = 91;
    gSaveBlock2Ptr->frontier.selectedPartyMons[5] = 4;
    gSaveBlock2Ptr->frontier.domeMonIds[15][5] = 1234;
    gSaveBlock2Ptr->frontier.domeMonIds[14][2] = 440;
    gSaveBlock2Ptr->frontier.pikeHeldItemsBackup[5] = 981;
    gSaveBlock2Ptr->frontier.domePlayerPartyData[5].evs[5] = 252;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ResetPokemonStorageSystem();
    ClearSav2();
    ClearSav3();
    u32 reads = PCStorageTestReadBytes();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_LT(PCStorageTestReadBytes() - reads, 12 * SECTOR_SIZE);
    EXPECT_EQ(PCStorageTestResidentCount(), 3);
    EXPECT_EQ(StorageGetCurrentBox(), 39);
    EXPECT_EQ(gPokemonStoragePtr->boxNames[39][0], 0xBB);
    EXPECT_EQ(gPokemonStoragePtr->boxWallpapers[39], 7);
    EXPECT_EQ(gPokemonStoragePtr->fusions[3].box.otId, 1200);
    EXPECT_EQ(gSaveBlock3Ptr->nuzlockeMode, 1);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.battlePoints, 91);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.selectedPartyMons[5], 4);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.domeMonIds[15][5], 1234);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.domeMonIds[14][2], 440);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.pikeHeldItemsBackup[5], 981);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.domePlayerPartyData[5].evs[5], 252);
    u32 writes = PCStorageTestWrites();
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        EXPECT(PCStorageWindow(box));
        for (u32 pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            struct BoxPokemon *stored = GetBoxedMonPtr(box, pos);
            EXPECT_EQ((u32)stored->otId, box * IN_BOX_COUNT + pos + 1);
            EXPECT_EQ((u32)stored->coolRibbon, 4);
            EXPECT_EQ((u32)stored->hpIV, 28);
        }
    }
    EXPECT(IsPokemonStorageFull());
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EndStorageTest(flash);
}

TEST("PC streaming preserves raw edits through eviction and rejects damaged pages")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon *src = GetBoxedMonPtr(39, 29);
    src->species = SPECIES_EEVEE;
    src->hasSpecies = TRUE;
    src->hpLost = 27;
    SetBoxMonAt(14, 0, src);
    EXPECT(PCStorageWindow(4));
    EXPECT_EQ(GetBoxMonDataAt(39, 29, MON_DATA_SPECIES), SPECIES_EEVEE);
    EXPECT_EQ(GetBoxMonDataAt(14, 0, MON_DATA_HP_LOST), 27);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(GetBoxMonDataAt(14, 0, MON_DATA_HP_LOST), 27);
    flash[(NUM_CORE_SAVE_SECTORS + 10) * SECTOR_SIZE] ^= 1;
    EXPECT(!PCStorageWindow(19));
    EXPECT(PCStorageFaulted());
    u32 writes = PCStorageTestWrites();
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EndStorageTest(flash);
}

TEST("PC streaming rolls back a partial seal and finishes an interrupted home write")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = { .species = SPECIES_PIKACHU, .hasSpecies = TRUE };
    for (u32 i = 0; i < 2; i++)
    {
        SetBoxMonAt(39, 29, &mon);
        gSaveBlock2Ptr->playerTrainerId[0] = 77;
        PCStorageTestFailure(i ? 3 * SECTOR_SIZE + 24 : 2 * SECTOR_SIZE - 1);
        EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
        PCStorageTestFailure(-1);
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        EXPECT_EQ(gSaveBlock2Ptr->playerTrainerId[0], i ? 77 : 0);
        EXPECT_EQ(GetBoxMonDataAt(39, 29, MON_DATA_SPECIES), i ? SPECIES_PIKACHU : SPECIES_NONE);
    }
    EndStorageTest(flash);
}

TEST("PC streaming checkpoints compact only the saved party and skip read-only exits")
{
    u8 *flash = StartStorageTest();
    u32 writes = PCStorageTestWrites();
    PCStoragePrefetch(1);
    EXPECT(PCStorageWindow(1));
    EXPECT(PCStorageFinish());
    EXPECT_EQ(PCStorageTestWrites(), writes);

    gPlayerParty[0].box.species = SPECIES_PIKACHU;
    gPlayerParty[2].box.species = SPECIES_EEVEE;
    gPlayerParty[2].mail = 3;
    gPlayerPartyCount = 2;
    GetBoxedMonPtr(1, 0)->species = SPECIES_MUDKIP;
    EXPECT(PCStorageFinish());
    EXPECT_EQ((u32)gPlayerParty[2].box.species, SPECIES_EEVEE);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(gPlayerPartyCount, 2);
    EXPECT_EQ((u32)gPlayerParty[1].box.species, SPECIES_EEVEE);
    EXPECT_EQ(gPlayerParty[1].mail, 3);
    EXPECT_EQ((u32)gPlayerParty[2].box.species, SPECIES_NONE);
    EXPECT_EQ((u32)GetBoxedMonPtr(1, 0)->species, SPECIES_MUDKIP);

    gDifferentSaveFile = TRUE;
    GetBoxedMonPtr(1, 0)->species = SPECIES_TREECKO;
    writes = PCStorageTestWrites();
    EXPECT(PCStorageFinish());
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ((u32)GetBoxedMonPtr(1, 0)->species, SPECIES_MUDKIP);
    ZeroPlayerPartyMons();
    gPlayerPartyCount = 0;
    EndStorageTest(flash);
}

TEST("PC streaming link save publishes the original warp and box together after synchronization")
{
    u8 *flash = StartStorageTest();
    for (u32 commit = 0; commit < 2; commit++)
    {
        gSaveBlock2Ptr->specialSaveWarpFlags = 1;
        GetBoxedMonPtr(39, 5)->species = SPECIES_CHARMANDER;
        EXPECT(!LinkFullSave_Init());
        EXPECT(LinkFullSave_WriteSector());
        gSaveBlock2Ptr->specialSaveWarpFlags = 0;
        EXPECT(!LinkFullSave_ReplaceLastSector());
        if (commit)
            EXPECT(!LinkFullSave_SetLastSectorSignature());
        EXPECT_EQ(gSaveBlock2Ptr->specialSaveWarpFlags, 0);
        EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
        EXPECT_EQ(gSaveBlock2Ptr->specialSaveWarpFlags, commit);
        EXPECT_EQ((u32)GetBoxedMonPtr(39, 5)->species, commit ? SPECIES_CHARMANDER : SPECIES_NONE);
    }
    EndStorageTest(flash);
}

TEST("PC streaming an untouched page is not rewritten and a failed log body preserves the last save")
{
    u8 *flash = StartStorageTest();
    PCStorageTestWriteFailure(NUM_CORE_SAVE_SECTORS + 5);
    GetBoxedMonPtr(9, 0)->species = SPECIES_TORCHIC;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    PCStorageTestWriteFailure(SECTOR_LOG_FIRST);
    GetBoxedMonPtr(9, 0)->species = SPECIES_MUDKIP;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    PCStorageTestWriteFailure(-1);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ((u32)GetBoxedMonPtr(9, 0)->species, SPECIES_TORCHIC);
    EndStorageTest(flash);
}

// Nonzero bytes in every word exercise the upper bound on the literal log.
static struct BoxPokemon DenseMon(void)
{
    struct BoxPokemon mon;
    for (u32 i = 0; i < sizeof(mon); i++)
        ((u8 *)&mon)[i] = i + 1;
    mon.species = SPECIES_PIKACHU;
    mon.hasSpecies = TRUE;
    mon.heldItem = ITEM_LIGHT_BALL;
    mon.pokeball = BALL_GREAT;
    mon.move1 = MOVE_THUNDERBOLT;
    mon.move2 = MOVE_SURF;
    mon.move3 = MOVE_PROTECT;
    mon.move4 = MOVE_QUICK_ATTACK;
    mon.abilityNum = 0;
    mon.teraType = TYPE_GRASS;
    return mon;
}

TEST("PC streaming refuses an oversized journal without writing and allows a smaller retry")
{
    u8 *flash = StartStorageTest();
    u32 writes = PCStorageTestWrites(), erases = PCStorageTestErases();
    struct BoxPokemon mon = DenseMon();
    for (u32 box = 0; box < 4; box++)
        for (u32 i = 0; i < IN_BOX_COUNT; i++)
            SetBoxMonAt(box, i, &mon);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    EXPECT(SaveLogFull());
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EXPECT_EQ(PCStorageTestErases(), erases);
    memset(&mon, 0, sizeof(mon));
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
        SetBoxMonAt(3, i, &mon);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(!SaveLogFull());
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ((u32)GetBoxedMonPtr(2, 29)->species, SPECIES_PIKACHU);
    EXPECT_EQ((u32)GetBoxedMonPtr(3, 29)->species, SPECIES_NONE);
    EndStorageTest(flash);
}

TEST("PC streaming compresses four full boxes and recovers an interrupted bulk clear")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = DenseMon();
    // A five-word fill per slot fits with the literal tails and run headers.
    memset(&mon, 0x77, 5 * sizeof(u32));
    mon.species = SPECIES_BULBASAUR;
    for (u32 box = 0; box < 4; box++)
        for (u32 i = 0; i < IN_BOX_COUNT; i++)
            SetBoxMonAt(box, i, &mon);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ((u32)GetBoxedMonPtr(3, 29)->species, SPECIES_BULBASAUR);
    memset(&mon, 0, sizeof(mon));
    for (u32 box = 0; box < 4; box++)
        for (u32 i = 0; i < IN_BOX_COUNT; i++)
            SetBoxMonAt(box, i, &mon);
    PCStorageTestWriteFailure(NUM_CORE_SAVE_SECTORS + 1);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    PCStorageTestWriteFailure(-1);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    for (u32 box = 0; box < 4; box++)
        for (u32 i = 0; i < IN_BOX_COUNT; i++)
            EXPECT_EQ((u32)GetBoxedMonPtr(box, i)->species, SPECIES_NONE);
    EndStorageTest(flash);
}

TEST("Save format distinguishes legacy, future, damaged and empty files without writing")
{
    u8 *flash = StartStorageTest();
    struct SaveSector *header = (void *)flash;
    u32 writes = PCStorageTestWrites();
    EXPECT_EQ(header->signature, SECTOR_SIGNATURE);
    EXPECT_EQ(header->data[0], SAVE_FORMAT_VERSION);
    header->signature = SAVE_LEGACY_SIGNATURE;
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_INCOMPATIBLE);
    EXPECT(!SaveStorageCheckpoint());
    header->signature = SAVE_FORMAT_FAMILY | (SAVE_FORMAT_VERSION + 1);
    header->data[0]++;
    header->checksum = SaveSectorChecksum(header->data, SECTOR_DATA_SIZE)
                     ^ header->counter ^ (header->counter >> 16);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_INCOMPATIBLE);
    header->signature = SECTOR_SIGNATURE;
    header->data[0]--;
    header->data[2] ^= 4; // Same version, different block length.
    header->checksum = SaveSectorChecksum(header->data, SECTOR_DATA_SIZE)
                     ^ header->counter ^ (header->counter >> 16);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_INCOMPATIBLE);
    header->data[5] ^= 1;
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EXPECT_EQ(PCStorageTestWrites(), writes);
    memset(header, 0xFF, SECTOR_SIZE);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_EMPTY);
    EndStorageTest(flash);
}

TEST("Save format preserves permanent expansion flags and variables across daily reset and reload")
{
    u8 *flash = StartStorageTest();
    FlagSet(DAILY_FLAGS_END);
    for (u32 i = FLAG_EXPANSION_START; i <= FLAG_EXPANSION_END; i++)
        FlagSet(i);
    for (u32 i = VAR_EXPANSION_START; i <= VARS_END; i++)
        VarSet(i, i ^ 0xFFFF);
    ClearDailyFlags();
    gSaveBlock2Ptr->playerTrainerId[0] = 123;
    gSaveBlock2Ptr->playerTrainerId[3] = 47;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(GetSaveBlocksPointersBaseOffset(), 170);
    ClearSav1();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(!FlagGet(DAILY_FLAGS_END));
    for (u32 i = FLAG_EXPANSION_START; i <= FLAG_EXPANSION_END; i++)
        EXPECT(FlagGet(i));
    for (u32 i = VAR_EXPANSION_START; i <= VARS_END; i++)
        EXPECT_EQ(VarGet(i), i ^ 0xFFFF);
    EndStorageTest(flash);
}

TEST("Save format stores all six Tower entrants and modern rental attributes without rerolling")
{
    u8 *flash = StartStorageTest();
    static const u8 nickname[] = _("ABCDEFGHIJKL");
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        CreateMon(mon, SPECIES_PIKACHU, 50 + i, 31, TRUE, 123456 + i, OT_ID_PRESET, 98765);
        SetMonData(mon, MON_DATA_NICKNAME, nickname);
        SetMonData(mon, MON_DATA_ABILITY_NUM, &(u8){2});
        SetMonData(mon, MON_DATA_HIDDEN_NATURE, &(u8){NATURE_TIMID});
        SetMonData(mon, MON_DATA_TERA_TYPE, &(u8){TYPE_GRASS});
        SetMonData(mon, MON_DATA_IS_SHINY, &(u8){TRUE});
        SetMonData(mon, MON_DATA_ATK_IV, &(u8){0});
        SetMonData(mon, MON_DATA_POKEBALL, &(u8){BALL_GREAT});
        SetMonMoveSlot(mon, MOVE_THUNDERBOLT, 0);
        mon->box.frontierTera = TRUE;
        frontier->selectedPartyMons[i] = PARTY_SIZE - i;
        StoreFactoryRental(&frontier->rentalMons[i], 55 + i, mon);
    }
    gPlayerPartyCount = PARTY_SIZE;
    SavePlayerParty();
    frontier->curChallengeBattleNum = 1;
    gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_SAVE;
    gSpecialVar_0x8005 = 0;
    CallBattleTowerFunc();
    ClearSav2();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    u32 checksum = frontier->towerPlayer.checksum;
    CalcEmeraldBattleTowerChecksum(&frontier->towerPlayer);
    EXPECT_NE(checksum, 0);
    EXPECT_EQ(frontier->towerPlayer.checksum, checksum);
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon restored;
        CreateBattleTowerMon(&restored, &frontier->towerPlayer.party[i]);
        u8 name[POKEMON_NAME_BUFFER_SIZE];
        GetMonData(&restored, MON_DATA_NICKNAME, name);
        EXPECT_EQ(memcmp(name, nickname, sizeof(nickname)), 0);
        EXPECT_EQ(restored.box.personality, 123456 + PARTY_SIZE - 1 - i);
        EXPECT_EQ(GetMonData(&restored, MON_DATA_ABILITY_NUM), 2);
        EXPECT_EQ(GetMonData(&restored, MON_DATA_HIDDEN_NATURE), NATURE_TIMID);
        EXPECT_EQ(GetMonData(&restored, MON_DATA_TERA_TYPE), TYPE_GRASS);
        EXPECT(GetMonData(&restored, MON_DATA_IS_SHINY));
    }
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_SET_PARTIES;
    gSpecialVar_0x8005 = 1;
    CallBattleFactoryFunction();
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        EXPECT_EQ(frontier->rentalMons[i].monId, 55 + i);
        EXPECT_EQ(mon->box.personality, 123456 + i);
        EXPECT_EQ(GetMonData(mon, MON_DATA_OT_ID), 98765);
        EXPECT_EQ(GetMonData(mon, MON_DATA_POKEBALL), BALL_GREAT);
        EXPECT_EQ(GetMonData(mon, MON_DATA_ABILITY_NUM), 2);
        EXPECT_EQ(GetMonData(mon, MON_DATA_TERA_TYPE), TYPE_GRASS);
        EXPECT_EQ(GetMonData(mon, MON_DATA_HIDDEN_NATURE), NATURE_TIMID);
        EXPECT_EQ(GetMonData(mon, MON_DATA_ATK_IV), 0);
        EXPECT_EQ(GetMonData(mon, MON_DATA_DEF_IV), 31);
        EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1), MOVE_THUNDERBOLT);
        EXPECT(mon->box.frontierTera);
        EXPECT(GetMonData(mon, MON_DATA_IS_SHINY));
    }
    EndStorageTest(flash);
}

TEST("Save format tracks facility progression, rewards, difficulty and Brain matches once per series")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_SET_DATA;
    gSpecialVar_0x8005 = FRONTIER_DATA_DIFFICULTY;
    gSpecialVar_0x8006 = FRONTIER_DIFFICULTY_HELL;
    CallFrontierUtilFunc();
    gSpecialVar_0x8006 = 255;
    CallFrontierUtilFunc();
    FrontierTrackMatch(FRONTIER_FACILITY_TOWER, FRONTIER_MATCH_NEXT_GAME, TRUE);
    FrontierTrackMatch(FRONTIER_FACILITY_TOWER, FRONTIER_MATCH_ABORTED, TRUE);
    FrontierTrackMatch(FRONTIER_FACILITY_TOWER, FRONTIER_MATCH_WON, TRUE);
    FrontierTrackMatch(FRONTIER_FACILITY_TOWER, FRONTIER_MATCH_LOST, TRUE);
    FrontierTrackClear(FRONTIER_FACILITY_TOWER, 12);
    FrontierAwardSymbol(FRONTIER_FACILITY_TOWER);
    FrontierAwardSymbol(FRONTIER_FACILITY_TOWER);
    gSaveBlock2Ptr->frontier.domeMonIds[15][5] = 777;
    gSaveBlock2Ptr->frontier.domePlayerPartyData[5].moves[3] = MOVE_THUNDERBOLT;
    gSaveBlock2Ptr->frontier.pikeHeldItemsBackup[5] = ITEM_LEFTOVERS;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ClearSav2();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    const struct FrontierProgress *record = &frontier->progress[FRONTIER_FACILITY_TOWER];
    EXPECT_EQ(record->matchesWon, 1);
    EXPECT_EQ(record->matchesLost, 1);
    EXPECT_EQ(record->brainWins, 1);
    EXPECT_EQ(record->brainLosses, 1);
    EXPECT_EQ(record->stage, 1);
    EXPECT_EQ(record->bestStage, 1);
    EXPECT_EQ(record->bpEarned, 12);
    EXPECT_EQ(record->clears, 1);
    EXPECT_EQ(record->rewardFlags, 3);
    EXPECT_EQ(frontier->progress[FRONTIER_FACILITY_DOME].difficulty, FRONTIER_DIFFICULTY_DEFAULT);
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_GET_DATA;
    CallFrontierUtilFunc();
    EXPECT_EQ(gSpecialVar_Result, FRONTIER_DIFFICULTY_HELL);
    EXPECT_EQ(frontier->domeMonIds[15][5], 777);
    EXPECT_EQ(frontier->domePlayerPartyData[5].moves[3], MOVE_THUNDERBOLT);
    EXPECT_EQ(frontier->pikeHeldItemsBackup[5], ITEM_LEFTOVERS);
    EndStorageTest(flash);
}

TEST("Save format journals two full PC pages as contiguous runs and replays after interruption")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = DenseMon();
    // Two pages occupy 8,064 bytes. Per-slot run headers would force a
    // refusal even though a single run per page fits the journal.
    for (u32 i = 0; i < PC_MONS_PER_PAGE * 2; i++)
        SetBoxMonAt(i / IN_BOX_COUNT, i % IN_BOX_COUNT, &mon);
    PCStorageTestWriteFailure(SECTOR_SCRATCH);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    PCStorageTestWriteFailure(-1);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    for (u32 i = 0; i < PC_MONS_PER_PAGE * 2; i++)
        EXPECT_EQ((u32)GetBoxedMonPtr(i / IN_BOX_COUNT, i % IN_BOX_COUNT)->species, SPECIES_PIKACHU);
    EndStorageTest(flash);
}

TEST("Save format rejects checksummed invalid IDs before exposing the party or inventory")
{
    u8 *flash = StartStorageTest();
    // Save the malformed values through the writer so each checksum is valid.
    gPlayerPartyCount = 1;
    gPlayerParty[0].box.species = NUM_SPECIES;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ZeroPlayerPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EXPECT_EQ((u32)gPlayerParty[0].box.species, SPECIES_NONE);
    EndStorageTest(flash);

    flash = StartStorageTest();
    gSaveBlock1Ptr->bag.berries[1].itemId = ITEMS_COUNT;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);

    flash = StartStorageTest();
    gPokemonStoragePtr->currentBox = TOTAL_BOXES_COUNT;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);
}

TEST("Save format validates remote boxes lazily and blocks writes after bad move data")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = { .species = SPECIES_PIKACHU, .move4 = MOVES_COUNT };
    SetBoxMonAt(19, 29, &mon);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    u32 writes = PCStorageTestWrites();
    EXPECT(!PCStorageWindow(19));
    EXPECT(PCStorageFaulted());
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EndStorageTest(flash);
}

TEST("Save format rejects invalid Frontier references and accepts the inactive rental marker")
{
    u8 *flash = StartStorageTest();
    gSaveBlock2Ptr->frontier.rentalMons[5].monId = UINT16_MAX;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    gSaveBlock2Ptr->frontier.rentalMons[5].monId = NUM_CUSTOM_FRONTIER_MONS;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);

    flash = StartStorageTest();
    gSaveBlock2Ptr->frontier.domeTrainers[15].trainerId = FRONTIER_TRAINERS_COUNT;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);

    flash = StartStorageTest();
    gSaveBlock2Ptr->frontier.towerRecords[0].party[5].species = SPECIES_EEVEE;
    gSaveBlock2Ptr->frontier.towerRecords[0].party[5].heldItem = ITEMS_COUNT;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);
}

TEST("Save format rejects an invalid later run before replay writes any home page")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = DenseMon();
    SetBoxMonAt(7, 8, &mon);
    PCStorageTestWriteFailure(SECTOR_SCRATCH);
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_ERROR);
    PCStorageTestWriteFailure(-1);
    struct SaveSector *log = (struct SaveSector *)flash + SECTOR_LOG_FIRST;
    // The first run is page zero, one literal word. Overlap it with run two.
    log->data[8] = log->data[9] = 0;
    log->checksum = SaveSectorChecksum(log->data, SECTOR_DATA_SIZE)
                  ^ log->id ^ log->counter ^ (log->counter >> 16);
    u32 writes = PCStorageTestWrites();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EXPECT_EQ(PCStorageTestWrites(), writes);
    EndStorageTest(flash);
}

TEST("Save format isolates trainer, Dex and Nuzlocke reservations from adjacent data")
{
    u8 *flash = StartStorageTest();
    SetTrainerFlag(TRAINERS_COUNT - 1);
    SetTrainerFlag(TRAINER_SECRET_BASE);
    EXPECT(!FlagGet(FLAG_SYS_POKEMON_GET));
    FlagSet(TRAINER_FLAGS_END);
    FlagSet(FLAG_SYS_POKEMON_GET);
    ClearTrainerFlag(TRAINER_SECRET_BASE);
    EXPECT(!HasTrainerBeenFought(TRAINER_SECRET_BASE));
    GetSetPokedexFlag(SAVE_DEX_CAPACITY, FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SAVE_DEX_CAPACITY + 1, FLAG_SET_SEEN);
    EXPECT(!GetSetPokedexFlag(1, FLAG_GET_CAUGHT));
    EXPECT(!GetSetPokedexFlag(0, FLAG_GET_CAUGHT));
    gSaveBlock3Ptr->nuzlockeMapSecs[31] = 0xA5;
    gSaveBlock3Ptr->nuzlockeFamilySpecies[255] = 0x5A;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ClearSav1();
    ClearSav3();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(HasTrainerBeenFought(TRAINERS_COUNT - 1));
    EXPECT(FlagGet(TRAINER_FLAGS_END));
    EXPECT(FlagGet(FLAG_SYS_POKEMON_GET));
    EXPECT(GetSetPokedexFlag(SAVE_DEX_CAPACITY, FLAG_GET_CAUGHT));
    EXPECT_EQ(gSaveBlock3Ptr->nuzlockeMapSecs[31], 0xA5);
    EXPECT_EQ(gSaveBlock3Ptr->nuzlockeFamilySpecies[255], 0x5A);
    EndStorageTest(flash);
}

TEST("Save format replaces retired Frontier sets in saved NPC teams without duplicating a species")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MULTI_RESTRICTED);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    frontier->challengeStatus = CHALLENGE_STATUS_PAUSED;
    frontier->trainerIds[TOWER_PARTNER_ID] = 0;
    frontier->trainerIds[TOWER_PARTNER_MONS] = CUSTOM_FRONTIER_MON_COSMOG_RESTRICTED_1;
    frontier->domeTrainers[0].trainerId = 0;
    frontier->domeMonIds[0][0] = CUSTOM_FRONTIER_MON_COSMOEM_RESTRICTED_2;
    frontier->domeMonIds[0][1] = CUSTOM_FRONTIER_MON_SOLGALEO_RESTRICTED_2;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(frontier->trainerIds[TOWER_PARTNER_MONS], CUSTOM_FRONTIER_MON_SOLGALEO_RESTRICTED_1);
    EXPECT_EQ(frontier->domeMonIds[0][0], CUSTOM_FRONTIER_MON_LUNALA_RESTRICTED_1);
    EXPECT_EQ(frontier->domeMonIds[0][1], CUSTOM_FRONTIER_MON_SOLGALEO_RESTRICTED_2);
    EndStorageTest(flash);
}

TEST("Save format restores an unlocked visiting Brain as a Tower Multi partner")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_MULTIS);
    FlagSet(FLAG_SYS_TOWER_GOLD + 2 * FRONTIER_FACILITY_DOME);
    u16 id = GetFrontierGuestId(FRONTIER_FACILITY_DOME);
    gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_PAUSED;
    gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID] = id;
    for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
        gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + i] = i;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID] = TRAINER_NONE;
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID], id);
    EXPECT_EQ(GetFrontierTrainerFrontSpriteId(id), TRAINER_PIC_DOME_ACE_TUCKER);
    EndStorageTest(flash);
}

TEST("Save format checks partner references at both NPC Multi desks")
{
    u32 mode;
    PARAMETRIZE { mode = FRONTIER_MODE_MULTIS; }
    PARAMETRIZE { mode = FRONTIER_MULTI_RESTRICTED; }
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
    gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_PAUSED;
    gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + 1] = UINT16_MAX;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);
}

TEST("Save format preserves original levels and experience through a reordered Pike rest")
{
    u8 *flash = StartStorageTest();
    const u16 species[PARTY_SIZE] = {SPECIES_MEW, SPECIES_PIKACHU, SPECIES_GENGAR, SPECIES_GARCHOMP, SPECIES_RALTS, SPECIES_ZAPDOS};
    u32 experience[PARTY_SIZE];
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PIKE);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        CreateMon(&gPlayerParty[i], species[i], 5 + i * 18, 31, FALSE, 0, OT_ID_PRESET, 1);
        experience[i] = gPlayerParty[i].box.experience + 7;
        SetMonData(&gPlayerParty[i], MON_DATA_EXP, &experience[i]);
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = PARTY_SIZE - i;
    }
    gPlayerPartyCount = PARTY_SIZE;
    SavePlayerParty();
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_CHECK_INELIGIBLE;
    CallFrontierUtilFunc();
    EXPECT_EQ(gSpecialVar_0x8004, FALSE);
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_SET_PARTY_ORDER;
    gSpecialVar_0x8005 = PARTY_SIZE;
    CallFrontierUtilFunc();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        EXPECT_EQ(gPlayerParty[i].level, 50);
        EXPECT_EQ((u32)gPlayerParty[i].box.species, species[PARTY_SIZE - 1 - i]);
    }
    gPlayerParty[0].hp = 0;
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_SAVE_PARTY;
    CallFrontierUtilFunc();
    LoadPlayerParty();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        EXPECT_EQ((u32)gPlayerParty[i].box.species, species[i]);
        EXPECT_EQ((u32)gPlayerParty[i].box.experience, experience[i]);
        EXPECT_EQ(gPlayerParty[i].level, 5 + i * 18);
    }
    EXPECT_EQ(gPlayerParty[PARTY_SIZE - 1].hp, 0);
    EndStorageTest(flash);
}

TEST("Save format validates a suspended Palace bracket before accessing drafted sets")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PALACE);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_DOUBLES);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    frontier->challengeStatus = CHALLENGE_STATUS_PAUSED;
    frontier->progress[FRONTIER_FACILITY_PALACE].stage = 1;
    struct FrontierRest rest = {
        .signature = FRONTIER_REST_SIGNATURE,
        .facility = FRONTIER_FACILITY_PALACE,
        .brainStatus = FRONTIER_BRAIN_SILVER,
        .palace = {
            .cpuTrainers = {0, 1, 2, 3, 4, 5, 6},
            .entrants = {1, 2, 5, 6},
            .roundSize = 4,
            .playerPosition = 0,
            .playerSlot = 1,
            .lobbyX = 19,
        },
    };
    for (u32 i = 0; i < DRAFT_HOUSE_TOTAL_PICKS; i++)
    {
        rest.palace.pickedSets[i] = i + 1;
        rest.palace.pickedSlots[i] = DRAFT_HOUSE_BOARD_CAPACITY - 1 - i;
    }
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(ValidFrontierRest());
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ClearSav2();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT(HasFrontierRest());
    EXPECT_EQ(memcmp(frontier->rentalMons, &rest, sizeof(rest)), 0);

    rest.palace.entrants[2] = 4; // Spenser must win his half of the bracket.
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    rest.palace.entrants[2] = 5;
    rest.palace.playerPosition = 255;
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    rest.palace.playerPosition = 0;
    rest.palace.pickedSlots[1] = rest.palace.pickedSlots[0];
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    rest.palace.pickedSlots[1]--;
    rest.palace.pickedSets[1] = NUM_CUSTOM_FRONTIER_MONS;
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);
}

TEST("Save format rejects an invalid Casino schedule, regulation or round")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_ARENA);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    frontier->challengeStatus = CHALLENGE_STATUS_PAUSED;
    frontier->progress[FRONTIER_FACILITY_ARENA].stage = 3;
    *GetSavedPlayerPartyCount() = PARTY_SIZE;
    struct FrontierRest rest = {
        .signature = FRONTIER_REST_SIGNATURE,
        .facility = FRONTIER_FACILITY_ARENA,
        .casino = { .opponents = {0, 1, 2, 3, 4}, .round = 3, .regulation = CASINO_REG_NO_LEGENDARIES },
    };
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(ValidFrontierRest());
    rest.casino.round = GRAND_CASINO_ROUNDS;
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    rest.casino.round = 3;
    rest.casino.regulation = CASINO_REG_COUNT;
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    rest.casino.regulation = CASINO_REG_NO_LEGENDARIES;
    rest.casino.opponents[3] = rest.casino.opponents[2];
    memcpy(frontier->rentalMons, &rest, sizeof(rest));
    EXPECT(!ValidFrontierRest());
    EndStorageTest(flash);
}

TEST("Save format restores four Factory rentals and four exact opponents for the swap")
{
    u8 *flash = StartStorageTest();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_FACTORY);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 personalities[FACTORY_TEAM_SIZE];
    u16 picks[FACTORY_TEAM_SIZE];
    frontier->challengeStatus = CHALLENGE_STATUS_PAUSED;
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        CreateMon(&gPlayerParty[i], SPECIES_PIKACHU, 50, 31, TRUE, 145 + i, OT_ID_PRESET, 98765);
        StoreFactoryRental(&frontier->rentalMons[i], 55 + i, &gPlayerParty[i]);
        picks[i] = ChooseFrontierTrainerSet(0, picks, i);
        CreateFactoryOpponent(i, picks[i], 21);
        personalities[i] = gEnemyParty[i].box.personality;
    }
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    ClearSav2();
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_OK);
    gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_SET_PARTIES;
    gSpecialVar_0x8005 = 0;
    CallBattleFactoryFunction();
    EXPECT_EQ(gPlayerPartyCount, FACTORY_TEAM_SIZE);
    EXPECT_EQ(gEnemyPartyCount, FACTORY_TEAM_SIZE);
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        EXPECT_EQ(gPlayerParty[i].box.personality, 145 + i);
        EXPECT_EQ(gEnemyParty[i].box.personality, personalities[i]);
    }
    SwapFactoryRental(3, 3);
    EXPECT_EQ(gPlayerParty[3].box.personality, personalities[3]);
    EXPECT_EQ(frontier->rentalMons[3].monId, picks[3]);
    frontier->trainerIds[FACTORY_SET_INDEX(3)] = NUM_CUSTOM_FRONTIER_MONS;
    EXPECT_EQ(HandleSavingData(SAVE_NORMAL), SAVE_STATUS_OK);
    EXPECT_EQ(LoadGameSave(SAVE_NORMAL), SAVE_STATUS_CORRUPT);
    EndStorageTest(flash);
}

TEST("PC streaming detects full box edits before eviction and does not checkpoint browsing")
{
    u8 *flash = StartStorageTest();
    struct BoxPokemon mon = DenseMon();
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
        SetBoxMonAt(0, i, &mon);
    EXPECT(PCStorageNeedsCheckpoint());
    EXPECT(SaveStorageCheckpoint());
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
        SetBoxMonAt(0, i, &mon);
    EXPECT(!PCStorageNeedsCheckpoint());
    EndStorageTest(flash);
}
