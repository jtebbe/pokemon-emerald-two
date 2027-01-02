#include "global.h"
#include "constants/battle_frontier.h"
#include "draft_house.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "bg.h"
#include "battle_tower.h"
#include "bxpy.h"
#include "bxpy_ai.h"
#include "battle_factory.h"
#include "battle_pike.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "frontier_facility.h"
#include "frontier_rest.h"
#include "frontier_util.h"
#include "constants/frontier_util.h"
#include "gpu_regs.h"
#include "grand_casino.h"
#include "international_string_util.h"
#include "item.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "move.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_storage_system.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/characters.h"
#include "constants/draft_house.h"
#include "constants/pokedex.h"
#include "constants/event_objects.h"
#include "constants/heal_locations.h"
#include "constants/maps.h"
#include "constants/flags.h"

#include "data/frontier/draft_house.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/battle_frontier_trainers.h"
#include "data/frontiertrainers.h"
#include "trainer_pools.h"
#include "swsh_storage_system.h"

#define DRAFT_HOUSE_CURSOR_Y_OFFSET 12
#define DRAFT_HOUSE_CPU_MIN_PRE_DELAY 24
#define DRAFT_HOUSE_CPU_MAX_PRE_DELAY 27
#define DRAFT_HOUSE_CPU_MIN_POST_DELAY 30
#define DRAFT_HOUSE_CPU_MAX_POST_DELAY 60
#define DRAFT_HOUSE_CPU_HOVER_FRAMES 12
#define DRAFT_HOUSE_WINS_PER_MATCH 2
#define PALTAG_DRAFT_HOUSE_GRAYSCALE 0xD500

STATIC_ASSERT(DRAFT_HOUSE_BOARD_CAPACITY <= NUM_CUSTOM_FRONTIER_MONS, DraftHousePoolFillsGrid);
STATIC_ASSERT(DRAFT_HOUSE_BOARD_CAPACITY < 256, DraftHouseBoardIndexFitsInByte);
STATIC_ASSERT(DRAFT_HOUSE_TOTAL_PICKS <= DRAFT_HOUSE_BOARD_CAPACITY, DraftHouseBoardFillsRosters);
STATIC_ASSERT(DRAFT_HOUSE_ROSTER_CAPACITY == PARTY_SIZE, DraftHouseRosterFitsBattleParty);
STATIC_ASSERT(FRONTIER_TRAINER_COUNT >= DRAFT_HOUSE_ORDER_SLOTS - 1, DraftHousePoolFillsCpuSlots);
// An internal pair, independent of authored team preferences.
#define GAS_SLOW_START_PAIR (1u << 31)
STATIC_ASSERT(FRONTIER_TEAM_COUNT <= 31, DraftHouseTeamStylesFitInMask);
STATIC_ASSERT(DRAFT_HOUSE_CPU_HOVER_FRAMES < DRAFT_HOUSE_CPU_MIN_PRE_DELAY, DraftHouseHoverFitsPreDelay);

enum DraftHouseTransition
{
    DRAFT_HOUSE_STAY,
    DRAFT_HOUSE_OPEN_SUMMARY,
    DRAFT_HOUSE_COMPLETE,
    DRAFT_HOUSE_START_GAUNTLET,
};

enum DraftHouseCpuPhase
{
    DRAFT_HOUSE_CPU_WAITING,
    DRAFT_HOUSE_CPU_HOVERING,
    DRAFT_HOUSE_CPU_SHOWING_PICK,
};

struct DraftHousePick
{
    u16 paletteTag;
    u8 slotId;
};

struct DraftHousePairOptions
{
    u32 enablers;
    u32 payoffs;
    u32 allyHitTypes;
    u32 allySafeTypes;
};

struct DraftHouseMonProfile
{
    struct DraftHousePairOptions pairs;
    u32 fits;
    u32 conflicts;
    u32 weaknesses;
    u32 resistances;
    u32 types;
    u32 coverage;
    u32 roles;
};

struct DraftHouseState
{
    struct Pokemon draftParty[DRAFT_HOUSE_ROSTER_CAPACITY];
    struct Pokemon summaryMons[DRAFT_HOUSE_ROSTER_CAPACITY];
    ALIGNED(2) u8 rosterTiles[DRAFT_HOUSE_ROSTER_CAPACITY][DRAFT_HOUSE_ROSTER_ICON_BYTES];
    u16 boardMons[DRAFT_HOUSE_BOARD_CAPACITY];
    struct DraftHouseMonProfile boardProfiles[DRAFT_HOUSE_BOARD_CAPACITY];
    u8 brainStatus;
    struct FrontierTrainer spenser;
    u16 cpuTrainers[DRAFT_HOUSE_ORDER_SLOTS - 1];
    struct DraftHousePick picks[DRAFT_HOUSE_TOTAL_PICKS];
    u16 fieldMusic;
    bool8 picked[DRAFT_HOUSE_BOARD_CAPACITY];
    u8 rosterSpriteIds[DRAFT_HOUSE_ROSTER_CAPACITY];
    u8 iconSpriteIds[DRAFT_HOUSE_MONS_PER_PAGE];
    u8 pickCount;
    u8 cursorSpriteId;
    u8 cursorSlot;
    u8 rosterRow;
    u8 page;
    u8 playerDraftSlot;
    u8 viewedDraftSlot;
    u8 cpuFrames;
    u8 cpuPickSlot;
    enum DraftHouseCpuPhase cpuPhase;
    bool8 menuOpen;
    enum DraftHouseTransition transition;
};

struct DraftHouseGauntlet
{
    struct Pokemon draftParty[PARTY_SIZE];
    struct Pokemon originalParty[PARTY_SIZE];
    u16 pickedSets[DRAFT_HOUSE_TOTAL_PICKS];
    u16 cpuTrainers[DRAFT_HOUSE_ORDER_SLOTS - 1];
    u8 pickedSlots[DRAFT_HOUSE_TOTAL_PICKS];
    u8 entrants[DRAFT_HOUSE_ORDER_SLOTS];
    u8 roundSize;
    u8 brainStatus;
    u8 playerPosition;
    u8 playerSlot;
    struct FrontierScore score;
    u16 previousOpponentGfx;
    u8 lobbyX;
    bool8 partyReplaced;
    u8 originalPartyCount;
};

// The overworld and battle engine reset the heap between screens.
static EWRAM_DATA struct DraftHouseGauntlet sDraftHouseGauntlet = {0};
static EWRAM_DATA struct DraftHouseState *sDraftHouse = NULL;

static void CB2_InitDraftHouse(void);
static void CB2_DraftHouse(void);
static void VBlankCB_DraftHouse(void);
static void CreateDraftHouseIcons(void);
static void DestroyDraftHouseIcons(void);
static void CreateDraftHouseRoster(void);
static void RefreshDraftHouseRoster(void);
static void DrawDraftHouseOrder(void);
static void PrepareDraftHouseTurn(void);
static void PrintDraftHouseTurn(void);
static void PrintDraftHousePageNumber(void);
static void UpdateDraftHouseCursorPosition(void);
static struct DraftHouseMonProfile GetDraftHouseMonProfile(const struct TrainerMon *mon);

// Discard the incomplete final group so every index has exactly the same odds,
// even when the number of species or sets does not divide the RNG range.
static u32 RollDraftIndex(u32 count)
{
    const u32 range = 1u << 16;
    u32 limit = range - range % count;
    u32 roll;
    do
        roll = Random();
    while (roll >= limit);
    return roll % count;
}

static u32 DraftHouseSetDex(u16 species, u32 mode)
{
    if (!IsSpeciesEnabled(species) || !FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, mode, species))
        return NATIONAL_DEX_NONE;
    u32 dex = SpeciesToNationalPokedexNum(species);
    return dex <= NATIONAL_DEX_COUNT ? dex : NATIONAL_DEX_NONE;
}

bool32 RollDraftHouseBoard(const struct TrainerMon *sets, u32 count, u32 mode, u16 *board)
{
    struct DraftPool
    {
        u16 species[POKEMON_SLOTS_NUMBER];
        u16 setCount[POKEMON_SLOTS_NUMBER];
        u8 slotPlusOne[POKEMON_SLOTS_NUMBER];
    };
    struct DraftPool *pool = AllocZeroed(sizeof(*pool));
    if (pool == NULL)
        return FALSE;

    // Give each National Dex number one entry, regardless of forms or set count.
    u32 speciesCount = 0;
    for (u32 i = 0; i < count; i++)
    {
        u32 dex = DraftHouseSetDex(sets[i].species, mode);
        if (dex != NATIONAL_DEX_NONE && pool->setCount[dex]++ == 0)
            pool->species[speciesCount++] = dex;
    }
    if (speciesCount < DRAFT_HOUSE_BOARD_CAPACITY)
    {
        Free(pool);
        return FALSE;
    }

    // Partial Fisher-Yates shuffle without replacement.
    for (u32 slot = 0; slot < DRAFT_HOUSE_BOARD_CAPACITY; slot++)
    {
        u32 index = slot + RollDraftIndex(speciesCount - slot);
        u16 temp;
        SWAP(pool->species[slot], pool->species[index], temp);
    }

    // Roll a one-based set number across all eligible forms, then resolve
    // all 72 choices in one catalog pass. A species' sets need not be adjacent.
    for (u32 slot = 0; slot < DRAFT_HOUSE_BOARD_CAPACITY; slot++)
    {
        u32 dex = pool->species[slot];
        pool->slotPlusOne[dex] = slot + 1;
        pool->setCount[dex] = 1 + RollDraftIndex(pool->setCount[dex]);
    }
    for (u32 i = 0; i < count; i++)
    {
        u32 dex = DraftHouseSetDex(sets[i].species, mode);
        if (pool->slotPlusOne[dex] && --pool->setCount[dex] == 0)
        {
            board[pool->slotPlusOne[dex] - 1] = i;
            pool->slotPlusOne[dex] = 0;
        }
    }
    Free(pool);
    return TRUE;
}

static bool32 BuildDraftHousePool(u32 mode)
{
    if (!RollDraftHouseBoard(gCustomBattleFrontierMons, NUM_CUSTOM_FRONTIER_MONS, mode, sDraftHouse->boardMons))
        return FALSE;

    for (u32 i = 0; i < DRAFT_HOUSE_BOARD_CAPACITY; i++)
    {
        u16 id = sDraftHouse->boardMons[i];
        sDraftHouse->boardProfiles[i] = GetDraftHouseMonProfile(&gCustomBattleFrontierMons[id]);
    }

    return TRUE;
}

// Seed Spenser opposite the player. His actual seat takes all six turns
// in the snake draft, including any picks the player leaves available.
static u32 SpenserSlot(u32 playerSlot)
{
    return playerSlot ^ (DRAFT_HOUSE_ORDER_SLOTS / 2);
}

static const struct Trainer *GetSpenser(void)
{
    return &gTrainers[GetTrainerDifficultyLevel(TRAINER_SPENSER)][TRAINER_SPENSER];
}

static void SelectDraftHouseCpuTrainers(void)
{
    sDraftHouse->brainStatus = GetPreparedFrontierBrainStatus(FRONTIER_FACILITY_PALACE);
    const enum FrontierTeamPreference *preferences = GetFrontierBrainPreferences(FRONTIER_FACILITY_PALACE, 0,
        sDraftHouse->brainStatus == FRONTIER_BRAIN_GOLD || sDraftHouse->brainStatus == FRONTIER_BRAIN_STREAK_LONG);
    sDraftHouse->spenser.trainer = *GetSpenser();
    memcpy(sDraftHouse->spenser.preferences, preferences, sizeof(sDraftHouse->spenser.preferences));

    for (u32 i = 0; i < ARRAY_COUNT(sDraftHouse->cpuTrainers); i++)
        sDraftHouse->cpuTrainers[i] = DrawFrontierOpponent(FRONTIER_FACILITY_PALACE, sDraftHouse->cpuTrainers, i);
}

const struct FrontierTrainer *GetDraftHouseCpuTrainer(u32 draftSlot)
{
    if (sDraftHouse == NULL || draftSlot >= DRAFT_HOUSE_ORDER_SLOTS || draftSlot == sDraftHouse->playerDraftSlot)
        return NULL;

    if (sDraftHouse->brainStatus && draftSlot == SpenserSlot(sDraftHouse->playerDraftSlot))
        return &sDraftHouse->spenser;

    u32 cpuIndex = draftSlot - (draftSlot > sDraftHouse->playerDraftSlot);
    return &gFrontierTrainers[GetFrontierTrainerProfileId(sDraftHouse->cpuTrainers[cpuIndex])];
}

void ShowDraftHouse(void)
{
    sDraftHouse = AllocZeroed(sizeof(*sDraftHouse));
    if (sDraftHouse == NULL)
    {
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
        return;
    }
    if (!BuildDraftHousePool(VarGet(VAR_FRONTIER_BATTLE_MODE)))
    {
        Free(sDraftHouse);
        sDraftHouse = NULL;
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
        return;
    }

    sDraftHouse->playerDraftSlot = RandomUniform(RNG_NONE, 0, DRAFT_HOUSE_ORDER_SLOTS - 1);
    SelectDraftHouseCpuTrainers();
    sDraftHouse->rosterRow = DRAFT_HOUSE_ROSTER_CAPACITY;
    sDraftHouse->fieldMusic = GetCurrentMapMusic();
    PrepareDraftHouseTurn();
    SetMainCallback2(CB2_InitDraftHouse);
}

static bool32 LoadDraftHouseBoard(void)
{
    static const u8 blankTile[TILE_SIZE_4BPP] = {0};
    u8 *tiles = (u8 *)BG_CHAR_ADDR(2);
    u16 *tilemap = (u16 *)BG_SCREEN_ADDR(31);
    u32 nextTile = DRAFT_HOUSE_BOARD_TILE_START;
    const u16 paletteBits = DRAFT_HOUSE_BOARD_PALETTE << 12;
    const u16 emptyTile = DRAFT_HOUSE_PAGE_TEXT_TILE_START | paletteBits;

    DecompressDataWithHeaderVram(sDraftHouseBoardTiles, tiles + nextTile * TILE_SIZE_4BPP);
    CpuFill16(emptyTile, tilemap, sizeof(sDraftHouseBoardTilemap));

    // Collapse the transparent grid area into a shared tile to make room for the menu.
    for (u32 y = 0; y < DISPLAY_HEIGHT / 8; y++)
    {
        for (u32 x = 0; x < DISPLAY_WIDTH / 8; x++)
        {
            u32 cell = y * 32 + x;
            const u8 *tile = tiles + (sDraftHouseBoardTilemap[cell] + DRAFT_HOUSE_BOARD_TILE_START) * TILE_SIZE_4BPP;
            if (memcmp(tile, blankTile, sizeof(blankTile)) == 0)
                continue;

            if (nextTile == DRAFT_HOUSE_OVERLAY_TILE_START)
                return FALSE;
            CpuCopy16(tile, tiles + nextTile * TILE_SIZE_4BPP, TILE_SIZE_4BPP);
            tilemap[cell] = nextTile++ | paletteBits;
        }
    }

    return TRUE;
}

static void CB2_InitDraftHouse(void)
{
    SetVBlankHBlankCallbacksToNull();
    // Forced blank displays white on GBA. Keep a black backdrop while loading.
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    TransferPlttBuffer();
    ClearScheduledBgCopiesToVram();
    ScanlineEffect_Stop();
    FreeAllWindowBuffers();
    DeactivateAllTextPrinters();
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    CpuFill16(0, (void *)VRAM, VRAM_SIZE);
    CpuFill32(0, (void *)OAM, OAM_SIZE);

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sDraftHouseBgTemplates, ARRAY_COUNT(sDraftHouseBgTemplates));
    ResetAllBgsCoordinates();
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);

    // Both 240x160 images use 30 tiles per row and the same 32-stride map.
    DecompressDataWithHeaderVram(sDraftHouseBackgroundTiles, (void *)BG_CHAR_ADDR(0));
    CpuCopy16(sDraftHouseBoardTilemap, (void *)BG_SCREEN_ADDR(30), sizeof(sDraftHouseBoardTilemap));
    LoadPalette(sDraftHouseBackgroundPalette, BG_PLTT_ID(0), sizeof(sDraftHouseBackgroundPalette));

    if (!LoadDraftHouseBoard() || !InitWindows(sDraftHouseWindows))
    {
        FreeAllWindowBuffers();
        if (GetCurrentMapMusic() != sDraftHouse->fieldMusic)
            PlayNewMapMusic(sDraftHouse->fieldMusic);
        Free(sDraftHouse);
        sDraftHouse = NULL;
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
        return;
    }
    LoadPalette(sDraftHouseBoardPalette, BG_PLTT_ID(DRAFT_HOUSE_BOARD_PALETTE), sizeof(sDraftHouseBoardPalette));
    LoadPalette((const u16[]){RGB_BLACK}, BG_PLTT_ID(DRAFT_HOUSE_PAGE_TEXT_PALETTE) + DRAFT_HOUSE_PAGE_TEXT_COLOR, sizeof(u16));
    LoadPalette(sDraftHouseOrderIconPalette, BG_PLTT_ID(DRAFT_HOUSE_ORDER_PALETTE), sizeof(sDraftHouseOrderIconPalette));
    LoadPalette((const u16[]){RGB_BLACK}, BG_PLTT_ID(DRAFT_HOUSE_ORDER_PALETTE) + DRAFT_HOUSE_ORDER_LABEL_COLOR, sizeof(u16));
    Menu_LoadStdPalAt(BG_PLTT_ID(DRAFT_HOUSE_MENU_PALETTE));
    LoadUserWindowBorderGfx(DRAFT_HOUSE_WINDOW_MENU, 0, BG_PLTT_ID(DRAFT_HOUSE_MENU_FRAME_PALETTE));
    // Keep the overlay transparent outside the visible windows.
    for (u32 i = 0; i < 32 * 32; i++)
        ((u16 *)GetBgTilemapBuffer(2))[i] = DRAFT_HOUSE_PAGE_TEXT_TILE_START | (DRAFT_HOUSE_PAGE_TEXT_PALETTE << 12);
    PutWindowTilemap(DRAFT_HOUSE_WINDOW_PAGE);
    PutWindowTilemap(DRAFT_HOUSE_WINDOW_ORDER);
    PutWindowTilemap(DRAFT_HOUSE_WINDOW_TURN);
    DrawDraftHouseOrder();
    PrintDraftHouseTurn();
    PrintDraftHousePageNumber();
    LoadMonIconPalettes();
    CreateDraftHouseRoster();
    RefreshDraftHouseRoster();
    CreateDraftHouseIcons();
    LoadSwShStorageCursorGfx();
    sDraftHouse->cursorSpriteId = CreateSprite(&gSwShStorageCursorSpriteTemplate, 0, 0, 0);
    gSprites[sDraftHouse->cursorSpriteId].oam.priority = 0;
    UpdateDraftHouseCursorPosition();
    BuildOamBuffer();
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    TransferPlttBuffer();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_DraftHouse);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    Overworld_PlaySpecialMapMusic();
    SetMainCallback2(CB2_DraftHouse);
}

