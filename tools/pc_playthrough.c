// A private mGBA build drives the actual storage task. The production ROM
// needs no exported menu state or input hooks.
#include "../src/swsh_storage_system.c"
#include "new_game.h"
#include "load_save.h"
#include "link.h"
#include "hall_of_fame.h"
#include "event_data.h"
#include "pokedex.h"
#include "battle_factory.h"
#include "battle_pyramid.h"
#include "constants/battle_frontier.h"
#include "constants/battle_pyramid.h"
#include "item.h"
#include "constants/battle_frontier_custom_mons.h"

#define DEBUG_REG(addr) (*(volatile u16 *)(addr))
#define CHECK(condition) do { if (!(condition)) Finish("PC check failed: " #condition); } while (0)
#define SCROLLS (4 * TOTAL_BOXES_COUNT)

static struct
{
    bool8 ready;
    u32 frames;
    u32 scrolls;
    u32 action;
    u32 cursor;
    u32 start;
    u32 limit;
    u32 pause;
    u32 generation;
} sTest;

static void Finish(const char *message)
{
    volatile char *out = (volatile char *)0x4FFF600;
    while (*message)
        *out++ = *message++;
    *out = 0;
    DEBUG_REG(0x4FFF700) = 0x103;
    register unsigned r0 asm("r0") = 0;
    asm volatile("swi 3" : : "r"(r0) : "memory");
    for (;;)
        ;
}

// Preserve a late-game reference image from the non-TESTING ROM. This
// opt-in path only prints hex to the private emulator's debug log.
#ifdef RECORD_SAVE_FIXTURE
static void RecordPostgame(void)
{
    static const char hex[] = "0123456789abcdef";
    FlagSet(FLAG_SYS_GAME_CLEAR);
    FlagSet(FLAG_EXPANSION_END);
    for (u32 flag = FLAG_BADGE01_GET; flag <= FLAG_BADGE08_GET; flag++)
        FlagSet(flag);
    VarSet(VARS_END, 0xABCD);
    GetSetPokedexFlag(NATIONAL_DEX_PIKACHU, FLAG_SET_SEEN);
    GetSetPokedexFlag(NATIONAL_DEX_PIKACHU, FLAG_SET_CAUGHT);
    SetBoxMonAt(TOTAL_BOXES_COUNT - 1, IN_BOX_COUNT - 1, &gPlayerParty[0].box);
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_TOWER].matchesWon = 81;
    gSaveBlock2Ptr->frontier.battlePoints = 123;
    struct Pokemon mon;
    CreateMon(&mon, SPECIES_VENUSAUR, 50, 31, TRUE, 999, OT_ID_PRESET, 42);
    StoreFactoryRental(&gSaveBlock2Ptr->frontier.rentalMons[0], CUSTOM_FRONTIER_MON_VENUSAUR_GENERIC_2, &mon);
    CHECK(HandleSavingData(SAVE_NORMAL) == SAVE_STATUS_OK);
    for (u32 page = 0; page < SECTORS_COUNT; page++)
    {
        SaveFlashRead(page, 0, &gSaveDataBuffer, SECTOR_SIZE);
        const u8 *bytes = (const u8 *)&gSaveDataBuffer;
        for (u32 pos = 0; pos < SECTOR_SIZE; pos += 64)
        {
            volatile char *out = (volatile char *)0x4FFF600;
            *out++ = 'V';
            for (u32 i = pos; i < pos + 64; i++)
            {
                *out++ = hex[bytes[i] >> 4];
                *out++ = hex[bytes[i] & 15];
            }
            *out = 0;
            DEBUG_REG(0x4FFF700) = 0x103;
        }
    }
}
#else
static void CheckPyramidItems(void)
{
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PYRAMID);
    for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
    {
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = PARTY_SIZE - i;
        gPlayerParty[PARTY_SIZE - 1 - i].box.heldItem = ITEM_LEFTOVERS;
    }
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_HELD_ITEMS;
    gSpecialVar_0x8005 = TRUE;
    CallBattlePyramidFunction();
    CHECK(HandleSavingData(SAVE_NORMAL) == SAVE_STATUS_OK);
    memset(gSaveBlock2Ptr->frontier.pikeHeldItemsBackup, 0, sizeof(gSaveBlock2Ptr->frontier.pikeHeldItemsBackup));
    CHECK(LoadGameSave(SAVE_NORMAL) == SAVE_STATUS_OK);
    LoadPlayerParty();
    for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
        CHECK(gPlayerParty[PARTY_SIZE - 1 - i].box.heldItem == ITEM_NONE);
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_HELD_ITEMS;
    gSpecialVar_0x8005 = FALSE;
    CallBattlePyramidFunction();
    for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
        CHECK(gPlayerParty[PARTY_SIZE - 1 - i].box.heldItem == ITEM_LEFTOVERS);
}

