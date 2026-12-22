#include "global.h"
#include "draft_house.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "bg.h"
#include "bxpy.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "gpu_regs.h"
#include "international_string_util.h"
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
#include "swsh_storage_system.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_util.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/characters.h"
#include "constants/draft_house.h"
#include "constants/event_objects.h"
#include "constants/heal_locations.h"
#include "constants/maps.h"

#include "data/frontier/draft_house.h"
#include "data/frontiermons.h"
#include "data/frontiertrainers.h"

#define DRAFT_HOUSE_CURSOR_Y_OFFSET 12
#define DRAFT_HOUSE_CPU_MIN_PRE_DELAY 24
#define DRAFT_HOUSE_CPU_MAX_PRE_DELAY 27
#define DRAFT_HOUSE_CPU_MIN_POST_DELAY 30
#define DRAFT_HOUSE_CPU_MAX_POST_DELAY 60
#define DRAFT_HOUSE_CPU_HOVER_FRAMES 12
#define DRAFT_HOUSE_WINS_PER_MATCH 2
#define PALTAG_DRAFT_HOUSE_GRAYSCALE 0xD500

STATIC_ASSERT(DRAFT_HOUSE_SLOT_COUNT <= FRONTIER_MON_COUNT, DraftHousePoolFillsGrid);
STATIC_ASSERT(DRAFT_HOUSE_SLOT_COUNT < 256, DraftHousePickOrderFitsInByte);
STATIC_ASSERT(DRAFT_HOUSE_SLOT_COUNT == DRAFT_HOUSE_ORDER_SLOTS * DRAFT_HOUSE_ROSTER_CAPACITY, DraftHouseRoundsFillRosters);
STATIC_ASSERT(DRAFT_HOUSE_ROSTER_CAPACITY == PARTY_SIZE, DraftHouseRosterFitsBattleParty);
STATIC_ASSERT(FRONTIER_TRAINER_COUNT >= DRAFT_HOUSE_ORDER_SLOTS - 1, DraftHousePoolFillsCpuSlots);
STATIC_ASSERT(FRONTIER_TEAM_COUNT <= 32, DraftHouseTeamStylesFitInMask);
STATIC_ASSERT(DRAFT_HOUSE_CPU_HOVER_FRAMES < DRAFT_HOUSE_CPU_MIN_PRE_DELAY, DraftHouseHoverFitsPreDelay);