static u32 GetDraftHouseSlotId(u32 slot)
{
    return sDraftHouse->page * DRAFT_HOUSE_MONS_PER_PAGE + slot;
}

static bool32 IsDraftHouseSlotPicked(u32 slotId)
{
    return sDraftHouse->picked[slotId];
}

static u32 GetDraftHouseRoundSlot(u32 round, u32 slot)
{
    return round % 2 == 0 ? slot : DRAFT_HOUSE_ORDER_SLOTS - 1 - slot;
}

static u32 GetViewedDraftHouseMonCount(void)
{
    u32 pick = sDraftHouse->pickCount;
    u32 round = pick / DRAFT_HOUSE_ORDER_SLOTS;
    u32 position = GetDraftHouseRoundSlot(round, sDraftHouse->viewedDraftSlot);
    return round + (position < pick % DRAFT_HOUSE_ORDER_SLOTS);
}

static const struct DraftHousePick *GetViewedDraftHousePick(u32 row)
{
    u32 position = GetDraftHouseRoundSlot(row, sDraftHouse->viewedDraftSlot);
    return &sDraftHouse->picks[row * DRAFT_HOUSE_ORDER_SLOTS + position];
}

static bool32 IsDraftHouseRosterFocused(void)
{
    return sDraftHouse->rosterRow < GetViewedDraftHouseMonCount();
}

static u32 GetActiveDraftHouseSlot(void)
{
    u32 pick = sDraftHouse->pickCount;
    // Keep the CPU's turn on screen while its new roster entry is visible.
    if (sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_SHOWING_PICK)
        pick--;
    if (pick >= DRAFT_HOUSE_TOTAL_PICKS)
        return DRAFT_HOUSE_ORDER_SLOTS;

    return GetDraftHouseRoundSlot(pick / DRAFT_HOUSE_ORDER_SLOTS, pick % DRAFT_HOUSE_ORDER_SLOTS);
}

static void GrayDraftHouseIcon(struct Sprite *icon)
{
    u16 tag = PALTAG_DRAFT_HOUSE_GRAYSCALE + icon->oam.paletteNum;
    u8 grayPaletteNum = IndexOfSpritePaletteTag(tag);
    if (grayPaletteNum == 0xFF)
    {
        u16 grayPalette[16];
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(icon->oam.paletteNum)], grayPalette, sizeof(grayPalette));
        TintPalette_GrayScale(grayPalette, ARRAY_COUNT(grayPalette));
        grayPaletteNum = LoadSpritePaletteWithTag(grayPalette, tag);
    }
    icon->oam.paletteNum = grayPaletteNum;
    icon->callback = SpriteCallbackDummy;
}

static void AnimateDraftHouseHoveredIcon(void)
{
    u32 slot = sDraftHouse->cursorSlot;
    if (!IsDraftHouseRosterFocused() && !IsDraftHouseSlotPicked(GetDraftHouseSlotId(slot)))
        gSprites[sDraftHouse->iconSpriteIds[slot]].callback = SpriteCB_MonIcon;
}

static void CreateDraftHouseIcons(void)
{
    for (u32 slot = 0; slot < DRAFT_HOUSE_MONS_PER_PAGE; slot++)
    {
        u32 slotId = GetDraftHouseSlotId(slot);
        u16 species = gCustomBattleFrontierMons[sDraftHouse->boardMons[slotId]].species;
        u32 column = slot % DRAFT_HOUSE_GRID_COLUMNS;
        u32 row = slot / DRAFT_HOUSE_GRID_COLUMNS;
        s16 x = DRAFT_HOUSE_GRID_X + column * DRAFT_HOUSE_CELL_SIZE + DRAFT_HOUSE_CELL_SIZE / 2;
        s16 y = DRAFT_HOUSE_GRID_Y + row * DRAFT_HOUSE_CELL_SIZE + DRAFT_HOUSE_CELL_SIZE / 2;
        u8 spriteId = CreateMonIcon(species, SpriteCallbackDummy, x, y, 1, 0);
        sDraftHouse->iconSpriteIds[slot] = spriteId;
        gSprites[spriteId].oam.priority = 0;
        if (IsDraftHouseSlotPicked(slotId))
            GrayDraftHouseIcon(&gSprites[spriteId]);
    }
    AnimateDraftHouseHoveredIcon();
}

static void DestroyDraftHouseIcons(void)
{
    for (u32 slot = 0; slot < DRAFT_HOUSE_MONS_PER_PAGE; slot++)
        FreeAndDestroyMonIconSprite(&gSprites[sDraftHouse->iconSpriteIds[slot]]);
}

static u32 IconTileByteOffset(u32 x, u32 y, u32 tilesPerRow)
{
    return (y / 8 * tilesPerRow + x / 8) * TILE_SIZE_4BPP + (y % 8) * 4 + (x % 8) / 2;
}

static u32 BuildDraftHouseRosterIcon(u8 *tiles, u16 species)
{
    enum { MON_ICON_SIZE = 32 };
    const u8 *fullSizeTiles = GetMonIconPtr(species, 0);
    const u32 padding = (DRAFT_HOUSE_ROSTER_CANVAS_SIZE - DRAFT_HOUSE_ROSTER_ICON_SIZE) / 2;
    u32 bottomPixel = 0;

    CpuFill16(0, tiles, DRAFT_HOUSE_ROSTER_ICON_BYTES);
    // Center the scaled pixels inside a hardware-supported 32x32 sprite.
    for (u32 y = 0; y < DRAFT_HOUSE_ROSTER_ICON_SIZE; y++)
    {
        u32 srcY = (2 * y + 1) * MON_ICON_SIZE / (2 * DRAFT_HOUSE_ROSTER_ICON_SIZE);
        u32 dstY = y + padding;
        for (u32 x = 0; x < DRAFT_HOUSE_ROSTER_ICON_SIZE; x++)
        {
            u32 srcX = (2 * x + 1) * MON_ICON_SIZE / (2 * DRAFT_HOUSE_ROSTER_ICON_SIZE);
            u32 dstX = x + padding;
            u8 packed = fullSizeTiles[IconTileByteOffset(srcX, srcY, MON_ICON_SIZE / 8)];
            u8 pixel = (packed >> (4 * (srcX % 2))) & 0xF;
            tiles[IconTileByteOffset(dstX, dstY, DRAFT_HOUSE_ROSTER_CANVAS_SIZE / 8)] |= pixel << (4 * (dstX % 2));
            if (pixel != 0)
                bottomPixel = dstY;
        }
    }
    return bottomPixel;
}

static void CreateDraftHouseRoster(void)
{
    for (u32 row = 0; row < DRAFT_HOUSE_ROSTER_CAPACITY; row++)
    {
        u8 spriteId = CreateSprite(&sDraftHouseRosterSprite, DRAFT_HOUSE_ROSTER_X, 0, 1);
        sDraftHouse->rosterSpriteIds[row] = spriteId;
        gSprites[spriteId].invisible = TRUE;
        gSprites[spriteId].animBeginning = FALSE;
        gSprites[spriteId].animPaused = TRUE;
    }
}

static void ShowDraftHouseRosterPick(u32 row)
{
    struct Sprite *sprite = &gSprites[sDraftHouse->rosterSpriteIds[row]];
    const struct DraftHousePick *pick = GetViewedDraftHousePick(row);
    u16 species = gCustomBattleFrontierMons[sDraftHouse->boardMons[pick->slotId]].species;
    u8 *tiles = sDraftHouse->rosterTiles[row];
    u32 bottomPixel = BuildDraftHouseRosterIcon(tiles, species);

    sprite->invisible = FALSE;
    sprite->y = DRAFT_HOUSE_ROSTER_FIRST_FOOT_Y + row * DRAFT_HOUSE_ROSTER_ROW_STEP
              + DRAFT_HOUSE_ROSTER_CANVAS_SIZE / 2 - bottomPixel;
    sprite->oam.paletteNum = IndexOfSpritePaletteTag(pick->paletteTag);
    RequestSpriteCopy(tiles, (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP, DRAFT_HOUSE_ROSTER_ICON_BYTES);
}

static void RefreshDraftHouseRoster(void)
{
    u32 count = GetViewedDraftHouseMonCount();
    for (u32 row = 0; row < DRAFT_HOUSE_ROSTER_CAPACITY; row++)
    {
        if (row < count)
            ShowDraftHouseRosterPick(row);
        else
            gSprites[sDraftHouse->rosterSpriteIds[row]].invisible = TRUE;
    }
}

static void GenerateDraftHouseRosterMon(struct Pokemon *mon, u16 monId, u32 slotId, u32 trainerSlot, const struct Trainer *trainer)
{
    u32 otId = (u32)gSaveBlock2Ptr->playerTrainerId[0]
             | (u32)gSaveBlock2Ptr->playerTrainerId[1] << 8
             | (u32)gSaveBlock2Ptr->playerTrainerId[2] << 16
             | (u32)gSaveBlock2Ptr->playerTrainerId[3] << 24;
    if (trainer != NULL)
        otId ^= (trainerSlot + 1) << 16;
    CreateFacilityMonSeeded(&gCustomBattleFrontierMons[monId], 50, 31, otId, otId ^ slotId, mon);
}

static void GenerateDraftHouseMon(struct Pokemon *mon, u32 slotId, u32 trainerSlot)
{
    const struct FrontierTrainer *trainer = GetDraftHouseCpuTrainer(trainerSlot);
    GenerateDraftHouseRosterMon(mon, sDraftHouse->boardMons[slotId], slotId, trainerSlot, trainer == NULL ? NULL : &trainer->trainer);
}

static void StartDraftHouseCompletion(void)
{
    u8 window = DRAFT_HOUSE_WINDOW_COMPLETE;
    static const u8 text[] = _("The draft is complete!");
    // The draft has finished, so the dialogue can reuse the action menu's tiles.
    LoadSwShMessageBoxGfx(window, 0, BG_PLTT_ID(DRAFT_HOUSE_MENU_FRAME_PALETTE));
    DrawDialogFrameWithCustomTileAndPalette(window, FALSE, SWSH_FRAME_FLAG | DRAFT_HOUSE_OVERLAY_TILE_START, DRAFT_HOUSE_MENU_FRAME_PALETTE);
    u8 x = GetStringCenterAlignXOffset(FONT_NORMAL, text, DRAFT_HOUSE_COMPLETE_WIDTH * TILE_WIDTH);
    u8 y = (DRAFT_HOUSE_COMPLETE_HEIGHT * TILE_HEIGHT - GetFontAttribute(FONT_NORMAL, FONTATTR_MAX_LETTER_HEIGHT)) / 2;
    AddTextPrinterParameterized(window, FONT_NORMAL, text, x, y, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(window, COPYWIN_FULL);

    for (u32 i = 0; i < DRAFT_HOUSE_MONS_PER_PAGE; i++)
        gSprites[sDraftHouse->iconSpriteIds[i]].oam.priority = 1;
    for (u32 i = 0; i < DRAFT_HOUSE_ROSTER_CAPACITY; i++)
        gSprites[sDraftHouse->rosterSpriteIds[i]].oam.priority = 1;
    gSprites[sDraftHouse->cursorSpriteId].oam.priority = 1;

    PlayFanfare(MUS_OBTAIN_BADGE);
    sDraftHouse->transition = DRAFT_HOUSE_COMPLETE;
}

static void AdvanceDraftHouseTurn(void)
{
    u32 previousView = sDraftHouse->viewedDraftSlot;
    PrepareDraftHouseTurn();
    if (previousView != sDraftHouse->viewedDraftSlot)
    {
        RefreshDraftHouseRoster();
        DrawDraftHouseOrder();
    }
    PrintDraftHouseTurn();
    if (sDraftHouse->pickCount == DRAFT_HOUSE_TOTAL_PICKS)
        StartDraftHouseCompletion();
}

static void PickDraftHouseMon(void)
{
    u32 slotId = GetDraftHouseSlotId(sDraftHouse->cursorSlot);
    if (sDraftHouse->pickCount >= DRAFT_HOUSE_TOTAL_PICKS || IsDraftHouseSlotPicked(slotId))
        return;

    u32 activeSlot = GetActiveDraftHouseSlot();
    u32 row = sDraftHouse->pickCount / DRAFT_HOUSE_ORDER_SLOTS;
    struct Sprite *icon = &gSprites[sDraftHouse->iconSpriteIds[sDraftHouse->cursorSlot]];
    if (activeSlot == sDraftHouse->playerDraftSlot)
        GenerateDraftHouseMon(&sDraftHouse->draftParty[row], slotId, activeSlot);
    else
        PlaySE(SE_SELECT);

    sDraftHouse->picks[sDraftHouse->pickCount++] = (struct DraftHousePick) {
        .paletteTag = GetSpritePaletteTagByPaletteNum(icon->oam.paletteNum),
        .slotId = slotId,
    };
    sDraftHouse->picked[slotId] = TRUE;
    GrayDraftHouseIcon(icon);

    if (activeSlot == sDraftHouse->viewedDraftSlot)
        ShowDraftHouseRosterPick(row);

    if (activeSlot == sDraftHouse->playerDraftSlot)
    {
        AdvanceDraftHouseTurn();
    }
    else
    {
        sDraftHouse->cpuPhase = DRAFT_HOUSE_CPU_SHOWING_PICK;
        sDraftHouse->cpuFrames = RandomUniform(RNG_DRAFT_HOUSE_CPU_DELAY, DRAFT_HOUSE_CPU_MIN_POST_DELAY, DRAFT_HOUSE_CPU_MAX_POST_DELAY);
    }
}

static void UpdateDraftHouseCursorPosition(void)
{
    u8 iconId = IsDraftHouseRosterFocused() ? sDraftHouse->rosterSpriteIds[sDraftHouse->rosterRow]
                                           : sDraftHouse->iconSpriteIds[sDraftHouse->cursorSlot];
    const struct Sprite *icon = &gSprites[iconId];
    struct Sprite *cursor = &gSprites[sDraftHouse->cursorSpriteId];

    cursor->x = icon->x;
    cursor->y = icon->y - DRAFT_HOUSE_CURSOR_Y_OFFSET;
}

static void SetDraftHouseCursorSlot(u32 slot)
{
    gSprites[sDraftHouse->iconSpriteIds[sDraftHouse->cursorSlot]].callback = SpriteCallbackDummy;
    sDraftHouse->cursorSlot = slot;
    sDraftHouse->rosterRow = DRAFT_HOUSE_ROSTER_CAPACITY;
    AnimateDraftHouseHoveredIcon();
    UpdateDraftHouseCursorPosition();
}

static void CycleDraftHouseRoster(void)
{
    bool32 wasFocused = IsDraftHouseRosterFocused();
    sDraftHouse->viewedDraftSlot = (sDraftHouse->viewedDraftSlot + 1) % DRAFT_HOUSE_ORDER_SLOTS;
    RefreshDraftHouseRoster();
    DrawDraftHouseOrder();

    if (wasFocused)
    {
        u32 count = GetViewedDraftHouseMonCount();
        if (count == 0)
        {
            SetDraftHouseCursorSlot(sDraftHouse->cursorSlot);
        }
        else
        {
            sDraftHouse->rosterRow = min(sDraftHouse->rosterRow, count - 1);
            UpdateDraftHouseCursorPosition();
        }
    }
    PlaySE(SE_SELECT);
}

static void FocusDraftHouseRoster(void)
{
    struct Sprite *icon = &gSprites[sDraftHouse->iconSpriteIds[sDraftHouse->cursorSlot]];
    s32 closest = DISPLAY_HEIGHT;
    u32 count = GetViewedDraftHouseMonCount();
    for (u32 row = 0; row < count; row++)
    {
        s32 platformY = DRAFT_HOUSE_ROSTER_FIRST_FOOT_Y + row * DRAFT_HOUSE_ROSTER_ROW_STEP;
        s32 distance = abs(icon->y - platformY);
        if (distance < closest)
        {
            closest = distance;
            sDraftHouse->rosterRow = row;
        }
    }
    icon->callback = SpriteCallbackDummy;
    UpdateDraftHouseCursorPosition();
    PlaySE(SE_SELECT);
}

static void MoveDraftHouseRosterCursor(void)
{
    s32 row = sDraftHouse->rosterRow;
    if (JOY_REPEAT(DPAD_UP) && row > 0)
        row--;
    else if (JOY_REPEAT(DPAD_DOWN) && row + 1 < GetViewedDraftHouseMonCount())
        row++;
    else if (JOY_REPEAT(DPAD_LEFT))
    {
        SetDraftHouseCursorSlot(sDraftHouse->cursorSlot);
        PlaySE(SE_SELECT);
        return;
    }

    if (row != sDraftHouse->rosterRow)
    {
        sDraftHouse->rosterRow = row;
        UpdateDraftHouseCursorPosition();
        PlaySE(SE_SELECT);
    }
}

static void MoveDraftHouseCursor(void)
{
    u32 previousSlot = sDraftHouse->cursorSlot;
    s32 column = previousSlot % DRAFT_HOUSE_GRID_COLUMNS;
    s32 row = previousSlot / DRAFT_HOUSE_GRID_COLUMNS;

    if (JOY_REPEAT(DPAD_UP))
        row--;
    else if (JOY_REPEAT(DPAD_DOWN))
        row++;
    else if (JOY_REPEAT(DPAD_LEFT))
        column--;
    else if (JOY_REPEAT(DPAD_RIGHT))
        column++;

    if (column == DRAFT_HOUSE_GRID_COLUMNS && GetViewedDraftHouseMonCount() != 0
        && GetActiveDraftHouseSlot() == sDraftHouse->playerDraftSlot)
    {
        FocusDraftHouseRoster();
        return;
    }
    if (column < 0 || column >= DRAFT_HOUSE_GRID_COLUMNS || row < 0 || row >= DRAFT_HOUSE_GRID_ROWS)
        return;

    SetDraftHouseCursorSlot(row * DRAFT_HOUSE_GRID_COLUMNS + column);
    PlaySE(SE_SELECT);
}

static void ChangeDraftHousePage(u32 page)
{
    if (sDraftHouse->page == page)
        return;

    DestroyDraftHouseIcons();
    sDraftHouse->page = page;
    CreateDraftHouseIcons();
    UpdateDraftHouseCursorPosition();
    PrintDraftHousePageNumber();
    PlaySE(SE_SELECT);
}

static void DrawDraftHouseOrder(void)
{
    u8 colorMap[16];

    for (u32 color = 0; color < ARRAY_COUNT(colorMap); color++)
        colorMap[color] = color;

    for (u32 slot = 0; slot < DRAFT_HOUSE_ORDER_SLOTS; slot++)
    {
        u8 *tiles = gWindows[DRAFT_HOUSE_WINDOW_ORDER].tileData + slot * sizeof(sDraftHouseOrderIconTiles);
        colorMap[DRAFT_HOUSE_ORDER_FIRST_FILL_COLOR] = DRAFT_HOUSE_ORDER_FIRST_FILL_COLOR + slot;
        colorMap[DRAFT_HOUSE_ORDER_ACTIVE_COLOR] = slot == sDraftHouse->viewedDraftSlot
            ? DRAFT_HOUSE_ORDER_ACTIVE_COLOR : DRAFT_HOUSE_ORDER_INACTIVE_COLOR;
        for (u32 i = 0; i < sizeof(sDraftHouseOrderIconTiles); i++)
        {
            u8 pixels = sDraftHouseOrderIconTiles[i];
            tiles[i] = colorMap[pixels & 0xF] | (colorMap[pixels >> 4] << 4);
        }

        u8 label[] = {CHAR_P, EOS, EOS};
        if (slot != sDraftHouse->playerDraftSlot)
        {
            label[0] = CHAR_C;
            label[1] = CHAR_1 + slot;
        }

        // The icon is a pixel left of center, and the font includes a trailing blank pixel.
        s32 x = DRAFT_HOUSE_ORDER_ICON_CENTER_X - (GetStringWidth(FONT_SMALL, label, 0) - 2) / 2;
        AddTextPrinterParameterized3(DRAFT_HOUSE_WINDOW_ORDER, FONT_SMALL, x, slot * DRAFT_HOUSE_ORDER_ICON_SIZE + 1,
                                    sDraftHouseOrderLabelColors, TEXT_SKIP_DRAW, label);
    }

    CopyWindowToVram(DRAFT_HOUSE_WINDOW_ORDER, COPYWIN_GFX);
}

static void PrepareDraftHouseTurn(void)
{
    sDraftHouse->cpuPhase = DRAFT_HOUSE_CPU_WAITING;
    u32 activeSlot = GetActiveDraftHouseSlot();
    if (activeSlot >= DRAFT_HOUSE_ORDER_SLOTS)
        return;

    sDraftHouse->viewedDraftSlot = activeSlot;
    if (activeSlot != sDraftHouse->playerDraftSlot)
    {
        u32 preDelay = RandomUniform(RNG_DRAFT_HOUSE_CPU_PRE_DELAY, DRAFT_HOUSE_CPU_MIN_PRE_DELAY, DRAFT_HOUSE_CPU_MAX_PRE_DELAY);
        sDraftHouse->cpuFrames = preDelay - DRAFT_HOUSE_CPU_HOVER_FRAMES;
        sDraftHouse->cpuPickSlot = DRAFT_HOUSE_BOARD_CAPACITY;
    }
}

static void PrintDraftHouseTurn(void)
{
    u32 activeSlot = GetActiveDraftHouseSlot();
    u8 cpuLabel[sizeof(sDraftHouseCpuTurn)];
    const u8 *label = sDraftHouseComplete;

    if (activeSlot == sDraftHouse->playerDraftSlot)
    {
        label = sDraftHousePlayerTurn;
    }
    else if (activeSlot < DRAFT_HOUSE_ORDER_SLOTS)
    {
        StringCopy(cpuLabel, sDraftHouseCpuTurn);
        cpuLabel[1] = CHAR_1 + activeSlot;
        label = cpuLabel;
    }

    u8 window = DRAFT_HOUSE_WINDOW_TURN;
    u32 x = DRAFT_HOUSE_TURN_CENTER_X - GetStringWidth(FONT_SMALL_NARROWER, label, 0) / 2;
    FillWindowPixelBuffer(window, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    AddTextPrinterParameterized3(window, FONT_SMALL_NARROWER, x, 0, sDraftHousePageTextColors, TEXT_SKIP_DRAW, label);
    ScrollWindow(window, 0, activeSlot < DRAFT_HOUSE_ORDER_SLOTS ? 1 : 2, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    CopyWindowToVram(window, COPYWIN_GFX);
}

#define DRAFT_STYLE(style) (1u << FRONTIER_TEAM_##style)
#define DRAFT_WEATHER_STYLES (DRAFT_STYLE(SUN) | DRAFT_STYLE(RAIN) | DRAFT_STYLE(SNOW) | DRAFT_STYLE(SAND))
#define DRAFT_TERRAIN_STYLES (DRAFT_STYLE(ELECTRIC_TERRAIN) | DRAFT_STYLE(PSYCHIC_TERRAIN) | DRAFT_STYLE(GRASSY_TERRAIN) | DRAFT_STYLE(MISTY_TERRAIN))
#define DRAFT_SPEED_STYLES (DRAFT_STYLE(TRICK_ROOM) | DRAFT_STYLE(TAILWIND))
#define DRAFT_PAIR_STYLES (DRAFT_WEATHER_STYLES | DRAFT_TERRAIN_STYLES | DRAFT_SPEED_STYLES | DRAFT_STYLE(COMMANDER) | DRAFT_STYLE(PERISH_TRAP) | DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS))

#define DRAFT_ATTACK_ROLES (DRAFT_ROLE_PHYSICAL | DRAFT_ROLE_SPECIAL)
#define DRAFT_PACE_ROLES (DRAFT_ROLE_SLOW_ATTACKER | DRAFT_ROLE_FAST_ATTACKER)
#define DRAFT_SUPPORT_ROLES (DRAFT_ROLE_PIVOT | DRAFT_ROLE_DAMAGE_CONTROL | DRAFT_ROLE_REDIRECTION | DRAFT_ROLE_DISRUPTION | DRAFT_ROLE_PROTECTION | DRAFT_ROLE_HEALING | DRAFT_ROLE_SUPPORT)

struct DraftHouseTeamProfile
{
    struct DraftHouseMonProfile combined;
    u32 pairedStyles;
    u32 sharedTypes;
    u32 sharedWeaknesses;
    u32 repeatedRoles;
    u8 count;
};

static const u32 sDraftHouseMoveRoles[] =
{
    [MOVE_U_TURN] = DRAFT_ROLE_PIVOT,
    [MOVE_VOLT_SWITCH] = DRAFT_ROLE_PIVOT,
    [MOVE_FLIP_TURN] = DRAFT_ROLE_PIVOT,
    [MOVE_PARTING_SHOT] = DRAFT_ROLE_PIVOT | DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_CHILLY_RECEPTION] = DRAFT_ROLE_PIVOT,
    [MOVE_ICY_WIND] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_ELECTROWEB] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_THUNDER_WAVE] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_STRING_SHOT] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_ROCK_TOMB] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_BULLDOZE] = DRAFT_ROLE_SPEED_CONTROL,
    [MOVE_WILL_O_WISP] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_SNARL] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_BREAKING_SWIPE] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_REFLECT] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_LIGHT_SCREEN] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_AURORA_VEIL] = DRAFT_ROLE_DAMAGE_CONTROL,
    [MOVE_FOLLOW_ME] = DRAFT_ROLE_REDIRECTION,
    [MOVE_RAGE_POWDER] = DRAFT_ROLE_REDIRECTION,
    [MOVE_FAKE_OUT] = DRAFT_ROLE_FAKE_OUT,
    [MOVE_TAUNT] = DRAFT_ROLE_SETUP_DENIAL,
    [MOVE_ENCORE] = DRAFT_ROLE_SETUP_DENIAL,
    [MOVE_HAZE] = DRAFT_ROLE_SETUP_DENIAL,
    [MOVE_CLEAR_SMOG] = DRAFT_ROLE_SETUP_DENIAL,
    [MOVE_SPORE] = DRAFT_ROLE_DISRUPTION,
    [MOVE_YAWN] = DRAFT_ROLE_DISRUPTION,
    [MOVE_FEINT] = DRAFT_ROLE_DISRUPTION,
    [MOVE_WIDE_GUARD] = DRAFT_ROLE_WIDE_GUARD,
    [MOVE_QUICK_GUARD] = DRAFT_ROLE_QUICK_GUARD,
    [MOVE_HEAL_PULSE] = DRAFT_ROLE_HEALING,
    [MOVE_LIFE_DEW] = DRAFT_ROLE_HEALING,
    [MOVE_POLLEN_PUFF] = DRAFT_ROLE_HEALING,
};