static void CheckTransformPocket(void)
{
    // Exercise the packed slots through real flash before loading the frozen v2 fixture.
    ClearBag();
    for (u32 item = 1; item < ITEMS_COUNT; item++)
        if (GetItemPocket(item) == POCKET_TRANSFORM_ITEMS)
            CHECK(AddBagItem(item, MAX_BAG_ITEM_CAPACITY));
    CHECK(AddBagItem(ITEM_POTION, 7));
    CHECK(AddBagItem(ITEM_TM01, 1));
    CHECK(HandleSavingData(SAVE_NORMAL) == SAVE_STATUS_OK);
    ClearBag();
    CHECK(LoadGameSave(SAVE_NORMAL) == SAVE_STATUS_OK);
    for (u32 item = 1; item < ITEMS_COUNT; item++)
        if (GetItemPocket(item) == POCKET_TRANSFORM_ITEMS)
            CHECK(CheckBagHasItem(item, MAX_BAG_ITEM_CAPACITY));
    CHECK(CheckBagHasItem(ITEM_POTION, 7));
    CHECK(CheckBagHasItem(ITEM_TM01, 1));
}

static void CheckPostgame(void)
{
    static const u8 fixture[] = INCBIN_U8("test/fixtures/save-v2-postgame.bin");
    _Static_assert(sizeof(fixture) == SECTORS_COUNT * SECTOR_SIZE, "Complete flash image required");
    for (u32 page = 0; page < SECTORS_COUNT; page++)
    {
        memcpy(&gSaveDataBuffer, fixture + page * SECTOR_SIZE, SECTOR_SIZE);
        CHECK(SaveFlashWriteBuffer(page));
    }
    CHECK(LoadGameSave(SAVE_NORMAL) == SAVE_STATUS_OK);
    CHECK(FlagGet(FLAG_SYS_GAME_CLEAR) && FlagGet(FLAG_EXPANSION_END));
    for (u32 flag = FLAG_BADGE01_GET; flag <= FLAG_BADGE08_GET; flag++)
        CHECK(FlagGet(flag));
    CHECK(VarGet(VARS_END) == 0xABCD);
    CHECK(GetSetPokedexFlag(NATIONAL_DEX_PIKACHU, FLAG_GET_CAUGHT));
    CHECK(gPlayerPartyCount == PARTY_SIZE && gPlayerParty[0].box.species == SPECIES_PIKACHU);
    CHECK(GetBoxedMonPtr(39, 29)->species == SPECIES_PIKACHU);
    CHECK(gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_TOWER].matchesWon == 81);
    CHECK(gSaveBlock2Ptr->frontier.battlePoints == 123);
    const struct RentalMon *rental = &gSaveBlock2Ptr->frontier.rentalMons[0];
    CHECK(rental->monId == CUSTOM_FRONTIER_MON_VENUSAUR_GENERIC_2 && rental->mon.species == SPECIES_VENUSAUR);
    CHECK(LoadGameSave(SAVE_HALL_OF_FAME) == SAVE_STATUS_OK);
    CHECK(gHoFSaveBuffer[0].mon[0].species == SPECIES_PIKACHU);
    CHECK(gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[0].species == SPECIES_EEVEE);
}
#endif

void PCPlaythroughInit(void)
{
    DEBUG_REG(0x4FFF780) = 0xC0DE;
    SetSaveBlocksPointers(0);
    Sav2_ClearSetDefault();
    NewGameInitData();
    gSaveBlock2Ptr->playerName[0] = 0xBB;
    gSaveBlock2Ptr->playerName[1] = EOS;
    gSaveBlock2Ptr->optionsButtonMode = OPTIONS_BUTTON_MODE_LR;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreateMon(&gPlayerParty[i], SPECIES_PIKACHU + i, 64, 20, FALSE, 0, OT_ID_PRESET, 1);
    gPlayerPartyCount = PARTY_SIZE;
    for (u32 i = 0; i < 2 * IN_BOX_COUNT; i++)
    {
        struct Pokemon mon;
        CreateMon(&mon, i + 1, 50, 20, FALSE, 0, OT_ID_PRESET, 1);
        SetBoxMonAt(1 + i / IN_BOX_COUNT, i % IN_BOX_COUNT, &mon.box);
    }
    CHECK(HandleSavingData(SAVE_OVERWRITE_DIFFERENT_FILE) == SAVE_STATUS_OK);
    gHoFSaveBuffer = AllocZeroed(SECTOR_SIZE * NUM_HOF_SECTORS);
    CHECK(gHoFSaveBuffer);
    gHoFSaveBuffer[0].mon[0].species = SPECIES_PIKACHU;
    gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[0].species = SPECIES_EEVEE;
    CHECK(HandleSavingData(SAVE_HALL_OF_FAME) == SAVE_STATUS_OK);
    memset(gHoFSaveBuffer, 0, SECTOR_SIZE * NUM_HOF_SECTORS);
    CHECK(LoadGameSave(SAVE_HALL_OF_FAME) == SAVE_STATUS_OK);
    CHECK(gHoFSaveBuffer[0].mon[0].species == SPECIES_PIKACHU);
    CHECK(gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[0].species == SPECIES_EEVEE);
#ifdef RECORD_SAVE_FIXTURE
    RecordPostgame();
#else
    CheckPyramidItems();
    CheckTransformPocket();
    CheckPostgame();
#endif
    TRY_FREE_AND_SET_NULL(gHoFSaveBuffer);
    CHECK(LoadGameSave(SAVE_NORMAL) == SAVE_STATUS_OK);
    sTest.generation = gSaveCounter;
    sTest.ready = TRUE;
    EnterPokeStorage_SwSh(OPTION_MOVE_MONS);
}