enum DraftHouseTransition
{
    DRAFT_HOUSE_STAY,
    DRAFT_HOUSE_OPEN_SUMMARY,
    DRAFT_HOUSE_COMPLETE,
    DRAFT_HOUSE_ENTER_ROOM,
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
    enum FrontierMonId boardMons[DRAFT_HOUSE_SLOT_COUNT];
    struct DraftHouseMonProfile boardProfiles[DRAFT_HOUSE_SLOT_COUNT];
    enum FrontierTrainerId cpuTrainers[DRAFT_HOUSE_ORDER_SLOTS - 1];
    struct DraftHousePick picks[DRAFT_HOUSE_SLOT_COUNT];
    u16 fieldMusic;
    bool8 picked[DRAFT_HOUSE_SLOT_COUNT];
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
    enum FrontierMonId boardMons[DRAFT_HOUSE_SLOT_COUNT];
    enum FrontierTrainerId cpuTrainers[DRAFT_HOUSE_ORDER_SLOTS - 1];
    u8 picks[DRAFT_HOUSE_SLOT_COUNT];
    u8 entrants[DRAFT_HOUSE_ORDER_SLOTS];
    u8 roundSize;
    u8 playerPosition;
    u8 playerSlot;
    u8 playerWins;
    u8 opponentWins;
    u16 previousOpponentGfx;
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
static struct DraftHouseMonProfile GetDraftHouseMonProfile(const struct TrainerMon *mon, const struct FrontierDraftTags *tags);

static void ShuffleDraftHouseMons(enum FrontierMonId *mons, u32 count)
{
    for (u32 remaining = count; remaining > 1; remaining--)
    {
        u32 last = remaining - 1;
        u32 other = RandomUniform(RNG_DRAFT_HOUSE_SHUFFLE, 0, last);
        enum FrontierMonId temp = mons[last];
        mons[last] = mons[other];
        mons[other] = temp;
    }
}

static bool32 BuildDraftHousePool(void)
{
    enum FrontierMonId *candidates = AllocUnchecked(FRONTIER_MON_COUNT * sizeof(*candidates));
    if (candidates == NULL)
        return FALSE;

    for (u32 i = 0; i < FRONTIER_MON_COUNT; i++)
        candidates[i] = i;
    ShuffleDraftHouseMons(candidates, FRONTIER_MON_COUNT);

    u16 selectedSpecies[DRAFT_HOUSE_SLOT_COUNT];
    u32 selected = 0;
    u32 duplicates = 0;
    for (u32 i = 0; i < FRONTIER_MON_COUNT && selected < DRAFT_HOUSE_SLOT_COUNT; i++)
    {
        enum FrontierMonId mon = candidates[i];
        u16 dexNum = SpeciesToNationalPokedexNum(gFrontierMons[mon].species);
        u32 j;
        for (j = 0; j < selected && selectedSpecies[j] != dexNum; j++)
            ;

        if (j == selected)
        {
            selectedSpecies[selected] = dexNum;
            sDraftHouse->boardMons[selected++] = mon;
        }
        else
        {
            // Reuse the consumed part of the deck to save skipped sets for fallback.
            candidates[duplicates++] = mon;
        }
    }

    if (selected < DRAFT_HOUSE_SLOT_COUNT)
    {
        for (u32 i = 0; selected < DRAFT_HOUSE_SLOT_COUNT; i++)
            sDraftHouse->boardMons[selected++] = candidates[i];
        ShuffleDraftHouseMons(sDraftHouse->boardMons, DRAFT_HOUSE_SLOT_COUNT);
    }

    for (u32 i = 0; i < DRAFT_HOUSE_SLOT_COUNT; i++)
    {
        enum FrontierMonId id = sDraftHouse->boardMons[i];
        sDraftHouse->boardProfiles[i] = GetDraftHouseMonProfile(&gFrontierMons[id], &gFrontierMonDraftTags[id]);
    }

    Free(candidates);
    return TRUE;
}

static void SelectDraftHouseCpuTrainers(void)
{
    enum FrontierTrainerId candidates[FRONTIER_TRAINER_COUNT];
    u32 remaining = ARRAY_COUNT(candidates);

    for (u32 i = 0; i < remaining; i++)
        candidates[i] = i;
    for (u32 i = 0; i < ARRAY_COUNT(sDraftHouse->cpuTrainers); i++)
    {
        u32 index = RandomUniform(RNG_DRAFT_HOUSE_TRAINER, 0, remaining - 1);
        sDraftHouse->cpuTrainers[i] = candidates[index];
        candidates[index] = candidates[--remaining];
    }
}

const struct FrontierTrainer *GetDraftHouseCpuTrainer(u32 draftSlot)
{
    if (sDraftHouse == NULL || draftSlot >= DRAFT_HOUSE_ORDER_SLOTS || draftSlot == sDraftHouse->playerDraftSlot)
        return NULL;

    u32 cpuIndex = draftSlot - (draftSlot > sDraftHouse->playerDraftSlot);
    return &gFrontierTrainers[sDraftHouse->cpuTrainers[cpuIndex]];
}

void ShowDraftHouse(void)
{
    sDraftHouse = AllocZeroed(sizeof(*sDraftHouse));
    if (sDraftHouse == NULL)
    {
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
        return;
    }
    if (!BuildDraftHousePool())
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

    if (!LoadDraftHouseBoard() || !InitWindowsUnchecked(sDraftHouseWindows))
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
    if (SWSH_STORAGE_SYSTEM)
    {
        LoadSwShStorageCursorGfx();
        sDraftHouse->cursorSpriteId = CreateSprite(&gSwShStorageCursorSpriteTemplate, 0, 0, 0);
    }
    else
    {
        LoadStorageHandCursorGfx();
        sDraftHouse->cursorSpriteId = CreateSprite(&gStorageHandCursorSpriteTemplate, 0, 0, 0);
    }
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
    if (GetCurrentMapMusic() != MUS_CASINO_NIGHT)
        PlayNewMapMusic(MUS_CASINO_NIGHT);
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
    if (pick >= DRAFT_HOUSE_SLOT_COUNT)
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
        enum Species species = gFrontierMons[sDraftHouse->boardMons[slotId]].species;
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

static u32 BuildDraftHouseRosterIcon(u8 *tiles, enum Species species)
{
    enum { MON_ICON_SIZE = 32 };
    ALIGNED(4) u8 fullSizeTiles[MON_ICON_SIZE * MON_ICON_SIZE / 2];
    const u32 padding = (DRAFT_HOUSE_ROSTER_CANVAS_SIZE - DRAFT_HOUSE_ROSTER_ICON_SIZE) / 2;
    u32 bottomPixel = 0;

    RlFastUncomp(GetMonIconPtr(species, 0), fullSizeTiles, 0, sizeof(fullSizeTiles));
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
    enum Species species = gFrontierMons[sDraftHouse->boardMons[pick->slotId]].species;
    u8 *tiles = sDraftHouse->rosterTiles[row];
    u32 bottomPixel = BuildDraftHouseRosterIcon(tiles, species);

    sprite->invisible = FALSE;
    sprite->y = DRAFT_HOUSE_ROSTER_FIRST_FOOT_Y + row * DRAFT_HOUSE_ROSTER_ROW_STEP
              + DRAFT_HOUSE_ROSTER_CANVAS_SIZE / 2 - bottomPixel;
    sprite->oam.paletteNum = IndexOfSpritePaletteTag(pick->paletteTag);
    RequestSpriteCopy(tiles, (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP, DRAFT_HOUSE_ROSTER_ICON_BYTES, FALSE, 0);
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

static void GenerateDraftHouseRosterMon(struct Pokemon *mon, enum FrontierMonId monId, u32 slotId, u32 trainerSlot, const struct Trainer *trainer)
{
    struct TrainerGenerator generator = {
        .localRngState = LocalRandomSeed(READ_OTID_FROM_SAVE ^ slotId),
    };
    if (trainer == NULL)
    {
        generator.otID = OTID_STRUCT_PLAYER_ID;
        generator.gender = gSaveData.playerGender;
        *StringCopyN(generator.name, gSaveData.playerName, PLAYER_NAME_LENGTH) = EOS;
    }
    else
    {
        generator.otID = OTID_STRUCT_PRESET(READ_OTID_FROM_SAVE ^ ((trainerSlot + 1) << 16));
        generator.gender = trainer->gender;
        generator.trainerClass = trainer->trainerClass;
        StringCopy(generator.name, trainer->trainerName);
    }
    GenerateMonFromTrainerMon(mon, &gFrontierMons[monId], &generator);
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
    LoadMessageBoxGfx(window, 0, BG_PLTT_ID(DRAFT_HOUSE_MENU_FRAME_PALETTE));
    DrawDialogFrameWithCustomTileAndPalette(window, FALSE, DRAFT_HOUSE_OVERLAY_TILE_START, DRAFT_HOUSE_MENU_FRAME_PALETTE);
    u8 x = GetStringCenterAlignXOffset(FONT_NORMAL, text, DRAFT_HOUSE_COMPLETE_WIDTH * 8);
    AddTextPrinterParameterized(window, FONT_NORMAL, text, x, 9, TEXT_SKIP_DRAW, NULL);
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
    if (sDraftHouse->pickCount == DRAFT_HOUSE_SLOT_COUNT)
        StartDraftHouseCompletion();
}

static void PickDraftHouseMon(void)
{
    u32 slotId = GetDraftHouseSlotId(sDraftHouse->cursorSlot);
    if (IsDraftHouseSlotPicked(slotId))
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
        sDraftHouse->cpuPickSlot = DRAFT_HOUSE_SLOT_COUNT;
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

enum DraftHouseRole
{
    DRAFT_ROLE_PHYSICAL = 1 << 0,
    DRAFT_ROLE_SPECIAL = 1 << 1,
    DRAFT_ROLE_SLOW_ATTACKER = 1 << 2,
    DRAFT_ROLE_FAST_ATTACKER = 1 << 3,
    DRAFT_ROLE_SPEED_CONTROL = 1 << 4,
    DRAFT_ROLE_PIVOT = 1 << 5,
    DRAFT_ROLE_DAMAGE_CONTROL = 1 << 6,
    DRAFT_ROLE_REDIRECTION = 1 << 7,
    DRAFT_ROLE_DISRUPTION = 1 << 8,
    DRAFT_ROLE_PROTECTION = 1 << 9,
    DRAFT_ROLE_HEALING = 1 << 10,
    DRAFT_ROLE_FOE_ONLY_SPREAD = 1 << 11,
    DRAFT_ROLE_PRIORITY_ATTACKER = 1 << 12,
    DRAFT_ROLE_PSYCHIC_SPREAD = 1 << 13,
    DRAFT_ROLE_FAKE_OUT = 1 << 14,
    DRAFT_ROLE_SETUP_DENIAL = 1 << 15,
    DRAFT_ROLE_WIDE_GUARD = 1 << 16,
    DRAFT_ROLE_QUICK_GUARD = 1 << 17,
};

#define DRAFT_ATTACK_ROLES (DRAFT_ROLE_PHYSICAL | DRAFT_ROLE_SPECIAL)
#define DRAFT_PACE_ROLES (DRAFT_ROLE_SLOW_ATTACKER | DRAFT_ROLE_FAST_ATTACKER)
#define DRAFT_SUPPORT_ROLES (DRAFT_ROLE_PIVOT | DRAFT_ROLE_DAMAGE_CONTROL | DRAFT_ROLE_REDIRECTION | DRAFT_ROLE_DISRUPTION | DRAFT_ROLE_PROTECTION | DRAFT_ROLE_HEALING)

struct DraftHouseTagTraits
{
    u32 enablers;
    u32 payoffs;
    u32 fits;
    u32 roles;
};

static const struct DraftHouseTagTraits sDraftHouseTagTraits[FRONTIER_DRAFT_TAG_COUNT] =
{
#define DRAFT_TAG_TRAITS(name, member, mask) [FRONTIER_DRAFT_TAG_##name] = { .member = mask },
    FOREACH_FRONTIER_DRAFT_TAG(DRAFT_TAG_TRAITS)
#undef DRAFT_TAG_TRAITS
};

static struct DraftHouseTagTraits GetDraftHouseTagTraits(u64 mask)
{
    struct DraftHouseTagTraits result = {0};
    for (u32 i = 0; i < FRONTIER_DRAFT_TAG_COUNT && mask != 0; i++, mask >>= 1)
    {
        if (!(mask & 1))
            continue;
        result.enablers |= sDraftHouseTagTraits[i].enablers;
        result.payoffs |= sDraftHouseTagTraits[i].payoffs;
        result.fits |= sDraftHouseTagTraits[i].fits;
        result.roles |= sDraftHouseTagTraits[i].roles;
    }
    return result;
}

struct DraftHouseTeamProfile
{
    struct DraftHouseMonProfile combined;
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
    [ABILITY_SAND_STREAM] = DRAFT_STYLE(SAND),
    [ABILITY_ELECTRIC_SURGE] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_PSYCHIC_SURGE] = DRAFT_STYLE(PSYCHIC_TERRAIN),
    [ABILITY_GRASSY_SURGE] = DRAFT_STYLE(GRASSY_TERRAIN),
    [ABILITY_MISTY_SURGE] = DRAFT_STYLE(MISTY_TERRAIN),
    [ABILITY_JETSTREAM_RIDER] = DRAFT_STYLE(TAILWIND),
    [ABILITY_SHADOW_TAG] = DRAFT_STYLE(PERISH_TRAP),
    [ABILITY_ARENA_TRAP] = DRAFT_STYLE(PERISH_TRAP),
};

static const u32 sDraftHouseAbilityPayoffs[] =
{
    [ABILITY_CHLOROPHYLL] = DRAFT_STYLE(SUN),
    [ABILITY_SOLAR_POWER] = DRAFT_STYLE(SUN),
    [ABILITY_HARVEST] = DRAFT_STYLE(SUN),
    [ABILITY_SWIFT_SWIM] = DRAFT_STYLE(RAIN),
    [ABILITY_RAIN_DISH] = DRAFT_STYLE(RAIN),
    [ABILITY_DRY_SKIN] = DRAFT_STYLE(RAIN),
    [ABILITY_SLUSH_RUSH] = DRAFT_STYLE(SNOW),
    [ABILITY_ICE_BODY] = DRAFT_STYLE(SNOW),
    [ABILITY_SAND_RUSH] = DRAFT_STYLE(SAND),
    [ABILITY_SAND_FORCE] = DRAFT_STYLE(SAND),
    [ABILITY_QUARK_DRIVE] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_SURGE_SURFER] = DRAFT_STYLE(ELECTRIC_TERRAIN),
    [ABILITY_WIND_RIDER] = DRAFT_STYLE(TAILWIND),
};

static const u32 sDraftHouseMoveEnablers[] =
{
    [MOVE_TRICK_ROOM] = DRAFT_STYLE(TRICK_ROOM),
    [MOVE_TAILWIND] = DRAFT_STYLE(TAILWIND),
    [MOVE_SUNNY_DAY] = DRAFT_STYLE(SUN),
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
    [MOVE_THUNDER] = DRAFT_STYLE(RAIN),
    [MOVE_HURRICANE] = DRAFT_STYLE(RAIN),
    [MOVE_ELECTRO_SHOT] = DRAFT_STYLE(RAIN),
    [MOVE_BLIZZARD] = DRAFT_STYLE(SNOW),
    [MOVE_AURORA_VEIL] = DRAFT_STYLE(SNOW),
    [MOVE_SHORE_UP] = DRAFT_STYLE(SAND),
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

static enum Type GetDraftHouseAttackType(enum Move move, enum Ability ability)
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

static struct DraftHouseMonProfile GetDraftHouseMonProfile(const struct TrainerMon *mon, const struct FrontierDraftTags *tags)
{
    struct FormChangeContext formChange = {
        .method = FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM,
        .currentSpecies = mon->species,
        .heldItem = mon->heldItem,
    };
    enum Species species = GetFormChangeTargetSpecies_Internal(formChange);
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
    if (species == SPECIES_DONDOZO)
        profile.pairs.enablers |= DRAFT_STYLE(COMMANDER);
    if (ability == ABILITY_COMMANDER && GetBaseSpecies(mon->species) == SPECIES_TATSUGIRI)
        profile.pairs.payoffs |= DRAFT_STYLE(COMMANDER);
    if (ability == ABILITY_INTIMIDATE || battleAbility == ABILITY_INTIMIDATE)
        profile.roles |= DRAFT_ROLE_DAMAGE_CONTROL;

    u32 damagingMoves = 0;
    u32 attackingTypes = 0;
    u32 physicalPower = 0;
    u32 specialPower = 0;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move move = mon->moves[i];
        if (move == MOVE_NONE)
            continue;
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
            enum MoveTarget target = GetMoveTarget(move);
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
            if (target == TARGET_BOTH || target == TARGET_FOES_AND_ALLY || move == MOVE_EXPANDING_FORCE)
            {
                profile.pairs.payoffs |= DRAFT_STYLE(SPREAD_OFFENSE);
                if (target == TARGET_FOES_AND_ALLY)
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

    struct DraftHouseTagTraits removed = {0};
    if (tags != NULL)
    {
        struct DraftHouseTagTraits added = GetDraftHouseTagTraits(tags->add);
        removed = GetDraftHouseTagTraits(tags->remove);
        profile.pairs.enablers = (profile.pairs.enablers | added.enablers) & ~removed.enablers;
        profile.pairs.payoffs = (profile.pairs.payoffs | added.payoffs) & ~removed.payoffs;
        profile.fits = (profile.fits | added.fits) & ~removed.fits;
        profile.roles = (profile.roles | added.roles) & ~removed.roles;
    }
    if (profile.roles & DRAFT_ROLE_PIVOT)
        profile.pairs.enablers |= DRAFT_STYLE(PIVOT_BALANCE);
    if ((profile.pairs.enablers & DRAFT_SPEED_STYLES) && !(removed.roles & DRAFT_ROLE_SPEED_CONTROL))
        profile.roles |= DRAFT_ROLE_SPEED_CONTROL;
    if ((profile.roles & (DRAFT_ROLE_FAKE_OUT | DRAFT_ROLE_SETUP_DENIAL)) && !(removed.roles & DRAFT_ROLE_DISRUPTION))
        profile.roles |= DRAFT_ROLE_DISRUPTION;
    if ((profile.roles & (DRAFT_ROLE_WIDE_GUARD | DRAFT_ROLE_QUICK_GUARD)) && !(removed.roles & DRAFT_ROLE_PROTECTION))
        profile.roles |= DRAFT_ROLE_PROTECTION;
    return profile;
}

static void AddDraftHouseTeammate(struct DraftHouseTeamProfile *team, const struct DraftHouseMonProfile *mon)
{
    struct DraftHouseMonProfile *combined = &team->combined;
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
    if (pairs & DRAFT_STYLE(COMMANDER))
        points += 14;
    if (spreadPair)
        points += 10;
    else if (potentialSpreadPair)
        points += 3;

    if (team->count != 0)
    {
        u32 uncoveredWeaknesses = roster->weaknesses & ~roster->resistances;
        bool32 weatherTeam = ((1u << preferences[0]) & DRAFT_WEATHER_STYLES)
                          || (partners->enablers & partners->payoffs & DRAFT_WEATHER_STYLES);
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

#if TESTING
s32 DraftHouseTestScoreMon(s32 points, const struct TrainerMon *mon, const struct TrainerMon *teammate,
                           const struct TrainerMon *availablePartner, u32 preference, const struct FrontierDraftTags *tags)
{
    const enum FrontierTeamPreference preferences[FRONTIER_TRAINER_MAX_PREFERENCES] = {preference};
    struct DraftHouseMonProfile profile = GetDraftHouseMonProfile(mon, tags);
    struct DraftHouseTeamProfile team = {0};
    struct DraftHousePairOptions available = {0};
    if (teammate != NULL)
    {
        struct DraftHouseMonProfile partner = GetDraftHouseMonProfile(teammate, NULL);
        AddDraftHouseTeammate(&team, &partner);
    }
    if (availablePartner != NULL)
        available = GetDraftHouseMonProfile(availablePartner, NULL).pairs;
    return ScoreDraftHouseMon(points, &profile, &team, available, preferences);
}
#endif

static u32 GetDraftHouseCpuPick(void)
{
    u32 activeSlot = GetActiveDraftHouseSlot();
    const struct FrontierTrainer *trainer = GetDraftHouseCpuTrainer(activeSlot);
    struct DraftHouseTeamProfile team = {0};
    struct DraftHousePairOptions present = {0}, repeated = {0};

    for (u32 round = 0; round < sDraftHouse->pickCount / DRAFT_HOUSE_ORDER_SLOTS; round++)
    {
        u32 index = round * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(round, activeSlot);
        AddDraftHouseTeammate(&team, &sDraftHouse->boardProfiles[sDraftHouse->picks[index].slotId]);
    }
    for (u32 slot = 0; slot < DRAFT_HOUSE_SLOT_COUNT; slot++)
    {
        if (!IsDraftHouseSlotPicked(slot))
            AddDraftHouseAvailablePartner(&present, &repeated, &sDraftHouse->boardProfiles[slot].pairs);
    }

    u32 bestSlot = DRAFT_HOUSE_SLOT_COUNT;
    s32 bestPoints = 0;
    // Ties favor the first slot in the shuffled board order, including negative scores.
    for (u32 slot = 0; slot < DRAFT_HOUSE_SLOT_COUNT; slot++)
    {
        if (IsDraftHouseSlotPicked(slot))
            continue;
        const struct DraftHouseMonProfile *profile = &sDraftHouse->boardProfiles[slot];
        // Keep the traits of other unclaimed sets, including traits shared with this candidate.
        struct DraftHousePairOptions available = {
            .enablers = present.enablers & (~profile->pairs.enablers | repeated.enablers),
            .payoffs = present.payoffs & (~profile->pairs.payoffs | repeated.payoffs),
            .allyHitTypes = present.allyHitTypes & (~profile->pairs.allyHitTypes | repeated.allyHitTypes),
            .allySafeTypes = present.allySafeTypes & (~profile->pairs.allySafeTypes | repeated.allySafeTypes),
        };
        s32 points = ScoreDraftHouseMon(gFrontierMonPoints[sDraftHouse->boardMons[slot]], profile, &team, available, trainer->preferences);
        if (bestSlot == DRAFT_HOUSE_SLOT_COUNT || points > bestPoints)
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
    if (sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_WAITING && sDraftHouse->cpuPickSlot == DRAFT_HOUSE_SLOT_COUNT)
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
    if (slotId == DRAFT_HOUSE_SLOT_COUNT)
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

static void EnterDraftHouseRoom(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    memset(gauntlet, 0, sizeof(*gauntlet));
    memcpy(gauntlet->draftParty, sDraftHouse->draftParty, sizeof(gauntlet->draftParty));
    memcpy(gauntlet->boardMons, sDraftHouse->boardMons, sizeof(gauntlet->boardMons));
    memcpy(gauntlet->cpuTrainers, sDraftHouse->cpuTrainers, sizeof(gauntlet->cpuTrainers));
    for (u32 i = 0; i < DRAFT_HOUSE_SLOT_COUNT; i++)
        gauntlet->picks[i] = sDraftHouse->picks[i].slotId;
    for (u32 i = 0; i < DRAFT_HOUSE_ORDER_SLOTS; i++)
        gauntlet->entrants[i] = i;
    gauntlet->roundSize = DRAFT_HOUSE_ORDER_SLOTS;
    gauntlet->playerPosition = gauntlet->playerSlot = sDraftHouse->playerDraftSlot;
    gauntlet->previousOpponentGfx = VarGet(VAR_OBJ_GFX_ID_F);

    CloseDraftHouseDisplay();
    Free(sDraftHouse);
    sDraftHouse = NULL;
    StopMapMusic();
    SetWarpDestinationToMapWarp(MAP_GROUP(MAP_DRAFT_HOUSE_ROOM), MAP_NUM(MAP_DRAFT_HOUSE_ROOM), WARP_ID_PLAYER_1);
    WarpIntoMap();
    ResetInitialPlayerAvatarState();
    gFieldCallback = FieldCB_WarpExitFadeFromBlack;
    SetMainCallback2(CB2_LoadMap);
}

bool16 IsDraftHouseGauntletActive(void)
{
    return sDraftHouseGauntlet.roundSize > 1;
}

static u32 GetDraftHouseOpponentSlot(void)
{
    return sDraftHouseGauntlet.entrants[sDraftHouseGauntlet.playerPosition ^ 1];
}

const struct Trainer *GetDraftHouseOpponent(void)
{
    if (!IsDraftHouseGauntletActive())
        return &gTrainers[GetTrainerDifficultyLevel(TRAINER_NONE)][TRAINER_NONE];

    u32 slot = GetDraftHouseOpponentSlot();
    u32 cpuIndex = slot - (slot > sDraftHouseGauntlet.playerSlot);
    return &gFrontierTrainers[sDraftHouseGauntlet.cpuTrainers[cpuIndex]].trainer;
}

static u16 GetDraftHouseOpponentGraphics(const struct Trainer *trainer)
{
    // Use the matching field sprite where one exists and a generic trainer elsewhere.
    switch (trainer->trainerPic)
    {
    case TRAINER_PIC_HIKER: return OBJ_EVENT_GFX_HIKER;
    case TRAINER_PIC_HEX_MANIAC: return OBJ_EVENT_GFX_HEX_MANIAC;
    case TRAINER_PIC_LADY: return OBJ_EVENT_GFX_WOMAN_2;
    case TRAINER_PIC_PARASOL_LADY: return OBJ_EVENT_GFX_WOMAN_3;
    case TRAINER_PIC_BATTLE_GIRL:
    case TRAINER_PIC_CRUSH_GIRL_FRLG: return OBJ_EVENT_GFX_CRUSH_GIRL;
    case TRAINER_PIC_BEAUTY: return OBJ_EVENT_GFX_BEAUTY;
    case TRAINER_PIC_RICH_BOY: return OBJ_EVENT_GFX_RICH_BOY;
    case TRAINER_PIC_BLACK_BELT: return OBJ_EVENT_GFX_BLACK_BELT;
    case TRAINER_PIC_EXPERT_M: return OBJ_EVENT_GFX_EXPERT_M;
    case TRAINER_PIC_EXPERT_F: return OBJ_EVENT_GFX_EXPERT_F;
    case TRAINER_PIC_RUIN_MANIAC:
    case TRAINER_PIC_POKEMANIAC: return OBJ_EVENT_GFX_MANIAC;
    case TRAINER_PIC_TUBER_M: return OBJ_EVENT_GFX_TUBER_M_LAND;
    case TRAINER_PIC_TUBER_F: return OBJ_EVENT_GFX_TUBER_F;
    case TRAINER_PIC_POKEFAN_M: return OBJ_EVENT_GFX_POKEFAN_M;
    case TRAINER_PIC_POKEFAN_F: return OBJ_EVENT_GFX_POKEFAN_F;
    case TRAINER_PIC_PSYCHIC_M: return OBJ_EVENT_GFX_PSYCHIC_M;
    case TRAINER_PIC_GENTLEMAN: return OBJ_EVENT_GFX_GENTLEMAN;
    case TRAINER_PIC_YOUNGSTER: return OBJ_EVENT_GFX_YOUNGSTER;
    case TRAINER_PIC_SCHOOL_KID_M: return OBJ_EVENT_GFX_SCHOOL_KID_M;
    case TRAINER_PIC_BUG_CATCHER: return OBJ_EVENT_GFX_BUG_CATCHER;
    case TRAINER_PIC_LASS: return OBJ_EVENT_GFX_LASS;
    case TRAINER_PIC_CAMPER: return OBJ_EVENT_GFX_CAMPER;
    case TRAINER_PIC_PICNICKER: return OBJ_EVENT_GFX_PICNICKER;
    case TRAINER_PIC_FISHERMAN: return OBJ_EVENT_GFX_FISHERMAN;
    case TRAINER_PIC_CYCLING_TRIATHLETE_M: return OBJ_EVENT_GFX_CYCLING_TRIATHLETE_M;
    case TRAINER_PIC_RUNNING_TRIATHLETE_F: return OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F;
    case TRAINER_PIC_SWIMMER_M: return OBJ_EVENT_GFX_SWIMMER_M_LAND;
    case TRAINER_PIC_SWIMMING_TRIATHLETE_F:
    case TRAINER_PIC_SWIMMER_F: return OBJ_EVENT_GFX_SWIMMER_F_LAND;
    case TRAINER_PIC_NINJA_BOY: return OBJ_EVENT_GFX_NINJA_BOY;
    case TRAINER_PIC_SAILOR: return OBJ_EVENT_GFX_SAILOR;
    case TRAINER_PIC_BIKER_FRLG: return OBJ_EVENT_GFX_BIKER;
    case TRAINER_PIC_ROCKER_FRLG: return OBJ_EVENT_GFX_ROCKER;
    case TRAINER_PIC_SCIENTIST_FRLG: return OBJ_EVENT_GFX_SCIENTIST;
    case TRAINER_PIC_CHANNELER_FRLG: return OBJ_EVENT_GFX_CHANNELER;
    case TRAINER_PIC_YOUNGSTER_FRLG: return OBJ_EVENT_GFX_YOUNGSTER_FRLG;
    case TRAINER_PIC_GENTLEMAN_FRLG: return OBJ_EVENT_GFX_GENTLEMAN_FRLG;
    default: return trainer->gender == TRAINER_GENDER_FEMALE ? OBJ_EVENT_GFX_COOLTRAINER_F : OBJ_EVENT_GFX_COOLTRAINER_M;
    }
}

void PrepareDraftHouseOpponent(void)
{
    static const u8 quarterfinal[] = _("Quarterfinal");
    static const u8 semifinal[] = _("Semifinal");
    static const u8 final[] = _("Final");
    const struct Trainer *trainer = GetDraftHouseOpponent();
    VarSet(VAR_OBJ_GFX_ID_F, GetDraftHouseOpponentGraphics(trainer));
    StringCopy(gStringVar1, trainer->trainerName);
    u32 roundSize = sDraftHouseGauntlet.roundSize;
    StringCopy(gStringVar2, roundSize == 8 ? quarterfinal : roundSize == 4 ? semifinal : final);
}

void StartDraftHouseGame(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    u32 opponentSlot = GetDraftHouseOpponentSlot();
    const struct Trainer *opponent = GetDraftHouseOpponent();

    memcpy(gauntlet->originalParty, gParties[B_TRAINER_PLAYER], sizeof(gauntlet->originalParty));
    gauntlet->originalPartyCount = gPartiesCount[B_TRAINER_PLAYER];
    gauntlet->partyReplaced = TRUE;
    memcpy(gParties[B_TRAINER_PLAYER], gauntlet->draftParty, sizeof(gauntlet->draftParty));
    gPartiesCount[B_TRAINER_PLAYER] = PARTY_SIZE;

    ZeroEnemyPartyMons();
    for (u32 round = 0; round < PARTY_SIZE; round++)
    {
        u32 index = round * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(round, opponentSlot);
        u32 slot = gauntlet->picks[index];
        GenerateDraftHouseRosterMon(&gParties[B_TRAINER_OPPONENT_A][round], gauntlet->boardMons[slot], slot, opponentSlot, opponent);
    }
    CalculateEnemyPartyCount();

    gBattleOutcome = 0;
    gPartnerTrainerId = PARTNER_NONE;
    gBattleEnvironment = BattleSetup_GetEnvironmentId();
    BXPY_InitDraftHouse();
}

void RestoreDraftHousePlayerParty(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    if (!gauntlet->partyReplaced)
        return;

    memcpy(gParties[B_TRAINER_PLAYER], gauntlet->originalParty, sizeof(gauntlet->originalParty));
    gPartiesCount[B_TRAINER_PLAYER] = gauntlet->originalPartyCount;
    gauntlet->partyReplaced = FALSE;
}

static void AdvanceDraftHouseBracket(struct DraftHouseGauntlet *gauntlet)
{
    // Resolve offscreen CPU series so each successive opponent comes from the correct bracket branch.
    for (u32 i = 0; i < gauntlet->roundSize; i += 2)
    {
        if (i == (gauntlet->playerPosition & ~1))
        {
            gauntlet->entrants[i / 2] = gauntlet->playerSlot;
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
    gauntlet->playerWins = gauntlet->opponentWins = 0;
}

u16 RecordDraftHouseGame(void)
{
    struct DraftHouseGauntlet *gauntlet = &sDraftHouseGauntlet;
    RestoreDraftHousePlayerParty();
    switch (gBattleOutcome)
    {
    case B_OUTCOME_WON:
        gauntlet->playerWins++;
        break;
    case B_OUTCOME_LOST:
    case B_OUTCOME_FORFEITED:
        gauntlet->opponentWins++;
        break;
    default:
        return DRAFT_HOUSE_GAME_ABORTED;
    }

    ConvertIntToDecimalStringN(gStringVar1, gauntlet->playerWins, STR_CONV_MODE_LEFT_ALIGN, 1);
    ConvertIntToDecimalStringN(gStringVar2, gauntlet->opponentWins, STR_CONV_MODE_LEFT_ALIGN, 1);
    if (gauntlet->opponentWins == DRAFT_HOUSE_WINS_PER_MATCH)
        return DRAFT_HOUSE_MATCH_LOST;
    if (gauntlet->playerWins < DRAFT_HOUSE_WINS_PER_MATCH)
        return DRAFT_HOUSE_GAME_REMATCH;
    AdvanceDraftHouseBracket(gauntlet);
    return gauntlet->roundSize == 1 ? DRAFT_HOUSE_BRACKET_WON : DRAFT_HOUSE_MATCH_WON;
}

void FinishDraftHouseGauntlet(void)
{
    RestoreDraftHousePlayerParty();
    VarSet(VAR_OBJ_GFX_ID_F, sDraftHouseGauntlet.previousOpponentGfx);
    sDraftHouseGauntlet.roundSize = 0;
    SetWarpDestinationToHealLocation(HEAL_LOCATION_OUTDOOR);
    DoWarp();
}

static void CB2_DraftHouse(void)
{
    if (!gPaletteFade.active)
    {
        if (sDraftHouse->transition == DRAFT_HOUSE_ENTER_ROOM)
        {
            EnterDraftHouseRoom();
            return;
        }
        if (sDraftHouse->transition == DRAFT_HOUSE_COMPLETE)
        {
            if (IsFanfareTaskInactive())
            {
                PlaySE(SE_EXIT);
                BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
                sDraftHouse->transition = DRAFT_HOUSE_ENTER_ROOM;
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
            ChangeDraftHousePage(0);
        }
        else if (JOY_NEW(R_BUTTON))
        {
            ChangeDraftHousePage(1);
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