static const u32 sDraftHouseAbilityEnablers[] =
{
    [ABILITY_DROUGHT] = DRAFT_STYLE(SUN),
    [ABILITY_DRIZZLE] = DRAFT_STYLE(RAIN),
    [ABILITY_SNOW_WARNING] = DRAFT_STYLE(SNOW),
    [ABILITY_SNOW_BLOW] = DRAFT_STYLE(SNOW),
    [ABILITY_SAND_STREAM] = DRAFT_STYLE(SAND),
    [ABILITY_SAND_SPIT] = DRAFT_STYLE(SAND),
    [ABILITY_ELECTRIC_SURGE] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_PSYCHIC_SURGE] = DRAFT_STYLE(PSYCHIC_TERRAIN),
    [ABILITY_GRASSY_SURGE] = DRAFT_STYLE(GRASSY_TERRAIN),
    [ABILITY_MISTY_SURGE] = DRAFT_STYLE(MISTY_TERRAIN),
    [ABILITY_SHADOW_TAG] = DRAFT_STYLE(PERISH_TRAP),
    [ABILITY_ARENA_TRAP] = DRAFT_STYLE(PERISH_TRAP),
};

static const u32 sDraftHouseAbilityPayoffs[] =
{
    [ABILITY_CHLOROPHYLL] = DRAFT_STYLE(SUN),
    [ABILITY_SOLAR_POWER] = DRAFT_STYLE(SUN),
    [ABILITY_HARVEST] = DRAFT_STYLE(SUN),
    [ABILITY_PROTOSYNTHESIS] = DRAFT_STYLE(SUN),
    [ABILITY_SWIFT_SWIM] = DRAFT_STYLE(RAIN),
    [ABILITY_RAIN_DISH] = DRAFT_STYLE(RAIN),
    [ABILITY_DRY_SKIN] = DRAFT_STYLE(RAIN),
    [ABILITY_SLUSH_RUSH] = DRAFT_STYLE(SNOW),
    [ABILITY_ICE_BODY] = DRAFT_STYLE(SNOW),
    [ABILITY_SAND_RUSH] = DRAFT_STYLE(SAND),
    [ABILITY_SAND_FORCE] = DRAFT_STYLE(SAND),
    [ABILITY_QUARK_DRIVE] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_SURGE_SURFER] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_GRASS_PELT] = DRAFT_STYLE(GRASSY_TERRAIN),
    [ABILITY_WIND_RIDER] = DRAFT_STYLE(TAILWIND),
};

static const u32 sDraftHouseMoveEnablers[] =
{
    [MOVE_TRICK_ROOM] = DRAFT_STYLE(TRICK_ROOM),
    [MOVE_TAILWIND] = DRAFT_STYLE(TAILWIND),
    [MOVE_SUNNY_DAY] = DRAFT_STYLE(SUN),
    [MOVE_SUNBLOOM] = DRAFT_STYLE(SUN),
    [MOVE_STORM_SACRIFICE] = DRAFT_STYLE(RAIN) | DRAFT_STYLE(ELECTRIC_TERRAIN),
    [MOVE_RAIN_DANCE] = DRAFT_STYLE(RAIN),
    [MOVE_HAIL] = DRAFT_STYLE(SNOW),
    [MOVE_SNOWSCAPE] = DRAFT_STYLE(SNOW),
    [MOVE_CHILLY_RECEPTION] = DRAFT_STYLE(SNOW),
    [MOVE_SANDSTORM] = DRAFT_STYLE(SAND),
    [MOVE_ELECTRIC_TERRAIN] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [MOVE_PSYCHIC_TERRAIN] = DRAFT_STYLE(PSYCHIC_TERRAIN),
    [MOVE_GRASSY_TERRAIN] = DRAFT_STYLE(GRASSY_TERRAIN),
    [MOVE_MISTY_TERRAIN] = DRAFT_STYLE(MISTY_TERRAIN),
    [MOVE_REFLECT] = DRAFT_STYLE(SCREENS),
    [MOVE_LIGHT_SCREEN] = DRAFT_STYLE(SCREENS),
    [MOVE_AURORA_VEIL] = DRAFT_STYLE(SCREENS),
    [MOVE_MEAN_LOOK] = DRAFT_STYLE(PERISH_TRAP),
    [MOVE_BLOCK] = DRAFT_STYLE(PERISH_TRAP),
    [MOVE_FOLLOW_ME] = DRAFT_STYLE(SETUP),
    [MOVE_RAGE_POWDER] = DRAFT_STYLE(SETUP),
    [MOVE_FAKE_OUT] = DRAFT_STYLE(SETUP),
};

static const u32 sDraftHouseMovePayoffs[] =
{
    [MOVE_WEATHER_BALL] = DRAFT_WEATHER_STYLES,
    [MOVE_SOLAR_BEAM] = DRAFT_STYLE(SUN),
    [MOVE_SOLAR_BLADE] = DRAFT_STYLE(SUN),
    [MOVE_SUNBLOOM] = DRAFT_STYLE(SUN),
    [MOVE_THUNDER] = DRAFT_STYLE(RAIN),
    [MOVE_HURRICANE] = DRAFT_STYLE(RAIN),
    [MOVE_ELECTRO_SHOT] = DRAFT_STYLE(RAIN),
    [MOVE_BLIZZARD] = DRAFT_STYLE(SNOW),
    [MOVE_AURORA_VEIL] = DRAFT_STYLE(SNOW),
    [MOVE_SHORE_UP] = DRAFT_STYLE(SAND),
    [MOVE_DUST_DEVIL] = DRAFT_STYLE(SAND),
    [MOVE_HARSH_ZEPHYR] = DRAFT_STYLE(TAILWIND),
    [MOVE_EXPANDING_FORCE] = DRAFT_STYLE(PSYCHIC_TERRAIN),
    [MOVE_RISING_VOLTAGE] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [MOVE_GRASSY_GLIDE] = DRAFT_STYLE(GRASSY_TERRAIN),
    [MOVE_MISTY_EXPLOSION] = DRAFT_STYLE(MISTY_TERRAIN),
    [MOVE_PERISH_SONG] = DRAFT_STYLE(PERISH_TRAP),
    [MOVE_SWORDS_DANCE] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_NASTY_PLOT] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_DRAGON_DANCE] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_QUIVER_DANCE] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_BELLY_DRUM] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_SHELL_SMASH] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_CALM_MIND] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_BULK_UP] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_IRON_DEFENSE] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
    [MOVE_SHIFT_GEAR] = DRAFT_STYLE(SETUP) | DRAFT_STYLE(SCREENS),
};

static enum Type GetDraftHouseAttackType(u16 move, enum Ability ability)
{
    enum Type type = GetMoveType(move);
    if (ability == ABILITY_LIQUID_VOICE && IsSoundMove(move))
        return TYPE_WATER;
    if (type == TYPE_NORMAL)
    {
        switch (ability)
        {
        case ABILITY_AERILATE: return TYPE_FLYING;
        case ABILITY_PIXILATE: return TYPE_FAIRY;
        case ABILITY_REFRIGERATE: return TYPE_ICE;
        case ABILITY_GALVANIZE: return TYPE_ELECTRIC;
        default: break;
        }
    }
    return type;
}

static u32 GetDraftHouseAbilityImmunities(enum Ability ability)
{
    switch (ability)
    {
    case ABILITY_LEVITATE:
    case ABILITY_EARTH_EATER:
        return 1u << TYPE_GROUND;
    case ABILITY_DRY_SKIN:
    case ABILITY_STORM_DRAIN:
    case ABILITY_WATER_ABSORB:
        return 1u << TYPE_WATER;
    case ABILITY_FLASH_FIRE:
    case ABILITY_WELL_BAKED_BODY:
        return 1u << TYPE_FIRE;
    case ABILITY_LIGHTNING_ROD:
    case ABILITY_MOTOR_DRIVE:
    case ABILITY_VOLT_ABSORB:
        return 1u << TYPE_ELECTRIC;
    case ABILITY_SAP_SIPPER:
        return 1u << TYPE_GRASS;
    default:
        return 0;
    }
}

// These combinations have very few partners in the full catalog. Use
// the same traits for the live board, preview and ordinary team draws.
static u32 CoreEnabler(u16 species, enum Ability ability)
{
    if (ability == ABILITY_NEUTRALIZING_GAS)
        return GAS_SLOW_START_PAIR;
    if (species == SPECIES_DONDOZO)
        return DRAFT_STYLE(COMMANDER);
    return 0;
}

static u32 CorePayoff(u16 species, enum Ability ability)
{
    if (species == SPECIES_REGIGIGAS && ability == ABILITY_SLOW_START)
        return GAS_SLOW_START_PAIR;
    if (ability == ABILITY_COMMANDER && SpeciesToNationalPokedexNum(species) == SpeciesToNationalPokedexNum(SPECIES_TATSUGIRI))
        return DRAFT_STYLE(COMMANDER);
    return 0;
}

// An Origin set already stores the target species, but still needs its item.
static u16 GetFrontierItemForm(const struct TrainerMon *mon)
{
    if (mon->heldItem == ITEM_NONE)
        return SPECIES_NONE;
    for (const struct FormChange *change = GetSpeciesFormChanges(mon->species);
         change != NULL && change->method != FORM_CHANGE_TERMINATOR; change++)
    {
        if (change->param1 == mon->heldItem
         && (change->method == FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM
          || change->method == FORM_CHANGE_BATTLE_PRIMAL_REVERSION
          || change->method == FORM_CHANGE_BEGIN_BATTLE
          || change->method == FORM_CHANGE_ITEM_HOLD))
            return change->targetSpecies;
    }
    return SPECIES_NONE;
}