static void CheckIcons(void)
{
    u32 step = sTest.scrolls;
    u32 box = StorageGetCurrentBox();
    CHECK(box == (step <= SCROLLS / 2 ? step : SCROLLS - step) % TOTAL_BOXES_COUNT);
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
    {
        struct Sprite *icon = sStorage->boxMonsSprites[i];
        CHECK((icon != NULL) == (box == 1 || box == 2 || (box == 39 && i == 29)));
        if (icon != NULL)
        {
            CHECK(!icon->invisible);
            CHECK(icon->x == 92 + BOX_COLUMN_WIDTH * (i % IN_BOX_COLUMNS));
            CHECK(icon->y == 40 + 24 * (i / IN_BOX_COLUMNS));
        }
    }
}

// Exercise a fully occupied box with the preview both hidden and visible.
static bool32 CheckCursor(void)
{
    static const u16 keys[] = { DPAD_RIGHT, DPAD_LEFT, START_BUTTON, DPAD_RIGHT, DPAD_LEFT, START_BUTTON };
    static const u8 expected[] = { 0, 1, 0, 0, 1, 0, 0 };
    u32 step = sTest.cursor;
    CHECK(sCursorPosition == expected[step]);
    CHECK(sStorage->showMonInfo == (step >= 3 && step < 6));
    if (step == ARRAY_COUNT(keys))
        return FALSE;
    if (keys[step] != START_BUTTON)
    {
        sTest.start = gMain.vblankCounter1;
        sTest.limit = sStorage->showMonInfo ? 5 : 4;
    }
    gMain.heldKeys = gMain.newKeys = gMain.newAndRepeatedKeys = keys[step];
    sTest.cursor++;
    sTest.pause = 3;
    return TRUE;
}

// Move a pair from a populated box to an empty one, save and reload it.
static void CheckMove(void)
{
    static const u16 keys[] =
    {
        R_BUTTON, R_BUTTON, L_BUTTON, SELECT_BUTTON, A_BUTTON, START_BUTTON,
        0, A_BUTTON, START_BUTTON, SELECT_BUTTON, A_BUTTON, DPAD_RIGHT, 0,
        L_BUTTON, DPAD_DOWN, A_BUTTON, SELECT_BUTTON
    };
    u32 n = sTest.action;
    if (n == 1 && CheckCursor())
        return;
    if (n == 6)
        CHECK(sIsMonBeingMoved && sStorage->displayMon.species == SPECIES_BULBASAUR);
    if (n == 13)
        CHECK(sStorage->inBoxMovingMode == MOVE_MODE_MULTIPLE_MOVING);
    if (n == ARRAY_COUNT(keys))
    {
        CHECK(PCStorageFinish());
        CHECK(LoadGameSave(SAVE_NORMAL) == SAVE_STATUS_OK);
        CHECK(GetBoxMonDataAt(0, 6, MON_DATA_SPECIES) == SPECIES_BULBASAUR);
        CHECK(GetBoxMonDataAt(0, 7, MON_DATA_SPECIES) == SPECIES_IVYSAUR);
        CHECK(!GetBoxMonDataAt(1, 0, MON_DATA_SPECIES));
        CHECK(!GetBoxMonDataAt(1, 1, MON_DATA_SPECIES));
        Finish("PC playthrough passed");
    }
    gMain.heldKeys |= keys[n];
    gMain.newKeys = gMain.newAndRepeatedKeys = keys[n];
    sTest.action++;
}

bool8 PCPlaythroughFrame(void)
{
    if (!sTest.ready)
        return HandleLinkConnection();
    CHECK(++sTest.frames < 4000);
    if (sTest.action == 11)
        gMain.heldKeys = A_BUTTON;
    if (sStorage && gTasks[sStorage->taskId].func == Task_PokeStorageMain && sStorage->state == MSTATE_HANDLE_INPUT)
    {
        u32 now = gMain.vblankCounter1;
        if (sTest.limit)
        {
            CHECK(now - sTest.start <= sTest.limit);
            sTest.limit = 0;
        }
        if (sTest.scrolls <= SCROLLS)
        {
            CheckIcons();
            CHECK(sTest.generation == gSaveCounter);
            if (sTest.scrolls++ < SCROLLS)
            {
                sTest.start = now;
                sTest.limit = 13;
            }
            else
                sTest.pause = 5;
        }
        else if (sTest.pause)
            sTest.pause--;
        else
            CheckMove();
    }
    if (sTest.scrolls > 0 && sTest.scrolls <= SCROLLS)
        gMain.heldKeys = sTest.scrolls <= SCROLLS / 2 ? R_BUTTON : L_BUTTON;
    return HandleLinkConnection();
}