static struct DraftHouseMonProfile GetDraftHouseMonProfile(const struct TrainerMon *mon)
{
    u16 species = GetFrontierItemForm(mon);
    if (species == SPECIES_NONE)
        species = mon->species;
    enum Ability ability = mon->ability == ABILITY_NONE ? GetSpeciesAbility(mon->species, 0) : mon->ability;
    enum Ability battleAbility = species != mon->species ? GetSpeciesAbility(species, 0) : ability;
    enum Type type1 = GetSpeciesType(species, 0);
    enum Type type2 = GetSpeciesType(species, 1);
    u16 speed = GetSpeciesBaseSpeed(species) + 20 + (mon->ev == NULL ? 0 : mon->ev[5] / 8);
    speed = ModifyStatByNature(mon->nature, speed, STAT_SPEED);
    bool32 bulky = GetSpeciesBaseHP(species) + min(GetSpeciesBaseDefense(species), GetSpeciesBaseSpDefense(species)) >= 160;
    u32 attack = ModifyStatByNature(mon->nature, GetSpeciesBaseAttack(species) + 20 + (mon->ev == NULL ? 0 : mon->ev[1] / 8), STAT_ATK);
    u32 spAttack = ModifyStatByNature(mon->nature, GetSpeciesBaseSpAttack(species) + 20 + (mon->ev == NULL ? 0 : mon->ev[3] / 8), STAT_SPATK);
    if (battleAbility == ABILITY_HUGE_POWER || battleAbility == ABILITY_PURE_POWER)
        attack *= 2;
    if (mon->heldItem == ITEM_CHOICE_BAND)
        attack += attack / 2;
    if (mon->heldItem == ITEM_CHOICE_SPECS)
        spAttack += spAttack / 2;

    struct DraftHouseMonProfile profile = {0};
    profile.types = (1u << type1) | (1u << type2);
    if (ability < ARRAY_COUNT(sDraftHouseAbilityEnablers))
        profile.pairs.enablers |= sDraftHouseAbilityEnablers[ability];
    if (battleAbility < ARRAY_COUNT(sDraftHouseAbilityEnablers))
        profile.pairs.enablers |= sDraftHouseAbilityEnablers[battleAbility];
    if (battleAbility < ARRAY_COUNT(sDraftHouseAbilityPayoffs))
        profile.pairs.payoffs |= sDraftHouseAbilityPayoffs[battleAbility];
    profile.pairs.enablers |= CoreEnabler(species, battleAbility);
    profile.pairs.payoffs |= CorePayoff(mon->species, ability);
    if (ability == ABILITY_INTIMIDATE || battleAbility == ABILITY_INTIMIDATE)
        profile.roles |= DRAFT_ROLE_DAMAGE_CONTROL;

    u32 damagingMoves = 0;
    u32 attackingTypes = 0;
    u32 physicalPower = 0;
    u32 specialPower = 0;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = mon->moves[i];
        if (move == MOVE_NONE)
            continue;
        if (battleAbility == ABILITY_STORMDANCER && GetDraftHouseAttackType(move, battleAbility) == TYPE_FLYING)
            profile.pairs.enablers |= DRAFT_STYLE(RAIN);
        if (move < ARRAY_COUNT(sDraftHouseMoveEnablers))
            profile.pairs.enablers |= sDraftHouseMoveEnablers[move];
        if (move < ARRAY_COUNT(sDraftHouseMovePayoffs))
            profile.pairs.payoffs |= sDraftHouseMovePayoffs[move];
        if (move < ARRAY_COUNT(sDraftHouseMoveRoles))
            profile.roles |= sDraftHouseMoveRoles[move];
        enum BattleMoveEffects effect = GetMoveEffect(move);
        u32 power = GetMovePower(move);
        if (power >= 40 && move != MOVE_FAKE_OUT)
        {
            enum Type type = GetDraftHouseAttackType(move, battleAbility);
            enum DamageCategory category = GetMoveCategory(move);
            u32 target = GetMoveTarget(move);
            u32 attackingStat = category == DAMAGE_CATEGORY_SPECIAL ? spAttack : attack;
            if (effect == EFFECT_BODY_PRESS)
                attackingStat = ModifyStatByNature(mon->nature, GetSpeciesBaseDefense(species) + 20 + (mon->ev == NULL ? 0 : mon->ev[2] / 8), STAT_DEF);
            else if (effect == EFFECT_FOUL_PLAY)
                attackingStat = 120;
            u32 strength = power * attackingStat * ((type == type1 || type == type2) ? 3 : 2);
            if (category == DAMAGE_CATEGORY_PHYSICAL)
                physicalPower = max(physicalPower, strength);
            else if (category == DAMAGE_CATEGORY_SPECIAL)
                specialPower = max(specialPower, strength);
            if (strength >= 12000 && GetMovePriority(move) > 0)
                profile.roles |= DRAFT_ROLE_PRIORITY_ATTACKER;
            damagingMoves++;
            if (move != MOVE_WEATHER_BALL)
                attackingTypes |= 1u << type;
            if (target == MOVE_TARGET_BOTH || target == MOVE_TARGET_FOES_AND_ALLY || move == MOVE_EXPANDING_FORCE)
            {
                profile.pairs.payoffs |= DRAFT_STYLE(SPREAD_OFFENSE);
                if (target == MOVE_TARGET_FOES_AND_ALLY)
                    profile.pairs.allyHitTypes |= 1u << type;
                else if (move == MOVE_EXPANDING_FORCE)
                    profile.roles |= DRAFT_ROLE_PSYCHIC_SPREAD;
                else
                    profile.roles |= DRAFT_ROLE_FOE_ONLY_SPREAD;
            }
        }
        if (effect == EFFECT_RESTORE_HP || move == MOVE_STRENGTH_SAP || move == MOVE_TOXIC
         || move == MOVE_LEECH_SEED || move == MOVE_WILL_O_WISP)
            profile.pairs.payoffs |= DRAFT_STYLE(STALL);
    }

    if (physicalPower >= 12000 && physicalPower * 3 >= specialPower * 2)
        profile.roles |= DRAFT_ROLE_PHYSICAL;
    if (specialPower >= 12000 && specialPower * 3 >= physicalPower * 2)
        profile.roles |= DRAFT_ROLE_SPECIAL;
    if ((profile.roles & DRAFT_ATTACK_ROLES) && speed <= 90)
        profile.roles |= DRAFT_ROLE_SLOW_ATTACKER;
    if ((profile.roles & DRAFT_ATTACK_ROLES) && speed >= 120)
        profile.roles |= DRAFT_ROLE_FAST_ATTACKER;
    if (bulky || (profile.roles & (DRAFT_ROLE_DAMAGE_CONTROL | DRAFT_ROLE_HEALING)))
        profile.fits |= DRAFT_STYLE(PIVOT_BALANCE);

    if (damagingMoves != 0 && speed <= 90)
        profile.pairs.payoffs |= DRAFT_STYLE(TRICK_ROOM);
    if (damagingMoves >= 2 && speed >= 100 && speed <= 165)
        profile.fits |= DRAFT_STYLE(TAILWIND);
    if (damagingMoves >= 2 && speed >= 130)
        profile.fits |= DRAFT_STYLE(HYPER_OFFENSE);
    if (damagingMoves >= 2 && speed >= 145)
        profile.conflicts |= DRAFT_STYLE(TRICK_ROOM);
    if (bulky)
        profile.fits |= DRAFT_STYLE(STALL) | DRAFT_STYLE(PERISH_TRAP) | DRAFT_STYLE(BALANCE);
    if (bulky && damagingMoves >= 2)
        profile.pairs.payoffs |= DRAFT_STYLE(BULKY_OFFENSE);
    if (damagingMoves > 0 && damagingMoves < MAX_MON_MOVES)
        profile.fits |= DRAFT_STYLE(BALANCE);

    if (attackingTypes & (1u << TYPE_FIRE))
        profile.fits |= DRAFT_STYLE(SUN);
    if (attackingTypes & (1u << TYPE_WATER))
        profile.fits |= DRAFT_STYLE(RAIN);
    if (attackingTypes == (1u << TYPE_FIRE))
        profile.conflicts |= DRAFT_STYLE(RAIN);
    if (attackingTypes == (1u << TYPE_WATER))
        profile.conflicts |= DRAFT_STYLE(SUN);
    if (type1 == TYPE_ICE || type2 == TYPE_ICE)
        profile.fits |= DRAFT_STYLE(SNOW);
    if (type1 == TYPE_ROCK || type2 == TYPE_ROCK)
        profile.fits |= DRAFT_STYLE(SAND);

    bool32 grounded = type1 != TYPE_FLYING && type2 != TYPE_FLYING && battleAbility != ABILITY_LEVITATE
                   && mon->heldItem != ITEM_AIR_BALLOON;
    if (grounded)
    {
        if (attackingTypes & (1u << TYPE_GRASS))
            profile.fits |= DRAFT_STYLE(GRASSY_TERRAIN);
        if (attackingTypes & (1u << TYPE_PSYCHIC))
            profile.fits |= DRAFT_STYLE(PSYCHIC_TERRAIN);
        if (attackingTypes & (1u << TYPE_ELECTRIC))
            profile.fits |= DRAFT_STYLE(ELECTRIC_TERRAIN);
        if (bulky || type1 == TYPE_DRAGON || type2 == TYPE_DRAGON)
            profile.fits |= DRAFT_STYLE(MISTY_TERRAIN);
    }

    u32 immunities = GetDraftHouseAbilityImmunities(battleAbility);
    if (!grounded)
        immunities |= 1u << TYPE_GROUND;
    for (enum Type type = TYPE_NORMAL; type <= TYPE_FAIRY; type++)
    {
        if (type == TYPE_MYSTERY)
            continue;
        uq4_12_t modifier = GetTypeModifier(type, type1);
        if (type2 != type1)
            modifier = uq4_12_multiply(modifier, GetTypeModifier(type, type2));
        if (immunities & (1u << type))
            modifier = 0;
        if (modifier > UQ_4_12(1.0))
            profile.weaknesses |= 1u << type;
        else if (modifier < UQ_4_12(1.0))
            profile.resistances |= 1u << type;
        if (modifier == 0)
            profile.pairs.allySafeTypes |= 1u << type;

        for (u32 types = attackingTypes; types != 0; types &= types - 1)
        {
            if (GetTypeModifier(__builtin_ctz(types), type) > UQ_4_12(1.0))
            {
                profile.coverage |= 1u << type;
                break;
            }
        }
    }
    if (battleAbility == ABILITY_TELEPATHY)
        profile.pairs.allySafeTypes = ~0u;

    if (mon->tags & MON_POOL_TAG_LEAD)
        profile.roles |= DRAFT_ROLE_LEAD;
    if (mon->tags & MON_POOL_TAG_SUPPORT)
        profile.roles |= DRAFT_ROLE_SUPPORT;
    if (mon->tags & MON_POOL_TAG_WEATHER_SETTER)
        profile.fits |= profile.pairs.enablers & DRAFT_WEATHER_STYLES;
    if (mon->tags & MON_POOL_TAG_WEATHER_ABUSER)
        profile.fits |= profile.pairs.payoffs & DRAFT_WEATHER_STYLES;
    const u32 roleMask = (1u << (DRAFT_SYNERGY_FIRST + 1)) - 1;
    profile.roles = (profile.roles | (mon->draftRolesAdd & roleMask)) & ~mon->draftRolesRemove;
#define APPLY_SYNERGY(name, field, mask) \
    if (mon->draftRolesAdd & DRAFT_ROLE_##name) profile.field |= (mask); \
    if (mon->draftRolesRemove & DRAFT_ROLE_##name) profile.field &= ~(mask);
    FOREACH_DRAFT_SYNERGY(APPLY_SYNERGY)
#undef APPLY_SYNERGY
    if (profile.roles & DRAFT_ROLE_PIVOT)
        profile.pairs.enablers |= DRAFT_STYLE(PIVOT_BALANCE);
    if ((profile.pairs.enablers & DRAFT_SPEED_STYLES))
        profile.roles |= DRAFT_ROLE_SPEED_CONTROL;
    if ((profile.roles & (DRAFT_ROLE_FAKE_OUT | DRAFT_ROLE_SETUP_DENIAL)))
        profile.roles |= DRAFT_ROLE_DISRUPTION;
    if ((profile.roles & (DRAFT_ROLE_WIDE_GUARD | DRAFT_ROLE_QUICK_GUARD)))
        profile.roles |= DRAFT_ROLE_PROTECTION;
    profile.roles &= ~mon->draftRolesRemove;
    return profile;
}

// Use the draft evaluator's roles and pairings for the Dome announcer.
// A setter on its own isn't evidence of a weather or terrain strategy.
void DescribeFrontierTeam(const struct TrainerMon *mons, u32 size, const u8 **report)
{
    u32 setters = 0, payoffs = 0, fits = 0, roles = 0;
    u32 physical = 0, special = 0, pivots = 0, fast = 0, slow = 0, spread = 0;
    bool32 screens = FALSE, perish = FALSE;
    for (u32 i = 0; i < size; i++)
    {
        if (!mons[i].species || mons[i].species >= NUM_SPECIES)
            continue;
        struct DraftHouseMonProfile mon = GetDraftHouseMonProfile(&mons[i]);
        setters |= mon.pairs.enablers;
        payoffs |= mon.pairs.payoffs;
        fits |= mon.fits;
        roles |= mon.roles;
        physical += !!(mon.roles & DRAFT_ROLE_PHYSICAL);
        special += !!(mon.roles & DRAFT_ROLE_SPECIAL);
        fast += !!(mon.roles & DRAFT_ROLE_FAST_ATTACKER);
        slow += !!(mon.roles & DRAFT_ROLE_SLOW_ATTACKER);
        pivots += !!(mon.roles & DRAFT_ROLE_PIVOT);
        spread += !!(mon.roles & DRAFT_ROLE_FOE_ONLY_SPREAD);
        for (u32 j = 0; j < MAX_MON_MOVES; j++)
        {
            u16 move = mons[i].moves[j];
            screens |= move == MOVE_REFLECT || move == MOVE_LIGHT_SCREEN || move == MOVE_AURORA_VEIL;
            perish |= move == MOVE_PERISH_SONG;
        }
    }

    u32 paired = setters & (payoffs | fits);
    if (setters & payoffs & DRAFT_STYLE(COMMANDER))
    {
        static const u8 sWatchForTheCommanderDuo[] = _("Watch for the Commander duo!");
        report[0] = sWatchForTheCommanderDuo;
    }
    else if (perish && (setters & DRAFT_STYLE(PERISH_TRAP)))
    {
        static const u8 sTheyTrapFoesForPerishSong[] = _("They trap foes for Perish Song!");
        report[0] = sTheyTrapFoesForPerishSong;
    }
    else if (paired & DRAFT_STYLE(RAIN))
    {
        static const u8 sRainPowersTheirOffense[] = _("Rain powers their offense!");
        report[0] = sRainPowersTheirOffense;
    }
    else if (paired & DRAFT_STYLE(SUN))
    {
        static const u8 sTheyTurnUpTheHeatIn[] = _("They turn up the heat in sun!");
        report[0] = sTheyTurnUpTheHeatIn;
    }
    else if (paired & DRAFT_STYLE(SAND))
    {
        static const u8 sTheyThriveInASandstorm[] = _("They thrive in a sandstorm!");
        report[0] = sTheyThriveInASandstorm;
    }
    else if (paired & DRAFT_STYLE(SNOW))
    {
        static const u8 sSnowPutsThemInControl[] = _("Snow puts them in control!");
        report[0] = sSnowPutsThemInControl;
    }
    else if (paired & DRAFT_STYLE(PSYCHIC_TERRAIN))
    {
        static const u8 sTheyExploitPsychicTerrain[] = _("They exploit Psychic Terrain!");
        report[0] = sTheyExploitPsychicTerrain;
    }
    else if (paired & DRAFT_STYLE(ELECTRIC_TERRAIN))
    {
        static const u8 sElectricTerrainFuelsTheAttack[] = _("Electric Terrain fuels the attack!");
        report[0] = sElectricTerrainFuelsTheAttack;
    }
    else if (paired & DRAFT_STYLE(GRASSY_TERRAIN))
    {
        static const u8 sTheyLeanOnGrassyTerrain[] = _("They lean on Grassy Terrain!");
        report[0] = sTheyLeanOnGrassyTerrain;
    }
    else if (pivots >= 2)
    {
        static const u8 sExpectFrequentSwitches[] = _("Expect frequent switches!");
        report[0] = sExpectFrequentSwitches;
    }
    else if (spread >= 2)
    {
        static const u8 sTheyTargetBothFoesAtOnce[] = _("They target both foes at once!");
        report[0] = sTheyTargetBothFoesAtOnce;
    }
    else if (physical > special)
    {
        static const u8 sPhysicalAttackersLeadTheWay[] = _("Physical attackers lead the way!");
        report[0] = sPhysicalAttackersLeadTheWay;
    }
    else if (special > physical)
    {
        static const u8 sSpecialAttackersTakeTheLead[] = _("Special attackers take the lead!");
        report[0] = sSpecialAttackersTakeTheLead;
    }
    else
    {
        static const u8 sTheyMixBothKindsOfAttack[] = _("They mix both kinds of attack!");
        report[0] = sTheyMixBothKindsOfAttack;
    }

    if ((setters & DRAFT_SPEED_STYLES) == DRAFT_SPEED_STYLES)
    {
        static const u8 sTailwindOrTrickRoomBoth[] = _("Tailwind or Trick Room? Both!");
        report[1] = sTailwindOrTrickRoomBoth;
    }
    else if (setters & DRAFT_STYLE(TRICK_ROOM))
    {
        static const u8 sTrickRoomFlipsTheTurnOrder[] = _("Trick Room flips the turn order!");
        report[1] = sTrickRoomFlipsTheTurnOrder;
    }
    else if (setters & DRAFT_STYLE(TAILWIND))
    {
        static const u8 sTailwindGivesThemTheJump[] = _("Tailwind gives them the jump!");
        report[1] = sTailwindGivesThemTheJump;
    }
    else if (roles & DRAFT_ROLE_SPEED_CONTROL)
    {
        static const u8 sTheyCanChangeThePace[] = _("They can change the pace!");
        report[1] = sTheyCanChangeThePace;
    }
    else if (roles & DRAFT_ROLE_PRIORITY_ATTACKER)
    {
        static const u8 sPriorityMovesCanStrikeFirst[] = _("Priority moves can strike first!");
        report[1] = sPriorityMovesCanStrikeFirst;
    }
    else if (fast > slow)
    {
        static const u8 sTheirFastAttackersSetThePace[] = _("Their fast attackers set the pace!");
        report[1] = sTheirFastAttackersSetThePace;
    }
    else if (slow > fast)
    {
        static const u8 sLookOutForSlowHeavyHitters[] = _("Look out for slow heavy hitters!");
        report[1] = sLookOutForSlowHeavyHitters;
    }
    else
    {
        static const u8 sNoClearEdgeInSpeed[] = _("No clear edge in Speed!");
        report[1] = sNoClearEdgeInSpeed;
    }

    if (roles & DRAFT_ROLE_REDIRECTION)
    {
        static const u8 sTheyDrawFireFromAllies[] = _("They draw fire from allies!");
        report[2] = sTheyDrawFireFromAllies;
    }
    else if (roles & DRAFT_ROLE_FAKE_OUT)
    {
        static const u8 sWatchForFakeOutOnEntry[] = _("Watch for Fake Out on entry!");
        report[2] = sWatchForFakeOutOnEntry;
    }
    else if (roles & DRAFT_ROLE_WIDE_GUARD)
    {
        static const u8 sWideGuardCanStopSpreadHits[] = _("Wide Guard can stop spread hits!");
        report[2] = sWideGuardCanStopSpreadHits;
    }
    else if (screens)
    {
        static const u8 sScreensCanBluntYourAttack[] = _("Screens can blunt your attack!");
        report[2] = sScreensCanBluntYourAttack;
    }
    else if (roles & DRAFT_ROLE_SETUP_DENIAL)
    {
        static const u8 sTheyCanShutDownSetup[] = _("They can shut down setup!");
        report[2] = sTheyCanShutDownSetup;
    }
    else if (roles & DRAFT_ROLE_HEALING)
    {
        static const u8 sHealingKeepsThemInPlay[] = _("Healing keeps them in play!");
        report[2] = sHealingKeepsThemInPlay;
    }
    else if (roles & DRAFT_ROLE_DAMAGE_CONTROL)
    {
        static const u8 sTheyCanWeakenYourAttacks[] = _("They can weaken your attacks!");
        report[2] = sTheyCanWeakenYourAttacks;
    }
    else if (spread && spread < 2)
    {
        static const u8 sASpreadMoveThreatensBoth[] = _("A spread move threatens both!");
        report[2] = sASpreadMoveThreatensBoth;
    }
    else if (pivots == 1)
    {
        static const u8 sAPivotCanChangeTheMatchup[] = _("A pivot can change the matchup!");
        report[2] = sAPivotCanChangeTheMatchup;
    }
    else if (roles & DRAFT_ROLE_DISRUPTION)
    {
        static const u8 sTheyHaveTricksToDisruptPlay[] = _("They have tricks to disrupt play!");
        report[2] = sTheyHaveTricksToDisruptPlay;
    }
    else
    {
        static const u8 sExpectADirectAttack[] = _("Expect a direct attack!");
        report[2] = sExpectADirectAttack;
    }
}

// Compare disjoint groups. A single set with both tags cannot be its own partner.
static u32 GetDraftHousePairedStyles(const struct DraftHouseMonProfile *a, const struct DraftHouseMonProfile *b)
{
    u32 payoffsA = a->pairs.payoffs | (a->fits & DRAFT_STYLE(TAILWIND));
    u32 payoffsB = b->pairs.payoffs | (b->fits & DRAFT_STYLE(TAILWIND));
    u32 paired = (a->pairs.enablers & payoffsB) | (b->pairs.enablers & payoffsA);
    if ((a->pairs.allyHitTypes & b->pairs.allySafeTypes) || (b->pairs.allyHitTypes & a->pairs.allySafeTypes)
     || ((a->roles & DRAFT_ROLE_PSYCHIC_SPREAD) && (b->pairs.enablers & DRAFT_STYLE(PSYCHIC_TERRAIN)))
     || ((b->roles & DRAFT_ROLE_PSYCHIC_SPREAD) && (a->pairs.enablers & DRAFT_STYLE(PSYCHIC_TERRAIN))))
        paired |= DRAFT_STYLE(SPREAD_OFFENSE);
    return paired;
}

static void AddDraftHouseTeammate(struct DraftHouseTeamProfile *team, const struct DraftHouseMonProfile *mon)
{
    struct DraftHouseMonProfile *combined = &team->combined;
    team->pairedStyles |= GetDraftHousePairedStyles(combined, mon);
    team->sharedTypes |= combined->types & mon->types;
    team->sharedWeaknesses |= combined->weaknesses & mon->weaknesses;
    team->repeatedRoles |= combined->roles & mon->roles;
    team->count++;
    combined->pairs.enablers |= mon->pairs.enablers;
    combined->pairs.payoffs |= mon->pairs.payoffs;
    combined->pairs.allyHitTypes |= mon->pairs.allyHitTypes;
    combined->pairs.allySafeTypes |= mon->pairs.allySafeTypes;
    combined->fits |= mon->fits;
    combined->conflicts |= mon->conflicts;
    combined->weaknesses |= mon->weaknesses;
    combined->resistances |= mon->resistances;
    combined->types |= mon->types;
    combined->coverage |= mon->coverage;
    combined->roles |= mon->roles;
}

static s32 ScoreDraftHouseMon(s32 points, const struct DraftHouseMonProfile *mon,
                             const struct DraftHouseTeamProfile *team, struct DraftHousePairOptions available,
                             const enum FrontierTeamPreference *preferences)
{
    const struct DraftHouseMonProfile *roster = &team->combined;
    const struct DraftHousePairOptions *pick = &mon->pairs;
    const struct DraftHousePairOptions *partners = &roster->pairs;
    if (team->count == DRAFT_HOUSE_ROSTER_CAPACITY - 1)
        available = (struct DraftHousePairOptions){0};

    u32 pairs = (partners->enablers & pick->payoffs) | (pick->enablers & partners->payoffs);
    u32 potentialPairs = (available.enablers & pick->payoffs) | (pick->enablers & available.payoffs);
    bool32 safeSpreadPartner = (pick->allyHitTypes & partners->allySafeTypes) != 0;
    bool32 spreadPair = safeSpreadPartner || (partners->allyHitTypes & pick->allySafeTypes);
    bool32 potentialSpreadPair = (pick->allyHitTypes & available.allySafeTypes) || (available.allyHitTypes & pick->allySafeTypes);
    u32 reachableEnablers = partners->enablers | pick->enablers | available.enablers;
    bool32 usableSpread = (mon->roles & DRAFT_ROLE_FOE_ONLY_SPREAD) || safeSpreadPartner
                       || (pick->allyHitTypes & available.allySafeTypes)
                       || ((mon->roles & DRAFT_ROLE_PSYCHIC_SPREAD) && (reachableEnablers & DRAFT_STYLE(PSYCHIC_TERRAIN)));
    bool32 tailroom = FALSE;
    u32 preferredStyles = 0;

    for (u32 i = 0; i < FRONTIER_TRAINER_MAX_PREFERENCES && preferences[i] != FRONTIER_TEAM_NONE; i++)
    {
        u32 style = 1u << preferences[i];
        preferredStyles |= style;
        if (style == DRAFT_STYLE(TAILROOM))
        {
            tailroom = TRUE;
            preferredStyles |= DRAFT_SPEED_STYLES;
            u32 missingSpeedControl = pick->enablers & DRAFT_SPEED_STYLES & ~partners->enablers;
            u32 missingPace = mon->roles & DRAFT_PACE_ROLES & ~roster->roles;
            if (missingSpeedControl)
                points += 26 >> i;
            if (((missingPace & DRAFT_ROLE_SLOW_ATTACKER) && (reachableEnablers & DRAFT_STYLE(TRICK_ROOM)))
             || ((missingPace & DRAFT_ROLE_FAST_ATTACKER) && (reachableEnablers & DRAFT_STYLE(TAILWIND))))
                points += 14 >> i;
            continue;
        }
        if (style == DRAFT_STYLE(COMMANDER) && !(pairs & style))
        {
            if (potentialPairs & style)
                points += 12 >> i;
            continue;
        }
        if (style == DRAFT_STYLE(SPREAD_OFFENSE) && !usableSpread)
        {
            if (pick->payoffs & style)
                points += 6 >> i;
            continue;
        }
        if (pick->enablers & style)
            points += 32 >> i;
        else if (pick->payoffs & style)
            points += 18 >> i;
        else if (mon->fits & style)
            points += 8 >> i;
    }

    // A secondary role (e.g. Tailwind) should not reward replacing the
    // trainer's preferred weather or terrain with a conflicting field.
    u32 primary = 1u << preferences[0];
    if ((primary & DRAFT_WEATHER_STYLES) && (pick->enablers & DRAFT_WEATHER_STYLES & ~primary))
        points -= 12;
    if ((primary & DRAFT_TERRAIN_STYLES) && (pick->enablers & DRAFT_TERRAIN_STYLES & ~primary))
        points -= 12;

    u32 sharedSetters = partners->enablers & pick->enablers;
    u32 differentSetters = partners->enablers & ~pick->enablers;
    u32 competingFields = 0;
    if ((pick->enablers & DRAFT_WEATHER_STYLES) && (differentSetters & DRAFT_WEATHER_STYLES))
    {
        points -= 12;
        competingFields |= DRAFT_WEATHER_STYLES & ~sharedSetters;
    }
    if ((pick->enablers & DRAFT_TERRAIN_STYLES) && (differentSetters & DRAFT_TERRAIN_STYLES))
    {
        points -= 12;
        competingFields |= DRAFT_TERRAIN_STYLES & ~sharedSetters;
    }
    if (sharedSetters & (DRAFT_WEATHER_STYLES | DRAFT_TERRAIN_STYLES | DRAFT_SPEED_STYLES | DRAFT_STYLE(PIVOT_BALANCE)))
        points -= 8;
    u32 conflicts = (partners->enablers & mon->conflicts) | (pick->enablers & roster->conflicts);
    if (tailroom && (reachableEnablers & DRAFT_STYLE(TAILWIND)))
        conflicts &= ~DRAFT_STYLE(TRICK_ROOM);
    points -= 8 * __builtin_popcount(conflicts);

    pairs &= ~competingFields;
    u32 otherFits = ((partners->enablers & mon->fits) | (pick->enablers & roster->fits)) & ~(pairs | competingFields);
    potentialPairs &= preferredStyles & ~(pairs | competingFields);
    points += 18 * min(__builtin_popcount(pairs), 2);
    points += 5 * min(__builtin_popcount(otherFits), 2);
    points += 4 * min(__builtin_popcount(potentialPairs), 2);
    if (pairs & (DRAFT_STYLE(COMMANDER) | GAS_SLOW_START_PAIR))
        points += 28;
    else if (pick->payoffs & (DRAFT_STYLE(COMMANDER) | GAS_SLOW_START_PAIR) & ~available.enablers)
        points -= 24;
    if (spreadPair)
        points += 10;
    else if (potentialSpreadPair)
        points += 3;

    if (team->count == 0 && (mon->roles & DRAFT_ROLE_LEAD))
        points += 6;
    if (team->count != 0)
    {
        u32 uncoveredWeaknesses = roster->weaknesses & ~roster->resistances;
        bool32 weatherTeam = ((1u << preferences[0]) & DRAFT_WEATHER_STYLES)
                          || (team->pairedStyles & DRAFT_WEATHER_STYLES);
        points += 3 * __builtin_popcount(mon->resistances & uncoveredWeaknesses);
        points += __builtin_popcount(mon->weaknesses & roster->resistances);
        points -= 3 * __builtin_popcount(mon->weaknesses & uncoveredWeaknesses);
        points -= 2 * __builtin_popcount(mon->weaknesses & team->sharedWeaknesses & uncoveredWeaknesses);
        points += (weatherTeam ? 1 : 2) * min(__builtin_popcount(mon->coverage & ~roster->coverage), 4);
        if (!weatherTeam)
            points -= 4 * __builtin_popcount(mon->types & team->sharedTypes);

        u32 newRoles = mon->roles & ~roster->roles;
        u32 secondDamageSource = mon->roles & roster->roles & ~team->repeatedRoles & DRAFT_ATTACK_ROLES;
        points += (team->count >= 3 ? 9 : 5) * __builtin_popcount(newRoles & DRAFT_ATTACK_ROLES);
        points += 3 * __builtin_popcount(secondDamageSource);
        points += 3 * min(__builtin_popcount(newRoles & DRAFT_SUPPORT_ROLES), 3);
        if (newRoles & DRAFT_ROLE_SPEED_CONTROL)
            points += 7;
        if (newRoles & DRAFT_ROLE_PRIORITY_ATTACKER)
            points += 4;
        if (roster->roles & DRAFT_ROLE_SPEED_CONTROL)
            points += 2 * __builtin_popcount(newRoles & DRAFT_PACE_ROLES);
        if (team->count >= 3 && pick->allyHitTypes && !usableSpread)
            points -= 5;
    }
    return points;
}

static void AddDraftHouseAvailableTraits(u32 *present, u32 *repeated, u32 traits)
{
    *repeated |= *present & traits;
    *present |= traits;
}

static void AddDraftHouseAvailablePartner(struct DraftHousePairOptions *present, struct DraftHousePairOptions *repeated,
                                         const struct DraftHousePairOptions *partner)
{
    AddDraftHouseAvailableTraits(&present->enablers, &repeated->enablers, partner->enablers);
    AddDraftHouseAvailableTraits(&present->payoffs, &repeated->payoffs, partner->payoffs);
    AddDraftHouseAvailableTraits(&present->allyHitTypes, &repeated->allyHitTypes, partner->allyHitTypes);
    AddDraftHouseAvailableTraits(&present->allySafeTypes, &repeated->allySafeTypes, partner->allySafeTypes);
}

// Aggregate the remaining board once per turn. No state survives a rival's pick.
struct DraftHouseBoard
{
    struct DraftHouseMonProfile pool;
    struct DraftHousePairOptions repeated;
    u32 pairedStyles;
};

static void AddDraftHouseOption(struct DraftHouseBoard *board, const struct DraftHouseMonProfile *mon)
{
    board->pairedStyles |= GetDraftHousePairedStyles(&board->pool, mon);
    AddDraftHouseAvailablePartner(&board->pool.pairs, &board->repeated, &mon->pairs);
    board->pool.fits |= mon->fits;
    board->pool.roles |= mon->roles;
}

static void GetDraftHousePreferences(const struct DraftHouseTeamProfile *team, const struct DraftHouseBoard *board,
                                    u32 slotsLeft, const enum FrontierTeamPreference *authored,
                                    enum FrontierTeamPreference *effective)
{
    const struct DraftHouseMonProfile *pool = &board->pool;
    u32 supported = team->pairedStyles | GetDraftHousePairedStyles(&team->combined, pool);
    if (slotsLeft >= 2)
        supported |= board->pairedStyles;

    // Generic fits (e.g. a Fire attack) are useful after sun is online,
    // but cannot justify drafting for weather in place of a real payoff.
    supported |= (pool->fits | pool->pairs.enablers | pool->pairs.payoffs)
               & ~(DRAFT_PAIR_STYLES | DRAFT_STYLE(SPREAD_OFFENSE));
    if (pool->roles & DRAFT_ROLE_FOE_ONLY_SPREAD)
        supported |= DRAFT_STYLE(SPREAD_OFFENSE);

    u32 count = 0;
    u32 used = 0;
    for (u32 i = 0; i < FRONTIER_TRAINER_MAX_PREFERENCES && authored[i] != FRONTIER_TEAM_NONE; i++)
    {
        enum FrontierTeamPreference style = authored[i];
        if (style == FRONTIER_TEAM_TAILROOM)
        {
            u32 speed = supported & DRAFT_SPEED_STYLES;
            if (speed == DRAFT_SPEED_STYLES && (slotsLeft >= 2 || (team->pairedStyles & DRAFT_SPEED_STYLES)))
                supported |= DRAFT_STYLE(TAILROOM);
            else if (speed)
                style = (speed & DRAFT_STYLE(TRICK_ROOM)) ? FRONTIER_TEAM_TRICK_ROOM : FRONTIER_TEAM_TAILWIND;
        }
        u32 bit = 1u << style;
        if ((supported & bit) && !(used & bit))
        {
            effective[count++] = style;
            used |= bit;
        }
    }
    while (count < FRONTIER_TRAINER_MAX_PREFERENCES)
        effective[count++] = FRONTIER_TEAM_NONE;
}

static s32 ScoreDraftHouseOption(s32 points, const struct DraftHouseMonProfile *mon,
                                const struct DraftHouseTeamProfile *team, const struct DraftHouseBoard *board,
                                u32 slotsLeft, const enum FrontierTeamPreference *preferences, bool32 drafting)
{
    struct DraftHousePairOptions available = {0};
    if (slotsLeft >= 2)
    {
        // Subtract this candidate, keeping any traits another unclaimed set shares.
        const struct DraftHousePairOptions *pool = &board->pool.pairs;
        available.enablers = pool->enablers & (~mon->pairs.enablers | board->repeated.enablers);
        available.payoffs = pool->payoffs & (~mon->pairs.payoffs | board->repeated.payoffs);
        available.allyHitTypes = pool->allyHitTypes & (~mon->pairs.allyHitTypes | board->repeated.allyHitTypes);
        available.allySafeTypes = pool->allySafeTypes & (~mon->pairs.allySafeTypes | board->repeated.allySafeTypes);
    }

    if (drafting)
    {
        u32 completes = GetDraftHousePairedStyles(&team->combined, mon) & ~team->pairedStyles;
        if (preferences[0] == FRONTIER_TEAM_NONE)
        {
            // With no workable authored plan, follow a real opening on this
            // board. Completed pairs already score more than speculative ones.
            if ((mon->pairs.enablers & available.payoffs) || (mon->pairs.payoffs & available.enablers))
                points += 8;
        }
        else if (completes & (1u << preferences[0]))
        {
            // Secure a missing partner before drafting redundant setters.
            points += 14;
        }
    }
    return ScoreDraftHouseMon(points, mon, team, available, preferences);
}

#if TESTING
u32 DraftHouseTestPick(const struct TrainerMon *roster, u32 count, const struct TrainerMon *options, u32 size,
                       u32 slotsLeft, u32 primary, u32 secondary)
{
    const enum FrontierTeamPreference authored[FRONTIER_TRAINER_MAX_PREFERENCES] = {primary, secondary};
    enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES];
    struct DraftHouseTeamProfile team = {0};
    struct DraftHouseBoard board = {0};
    for (u32 i = 0; i < count; i++)
    {
        struct DraftHouseMonProfile mon = GetDraftHouseMonProfile(&roster[i]);
        AddDraftHouseTeammate(&team, &mon);
    }
    for (u32 i = 0; i < size; i++)
    {
        struct DraftHouseMonProfile mon = GetDraftHouseMonProfile(&options[i]);
        AddDraftHouseOption(&board, &mon);
    }
    GetDraftHousePreferences(&team, &board, slotsLeft, authored, preferences);
    u32 best = 0;
    s32 bestScore = 0;
    for (u32 i = 0; i < size; i++)
    {
        struct DraftHouseMonProfile mon = GetDraftHouseMonProfile(&options[i]);
        s32 score = ScoreDraftHouseOption(options[i].draftPoints, &mon, &team, &board, slotsLeft, preferences, TRUE);
        if (i == 0 || score > bestScore)
        {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

s32 DraftHouseTestScoreMon(s32 points, const struct TrainerMon *mon, const struct TrainerMon *teammate,
                           const struct TrainerMon *availablePartner, u32 preference)
{
    const enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES] = {preference};
    struct DraftHouseMonProfile profile = GetDraftHouseMonProfile(mon);
    struct DraftHouseTeamProfile team = {0};
    struct DraftHousePairOptions available = {0};
    if (teammate != NULL)
    {
        struct DraftHouseMonProfile partner = GetDraftHouseMonProfile(teammate);
        AddDraftHouseTeammate(&team, &partner);
    }
    if (availablePartner != NULL)
        available = GetDraftHouseMonProfile(availablePartner).pairs;
    return ScoreDraftHouseMon(points, &profile, &team, available, preferences);
}
#endif

// Type identity is a preference. It never bypasses restrictions, rental
// availability, item/species clauses or the Palace's current board.
static s32 SpecialtyBonus(u32 specialty, const struct DraftHouseMonProfile *mon)
{
    return mon->types & specialty ? 42 : 0;
}

static u32 GetDraftHouseCpuPick(void)
{
    u32 activeSlot = GetActiveDraftHouseSlot();
    const struct FrontierTrainer *trainer = GetDraftHouseCpuTrainer(activeSlot);
    struct DraftHouseTeamProfile team = {0};
    struct DraftHouseBoard board = {0};
    enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES];

    for (u32 round = 0; round < sDraftHouse->pickCount / DRAFT_HOUSE_ORDER_SLOTS; round++)
    {
        u32 index = round * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(round, activeSlot);
        AddDraftHouseTeammate(&team, &sDraftHouse->boardProfiles[sDraftHouse->picks[index].slotId]);
    }
    for (u32 slot = 0; slot < DRAFT_HOUSE_BOARD_CAPACITY; slot++)
    {
        if (!IsDraftHouseSlotPicked(slot))
            AddDraftHouseOption(&board, &sDraftHouse->boardProfiles[slot]);
    }

    u32 slotsLeft = DRAFT_HOUSE_ROSTER_CAPACITY - team.count;
    GetDraftHousePreferences(&team, &board, slotsLeft, trainer->preferences, preferences);
    u32 bestSlot = DRAFT_HOUSE_BOARD_CAPACITY;
    s32 bestPoints = 0;
    // Ties favor the first slot in the shuffled board order, including negative scores.
    for (u32 slot = 0; slot < DRAFT_HOUSE_BOARD_CAPACITY; slot++)
    {
        if (IsDraftHouseSlotPicked(slot))
            continue;
        const struct DraftHouseMonProfile *profile = &sDraftHouse->boardProfiles[slot];
        s32 points = ScoreDraftHouseOption(gCustomBattleFrontierMons[sDraftHouse->boardMons[slot]].draftPoints,
                                          profile, &team, &board, slotsLeft, preferences, TRUE);
        points += SpecialtyBonus(trainer->specialty, profile);
        if (bestSlot == DRAFT_HOUSE_BOARD_CAPACITY || points > bestPoints)
        {
            bestSlot = slot;
            bestPoints = points;
        }
    }
    return bestSlot;
}

static void RunDraftHouseCpuTurn(void)
{
    // Evaluate the board on the first waiting frame, before a possible page redraw.
    if (sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_WAITING && sDraftHouse->cpuPickSlot == DRAFT_HOUSE_BOARD_CAPACITY)
        sDraftHouse->cpuPickSlot = GetDraftHouseCpuPick();

    if (sDraftHouse->cpuFrames > 0 && --sDraftHouse->cpuFrames > 0)
        return;

    if (sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_SHOWING_PICK)
    {
        AdvanceDraftHouseTurn();
        return;
    }

    if (sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_HOVERING)
    {
        PickDraftHouseMon();
        return;
    }

    u32 slotId = sDraftHouse->cpuPickSlot;
    if (slotId == DRAFT_HOUSE_BOARD_CAPACITY)
        return;

    u32 page = slotId / DRAFT_HOUSE_MONS_PER_PAGE;
    u32 slot = slotId % DRAFT_HOUSE_MONS_PER_PAGE;
    if (page == sDraftHouse->page)
    {
        SetDraftHouseCursorSlot(slot);
    }
    else
    {
        sDraftHouse->cursorSlot = slot;
        ChangeDraftHousePage(page);
    }
    sDraftHouse->cpuPhase = DRAFT_HOUSE_CPU_HOVERING;
    sDraftHouse->cpuFrames = DRAFT_HOUSE_CPU_HOVER_FRAMES;
}

static void PrintDraftHousePageNumber(void)
{
    const u8 *label = sDraftHousePageLabels[sDraftHouse->page];

    FillWindowPixelBuffer(DRAFT_HOUSE_WINDOW_PAGE, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    AddTextPrinterParameterized3(DRAFT_HOUSE_WINDOW_PAGE, FONT_SMALL, 6, 3, sDraftHousePageTextColors, TEXT_SKIP_DRAW, label);
    CopyWindowToVram(DRAFT_HOUSE_WINDOW_PAGE, COPYWIN_FULL);
}

static void OpenDraftHouseActionMenu(void)
{
    bool32 roster = IsDraftHouseRosterFocused();
    u8 window = roster ? DRAFT_HOUSE_WINDOW_ROSTER_MENU : DRAFT_HOUSE_WINDOW_MENU;
    const struct MenuAction *actions = roster ? sDraftHouseRosterActions : sDraftHouseActions;
    u32 actionCount = roster ? ARRAY_COUNT(sDraftHouseRosterActions) : ARRAY_COUNT(sDraftHouseActions);
    if (!roster)
    {
        u32 column = sDraftHouse->cursorSlot % DRAFT_HOUSE_GRID_COLUMNS;
        SetWindowAttribute(window, WINDOW_TILEMAP_LEFT, column < DRAFT_HOUSE_GRID_COLUMNS / 2 ? 17 : 3);
    }
    DrawStdFrameWithCustomTileAndPalette(window, FALSE, DRAFT_HOUSE_OVERLAY_TILE_START, DRAFT_HOUSE_MENU_FRAME_PALETTE);
    PrintMenuTable(window, actionCount, actions);
    InitMenuInUpperLeftCornerNormal(window, actionCount, 0);
    CopyBgTilemapBufferToVram(2);

    // At equal priority OBJ is drawn over BG2. Move it behind the menu frame.
    for (u32 slot = 0; slot < DRAFT_HOUSE_MONS_PER_PAGE; slot++)
        gSprites[sDraftHouse->iconSpriteIds[slot]].oam.priority = 1;
    gSprites[sDraftHouse->cursorSpriteId].oam.priority = 1;
    sDraftHouse->menuOpen = TRUE;
    PlaySE(SE_SELECT);
}

static void CloseDraftHouseActionMenu(void)
{
    u8 windowId = IsDraftHouseRosterFocused() ? DRAFT_HOUSE_WINDOW_ROSTER_MENU : DRAFT_HOUSE_WINDOW_MENU;
    const struct WindowTemplate *window = &gWindows[windowId].window;
    FillBgTilemapBufferRect(window->bg, DRAFT_HOUSE_PAGE_TEXT_TILE_START,
                           window->tilemapLeft - 1, window->tilemapTop - 1,
                           window->width + 2, window->height + 2, DRAFT_HOUSE_PAGE_TEXT_PALETTE);
    CopyBgTilemapBufferToVram(window->bg);
    for (u32 slot = 0; slot < DRAFT_HOUSE_MONS_PER_PAGE; slot++)
        gSprites[sDraftHouse->iconSpriteIds[slot]].oam.priority = 0;
    gSprites[sDraftHouse->cursorSpriteId].oam.priority = 0;
    sDraftHouse->menuOpen = FALSE;
}

static void HandleDraftHouseActionMenu(void)
{
    s8 action = Menu_ProcessInputNoWrap();
    if (action == MENU_NOTHING_CHOSEN)
        return;

    CloseDraftHouseActionMenu();
    if (action == DRAFT_HOUSE_ACTION_SUMMARY)
    {
        if (!IsDraftHouseRosterFocused())
        {
            GenerateDraftHouseMon(&sDraftHouse->summaryMons[0], GetDraftHouseSlotId(sDraftHouse->cursorSlot), sDraftHouse->playerDraftSlot);
        }
        else if (sDraftHouse->viewedDraftSlot != sDraftHouse->playerDraftSlot)
        {
            u32 count = GetViewedDraftHouseMonCount();
            for (u32 row = 0; row < count; row++)
                GenerateDraftHouseMon(&sDraftHouse->summaryMons[row], GetViewedDraftHousePick(row)->slotId, sDraftHouse->viewedDraftSlot);
        }
        sDraftHouse->transition = DRAFT_HOUSE_OPEN_SUMMARY;
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    }
    else if (action == DRAFT_HOUSE_ACTION_PICK && !IsDraftHouseRosterFocused())
    {
        PickDraftHouseMon();
    }
}

static void CB2_ReturnToDraftHouseFromRosterSummary(void)
{
    sDraftHouse->rosterRow = gLastViewedMonIndex;
    CB2_InitDraftHouse();
}

static void CloseDraftHouseDisplay(void)
{
    // Keep the backdrop black until the next screen is ready to fade in.
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    TransferPlttBuffer();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetVBlankHBlankCallbacksToNull();
    DestroyDraftHouseIcons();
    for (u32 row = 0; row < DRAFT_HOUSE_ROSTER_CAPACITY; row++)
        DestroySprite(&gSprites[sDraftHouse->rosterSpriteIds[row]]);
    DestroySpriteAndFreeResources(&gSprites[sDraftHouse->cursorSpriteId]);
    FreeAllSpritePalettes();
    FreeAllWindowBuffers();
}

static void StartDraftHouseGauntlet(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    memset(gauntlet, 0, sizeof(*gauntlet));
    memcpy(gauntlet->draftParty, sDraftHouse->draftParty, sizeof(gauntlet->draftParty));
    memcpy(gauntlet->cpuTrainers, sDraftHouse->cpuTrainers, sizeof(gauntlet->cpuTrainers));
    // Keep only the picks in draft order. The original slot seeds the same
    // Pokémon that appeared in the draft summary, even on the last page.
    for (u32 i = 0; i < DRAFT_HOUSE_TOTAL_PICKS; i++)
    {
        u32 slot = sDraftHouse->picks[i].slotId;
        gauntlet->pickedSets[i] = sDraftHouse->boardMons[slot];
        gauntlet->pickedSlots[i] = slot;
    }
    for (u32 i = 0; i < DRAFT_HOUSE_ORDER_SLOTS; i++)
        gauntlet->entrants[i] = i;
    gauntlet->roundSize = DRAFT_HOUSE_ORDER_SLOTS;
    gauntlet->brainStatus = sDraftHouse->brainStatus;
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_PALACE].stage = 0;
    gauntlet->playerPosition = gauntlet->playerSlot = sDraftHouse->playerDraftSlot;
    gauntlet->previousOpponentGfx = VarGet(VAR_OBJ_GFX_ID_F);
    gauntlet->lobbyX = gSaveBlock1Ptr->pos.x;

    CloseDraftHouseDisplay();
    Free(sDraftHouse);
    sDraftHouse = NULL;
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

struct Pokemon *GetPalaceDraftParty(void)
{
    return sDraftHouseGauntlet.draftParty;
}

bool16 IsDraftHouseGauntletActive(void)
{
    return sDraftHouseGauntlet.roundSize > 1;
}

static u32 GetDraftHouseOpponentSlot(void)
{
    return sDraftHouseGauntlet.entrants[sDraftHouseGauntlet.playerPosition ^ 1];
}

static u16 DraftHouseOpponentId(void)
{
    u32 slot = GetDraftHouseOpponentSlot();
    if (sDraftHouseGauntlet.brainStatus && slot == SpenserSlot(sDraftHouseGauntlet.playerSlot))
        return TRAINER_FRONTIER_BRAIN;
    return sDraftHouseGauntlet.cpuTrainers[slot - (slot > sDraftHouseGauntlet.playerSlot)];
}

const struct Trainer *GetDraftHouseOpponent(void)
{
    if (!IsDraftHouseGauntletActive())
        return &gTrainers[GetTrainerDifficultyLevel(TRAINER_NONE)][TRAINER_NONE];
    u16 id = DraftHouseOpponentId();
    return id == TRAINER_FRONTIER_BRAIN ? GetSpenser() : GetFrontierOpponent(id);
}

STATIC_ASSERT(FRONTIER_TRAINER_NPC_GRETEL + 1 == FRONTIER_TRAINERS_COUNT, OriginalFrontierTrainerIds);
STATIC_ASSERT(FRONTIER_TRAINER_GUEST_ANABEL + NUM_FRONTIER_FACILITIES == FRONTIER_TRAINER_COUNT, FrontierGuestIds);
// Preserve existing saves, including the seven Gold visitors. New entries
// start after record mixing, apprentices and the e-Reader trainer.
#define FIRST_VISITOR FRONTIER_TRAINER_JOHTO_ARCHER
#define VISITOR_ID_BASE (TRAINER_EREADER + 1)
#define GOLD_ID_BASE (FIRST_VISITOR + BATTLE_TOWER_RECORD_COUNT)
// Both rivals have stable IDs, but a save has just one story rival.
#define RIVAL_SLOT FRONTIER_TRAINER_HOENN_MAY
#define REGULAR_DRAW_COUNT (FRONTIER_TRAINER_GUEST_ANABEL - 1)
STATIC_ASSERT(GOLD_ID_BASE + NUM_FRONTIER_FACILITIES <= TRAINER_RECORD_MIXING_APPRENTICE, GoldTrainerIdsFit);
STATIC_ASSERT(VISITOR_ID_BASE + FRONTIER_TRAINER_GUEST_ANABEL - FIRST_VISITOR <= MAX_TRAINERS_COUNT, VisitorIdsFit);
STATIC_ASSERT(RIVAL_SLOT + 1 == FRONTIER_TRAINER_HOENN_BRENDAN, RivalsShareOneSlot);

u32 GetFrontierTrainerProfileId(u32 trainerId)
{
    if (trainerId < FRONTIER_TRAINERS_COUNT)
        return trainerId;
    if (trainerId >= TRAINER_RECORD_MIXING_FRIEND + BATTLE_TOWER_RECORD_COUNT && trainerId < GOLD_ID_BASE)
        return trainerId - BATTLE_TOWER_RECORD_COUNT;
    if (trainerId >= GOLD_ID_BASE && trainerId < GOLD_ID_BASE + NUM_FRONTIER_FACILITIES)
        return FRONTIER_TRAINER_GUEST_ANABEL + trainerId - GOLD_ID_BASE;
    if (trainerId >= VISITOR_ID_BASE && trainerId - VISITOR_ID_BASE < FRONTIER_TRAINER_GUEST_ANABEL - FIRST_VISITOR)
        return FIRST_VISITOR + trainerId - VISITOR_ID_BASE;
    return FRONTIER_TRAINER_COUNT;
}

const struct FrontierDialogue *GetFrontierDialogue(u32 trainerId)
{
    u32 profile = GetFrontierTrainerProfileId(trainerId);
    return profile < FRONTIER_TRAINER_COUNT ? gFrontierTrainers[profile].dialogue : NULL;
}

u16 GetFrontierGuestId(u32 guest)
{
    return GOLD_ID_BASE + guest;
}

bool32 IsFrontierTrainerId(u32 trainerId)
{
    return GetFrontierTrainerProfileId(trainerId) != FRONTIER_TRAINER_COUNT;
}

const struct Trainer *GetFrontierOpponent(u32 trainerId)
{
    u32 profile = GetFrontierTrainerProfileId(trainerId);
    return profile < FRONTIER_TRAINER_COUNT ? &gFrontierTrainers[profile].trainer : NULL;
}

// Visiting Brains are ordinary opponents, never TRAINER_FRONTIER_BRAIN.
// That special ID is reserved for the host's milestone battle.
static bool32 CanVisitFrontier(u32 host, u32 guest)
{
    return host != guest && FlagGet(FLAG_SYS_TOWER_GOLD + 2 * guest);
}

u32 GetFrontierOpponentCount(u32 facility)
{
    u32 count = REGULAR_DRAW_COUNT;
    for (u32 guest = 0; guest < NUM_FRONTIER_FACILITIES; guest++)
        count += CanVisitFrontier(facility, guest);
    return count;
}

u16 GetFrontierOpponentId(u32 facility, u32 index)
{
    if (index < FRONTIER_TRAINERS_COUNT)
        return index;
    if (index < FIRST_VISITOR)
        return index + BATTLE_TOWER_RECORD_COUNT;
    if (index < REGULAR_DRAW_COUNT)
    {
        if (index > RIVAL_SLOT || (index == RIVAL_SLOT && gSaveBlock2Ptr->playerGender == FEMALE))
            index++;
        return VISITOR_ID_BASE + index - FIRST_VISITOR;
    }
    index -= REGULAR_DRAW_COUNT;
    for (u32 guest = 0; guest < NUM_FRONTIER_FACILITIES; guest++)
        if (CanVisitFrontier(facility, guest) && index-- == 0)
            return GetFrontierGuestId(guest);
    return TRAINER_NONE;
}

u16 DrawFrontierOpponent(u32 facility, const u16 *previous, u32 count)
{
    // Draw without replacement. The caller supplies earlier draws from this
    // same pool, so even a repeated random roll always makes progress.
    u32 total = GetFrontierOpponentCount(facility);
    if (count >= total)
        return TRAINER_NONE;
    u32 last = total - count - 1;
    u32 rank = facility == FRONTIER_FACILITY_PALACE
             ? RandomUniform(RNG_DRAFT_HOUSE_TRAINER, 0, last)
             : RandomUniform(RNG_NONE, 0, last);
    if (count == 0)
        return GetFrontierOpponentId(facility, rank);
    for (u32 index = 0; index < total; index++)
    {
        u16 id = GetFrontierOpponentId(facility, index);
        u32 i = 0;
        while (i < count && previous[i] != id)
            i++;
        if (i == count && rank-- == 0)
            return id;
    }
    return TRAINER_NONE;
}

// Score a small random shortlist, so repeated battles against a trainer vary.
// Picks are set IDs, preserving authored tags even for different sets of one species.
// Count weather-dependent abilities separately from moves that simply get
// stronger in a field. Protosynthesis can also activate via Booster Energy.
static u32 WeatherBenefit(const struct TrainerMon *mon)
{
    if (mon->ability == ABILITY_PROTOSYNTHESIS || mon->ability >= ARRAY_COUNT(sDraftHouseAbilityPayoffs))
        return 0;
    return sDraftHouseAbilityPayoffs[mon->ability] & DRAFT_WEATHER_STYLES;
}

static s32 FrontierOpponentTarget(u32 facility, u32 mode)
{
    s32 target = FrontierPointTarget(facility, GetFacilityWinStreakForMode(facility, mode));
    if (facility == FRONTIER_FACILITY_PIKE && IsHardPikeBattle())
        target += 6;
    return target;
}

static u16 ChooseSetByPreferences(const enum FrontierTeamPreference *preferences, u32 specialty, const u16 *picks, u32 count, const u16 *sample, u32 size, s32 target)
{
    struct DraftHouseTeamProfile team = {0};
    struct DraftHousePairOptions available = {0};
    s32 bestScore = 0;
    u16 best = 0;

    // Outside the live draft, use a soft team strength target. Every legal
    // set is eligible, even if its rating exceeds the target.
    s32 remaining = target * (count + 1);
    u32 weatherBenefits = 0;

    for (u32 i = 0; i < count; i++)
    {
        struct DraftHouseMonProfile partner = GetDraftHouseMonProfile(&gCustomBattleFrontierMons[picks[i]]);
        remaining -= gCustomBattleFrontierMons[picks[i]].draftPoints;
        weatherBenefits |= WeatherBenefit(&gCustomBattleFrontierMons[picks[i]]);
        AddDraftHouseTeammate(&team, &partner);
    }
    remaining = max(1, min(48, remaining));
    bool32 bestConflicts = TRUE;
    u32 fields = team.combined.pairs.enablers | (1u << preferences[0]);
    for (u32 i = 0; i < size; i++)
    {
        struct DraftHouseMonProfile mon = GetDraftHouseMonProfile(&gCustomBattleFrontierMons[sample[i]]);
        s32 price = gCustomBattleFrontierMons[sample[i]].draftPoints;
        s32 score = ScoreDraftHouseMon(0, &mon, &team, available, preferences);
        score += SpecialtyBonus(specialty, &mon);
        // Give a specialist a stronger reason to take their first matching
        // pick. Subsequent slots can more freely cover shared weaknesses.
        if (!(team.combined.types & specialty) && (mon.types & specialty))
            score += 24;
        // Keep a competing weather or terrain setter as a fallback only.
        u32 adds = mon.pairs.enablers & ~fields;
        bool32 conflicts = ((fields & DRAFT_WEATHER_STYLES) && (adds & DRAFT_WEATHER_STYLES))
                        || ((fields & DRAFT_TERRAIN_STYLES) && (adds & DRAFT_TERRAIN_STYLES));
        // A preferred weather isn't an actual setter. Don't double up on
        // dependent abilities without a way to start their weather.
        u32 weather = team.combined.pairs.enablers | mon.pairs.enablers;
        if (WeatherBenefit(&gCustomBattleFrontierMons[sample[i]]) & weatherBenefits & ~weather)
            conflicts = TRUE;
        score -= 2 * abs(price - remaining);
        if (i == 0 || (bestConflicts && !conflicts) || (bestConflicts == conflicts && score > bestScore))
        {
            bestConflicts = conflicts;
            best = sample[i];
            bestScore = score;
        }
    }
    return best;
}

u16 ChooseFrontierSetFromSample(u32 profileId, const u16 *picks, u32 count, const u16 *sample, u32 size)
{
    s32 target = FrontierOpponentTarget(VarGet(VAR_FRONTIER_FACILITY), VarGet(VAR_FRONTIER_BATTLE_MODE));
    return ChooseSetByPreferences(gFrontierTrainers[profileId].preferences, gFrontierTrainers[profileId].specialty, picks, count, sample, size, target);
}

// Retain the authored set IDs through preview. Species alone is ambiguous
// because several sets for the same Pokémon can have different draft tags.
// Store the two opponents first, then the optional Tower partner.
static EWRAM_DATA u16 sPreviewSetIds[PARTY_SIZE + MULTI_PARTY_SIZE] = {0};

void SetFrontierPreviewSet(u32 slot, u16 setId)
{
    sPreviewSetIds[slot] = setId;
}

static struct DraftHouseMonProfile GetPreviewProfile(const struct BXPYAiPartyData *data, u32 slot)
{
    struct Pokemon *mon = &BXPY_GetParty(data->trainer)[slot];
    struct TrainerMon current = {0};
    u8 evs[NUM_STATS];
    if (data->profile < FRONTIER_TRAINER_COUNT)
    {
        u32 offset = data->trainer == B_TRAINER_PARTNER ? PARTY_SIZE
                   : data->trainer == B_TRAINER_OPPONENT_B ? MULTI_PARTY_SIZE : 0;
        u32 index = offset + slot;
        const struct TrainerMon *set = &gCustomBattleFrontierMons[sPreviewSetIds[index]];
        if (index >= PARTY_SIZE || !GrandCasinoHasRule(CASINO_RULE_SWAP | CASINO_RULE_SHUFFLE_ITEMS))
            return GetDraftHouseMonProfile(set);
        if (!GrandCasinoOpponentSlotSwapped(index))
        {
            current = *set;
            current.heldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
            return GetDraftHouseMonProfile(&current);
        }
    }

    // Story trainers, Brains and swapped Casino slots have no authored set ID.
    current.species = GetMonData(mon, MON_DATA_SPECIES);
    current.ability = GetMonAbility(mon);
    current.nature = GetNature(mon);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        current.moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
    const u8 fields[NUM_STATS] = {MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV, MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV, MON_DATA_SPEED_EV};
    for (u32 i = 0; i < NUM_STATS; i++)
        evs[i] = GetMonData(mon, fields[i]);
    current.ev = evs;
    current.heldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
    return GetDraftHouseMonProfile(&current);
}

struct PreviewTeam
{
    const struct BXPYAiPartyData *data;
    struct DraftHouseMonProfile candidates[PARTY_SIZE];
    struct DraftHouseTeamProfile team;
    u32 chosen;
    u8 *order;
};

static void InitPreviewTeam(struct PreviewTeam *preview, const struct BXPYAiPartyData *data, u8 *order)
{
    preview->data = data;
    preview->order = order;
    memset(order, PARTY_SIZE, PARTY_SIZE);
    for (u32 i = 0; i < data->size; i++)
        preview->candidates[i] = GetPreviewProfile(data, i);
}

// Re-evaluate the remaining board and the trainer's plan after each pick.
static u32 GetPreviewOptions(const struct PreviewTeam *preview, struct BXPYOption *options)
{
    const struct BXPYAiPartyData *data = preview->data;
    struct DraftHouseBoard board = {0};
    u32 left = data->count - preview->team.count;
    u32 count = 0;
    for (u32 i = 0; i < data->size; i++)
    {
        if (preview->chosen & (1u << i))
            continue;
        options[count++] = (struct BXPYOption){.score = data->scores[i], .first = i};
        AddDraftHouseOption(&board, &preview->candidates[i]);
    }
    if (data->profile >= FRONTIER_TRAINER_COUNT)
        return count;

    enum FrontierTeamPreference effective[FRONTIER_TRAINER_MAX_PREFERENCES];
    const enum FrontierTeamPreference *preferences = gFrontierTrainers[data->profile].preferences;
    bool32 drafting = (gBattleTypeFlags & BATTLE_TYPE_DRAFT_HOUSE) != 0;
    if (drafting)
    {
        GetDraftHousePreferences(&preview->team, &board, left, preferences, effective);
        preferences = effective;
    }
    for (u32 i = 0; i < count; i++)
    {
        const struct DraftHouseMonProfile *mon = &preview->candidates[options[i].first];
        options[i].score = ScoreDraftHouseOption(options[i].score, mon, &preview->team, &board, left, preferences, drafting);
    }
    return count;
}

static void PickPreviewMon(struct PreviewTeam *preview, u32 slot)
{
    preview->chosen |= 1u << slot;
    preview->order[preview->team.count] = slot;
    AddDraftHouseTeammate(&preview->team, &preview->candidates[slot]);
}

static s32 PartnerScore(const struct DraftHouseMonProfile *first, const struct DraftHouseMonProfile *second)
{
    static const enum FrontierTeamPreference neutral[] = {FRONTIER_TEAM_NONE};
    struct DraftHouseTeamProfile team = {0};
    AddDraftHouseTeammate(&team, first);
    return ScoreDraftHouseMon(0, second, &team, (struct DraftHousePairOptions){0}, neutral);
}

static void PickPreviewLeads(struct PreviewTeam *a, struct PreviewTeam *b)
{
    struct BXPYOption left[PARTY_SIZE], right[PARTY_SIZE];
    struct BXPYOption pairs[PARTY_SIZE * (PARTY_SIZE - 1) / 2];
    u32 count = 0;
    u32 n = GetPreviewOptions(a, left);
    u32 m = a == b ? n : GetPreviewOptions(b, right);

    // One trainer has at most 15 unordered pairs. Two trainers have at
    // most 3 x 3, with one lead from each. Never read the player's picks.
    for (u32 i = 0; i < n; i++)
    {
        for (u32 j = a == b ? i + 1 : 0; j < m; j++)
        {
            const struct DraftHouseMonProfile *x = &a->candidates[i];
            const struct DraftHouseMonProfile *y = &b->candidates[j];
            s32 first = left[i].score;
            s32 second = a == b ? left[j].score : right[j].score;
            // Both leads enter together. Average directional coverage bonuses
            // and count the pair's weather, terrain and spread synergy once.
            s32 score = first + second + (PartnerScore(x, y) + PartnerScore(y, x)) / 2;
            bool32 reverse = a == b && second > first;
            pairs[count++] = (struct BXPYOption){score, reverse ? j : i, reverse ? i : j};
        }
    }
    struct BXPYOption leads = BXPY_ChooseOption(pairs, count, a->data->brain || b->data->brain);
    PickPreviewMon(a, leads.first);
    PickPreviewMon(b, leads.second);
}

static void FinishPreviewTeam(struct PreviewTeam *preview)
{
    while (preview->team.count < preview->data->count)
    {
        struct BXPYOption options[PARTY_SIZE];
        u32 count = GetPreviewOptions(preview, options);
        PickPreviewMon(preview, BXPY_ChooseOption(options, count, preview->data->brain).first);
    }
}

void BXPY_ChooseParty(const struct BXPYAiPartyData *a, u8 *orderA, const struct BXPYAiPartyData *b, u8 *orderB)
{
    struct PreviewTeam first = {0}, second = {0};
    InitPreviewTeam(&first, a, orderA);
    if (b && b->count)
    {
        InitPreviewTeam(&second, b, orderB);
        if (a->count)
            PickPreviewLeads(&first, &second);
        FinishPreviewTeam(&second);
    }
    else if ((gBattleTypeFlags & BATTLE_TYPE_DOUBLE) && a->trainer != B_TRAINER_PARTNER && a->count >= 2)
    {
        PickPreviewLeads(&first, &first);
    }
    FinishPreviewTeam(&first);
}

static bool32 IsFrontierSetUnique(u32 id, const u16 *picks, u32 count)
{
    const struct TrainerMon *candidate = &gCustomBattleFrontierMons[id];
    u16 dexNum = SpeciesToNationalPokedexNum(candidate->species);

    for (u32 i = 0; i < count; i++)
    {
        const struct TrainerMon *other = &gCustomBattleFrontierMons[picks[i]];
        if (dexNum == SpeciesToNationalPokedexNum(other->species)
            || (candidate->heldItem != ITEM_NONE && candidate->heldItem == other->heldItem))
            return FALSE;
    }
    return TRUE;
}

static bool32 IsFactoryOpponentSetAvailable(u32 id)
{
    u16 dexNum = SpeciesToNationalPokedexNum(gCustomBattleFrontierMons[id].species);
    if (dexNum == SpeciesToNationalPokedexNum(SPECIES_UNOWN))
        return FALSE;
    // All six offers matter before registration. Only four snapshots
    // represent the actual team after the first match.
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 count = frontier->curChallengeBattleNum ? FACTORY_TEAM_SIZE : ARRAY_COUNT(frontier->rentalMons);
    for (u32 i = 0; i < count; i++)
    {
        u16 rental = frontier->rentalMons[i].monId;
        if (rental < NUM_CUSTOM_FRONTIER_MONS && dexNum == SpeciesToNationalPokedexNum(gCustomBattleFrontierMons[rental].species))
            return FALSE;
    }
    return TRUE;
}

u16 ChooseFactoryRentalSet(u32 mode, const u16 *offers, u32 count, u32 target)
{
    u32 best = 0, distance = UINT32_MAX;
    u32 start = RandomUniform(RNG_NONE, 0, NUM_CUSTOM_FRONTIER_MONS - 1);
    for (u32 i = 0; i < NUM_CUSTOM_FRONTIER_MONS; i++)
    {
        u32 id = (start + 137 * i) % NUM_CUSTOM_FRONTIER_MONS;
        const struct TrainerMon *mon = &gCustomBattleFrontierMons[id];
        if (mon->species == SPECIES_UNOWN || !IsSpeciesEnabled(mon->species)
            || !FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, mode, mon->species)
            || !IsFrontierSetUnique(id, offers, count))
            continue;
        u32 delta = abs((s32)mon->draftPoints - (s32)target);
        if (delta < distance)
        {
            best = id;
            distance = delta;
        }
        // High-price nonlegendary rentals are sparse. Search the pool for
        // a close fit before falling back to the nearest legal offer.
        if (distance <= 4)
            break;
    }
    return best;
}

u16 ChooseFrontierSetWithLimit(u32 trainerId, const u16 *picks, u32 count, u32 limit)
{
    return ChooseFrontierSetForMode(VarGet(VAR_FRONTIER_FACILITY), VarGet(VAR_FRONTIER_BATTLE_MODE), trainerId, picks, count, limit);
}

static bool32 IsOpponentSetAvailable(u32 facility, u32 id)
{
    if (facility == FRONTIER_FACILITY_FACTORY)
        return IsFactoryOpponentSetAvailable(id);
    return facility != FRONTIER_FACILITY_PYRAMID || CanUsePyramidFloorSet(&gCustomBattleFrontierMons[id]);
}

bool32 CanUsePyramidFloorSet(const struct TrainerMon *mon)
{
    // Floor trainers fight without items. Skip sets built around an item
    // transformation or a move that would always fail without one.
    if (GetFrontierItemForm(mon) != SPECIES_NONE)
        return FALSE;
    switch (GetItemHoldEffect(mon->heldItem))
    {
    case HOLD_EFFECT_MEGA_STONE:
    case HOLD_EFFECT_Z_CRYSTAL:
    case HOLD_EFFECT_OGERPON_MASK:
    case HOLD_EFFECT_PLATE:
    case HOLD_EFFECT_MEMORY:
    case HOLD_EFFECT_DRIVE:
        return FALSE;
    default:
        break;
    }

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        switch (mon->moves[i])
        {
        case MOVE_TRICK:
        case MOVE_SWITCHEROO:
        case MOVE_BESTOW:
        case MOVE_RECYCLE:
        case MOVE_FLING:
        case MOVE_NATURAL_GIFT:
        case MOVE_STUFF_CHEEKS:
            return FALSE;
        }
    }
    return TRUE;
}

static bool32 IsExcludedPartnerSpecies(u16 species, const u16 *excluded, u32 n)
{
    if (n == 0)
        return FALSE;
    u16 dex = SpeciesToNationalPokedexNum(species);
    for (u32 i = 0; i < n; i++)
        if (excluded[i] == dex)
            return TRUE;
    return FALSE;
}

static u16 ChooseFacilitySet(u32 facility, u32 mode, u32 trainerId, const u16 *picks, u32 count, u32 limit,
                             const u16 *excluded, u32 excludedCount)
{
    u16 sample[FRONTIER_CANDIDATE_COUNT];
    u32 profile = GetFrontierTrainerProfileId(trainerId);
    s32 target = FrontierOpponentTarget(facility, mode);
    if (profile == FRONTIER_TRAINER_COUNT)
        profile = FRONTIER_TRAINER_EXPERT_M;

    // Fill the permitted restricted slots first. Score legal candidates
    // with the same trainer preferences and synergy tags as the draft.
    u32 restricted = 0;
    u32 enablers = 0, payoffs = 0, teamTypes = 0;
    for (u32 i = 0; i < count; i++)
    {
        const struct TrainerMon *member = &gCustomBattleFrontierMons[picks[i]];
        restricted += FrontierIsRestricted(member->species);
        teamTypes |= (1u << GetSpeciesType(member->species, 0)) | (1u << GetSpeciesType(member->species, 1));
        enablers |= CoreEnabler(member->species, member->ability);
        payoffs |= CorePayoff(member->species, member->ability);
    }
    bool32 wantRestricted = restricted < limit;
    u32 size = 0;
    u32 specialty = gFrontierTrainers[profile].specialty;
    bool32 needsSpecialty = specialty && !(specialty & teamTypes) && !wantRestricted;
    u32 start = RandomUniform(RNG_NONE, 0, NUM_CUSTOM_FRONTIER_MONS - 1);
    // Reserve one shortlist entry for a missing partner if a legal one
    // exists. It must still win the normal score comparison. In particular,
    // Noland cannot borrow a set from the player's rentals.
    if (!wantRestricted && enablers != payoffs)
    {
        for (u32 i = 0; i < NUM_CUSTOM_FRONTIER_MONS; i++)
        {
            u32 id = (start + i) % NUM_CUSTOM_FRONTIER_MONS;
            const struct TrainerMon *mon = &gCustomBattleFrontierMons[id];
            if (!(CoreEnabler(mon->species, mon->ability) & payoffs & ~enablers)
             && !(CorePayoff(mon->species, mon->ability) & enablers & ~payoffs))
                continue;
            if (FrontierSpeciesAllowed(facility, mode, mon->species) && IsSpeciesEnabled(mon->species)
                && !FrontierIsRestricted(mon->species) && IsFrontierSetUnique(id, picks, count)
                && !IsExcludedPartnerSpecies(mon->species, excluded, excludedCount)
                && IsOpponentSetAvailable(facility, id))
            {
                sample[size++] = id;
                break;
            }
        }
    }
    for (u32 i = 0; i < NUM_CUSTOM_FRONTIER_MONS && size < ARRAY_COUNT(sample); i++)
    {
        u32 id = (start + i * 137) % NUM_CUSTOM_FRONTIER_MONS;
        // Sample broadly even when eligible sets are adjacent in the file.
        if (i < 32 && facility != FRONTIER_FACILITY_FACTORY)
            id = RandomUniform(RNG_NONE, 0, NUM_CUSTOM_FRONTIER_MONS - 1);
        // Prefer the current point band. Widen it for sparse legal pools
        // (notably restricted picks), then score team fit and remaining points.
        if (i < 64 && abs((s32)gCustomBattleFrontierMons[id].draftPoints - target) > 12)
            continue;
        u16 species = gCustomBattleFrontierMons[id].species;
        if (!FrontierSpeciesAllowed(facility, mode, species) || !IsSpeciesEnabled(species)
            || FrontierIsRestricted(species) != wantRestricted
            || IsExcludedPartnerSpecies(species, excluded, excludedCount))
            continue;
        // A generated team cannot count on a later slot being available.
        // Draft the independent partner first (Dondozo or Neutralizing Gas).
        if (CorePayoff(species, gCustomBattleFrontierMons[id].ability) & ~enablers)
            continue;
        // If the point band was too narrow to find even one match, try
        // another 32 sets outside the band before opening up to coverage.
        u32 search = needsSpecialty ? (size ? 48 : 96) : 16;
        if (specialty && i < search
            && !(specialty & ((1u << GetSpeciesType(species, 0)) | (1u << GetSpeciesType(species, 1)))))
            continue;
        // Filter before scoring so repeated random rolls can't trap the rental picker.
        if (!IsFrontierSetUnique(id, picks, count) || !IsOpponentSetAvailable(facility, id))
            continue;
        sample[size++] = id;
    }
    if (size == 0 && wantRestricted)
        return ChooseFacilitySet(facility, mode, trainerId, picks, count, 0, excluded, excludedCount);
    if (trainerId == TRAINER_FRONTIER_BRAIN && facility == FRONTIER_FACILITY_FACTORY)
        return ChooseSetByPreferences(GetFrontierBrainPreferences(facility, mode, IsGoldFrontierBrain()), 0, picks, count, sample, size, target);
    return ChooseSetByPreferences(gFrontierTrainers[profile].preferences, specialty, picks, count, sample, size, target);
}

u16 ChooseFrontierSetForMode(u32 facility, u32 mode, u32 trainerId, const u16 *picks, u32 count, u32 limit)
{
    return ChooseFacilitySet(facility, mode, trainerId, picks, count, limit, NULL, 0);
}

u16 ChooseFrontierPartnerSet(u32 trainerId, const u16 *picks, u32 count, const u16 *excluded, u32 excludedCount)
{
    u32 mode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    u32 tower = FRONTIER_FACILITY_TOWER;
    return ChooseFacilitySet(tower, mode, trainerId, picks, count, FrontierRestrictedLimit(tower, mode), excluded, excludedCount);
}

u16 ChooseFrontierTrainerSet(u32 trainerId, const u16 *picks, u32 count)
{
    u32 facility = VarGet(VAR_FRONTIER_FACILITY);
    u32 mode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    u32 limit = FrontierRestrictedLimit(facility, mode);
    // The attendant previews the next regular opponent BEFORE offering a
    // swap. Keep every previous opponent available to rent, even after rest.
    // Noland builds his party after the swap, when the team is already final.
    if (facility == FRONTIER_FACILITY_FACTORY && trainerId != TRAINER_FRONTIER_BRAIN
        && gSaveBlock2Ptr->frontier.curChallengeBattleNum)
    {
        u16 excluded[FACTORY_TEAM_SIZE];
        u32 n = 0;
        for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
        {
            u16 id = gSaveBlock2Ptr->frontier.trainerIds[FACTORY_SET_INDEX(i)];
            if (id < NUM_CUSTOM_FRONTIER_MONS)
                excluded[n++] = SpeciesToNationalPokedexNum(gCustomBattleFrontierMons[id].species);
        }
        return ChooseFacilitySet(facility, mode, trainerId, picks, count, limit, excluded, n);
    }
    return ChooseFrontierSetForMode(facility, mode, trainerId, picks, count, limit);
}

const struct TrainerMon *GetFrontierFacilitySets(u32 *count)
{
    *count = NUM_CUSTOM_FRONTIER_MONS;
    return gCustomBattleFrontierMons;
}

const struct Trainer *GetFrontierFacilityTrainer(u32 index)
{
    return &gFrontierTrainers[index].trainer;
}

u32 GetFrontierFacilityTrainerCount(void)
{
    return FRONTIER_TRAINER_COUNT;
}

bool32 StorePalaceRest(struct FrontierRest *rest)
{
    const struct DraftHouseGauntlet *g = &sDraftHouseGauntlet;
    if (!IsDraftHouseGauntletActive() || g->partyReplaced || g->score.player || g->score.opponent)
        return FALSE;

    rest->previousOpponentGfx = g->previousOpponentGfx;
    rest->brainStatus = g->brainStatus;
    rest->palace.roundSize = g->roundSize;
    rest->palace.playerPosition = g->playerPosition;
    rest->palace.playerSlot = g->playerSlot;
    rest->palace.lobbyX = g->lobbyX;
    memcpy(rest->palace.pickedSets, g->pickedSets, sizeof(g->pickedSets));
    memcpy(rest->palace.pickedSlots, g->pickedSlots, sizeof(g->pickedSlots));
    memcpy(rest->palace.cpuTrainers, g->cpuTrainers, sizeof(g->cpuTrainers));
    memcpy(rest->palace.entrants, g->entrants, sizeof(g->entrants));
    return TRUE;
}

bool32 ValidPalaceRest(const struct FrontierRest *rest, u32 stage, u32 mode)
{
    const typeof(rest->palace) *p = &rest->palace;
    if (mode > FRONTIER_MODE_DOUBLES || p->lobbyX != (mode == FRONTIER_MODE_DOUBLES ? 19 : 5)
     || (stage != 1 && stage != 2) || p->roundSize != (DRAFT_HOUSE_ORDER_SLOTS >> stage)
     || p->playerSlot >= DRAFT_HOUSE_ORDER_SLOTS || p->playerPosition != (p->playerSlot >> stage)
     || p->entrants[p->playerPosition] != p->playerSlot)
        return FALSE;

    // Each winner must come from its original branch, including Spenser.
    for (u32 i = 0; i < p->roundSize; i++)
        if ((p->entrants[i] >> stage) != i)
            return FALSE;
    u32 spenser = SpenserSlot(p->playerSlot);
    if (rest->brainStatus && p->entrants[spenser >> stage] != spenser)
        return FALSE;

    bool8 used[DRAFT_HOUSE_BOARD_CAPACITY] = {0};
    for (u32 i = 0; i < DRAFT_HOUSE_TOTAL_PICKS; i++)
    {
        u32 id = p->pickedSets[i];
        u32 slot = p->pickedSlots[i];
        if (slot >= DRAFT_HOUSE_BOARD_CAPACITY || used[slot] || id >= NUM_CUSTOM_FRONTIER_MONS
         || !FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, mode, gCustomBattleFrontierMons[id].species))
            return FALSE;
        used[slot] = TRUE;
    }
    return TRUE;
}

void RestorePalaceRest(const struct FrontierRest *rest)
{
    struct DraftHouseGauntlet *g = &sDraftHouseGauntlet;
    memset(g, 0, sizeof(*g));
    g->previousOpponentGfx = rest->previousOpponentGfx;
    g->brainStatus = rest->brainStatus;
    g->roundSize = rest->palace.roundSize;
    g->playerPosition = rest->palace.playerPosition;
    g->playerSlot = rest->palace.playerSlot;
    g->lobbyX = rest->palace.lobbyX;
    memcpy(g->pickedSets, rest->palace.pickedSets, sizeof(g->pickedSets));
    memcpy(g->pickedSlots, rest->palace.pickedSlots, sizeof(g->pickedSlots));
    memcpy(g->cpuTrainers, rest->palace.cpuTrainers, sizeof(g->cpuTrainers));
    memcpy(g->entrants, rest->palace.entrants, sizeof(g->entrants));

    // Recreate the identical player builds with the original board-slot seeds.
    // PrepareDraftHouseGame uses the same saved picks for every CPU seat.
    for (u32 round = 0; round < PARTY_SIZE; round++)
    {
        u32 i = round * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(round, g->playerSlot);
        GenerateDraftHouseRosterMon(&g->draftParty[round], g->pickedSets[i], g->pickedSlots[i], g->playerSlot, NULL);
    }
}

void PrepareDraftHouseOpponent(void)
{
    static const u8 quarterfinal[] = _("Quarterfinal");
    static const u8 semifinal[] = _("Semifinal");
    static const u8 final[] = _("Final");
    const struct Trainer *trainer = GetDraftHouseOpponent();
    VarSet(VAR_OBJ_GFX_ID_F, GetFrontierFacilityTrainerGraphics(trainer));
    u16 id = DraftHouseOpponentId();
    VarSet(VAR_TEMP_5, id == TRAINER_FRONTIER_BRAIN ? sDraftHouseGauntlet.brainStatus : FRONTIER_BRAIN_NOT_READY);
    VarSet(VAR_TEMP_4, id == TRAINER_FRONTIER_BRAIN ? GetFrontierGuestId(FRONTIER_FACILITY_PALACE) : id);
    StringCopy(gStringVar1, trainer->trainerName);
    u32 roundSize = sDraftHouseGauntlet.roundSize;
    StringCopy(gStringVar2, roundSize == 8 ? quarterfinal : roundSize == 4 ? semifinal : final);
}

void PrepareDraftHouseGame(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    u32 opponentSlot = GetDraftHouseOpponentSlot();
    const struct Trainer *opponent = GetDraftHouseOpponent();

    memcpy(gauntlet->originalParty, gPlayerParty, sizeof(gauntlet->originalParty));
    gauntlet->originalPartyCount = gPlayerPartyCount;
    gauntlet->partyReplaced = TRUE;
    memcpy(gPlayerParty, gauntlet->draftParty, sizeof(gauntlet->draftParty));
    gPlayerPartyCount = PARTY_SIZE;

    ZeroEnemyPartyMons();
    for (u32 round = 0; round < PARTY_SIZE; round++)
    {
        u32 index = round * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(round, opponentSlot);
        u32 setId = gauntlet->pickedSets[index];
        SetFrontierPreviewSet(round, setId);
        GenerateDraftHouseRosterMon(&gEnemyParty[round], setId, gauntlet->pickedSlots[index], opponentSlot, opponent);
    }
    CalculateEnemyPartyCount();

    gBattleOutcome = 0;
    gPartnerTrainerId = TRAINER_PARTNER(PARTNER_NONE);
    gBattleEnvironment = BattleSetup_GetEnvironmentId();
    PrepareFrontierFacilityMatch(BATTLE_TYPE_DRAFT_HOUSE);
}

void RestoreDraftHousePlayerParty(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    if (!gauntlet->partyReplaced)
        return;

    memcpy(gPlayerParty, gauntlet->originalParty, sizeof(gauntlet->originalParty));
    gPlayerPartyCount = gauntlet->originalPartyCount;
    gauntlet->partyReplaced = FALSE;
}

static void AdvanceDraftHouseBracket(struct DraftHouseGauntlet *gauntlet)
{
    u32 spenser = gauntlet->brainStatus ? SpenserSlot(gauntlet->playerSlot) : DRAFT_HOUSE_ORDER_SLOTS;
    // Resolve offscreen CPU series so each successive opponent comes from the correct bracket branch.
    for (u32 i = 0; i < gauntlet->roundSize; i += 2)
    {
        if (i == (gauntlet->playerPosition & ~1))
        {
            gauntlet->entrants[i / 2] = gauntlet->playerSlot;
        }
        else if (gauntlet->entrants[i] == spenser || gauntlet->entrants[i + 1] == spenser)
        {
            gauntlet->entrants[i / 2] = spenser;
        }
        else
        {
            u8 wins[2] = {0};
            while (wins[0] < DRAFT_HOUSE_WINS_PER_MATCH && wins[1] < DRAFT_HOUSE_WINS_PER_MATCH)
                wins[RandomUniform(RNG_NONE, 0, 1)]++;
            gauntlet->entrants[i / 2] = gauntlet->entrants[i + (wins[1] == DRAFT_HOUSE_WINS_PER_MATCH)];
        }
    }
    gauntlet->roundSize /= 2;
    gauntlet->playerPosition /= 2;
    gauntlet->score = (struct FrontierScore){0};
}

u16 RecordDraftHouseGame(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    RestoreDraftHousePlayerParty();
    enum FrontierMatchResult result = FrontierRecordGame(&gauntlet->score, FRONTIER_FACILITY_PALACE, gBattleOutcome);
    FrontierTrackMatch(FRONTIER_FACILITY_PALACE, result, gauntlet->brainStatus && gauntlet->roundSize == 2);
    ConvertIntToDecimalStringN(gStringVar1, gauntlet->score.player, STR_CONV_MODE_LEFT_ALIGN, 1);
    ConvertIntToDecimalStringN(gStringVar2, gauntlet->score.opponent, STR_CONV_MODE_LEFT_ALIGN, 1);
    if (result == FRONTIER_MATCH_ABORTED)
        return DRAFT_HOUSE_GAME_ABORTED;
    if (result == FRONTIER_MATCH_LOST)
        return DRAFT_HOUSE_MATCH_LOST;
    if (result == FRONTIER_MATCH_NEXT_GAME)
        return DRAFT_HOUSE_GAME_REMATCH;
    AdvanceDraftHouseBracket(gauntlet);
    if (gauntlet->roundSize == 1)
        return DRAFT_HOUSE_BRACKET_WON;
    return DRAFT_HOUSE_MATCH_WON;
}

void FinishDraftHouseGauntlet(void)
{
    RestoreDraftHousePlayerParty();
    VarSet(VAR_OBJ_GFX_ID_F, sDraftHouseGauntlet.previousOpponentGfx);
    if (IsDraftHouseGauntletActive())
        ResetPreparedFrontierStreak(FRONTIER_FACILITY_PALACE);
    sDraftHouseGauntlet.roundSize = 0;
    SetWarpDestination(MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY), -1, sDraftHouseGauntlet.lobbyX, 7);
    DoWarp();
}

static void CB2_DraftHouse(void)
{
    if (!gPaletteFade.active)
    {
        if (sDraftHouse->transition == DRAFT_HOUSE_START_GAUNTLET)
        {
            StartDraftHouseGauntlet();
            return;
        }
        if (sDraftHouse->transition == DRAFT_HOUSE_COMPLETE)
        {
            if (IsFanfareTaskInactive())
            {
                PlaySE(SE_EXIT);
                BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
                sDraftHouse->transition = DRAFT_HOUSE_START_GAUNTLET;
            }
        }
        else if (sDraftHouse->transition == DRAFT_HOUSE_OPEN_SUMMARY)
        {
            sDraftHouse->transition = DRAFT_HOUSE_STAY;
            CloseDraftHouseDisplay();
            if (IsDraftHouseRosterFocused())
            {
                struct Pokemon *mons = sDraftHouse->viewedDraftSlot == sDraftHouse->playerDraftSlot ? sDraftHouse->draftParty : sDraftHouse->summaryMons;
                ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, mons,
                                         sDraftHouse->rosterRow, GetViewedDraftHouseMonCount() - 1,
                                         CB2_ReturnToDraftHouseFromRosterSummary);
            }
            else
            {
                ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, sDraftHouse->summaryMons, 0, 0, CB2_InitDraftHouse);
            }
            return;
        }
        if (sDraftHouse->transition != DRAFT_HOUSE_STAY)
            goto updateDisplay;

        u32 activeSlot = GetActiveDraftHouseSlot();
        bool32 cpuTurn = activeSlot < DRAFT_HOUSE_ORDER_SLOTS && activeSlot != sDraftHouse->playerDraftSlot;
        // B can close a pick menu or summary. Retirement is offered between matches.
        if (sDraftHouse->menuOpen)
        {
            HandleDraftHouseActionMenu();
        }
        else if (cpuTurn)
        {
            RunDraftHouseCpuTurn();
        }
        else if (JOY_NEW(SELECT_BUTTON))
        {
            CycleDraftHouseRoster();
        }
        else if (JOY_NEW(L_BUTTON))
        {
            ChangeDraftHousePage((sDraftHouse->page + DRAFT_HOUSE_PAGE_COUNT - 1) % DRAFT_HOUSE_PAGE_COUNT);
        }
        else if (JOY_NEW(R_BUTTON))
        {
            ChangeDraftHousePage((sDraftHouse->page + 1) % DRAFT_HOUSE_PAGE_COUNT);
        }
        else if (JOY_NEW(A_BUTTON))
        {
            if (IsDraftHouseRosterFocused() || !IsDraftHouseSlotPicked(GetDraftHouseSlotId(sDraftHouse->cursorSlot)))
                OpenDraftHouseActionMenu();
        }
        else if (JOY_REPEAT(DPAD_ANY))
        {
            if (IsDraftHouseRosterFocused())
                MoveDraftHouseRosterCursor();
            else
                MoveDraftHouseCursor();
        }
    }

updateDisplay:
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_DraftHouse(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}
