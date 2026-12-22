#include "global.h"
#include "draft_house.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "bg.h"
#include "bxpy.h"
#include "config_changes.h"
#include "debug.h"
#include "decompress.h"
#include "dma3.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "heal_location.h"
#include "item.h"
#include "m4a.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_storage_system.h"
#include "pokemon_summary_screen.h"
#include "swsh_storage_system.h"
#include "swsh_summary_screen.h"
#include "random.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text_window.h"
#include "trainer.h"
#include "trainer_slide.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/characters.h"
#include "test/test.h"
#include "constants/heal_locations.h"
#include "constants/event_objects.h"
#include "constants/maps.h"
#include "constants/pokemon_icon.h"
#include "../src/data/frontiermons.h"
#include "../src/data/frontiertrainers.h"

static const u16 sExpectedDraftBoardPalette[] = INCGFX_U16("graphics/frontier/draft_house/board.png", ".gbapal");
static const u32 sExpectedDraftBoardTiles[] = INCGFX_U32("graphics/frontier/draft_house/board.png", ".4bpp.lz");
static const u8 sExpectedDraftOrderIcon[] = INCGFX_U8("graphics/frontier/draft_house/trainericon.png", ".4bpp");
static const u16 sExpectedDraftOrderPalette[] = INCGFX_U16("graphics/frontier/draft_house/trainericon.png", ".gbapal");
static ALIGNED(8) EWRAM_DATA u8 sDraftHouseTestStack[8192] = {0};

#define DRAFT_HOUSE_CURSOR_TEMPLATE (SWSH_STORAGE_SYSTEM ? &gSwShStorageCursorSpriteTemplate : &gStorageHandCursorSpriteTemplate)

static void DraftHouseFrame(u16 keys)
{
    gMain.newKeys = keys;
    gMain.newAndRepeatedKeys = keys;
    gMain.callback2();
    MapMusicMain();
    // The real VBlank interrupt must not reenter these synchronous transfers.
    u16 ime = REG_IME;
    REG_IME = 0;
    if (gMain.vblankCallback != NULL)
        gMain.vblankCallback();
    ProcessDma3Requests();
    REG_IME = ime;
}

static void DraftHouseRoomFrame(u16 keys)
{
    gMain.newKeys = keys;
    gMain.heldKeys = keys;
    if (gMain.callback1 != NULL)
        gMain.callback1();
    DraftHouseFrame(keys);
}

static void FinishDraftHouseFade(void)
{
    for (u32 frame = 0; gPaletteFade.active; frame++)
    {
        EXPECT_LT(frame, 128);
        DraftHouseFrame(0);
    }
}

static void ExpectDraftHousePage(u32 page)
{
    bool8 occupied[24] = {0};
    u32 count = 0;

    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse || gSprites[i].invisible || gSprites[i].x == 224
            || gSprites[i].template == DRAFT_HOUSE_CURSOR_TEMPLATE)
            continue;

        struct Sprite *sprite = &gSprites[i];
        EXPECT_EQ((u32)sprite->oam.priority, 0);
        EXPECT_GE(sprite->x, 32);
        EXPECT_LE(sprite->x, 192);
        EXPECT_GE(sprite->y, 32);
        EXPECT_LE(sprite->y, 128);
        EXPECT_EQ((sprite->x - 32) % 32, 0);
        EXPECT_EQ((sprite->y - 32) % 32, 0);
        u32 slot = (sprite->y - 32) / 32 * 6 + (sprite->x - 32) / 32;
        EXPECT(!occupied[slot]);
        occupied[slot] = TRUE;
        count++;
    }
    EXPECT_EQ(count, ARRAY_COUNT(occupied));

    // Keep the page number in the bottom page controls.
    EXPECT_EQ(gWindows[0].window.tilemapLeft, 13);
    EXPECT_EQ(gWindows[0].window.tilemapTop, 18);
    EXPECT_EQ(gWindows[0].window.bg, 2);
    EXPECT_EQ(gPlttBufferUnfaded[BG_PLTT_ID(3) + 1], RGB_BLACK);
    // Text must never overwrite any color from an updated board palette.
    for (u32 i = 0; i < ARRAY_COUNT(sExpectedDraftBoardPalette); i++)
        EXPECT_EQ(gPlttBufferUnfaded[BG_PLTT_ID(2) + i], sExpectedDraftBoardPalette[i]);
    u32 ink = 0;
    for (u32 y = 0; y < 16; y++)
    {
        for (u32 x = 0; x < 16; x++)
        {
            u32 offset = ((y / 8) * 2 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2;
            u32 pixel = (gWindows[0].tileData[offset] >> ((x % 2) * 4)) & 0xF;
            if (pixel == 0)
                continue;
            EXPECT_EQ(pixel, 1);
            EXPECT_GE(x, 3);
            EXPECT_LE(x, 12);
            EXPECT_GE(y, 7);
            EXPECT_LE(y, 13);
            ink++;
        }
    }
    EXPECT_GT(ink, 0);
    // The leftmost top pixel distinguishes 1 from 2, including after returning.
    u32 firstPixel = (gWindows[0].tileData[7 * 4 + 3] >> 4) & 0xF;
    EXPECT_EQ(firstPixel, page);
}

static void ExpectDraftHouseCursorAt(s16 iconX, s16 iconY)
{
    u32 count = 0;

    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        const struct Sprite *sprite = &gSprites[i];
        if (!sprite->inUse || sprite->template != DRAFT_HOUSE_CURSOR_TEMPLATE)
            continue;

        EXPECT(!sprite->invisible);
        EXPECT_EQ(sprite->x, iconX);
        EXPECT_EQ(sprite->y, iconY - 12);
        EXPECT_EQ((u32)sprite->oam.priority, 0);
        EXPECT_EQ(sprite->subpriority, 0);
        count++;
    }

    EXPECT_EQ(count, 1);
}

static void ExpectDraftHouseOrder(u32 playerSlot, u32 viewedSlot)
{
    const struct Window *window = &gWindows[1];
    EXPECT_EQ(window->window.bg, 2);
    EXPECT_EQ(window->window.tilemapLeft, 0);
    EXPECT_EQ(window->window.tilemapTop, 2);
    EXPECT_EQ(window->window.width, 2);
    EXPECT_EQ(window->window.height, 16);
    u16 paletteStart = BG_PLTT_ID(window->window.paletteNum);
    for (u32 index = 0; index < ARRAY_COUNT(sExpectedDraftOrderPalette); index++)
        EXPECT_EQ(gPlttBufferUnfaded[paletteStart + index], index == 9 ? RGB_BLACK : sExpectedDraftOrderPalette[index]);

    VBlankIntrWait();
    const u16 *tilemap = (const u16 *)BG_SCREEN_ADDR(19);
    const u16 tileStart = GetBgAttribute(2, BG_ATTR_BASETILE) + window->window.baseBlock;
    const u16 paletteBits = window->window.paletteNum << 12;
    for (u32 row = 0; row < 16; row++)
        for (u32 column = 0; column < 2; column++)
            EXPECT_EQ(tilemap[(row + 2) * 32 + column], (tileStart + row * 2 + column) | paletteBits);
    const void *tilesInVram = (const void *)(BG_CHAR_ADDR(2) + tileStart * TILE_SIZE_4BPP);
    EXPECT_EQ(memcmp(tilesInVram, window->tileData, 8 * sizeof(sExpectedDraftOrderIcon)), 0);

    for (u32 slot = 0; slot < 8; slot++)
    {
        const u8 *tiles = window->tileData + slot * sizeof(sExpectedDraftOrderIcon);
        u32 left = 16, right = 0, top = 16, bottom = 0;
        for (u32 y = 0; y < 16; y++)
        {
            for (u32 x = 0; x < 16; x++)
            {
                u32 offset = ((y / 8) * 2 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2;
                u32 shift = (x % 2) * 4;
                u32 pixel = (tiles[offset] >> shift) & 0xF;
                u32 original = (sExpectedDraftOrderIcon[offset] >> shift) & 0xF;
                if (pixel == 9)
                {
                    EXPECT_EQ(original, 1);
                    left = min(left, x);
                    right = max(right, x);
                    top = min(top, y);
                    bottom = max(bottom, y);
                }
                else
                {
                    if (original == 1)
                        EXPECT_EQ(pixel, slot + 1);
                    else
                        EXPECT_EQ(pixel, slot != viewedSlot && original == 15 ? 10 : original);
                }
            }
        }
        EXPECT_EQ(left, slot == playerSlot ? 6 : 3);
        EXPECT_EQ(right, slot == playerSlot ? 9 : 11);
        EXPECT_EQ(top, 5);
        EXPECT_EQ(bottom, 11);
    }
}

static void ExpectDraftHouseViewedSlot(u32 viewedSlot)
{
    for (u32 slot = 0; slot < 8; slot++)
    {
        const u8 *tiles = gWindows[1].tileData + slot * sizeof(sExpectedDraftOrderIcon);
        bool32 active = FALSE;
        for (u32 i = 0; i < sizeof(sExpectedDraftOrderIcon); i++)
            active |= (tiles[i] >> 4) == 15 || (tiles[i] & 0xF) == 15;
        EXPECT_EQ(active, slot == viewedSlot);
    }
}

static void ExpectDraftHouseTurn(u32 playerSlot, u32 activeSlot)
{
    static const u8 player[] = _("Your{CLEAR 1}Go!");
    static const u8 cpu[] = _("C1{SHIFT_DOWN 2}'{SHIFT_DOWN 0}s{CLEAR 1}Go!");
    static const u8 complete[] = _("Done!");
    static const u8 colors[] = {0, 1, 0};
    u8 cpuLabel[sizeof(cpu)];
    memcpy(cpuLabel, cpu, sizeof(cpu));
    cpuLabel[1] = CHAR_1 + activeSlot;
    const u8 *label = activeSlot == playerSlot ? player : activeSlot < 8 ? cpuLabel : complete;

    struct Window *window = &gWindows[3];
    EXPECT_EQ(window->window.tilemapLeft, 11);
    EXPECT_EQ(window->window.tilemapTop, 0);
    ALIGNED(4) u8 expected[6 * 2 * TILE_SIZE_4BPP] = {0};
    u8 *actual = window->tileData;
    window->tileData = expected;
    u32 x = 25 - GetStringWidth(FONT_SMALL_NARROWER, label, 0) / 2;
    AddTextPrinterParameterized3(3, FONT_SMALL_NARROWER, x, 0, colors, TEXT_SKIP_DRAW, label);
    ScrollWindow(3, 0, activeSlot < 8 ? 1 : 2, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    window->tileData = actual;
    EXPECT_EQ(memcmp(actual, expected, sizeof(expected)), 0);
    for (u32 row = 0; row < 16; row++)
    {
        for (u32 col = 0; col < 48; col++)
        {
            u32 offset = (row / 8 * 6 + col / 8) * TILE_SIZE_4BPP + row % 8 * 4 + col % 8 / 2;
            if (((actual[offset] >> (4 * (col % 2))) & 0xF) != 0)
            {
                EXPECT_GE(col, 8);
                EXPECT_LE(col, 41);
                EXPECT_GE(row, activeSlot < 8 ? 3 : 2);
                EXPECT_LE(row, activeSlot < 8 ? 10 : 9);
            }
        }
    }
    VBlankIntrWait();
    const u16 *tilemap = (const u16 *)BG_SCREEN_ADDR(19);
    const u16 firstTile = GetBgAttribute(2, BG_ATTR_BASETILE) + window->window.baseBlock;
    EXPECT_EQ(tilemap[11], firstTile | (window->window.paletteNum << 12));
    EXPECT_EQ(memcmp((const void *)(BG_CHAR_ADDR(2) + firstTile * TILE_SIZE_4BPP), actual, sizeof(expected)), 0);
}

static const struct Sprite *GetDraftHouseIconAt(s16 x, s16 y)
{
    for (u32 i = 0; i < MAX_SPRITES; i++)
        if (gSprites[i].inUse && !gSprites[i].invisible && gSprites[i].x == x && gSprites[i].y == y)
            return &gSprites[i];

    EXPECT(FALSE);
    return NULL;
}

static u8 GetDraftHouseIconPixel(const u8 *tiles, u32 x, u32 y)
{
    u32 offset = (y / 8 * 4 + x / 8) * TILE_SIZE_4BPP + y % 8 * 4 + x % 8 / 2;
    return (tiles[offset] >> (4 * (x % 2))) & 0xF;
}

static void ExpectDraftHouseRoster(const enum Species *species, u32 count)
{
    u32 row = 0;

    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        const struct Sprite *sprite = &gSprites[i];
        if (!sprite->inUse || sprite->invisible || sprite->x != 224 || sprite->template == DRAFT_HOUSE_CURSOR_TEMPLATE)
            continue;

        EXPECT_LT(row, count);
        EXPECT_EQ((u32)sprite->oam.shape, SPRITE_SHAPE(32x32));
        EXPECT_EQ((u32)sprite->oam.size, SPRITE_SIZE(32x32));
        EXPECT(sprite->animPaused);
        EXPECT(sprite->callback == SpriteCallbackDummy);
        EXPECT_EQ(GetSpritePaletteTagByPaletteNum(sprite->oam.paletteNum), POKE_ICON_BASE_PAL_TAG + GetValidMonIconPalIndex(species[row]));

        const u8 *tiles = (const u8 *)OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP;
        ALIGNED(4) u8 original[32 * 32 / 2];
        RlFastUncomp(GetMonIconPtr(species[row], 0), original, 0, sizeof(original));
        s32 bottom = -1;
        for (u32 y = 0; y < 32; y++)
        {
            for (u32 x = 0; x < 32; x++)
            {
                u8 actual = GetDraftHouseIconPixel(tiles, x, y);
                u8 expected = 0;
                if (x >= 4 && x < 28 && y >= 4 && y < 28)
                    expected = GetDraftHouseIconPixel(original, ((x - 4) * 4 + 2) / 3, ((y - 4) * 4 + 2) / 3);
                EXPECT_EQ(actual, expected);
                if (actual != 0)
                    bottom = y;
            }
        }
        EXPECT_GE(bottom, 0);
        EXPECT_EQ(sprite->y - 16 + bottom, 28 + 26 * (s32)row);
        row++;
    }
    EXPECT_EQ(row, count);
}

static void ExpectDraftHouseMenuWindow(u32 windowId, bool32 open)
{
    VBlankIntrWait();
    const struct WindowTemplate *window = &gWindows[windowId].window;
    const u16 *map = (const u16 *)BG_SCREEN_ADDR(19);
    u16 framePalette = map[(window->tilemapTop - 1) * 32 + window->tilemapLeft - 1] >> 12;
    u16 textPalette = map[window->tilemapTop * 32 + window->tilemapLeft] >> 12;
    if (open)
    {
        EXPECT_EQ(textPalette, window->paletteNum);
        EXPECT_NE(framePalette, textPalette);
        for (u32 color = 0; color < STD_WINDOW_PALETTE_SIZE / sizeof(u16); color++)
            EXPECT_EQ(gPlttBufferUnfaded[BG_PLTT_ID(textPalette) + color], gStandardMenuPalette[color]);
        const u16 *frameColors = GetWindowFrameTilesPal(gSaveData.optionsWindowFrameType)->pal;
        for (u32 color = 0; color < 16; color++)
            EXPECT_EQ(gPlttBufferUnfaded[BG_PLTT_ID(framePalette) + color], frameColors[color]);
    }
    else
    {
        EXPECT_EQ(framePalette, 3);
        EXPECT_EQ(textPalette, 3);
    }
}

static void ExpectDraftHouseMenu(bool32 open)
{
    ExpectDraftHouseMenuWindow(2, open);
}

static void DraftHousePickHoveredMon(void)
{
    DraftHouseFrame(A_BUTTON);
    ExpectDraftHouseMenu(TRUE);
    DraftHouseFrame(DPAD_DOWN);
    DraftHouseFrame(A_BUTTON);
    ExpectDraftHouseMenu(FALSE);
}

static MainCallback OpenDraftHouseTestSummary(u32 window)
{
    MainCallback board = gMain.callback2;
    DraftHouseFrame(A_BUTTON);
    ExpectDraftHouseMenuWindow(window, TRUE);
    DraftHouseFrame(A_BUTTON);
    FinishDraftHouseFade();
    DraftHouseFrame(0);
    EXPECT_NE(gMain.callback2, board);
    DraftHouseFrame(0);
    FinishDraftHouseFade();
    return board;
}

static void CloseDraftHouseTestSummary(MainCallback board, u32 window, u32 expectedIndex)
{
    for (u32 frame = 0; gMain.callback2 != board; frame++)
    {
        EXPECT_LT(frame, 128);
        DraftHouseFrame(frame % 2 ? 0 : B_BUTTON);
    }
    FinishDraftHouseFade();
    EXPECT_EQ(gLastViewedMonIndex, expectedIndex);
    ExpectDraftHouseMenuWindow(window, FALSE);
}

static void CheckDraftHouseSummary(void)
{
    MainCallback board = OpenDraftHouseTestSummary(2);
#if SWSH_SUMMARY_SCREEN
    const u32 indicatorRow = 32;
    const u32 firstIcon = 2;
    const u16 normalTiles[] = {25, 29, 33};
    u16 *header = GetBgTilemapBuffer(2);
    const volatile u16 *displayed = (const volatile u16 *)BG_SCREEN_ADDR(GetBgAttribute(2, BG_ATTR_MAPBASEINDEX));
    for (u32 page = PSS_PAGE_INFO; page < PSS_PAGE_COUNT; page++)
    {
        for (u32 icon = 0; icon < ARRAY_COUNT(normalTiles); icon++)
        {
            u16 tile = normalTiles[icon];
            if (page == icon)
                tile -= 24;
            EXPECT_EQ(displayed[indicatorRow + firstIcon + icon * 2], tile);
        }
        // The read-only summary displays only its three usable pages.
        EXPECT_EQ(displayed[indicatorRow + 1], displayed[indicatorRow]);
        EXPECT_EQ(displayed[indicatorRow + 8], displayed[indicatorRow]);
        EXPECT_EQ(displayed[2 * indicatorRow + 8], displayed[2 * indicatorRow]);
        if (page < PSS_PAGE_BATTLE_MOVES)
        {
            header[indicatorRow + 8] = 45;
            header[2 * indicatorRow + 8] = 47;
            DraftHouseFrame(DPAD_RIGHT);
            for (u32 frame = 0; frame < 48; frame++)
                DraftHouseFrame(0);
        }
    }
#else
    const u32 firstDot = 11;
    const u32 tilesPerRow = 32;
    const u32 unusedDot = firstDot + 2 * PSS_PAGE_COUNT;
    u16 *header = GetBgTilemapBuffer(3);
    const volatile u16 *displayed = (const volatile u16 *)BG_SCREEN_ADDR(GetBgAttribute(3, BG_ATTR_MAPBASEINDEX));

    EXPECT_EQ(displayed[firstDot], 0x4041);
    EXPECT_EQ(displayed[firstDot + 2], 0x4043);
    EXPECT_EQ(displayed[firstDot + 4], 0x4048);
    EXPECT_EQ(displayed[unusedDot], 0x404A);

    for (u32 page = PSS_PAGE_SKILLS; page < PSS_PAGE_COUNT; page++)
    {
        // Simulate the old rightmost dot and verify that scrolling clears both rows of tiles.
        header[unusedDot] = 0x4048;
        header[unusedDot + 1] = 0x4049;
        header[tilesPerRow + unusedDot] = 0x4058;
        header[tilesPerRow + unusedDot + 1] = 0x4059;
        DraftHouseFrame(DPAD_RIGHT);
        for (u32 frame = 0; frame < 12; frame++)
            DraftHouseFrame(0);

        EXPECT_EQ(displayed[firstDot + 2 * page], page == PSS_PAGE_SKILLS ? 0x4041 : 0x404B);
        for (u32 column = unusedDot; column < DISPLAY_WIDTH / TILE_WIDTH; column++)
        {
            EXPECT_EQ(displayed[column], 0x404A);
            EXPECT_EQ(displayed[tilesPerRow + column], 0x405A);
        }
    }
#endif

    DraftHouseFrame(DPAD_UP);
    DraftHouseFrame(DPAD_DOWN);
    CloseDraftHouseTestSummary(board, 2, 0);
}

// The synchronous test runner leaves less IWRAM stack room than the game loop.
// The draft and summary callbacks need room for graphics decompression without
// overwriting the IWRAM window buffers. Switch before allocating test locals.
static NAKED void RunDraftHouseTestWithStack(void (*test)(void), void *stackTop)
{
    asm("push {r4, lr}\n"
        "mov r4, sp\n"
        "mov sp, r1\n"
        "ldr r1, =1f + 1\n"
        "mov lr, r1\n"
        "bx r0\n"
        "1:\n"
        "mov sp, r4\n"
        "pop {r4}\n"
        "pop {r0}\n"
        "bx r0\n"
        ".pool");
}

#if SWSH_PARTY_MENU && SWSH_SUMMARY_SCREEN
static void ExpectSwShAbilityThirdLine(void)
{
    for (u32 i = 0; i < WINDOWS_MAX; i++)
    {
        const struct Window *window = &gWindows[i];
        if (window->tileData == NULL || window->window.bg != 0
            || window->window.tilemapLeft != 1 || window->window.tilemapTop != 11)
            continue;

        EXPECT_EQ(window->window.height, 7);
        u32 rowBytes = window->window.width * TILE_SIZE_4BPP;
        const u8 *lastRow = window->tileData + (window->window.height - 1) * rowBytes;
        for (u32 col = 0; col < rowBytes; col++)
        {
            if ((lastRow[col] & 0xF) == 4 || (lastRow[col] >> 4) == 4)
                return;
        }
        break;
    }
    EXPECT(FALSE);
}

static void CheckSwShAbilityDisplays(void)
{
    MainCallback previous = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback;
    IntrCallback hblank = gMain.hblankCallback;
    const enum Ability abilities[] = {ABILITY_STATIC, ABILITY_PEAK_VOLTAGE, ABILITY_NONE, ABILITY_MINDLESS_RAMPAGE};
    enum Item meteorite = ITEM_APEX_METEORITE;
    u8 abilitySlot = 0;

    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 50, 0, OTID_STRUCT_PRESET(0));
    gParties[B_TRAINER_PLAYER][1] = gParties[B_TRAINER_PLAYER][0];
    CreateMon(&gParties[B_TRAINER_PLAYER][2], SPECIES_REGIGIGAS, 50, 0, OTID_STRUCT_PRESET(0));
    CreateMon(&gParties[B_TRAINER_PLAYER][3], SPECIES_GYARADOS, 50, 0, OTID_STRUCT_PRESET(0));
    for (u32 i = 0; i < ARRAY_COUNT(abilities); i++)
        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_ABILITY_NUM, &abilitySlot);
    SetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HELD_ITEM, &meteorite);
    SetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_HELD_ITEM, &meteorite);
    SetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_HELD_ITEM, &meteorite);
    gPartiesCount[B_TRAINER_PLAYER] = ARRAY_COUNT(abilities);

    memcpy(gBattlePartyCurrentOrder, (const u8[]){0x01, 0x23, 0x45}, sizeof(gBattlePartyCurrentOrder));
    OpenPartyMenuInBattle(PARTY_ACTION_CHOOSE_MON);
    gPartyMenu.exitCallback = previous;
    for (u32 i = 0; i < ARRAY_COUNT(abilities); i++)
    {
        gLastUsedAbility = ABILITY_ILLUSION;
        DraftHouseFrame(i == 0 ? 0 : DPAD_DOWN);
        for (u32 frame = 0; frame < 72; frame++)
            DraftHouseFrame(0);
        EXPECT_EQ(gLastUsedAbility, abilities[i]);
    }
    for (u32 frame = 0; gMain.callback2 != previous; frame++)
    {
        EXPECT_LT(frame, 96);
        DraftHouseFrame(frame == 0 ? B_BUTTON : 0);
    }

    ShowPokemonSummaryScreen(SUMMARY_MODE_LOCK_MOVES, gParties[B_TRAINER_PLAYER], 0, ARRAY_COUNT(abilities) - 1, previous);
    DraftHouseFrame(0);
    FinishDraftHouseFade();
    for (u32 i = 0; i < ARRAY_COUNT(abilities); i++)
    {
        gLastUsedAbility = ABILITY_ILLUSION;
        DraftHouseFrame(i == 0 ? DPAD_RIGHT : DPAD_DOWN);
        for (u32 frame = 0; frame < 72; frame++)
            DraftHouseFrame(0);
        EXPECT_EQ(gLastUsedAbility, abilities[i]);
    }
    ExpectSwShAbilityThirdLine();
    for (u32 frame = 0; gMain.callback2 != previous; frame++)
    {
        EXPECT_LT(frame, 96);
        DraftHouseFrame(frame == 0 ? B_BUTTON : 0);
    }
    SetVBlankCallback(vblank);
    SetHBlankCallback(hblank);
}

TEST("SwSh party and summary screens resolve the ability from the held Meteorite")
{
    ASSUME(GetSpeciesApexAbility(SPECIES_REGIGIGAS) == ABILITY_NONE);
    RunDraftHouseTestWithStack(CheckSwShAbilityDisplays, sDraftHouseTestStack + sizeof(sDraftHouseTestStack));
}
#endif

static u32 GetDraftHouseTestPage(void)
{
    return (gWindows[0].tileData[7 * 4 + 3] >> 4) & 0xF;
}

static const struct Sprite *GetDraftHouseTestCursor(void)
{
    for (u32 i = 0; i < MAX_SPRITES; i++)
        if (gSprites[i].inUse && gSprites[i].template == DRAFT_HOUSE_CURSOR_TEMPLATE)
            return &gSprites[i];

    EXPECT(FALSE);
    return NULL;
}

static const struct Sprite *GetDraftHousePageIcon(u32 slot)
{
    return GetDraftHouseIconAt(32 + slot % 6 * 32, 32 + slot / 6 * 32);
}

static void MoveDraftHouseTestCursorTo(u32 slot)
{
    u32 page = slot / 24;
    u32 cell = slot % 24;
    if (GetDraftHouseTestPage() != page)
        DraftHouseFrame(page == 0 ? L_BUTTON : R_BUTTON);
    EXPECT_EQ(GetDraftHouseTestPage(), page);

    const struct Sprite *cursor = GetDraftHouseTestCursor();
    s16 x = 32 + cell % 6 * 32;
    s16 y = 20 + cell / 6 * 32;
    for (u32 steps = 0; cursor->x != x; steps++)
    {
        EXPECT_LT(steps, 6);
        DraftHouseFrame(cursor->x < x ? DPAD_RIGHT : DPAD_LEFT);
    }
    for (u32 steps = 0; cursor->y != y; steps++)
    {
        EXPECT_LT(steps, 4);
        DraftHouseFrame(cursor->y < y ? DPAD_DOWN : DPAD_UP);
    }
    ExpectDraftHouseCursorAt(x, y + 12);
}

static void ExpectDraftHouseRosterCursorAt(u32 row)
{
    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        const struct Sprite *sprite = &gSprites[i];
        if (!sprite->inUse || sprite->invisible || sprite->x != 224 || sprite->template == DRAFT_HOUSE_CURSOR_TEMPLATE)
            continue;
        if (row-- == 0)
        {
            ExpectDraftHouseCursorAt(224, sprite->y);
            return;
        }
    }
    EXPECT(FALSE);
}

static void CheckDraftHouseRosterSummary(void)
{
    MainCallback board = OpenDraftHouseTestSummary(4);
    DraftHouseFrame(DPAD_DOWN);
    CloseDraftHouseTestSummary(board, 4, 1);
}

static void CheckDraftHouseRosterMenu(void)
{
    MoveDraftHouseTestCursorTo(5);
    DraftHouseFrame(DPAD_RIGHT);
    ExpectDraftHouseRosterCursorAt(0);
    EXPECT(GetDraftHousePageIcon(5)->callback == SpriteCallbackDummy);
    DraftHouseFrame(DPAD_UP);
    ExpectDraftHouseRosterCursorAt(0);
    DraftHouseFrame(DPAD_DOWN);
    ExpectDraftHouseRosterCursorAt(1);
    DraftHouseFrame(DPAD_DOWN);
    ExpectDraftHouseRosterCursorAt(1);

    DraftHouseFrame(A_BUTTON);
    ExpectDraftHouseMenuWindow(4, TRUE);
    EXPECT_EQ(gWindows[4].window.height, 4);
    DraftHouseFrame(DPAD_DOWN);
    DraftHouseFrame(A_BUTTON); // Exit
    ExpectDraftHouseMenuWindow(4, FALSE);
    ExpectDraftHouseRosterCursorAt(1);

    DraftHouseFrame(R_BUTTON);
    ExpectDraftHousePage(1);
    ExpectDraftHouseRosterCursorAt(1);
    DraftHouseFrame(DPAD_UP);
    ExpectDraftHouseRosterCursorAt(0);
    CheckDraftHouseRosterSummary();
    ExpectDraftHouseRosterCursorAt(1);
    ExpectDraftHousePage(1);
    DraftHouseFrame(DPAD_LEFT);
    ExpectDraftHouseCursorAt(192, 32);
}

static void ReadDraftHousePage(enum FrontierMonId *board, u32 page)
{
    EXPECT_EQ(GetDraftHouseTestPage(), page);
    for (u32 slot = 0; slot < 24; slot++)
    {
        const struct Sprite *icon = GetDraftHousePageIcon(slot);
        u32 id;
        for (id = 0; id < FRONTIER_MON_COUNT; id++)
            if ((const u8 *)icon->images == GetMonIconPtr(gFrontierMons[id].species, 0))
                break;
        EXPECT_LT(id, FRONTIER_MON_COUNT);
        board[page * 24 + slot] = id;
    }
}

static void ExpectDraftHousePickedIcon(const struct Sprite *icon)
{
    EXPECT(icon->callback == SpriteCallbackDummy);
    EXPECT_LT(GetSpritePaletteTagByPaletteNum(icon->oam.paletteNum), POKE_ICON_BASE_PAL_TAG);
    for (u32 color = 1; color < 16; color++)
    {
        u16 rgb = gPlttBufferUnfaded[OBJ_PLTT_ID(icon->oam.paletteNum) + color];
        EXPECT_EQ(GET_R(rgb), GET_G(rgb));
        EXPECT_EQ(GET_G(rgb), GET_B(rgb));
    }
}

static void ExpectDraftHouseClaims(const enum FrontierMonId *board, const bool8 *claimed, u32 page)
{
    ExpectDraftHousePage(page);
    for (u32 slot = 0; slot < 24; slot++)
    {
        u32 id = page * 24 + slot;
        const struct Sprite *icon = GetDraftHousePageIcon(slot);
        EXPECT_EQ((const u8 *)icon->images, GetMonIconPtr(gFrontierMons[board[id]].species, 0));
        if (claimed[id])
            ExpectDraftHousePickedIcon(icon);
        else
            EXPECT_GE(GetSpritePaletteTagByPaletteNum(icon->oam.paletteNum), POKE_ICON_BASE_PAL_TAG);
    }
}

static void CheckDraftHouseMenuAndHover(void)
{
    MoveDraftHouseTestCursorTo(0);
    const struct Sprite *previousIcon = GetDraftHousePageIcon(0);
    u8 previousFrame = previousIcon->animCmdIndex;
    u8 previousDelay = previousIcon->animDelayCounter;
    DraftHouseFrame(DPAD_RIGHT);
    const struct Sprite *hoveredIcon = GetDraftHousePageIcon(1);
    EXPECT(previousIcon->callback == SpriteCallbackDummy);
    EXPECT(hoveredIcon->callback == SpriteCB_MonIcon);
    u8 hoveredFrame = hoveredIcon->animCmdIndex;
    u8 hoveredDelay = hoveredIcon->animDelayCounter;
    DraftHouseFrame(0);
    EXPECT(hoveredIcon->animCmdIndex != hoveredFrame || hoveredIcon->animDelayCounter != hoveredDelay);
    EXPECT_EQ(previousIcon->animCmdIndex, previousFrame);
    EXPECT_EQ((u8)previousIcon->animDelayCounter, previousDelay);

    DraftHouseFrame(A_BUTTON);
    ExpectDraftHouseMenu(TRUE);
    DraftHouseFrame(DPAD_DOWN);
    DraftHouseFrame(DPAD_DOWN);
    DraftHouseFrame(A_BUTTON); // Exit
    ExpectDraftHouseMenu(FALSE);
    DraftHouseFrame(A_BUTTON);
    DraftHouseFrame(B_BUTTON);
    ExpectDraftHouseMenu(FALSE);
    ExpectDraftHouseRoster(NULL, 0);
}

static u32 FindLowestPointsDraftPick(const enum FrontierMonId *board, const bool8 *claimed)
{
    u32 choice = 48;
    for (u32 slot = 0; slot < 48; slot++)
    {
        if (claimed[slot])
            continue;
        if (choice == 48 || gFrontierMonPoints[board[slot]] < gFrontierMonPoints[board[choice]])
            choice = slot;
    }
    EXPECT_LT(choice, 48);
    return choice;
}

static u32 ExpectDraftHouseCpuPick(u32 delay, u32 activeSlot)
{
    const u32 hoverFrames = 12;
    const u32 ticksPerFrame = 4389; // 280896 GBA cycles at the benchmark's 64-cycle prescale.
    u32 waitFrames = delay - hoverFrames;
    const struct Sprite *cursor = GetDraftHouseTestCursor();
    s16 oldX = cursor->x;
    s16 oldY = cursor->y;
    u32 oldPage = GetDraftHouseTestPage();
    struct Benchmark scoringFrame;
    BENCHMARK(&scoringFrame)
        DraftHouseFrame(A_BUTTON | L_BUTTON | R_BUTTON | DPAD_DOWN | SELECT_BUTTON);
    EXPECT_LT((u32)scoringFrame.ticks, ticksPerFrame);
    ExpectDraftHouseMenu(FALSE);
    ExpectDraftHouseViewedSlot(activeSlot);
    for (u32 frame = 1; frame < waitFrames - 1; frame++)
        DraftHouseFrame(0);
    EXPECT_EQ(GetDraftHouseTestPage(), oldPage);
    ExpectDraftHouseCursorAt(oldX, oldY + 12);

    struct Benchmark hoverFrame;
    BENCHMARK(&hoverFrame)
        DraftHouseFrame(0);
    EXPECT_LT((u32)hoverFrame.ticks, 3 * ticksPerFrame);
    cursor = GetDraftHouseTestCursor();
    u32 column = (cursor->x - 32) / 32;
    u32 row = (cursor->y - 20) / 32;
    EXPECT_LT(column, 6);
    EXPECT_LT(row, 4);
    ExpectDraftHouseCursorAt(32 + column * 32, 32 + row * 32);
    u32 cell = row * 6 + column;
    u32 page = GetDraftHouseTestPage();
    const struct Sprite *icon = GetDraftHousePageIcon(cell);
    EXPECT(icon->callback == SpriteCB_MonIcon);
    for (u32 frame = 1; frame < hoverFrames; frame++)
        DraftHouseFrame(0);
    EXPECT(icon->callback == SpriteCB_MonIcon);
    DraftHouseFrame(0);
    ExpectDraftHousePickedIcon(icon);
    return page * 24 + cell;
}

static void ExpectDraftHouseCpuPostPick(u32 delay, u32 playerSlot, u32 activeSlot, const enum Species *roster, u32 count)
{
    ExpectDraftHouseViewedSlot(activeSlot);
    ExpectDraftHouseTurn(playerSlot, activeSlot);
    ExpectDraftHouseRoster(roster, count);

    DraftHouseFrame(SELECT_BUTTON | A_BUTTON | L_BUTTON | R_BUTTON | DPAD_DOWN);
    ExpectDraftHouseMenu(FALSE);
    for (u32 frame = 1; frame < delay - 1; frame++)
        DraftHouseFrame(0);
    ExpectDraftHouseViewedSlot(activeSlot);
    ExpectDraftHouseTurn(playerSlot, activeSlot);
    ExpectDraftHouseRoster(roster, count);

    DraftHouseFrame(0);
}

static void CheckDraftHouseSnake(void)
{
    static const u8 snake[] = {0, 1, 2, 3, 4, 5, 6, 7, 7, 6, 5, 4, 3, 2, 1, 0};
    enum FrontierMonId board[48];
    bool8 claimed[48] = {0};
    enum Species rosters[8][6];
    u8 rosterCounts[8] = {0};
    u32 firstPick = 0;

    ReadDraftHousePage(board, 0);
    DraftHouseFrame(R_BUTTON);
    ReadDraftHousePage(board, 1);
    DraftHouseFrame(R_BUTTON); // R selects page two again.
    ExpectDraftHousePage(1);
    DraftHouseFrame(L_BUTTON);
    ExpectDraftHousePage(0);
    EXPECT_NE(board[0], FRONTIER_MON_RILLABOOM);
    for (u32 i = 0; i < 48; i++)
        for (u32 j = 0; j < i; j++)
            EXPECT_NE(SpeciesToNationalPokedexNum(gFrontierMons[board[i]].species),
                      SpeciesToNationalPokedexNum(gFrontierMons[board[j]].species));

    CheckDraftHouseMenuAndHover();
    MoveDraftHouseTestCursorTo(5);
    DraftHouseFrame(DPAD_RIGHT);
    ExpectDraftHouseCursorAt(192, 32);

    for (u32 turn = 0; turn < 48; turn++)
    {
        u32 activeSlot = snake[turn % ARRAY_COUNT(snake)];
        ExpectDraftHouseViewedSlot(activeSlot);
        ExpectDraftHouseTurn(0, activeSlot);
        ExpectDraftHouseRoster(rosters[activeSlot], rosterCounts[activeSlot]);

        u32 slot;
        if (activeSlot == 0)
        {
            slot = FindLowestPointsDraftPick(board, claimed);
            u32 rosterCount = rosterCounts[0];
            if (rosterCount == 0)
            {
                // Leave a different roster on screen when handing off to the first CPU.
                DraftHouseFrame(SELECT_BUTTON);
                DraftHouseFrame(SELECT_BUTTON);
                ExpectDraftHouseViewedSlot(2);
                ExpectDraftHouseTurn(0, 0);
            }
            else if (rosterCount == 1)
            {
                MoveDraftHouseTestCursorTo(firstPick);
                DraftHouseFrame(A_BUTTON);
                ExpectDraftHouseMenu(FALSE);
                ExpectDraftHousePickedIcon(GetDraftHousePageIcon(firstPick % 24));
                MoveDraftHouseTestCursorTo(slot);
                CheckDraftHouseSummary();
                EXPECT_EQ(GetDraftHouseTestPage(), slot / 24);
                ExpectDraftHouseClaims(board, claimed, slot / 24);
                ExpectDraftHouseRoster(rosters[0], rosterCount);
                EXPECT_EQ(GetCurrentMapMusic(), MUS_CASINO_NIGHT);

                // Inspect an opponent's roster, then pick without cycling back first.
                DraftHouseFrame(SELECT_BUTTON);
                ExpectDraftHouseRoster(rosters[1], rosterCounts[1]);
                CheckDraftHouseRosterMenu();
                ExpectDraftHouseViewedSlot(1);
                ExpectDraftHouseTurn(0, 0);
            }
            else if (rosterCount == 2)
            {
                CheckDraftHouseRosterMenu();
                ExpectDraftHouseRoster(rosters[0], rosterCount);
                ExpectDraftHouseTurn(0, activeSlot);
            }
            MoveDraftHouseTestCursorTo(slot);
            DraftHousePickHoveredMon();
            ExpectDraftHousePickedIcon(GetDraftHousePageIcon(slot % 24));
            if (rosterCount == 0)
                firstPick = slot;
        }
        else
        {
            slot = ExpectDraftHouseCpuPick(24, activeSlot);
        }
        EXPECT_LT(slot, ARRAY_COUNT(claimed));
        EXPECT(!claimed[slot]);
        claimed[slot] = TRUE;
        rosters[activeSlot][rosterCounts[activeSlot]++] = gFrontierMons[board[slot]].species;
        if (activeSlot != 0)
            ExpectDraftHouseCpuPostPick(30, 0, activeSlot, rosters[activeSlot], rosterCounts[activeSlot]);
    }

    EXPECT_EQ(rosterCounts[0], 6);
    ExpectDraftHouseViewedSlot(0);
    ExpectDraftHouseTurn(0, 8);
    ExpectDraftHouseRoster(rosters[0], rosterCounts[0]);
    EXPECT_EQ(gMPlayInfo_SE2.songHeader, gSongTable[MUS_OBTAIN_BADGE].header);
    EXPECT_EQ(gWindows[5].window.tilemapTop, 15);
    u8 palette = gWindows[5].window.paletteNum;
    EXPECT_NE(palette, gWindows[2].window.paletteNum);
    EXPECT_EQ(memcmp(&gPlttBufferUnfaded[BG_PLTT_ID(palette)], GetOverworldTextboxPalettePtr(), PLTT_SIZE_4BPP), 0);
    const u8 *dialogTiles = (const u8 *)BG_CHAR_ADDR(GetBgAttribute(2, BG_ATTR_CHARBASEINDEX))
        + GetBgAttribute(2, BG_ATTR_BASETILE) * TILE_SIZE_4BPP;
    EXPECT_EQ(memcmp(dialogTiles, gMessageBox_Gfx, MESSAGE_BOX_TILE_COUNT * TILE_SIZE_4BPP), 0);
    u32 completionColors[4] = {0};
    for (u32 i = 0; i < gWindows[5].window.width * gWindows[5].window.height * TILE_SIZE_4BPP; i++)
    {
        u8 tiles = gWindows[5].tileData[i];
        EXPECT_LT(tiles & 0xF, ARRAY_COUNT(completionColors));
        EXPECT_LT(tiles >> 4, ARRAY_COUNT(completionColors));
        completionColors[tiles & 0xF]++;
        completionColors[tiles >> 4]++;
    }
    EXPECT_GT(completionColors[1], 0);
    EXPECT_GT(completionColors[2], 0);
    EXPECT_GT(completionColors[3], 0);
    for (u32 i = 0; i < ARRAY_COUNT(claimed); i++)
        EXPECT(claimed[i]);
}

static EWRAM_DATA bool8 sDraftHouseTestWins = FALSE;

static void CheckDraftHouseBattlePresentation(const struct Trainer *opponent)
{
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    gBattleResources = AllocZeroed(sizeof(*gBattleResources));
    gBattlersCount = MAX_BATTLERS_COUNT;
    gBattlerPositions[B_BATTLER_0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[B_BATTLER_1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPositions[B_BATTLER_2] = B_POSITION_PLAYER_RIGHT;
    gBattlerPositions[B_BATTLER_3] = B_POSITION_OPPONENT_RIGHT;
    FlagSet(TESTING_FLAG_TRAINER_SLIDES);
    VarSet(TESTING_VAR_TRAINER_SLIDES, TRAINER_SLIDE_BEFORE_FIRST_TURN);
    EXPECT_EQ(ShouldDoTrainerSlide(B_BATTLER_1, TRAINER_SLIDE_BEFORE_FIRST_TURN), TRAINER_SLIDE_TARGET_NONE);
    EXPECT(!AreMultiPartiesHalfTeams());
    FlagClear(TESTING_FLAG_TRAINER_SLIDES);
    VarSet(TESTING_VAR_TRAINER_SLIDES, TRAINER_SLIDE_NONE);

    u8 expected[32];
    u8 *name = StringCopy(expected, COMPOUND_STRING("Winner: "));
    StringCopy(name, gSaveData.playerName);
    gBattleOutcome = B_OUTCOME_WON;
    BufferStringBattle(STRINGID_DRAFTHOUSEWINNER, B_BATTLER_0);
    EXPECT_EQ(StringCompare(expected, gDisplayedStringBattle), 0);
    StringCopy(name, opponent->trainerName);
    gBattleOutcome = B_OUTCOME_LOST;
    BufferStringBattle(STRINGID_DRAFTHOUSEWINNER, B_BATTLER_0);
    EXPECT_EQ(StringCompare(expected, gDisplayedStringBattle), 0);

    gBattleMsgDataPtr = NULL;
    gBattlersCount = 0;
    memset(gBattlerPositions, 0, sizeof(gBattlerPositions));
    FREE_AND_SET_NULL(gBattleResources);
    FREE_AND_SET_NULL(gBattleStruct);
}

static void CheckDraftHouseBracket(void)
{
    // Real warps reset the shared heap. Keep test bookkeeping outside it until the return warp.
    struct FunctionTestRunnerState runnerState = *gFunctionTestRunnerState;
    Free(gFunctionTestRunnerState);
    gFunctionTestRunnerState = &runnerState;
    TestFreeConfigData();
    u8 textSpeed = gSaveData.optionsTextSpeed;
    gSaveData.optionsTextSpeed = OPTIONS_TEXT_SPEED_INSTANT;
    // Leave the draft through its completion sequence, then use the actual room and BXPY scripts.
    MainCallback board = gMain.callback2;
    for (u32 frame = 0; gMain.callback2 == board; frame++)
    {
        EXPECT_LT(frame, 400);
        DraftHouseFrame(B_BUTTON);
    }
    EXPECT_EQ(gMain.callback2, CB2_LoadMap);
    EXPECT_EQ(gSaveData.location.warpId, WARP_ID_PLAYER_1);
    EXPECT_EQ(gSaveData.pos.x, 3);
    EXPECT_EQ(gSaveData.pos.y, 8);

    static const u8 championshipOutcomes[] = {B_OUTCOME_LOST, B_OUTCOME_WON, B_OUTCOME_WON,
                                              B_OUTCOME_WON, B_OUTCOME_WON, B_OUTCOME_WON, B_OUTCOME_WON};
    static const u8 eliminationOutcomes[] = {B_OUTCOME_WON, B_OUTCOME_LOST, B_OUTCOME_LOST};
    const u8 *outcomes = sDraftHouseTestWins ? championshipOutcomes : eliminationOutcomes;
    u32 gameCount = sDraftHouseTestWins ? ARRAY_COUNT(championshipOutcomes) : ARRAY_COUNT(eliminationOutcomes);
    const struct Trainer *opponents[ARRAY_COUNT(championshipOutcomes)];
    for (u32 game = 0; game < gameCount; game++)
    {
        u32 exitFrames = 0;
        bool32 entranceSoundPlayed = FALSE;
        for (u32 frame = 0; gMain.callback2 != BXPY_SetupCallback; frame++)
        {
            EXPECT_LT(frame, 1000);
            // The next opponent must enter before the player acknowledges any dialogue.
            DraftHouseRoomFrame(frame % 2 && !FlagGet(FLAG_TEMP_1) ? A_BUTTON : 0);
            if (FlagGet(FLAG_TEMP_1) && gMPlayInfo_SE1.songHeader == gSongTable[SE_EXIT].header)
                exitFrames++;
            if (!FlagGet(FLAG_TEMP_1) && gMPlayInfo_SE1.songHeader == gSongTable[SE_DOOR].header)
                entranceSoundPlayed = TRUE;
        }
        EXPECT_EQ(gSaveData.location.mapGroup, MAP_GROUP(MAP_DRAFT_HOUSE_ROOM));
        EXPECT_EQ(gSaveData.location.mapNum, MAP_NUM(MAP_DRAFT_HOUSE_ROOM));
        u8 opponentId;
        EXPECT(!TryGetObjectEventIdByLocalIdAndMap(LOCALID_DRAFT_HOUSE_OPPONENT,
                                                   MAP_NUM(MAP_DRAFT_HOUSE_ROOM), MAP_GROUP(MAP_DRAFT_HOUSE_ROOM), &opponentId));
        EXPECT_EQ(gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.x, 6 + MAP_OFFSET);
        EXPECT_EQ(gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.y, 5 + MAP_OFFSET);
        EXPECT_EQ(gObjectEvents[opponentId].currentCoords.x, 10 + MAP_OFFSET);
        EXPECT_EQ(gObjectEvents[opponentId].currentCoords.y, 5 + MAP_OFFSET);
        EXPECT_EQ((u32)gObjectEvents[opponentId].facingDirection, DIR_WEST);
        EXPECT_EQ(TRAINER_BATTLE_PARAM.opponentA, TRAINER_DRAFT_HOUSE);
        EXPECT_EQ(CalculatePartyCount(B_TRAINER_PLAYER), 6);
        EXPECT_EQ(CalculatePartyCount(B_TRAINER_OPPONENT_A), 6);
        for (u32 trainer = B_TRAINER_PLAYER; trainer <= B_TRAINER_OPPONENT_A; trainer++)
        {
            for (u32 slot = 0; slot < PARTY_SIZE; slot++)
            {
                struct Pokemon *mon = &gParties[trainer][slot];
                enum Species species = GetMonData(mon, MON_DATA_SPECIES);
                enum Item item = GetMonData(mon, MON_DATA_HELD_ITEM);
                enum Type expectedTera = TYPE_NONE;
                for (u32 id = 0; id < FRONTIER_MON_COUNT; id++)
                {
                    const struct TrainerMon *set = &gFrontierMons[id];
                    if (set->species == species && set->heldItem == item)
                    {
                        expectedTera = set->teraType ?: TYPE_MYSTERY;
                        break;
                    }
                }
                EXPECT_NE(expectedTera, TYPE_NONE);
                EXPECT_EQ(GetMonData(mon, MON_DATA_TERA_TYPE), expectedTera);
            }
        }
        opponents[game] = GetDraftHouseOpponent();

        if (game > 0 && opponents[game] == opponents[game - 1])
        {
            // The first game against each trainer exercises team selection and the battle transition.
            // For rematches, verify the new preview and resume the field script with the result.
            gBattleOutcome = outcomes[game];
            RestoreDraftHousePlayerParty();
            SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
            continue;
        }

        EXPECT(entranceSoundPlayed);
        if (game > 0)
            EXPECT_GE(exitFrames, 45);

        for (u32 frame = 0; frame < 48; frame++)
            DraftHouseRoomFrame(0);
        EXPECT_EQ(GetSpriteTileStartByTag(BXPY_SPRITETAG_HP) != TAG_NONE, BXPY_SHOW_HP_BARS);
        if (game == 0 && BXPY_OPEN_TEAM_SHEET)
        {
            MainCallback preview = gMain.callback2;
            DraftHouseRoomFrame(DPAD_RIGHT);
            DraftHouseRoomFrame(A_BUTTON);
            for (u32 frame = 0; gMain.callback2 == preview; frame++)
            {
                EXPECT_LT(frame, 120);
                DraftHouseRoomFrame(0);
            }
            for (u32 frame = 0; frame < 48; frame++)
                DraftHouseRoomFrame(0);
#if SWSH_SUMMARY_SCREEN
            // The Montblanc summary places its page icons on BG2.
            const volatile u16 *summary = (const volatile u16 *)BG_SCREEN_ADDR(GetBgAttribute(2, BG_ATTR_MAPBASEINDEX));
            EXPECT_EQ(summary[32 + 2], 1);
#endif
            DraftHouseRoomFrame(DPAD_DOWN);
            for (u32 frame = 0; gMain.callback2 != BXPY_SetupCallback; frame++)
            {
                EXPECT_LT(frame, 160);
                DraftHouseRoomFrame(frame % 2 ? 0 : B_BUTTON);
            }
            EXPECT_EQ(VarGet(VAR_BXPY_MON_INDEX), 1);
            for (u32 frame = 0; frame < 48; frame++)
                DraftHouseRoomFrame(0);
            DraftHouseRoomFrame(DPAD_LEFT);
            DraftHouseRoomFrame(DPAD_UP);
        }
        for (u32 mon = 0; mon < 4; mon++)
        {
            DraftHouseRoomFrame(A_BUTTON);
            DraftHouseRoomFrame(0);
            DraftHouseRoomFrame(A_BUTTON);
            DraftHouseRoomFrame(DPAD_DOWN);
        }
        DraftHouseRoomFrame(START_BUTTON);
        for (u32 frame = 0; gMain.callback2 != CB2_InitBattle; frame++)
        {
            EXPECT_LT(frame, 700);
            DraftHouseRoomFrame(0);
        }
        EXPECT_EQ(CalculatePartyCount(B_TRAINER_PLAYER), 4);
        EXPECT_EQ(CalculatePartyCount(B_TRAINER_OPPONENT_A), 4);
        EXPECT(gBattleTypeFlags & BATTLE_TYPE_DOUBLE_TESTING);
        EXPECT(gBattleTypeFlags & BATTLE_TYPE_DRAFT_HOUSE);
        EXPECT(GetAiFlags(TRAINER_DRAFT_HOUSE, B_BATTLER_1) & AI_FLAG_SMART_TERA);
        if (game == 0)
            CheckDraftHouseBattlePresentation(opponents[game]);

        // Inject results at the battle callback boundary so the test can cover three series.
        gBattleOutcome = outcomes[game];
        SetMainCallback2(gMain.savedCallback);
    }
    EXPECT_EQ(opponents[0], opponents[1]);
    EXPECT_EQ(opponents[1], opponents[2]);
    if (sDraftHouseTestWins)
    {
        EXPECT_NE(opponents[2], opponents[3]);
        EXPECT_EQ(opponents[3], opponents[4]);
        EXPECT_NE(opponents[4], opponents[5]);
        EXPECT_EQ(opponents[5], opponents[6]);
        EXPECT_NE(opponents[0], opponents[6]);
    }

    for (u32 frame = 0; gMain.callback2 != CB2_Overworld || gSaveData.location.mapNum != MAP_NUM(MAP_OUTDOOR)
                           || gSaveData.location.mapGroup != MAP_GROUP(MAP_OUTDOOR) || gPaletteFade.active; frame++)
    {
        EXPECT_LT(frame, 1200);
        DraftHouseRoomFrame(frame % 2 ? A_BUTTON : 0);
        u16 ime = REG_IME;
        REG_IME = 0;
        m4aSoundMain();
        REG_IME = ime;
    }
    const struct HealLocation *heal = GetHealLocation(HEAL_LOCATION_OUTDOOR);
    EXPECT_EQ(gSaveData.pos.x, heal->x);
    EXPECT_EQ(gSaveData.pos.y, heal->y);
    gSaveData.optionsTextSpeed = textSpeed;
    CleanupOverworldWindowsAndTilemaps();
    ResetTasks();
    gFunctionTestRunnerState = Alloc(sizeof(runnerState));
    *gFunctionTestRunnerState = runnerState;
    TestInitConfigData();
}

TEST("Draft House scores trainer preferences, weather partners, and conflicting teammates")
{
    const struct TrainerMon *pelipper = &gFrontierMons[FRONTIER_MON_PELIPPER];
    const struct TrainerMon *torkoal = &gFrontierMons[FRONTIER_MON_TORKOAL];
    static const struct TrainerMon ludicolo =
    {
        .species = SPECIES_LUDICOLO,
        .ability = ABILITY_SWIFT_SWIM,
        .moves = {MOVE_HYDRO_PUMP, MOVE_ENERGY_BALL},
    };

    EXPECT_GT(DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_RAIN, NULL),
              DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_RAIN, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_SUN, NULL),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_SUN, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, &ludicolo, pelipper, NULL, FRONTIER_TEAM_NONE, NULL),
              DraftHouseTestScoreMon(0, &ludicolo, NULL, NULL, FRONTIER_TEAM_NONE, NULL));
    EXPECT_LT(DraftHouseTestScoreMon(0, torkoal, pelipper, NULL, FRONTIER_TEAM_NONE, NULL), 0);
    EXPECT_EQ(DraftHouseTestScoreMon(-5, pelipper, NULL, NULL, FRONTIER_TEAM_NONE, NULL), -5);
}

TEST("Frontier draft tags can add and suppress individual roles")
{
    const struct TrainerMon *pelipper = &gFrontierMons[FRONTIER_MON_PELIPPER];
    const struct TrainerMon *torkoal = &gFrontierMons[FRONTIER_MON_TORKOAL];
    const struct FrontierDraftTags *pelipperTags = &gFrontierMonDraftTags[FRONTIER_MON_PELIPPER];
    const struct FrontierDraftTags addRain = {.add = FRONTIER_DRAFT_TAG(RAIN_SETTER)};
    const struct FrontierDraftTags suppressRain = {
        .add = FRONTIER_DRAFT_TAG(WEATHER_BALL_USER),
        .remove = FRONTIER_DRAFT_TAG(RAIN_SETTER) | FRONTIER_DRAFT_TAG(RAIN_PAYOFF),
    };

    EXPECT(pelipperTags->add & FRONTIER_DRAFT_TAG(RAIN_SETTER));
    EXPECT(pelipperTags->add & FRONTIER_DRAFT_TAG(TAILWIND_SETTER));
    EXPECT(gFrontierMonDraftTags[FRONTIER_MON_DONDOZO].add & FRONTIER_DRAFT_TAG(COMMANDER_PARTNER));
    EXPECT_GT(DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_RAIN, &addRain),
              DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_RAIN, NULL));
    EXPECT_LT(DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_RAIN, &suppressRain),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_RAIN, pelipperTags));
    EXPECT_EQ(DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_TAILWIND, &suppressRain),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_TAILWIND, pelipperTags));
}

TEST("Draft House values completed pairs and checks for available partners")
{
    const struct TrainerMon *dondozo = &gFrontierMons[FRONTIER_MON_DONDOZO];
    const struct TrainerMon *tatsugiri = &gFrontierMons[FRONTIER_MON_TATSUGIRI];
    static const struct TrainerMon earthquakeUser = {
        .species = SPECIES_GARCHOMP,
        .moves = {MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW},
    };
    static const struct TrainerMon levitatingPartner = {
        .species = SPECIES_ROTOM_WASH,
        .ability = ABILITY_LEVITATE,
        .moves = {MOVE_HYDRO_PUMP, MOVE_THUNDERBOLT},
    };
    struct TrainerMon groundedPartner = levitatingPartner;
    groundedPartner.ability = ABILITY_PRESSURE;

    s32 noCommander = DraftHouseTestScoreMon(0, dondozo, NULL, NULL, FRONTIER_TEAM_COMMANDER, NULL);
    s32 availableCommander = DraftHouseTestScoreMon(0, dondozo, NULL, tatsugiri, FRONTIER_TEAM_COMMANDER, NULL);
    s32 draftedCommander = DraftHouseTestScoreMon(0, dondozo, tatsugiri, NULL, FRONTIER_TEAM_COMMANDER, NULL);
    EXPECT_GT(availableCommander, noCommander);
    EXPECT_GT(draftedCommander, availableCommander);
    EXPECT_GT(DraftHouseTestScoreMon(0, &earthquakeUser, NULL, &levitatingPartner, FRONTIER_TEAM_SPREAD_OFFENSE, NULL),
              DraftHouseTestScoreMon(0, &earthquakeUser, NULL, &groundedPartner, FRONTIER_TEAM_SPREAD_OFFENSE, NULL));
}

TEST("Draft House rewards damage variety and complementary support")
{
    const struct TrainerMon *incineroar = &gFrontierMons[FRONTIER_MON_INCINEROAR];
    const struct TrainerMon *whimsicott = &gFrontierMons[FRONTIER_MON_WHIMSICOTT];
    const struct TrainerMon *torkoal = &gFrontierMons[FRONTIER_MON_TORKOAL];
    static const struct TrainerMon physical = {
        .species = SPECIES_CHARIZARD,
        .moves = {MOVE_FLARE_BLITZ, MOVE_PROTECT},
    };
    struct TrainerMon special = physical;
    special.moves[0] = MOVE_FIRE_BLAST;
    struct TrainerMon speedSupport = special;
    speedSupport.moves[1] = MOVE_TAILWIND;
    struct TrainerMon redundantCoverage = special;
    redundantCoverage.moves[1] = MOVE_HEAT_WAVE;
    struct TrainerMon broaderCoverage = special;
    broaderCoverage.moves[1] = MOVE_DRAGON_PULSE;

    EXPECT_GT(DraftHouseTestScoreMon(0, &special, incineroar, NULL, FRONTIER_TEAM_BALANCE, NULL),
              DraftHouseTestScoreMon(0, &physical, incineroar, NULL, FRONTIER_TEAM_BALANCE, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, &broaderCoverage, incineroar, NULL, FRONTIER_TEAM_BALANCE, NULL),
              DraftHouseTestScoreMon(0, &redundantCoverage, incineroar, NULL, FRONTIER_TEAM_BALANCE, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, &speedSupport, incineroar, NULL, FRONTIER_TEAM_NONE, NULL),
              DraftHouseTestScoreMon(0, &special, incineroar, NULL, FRONTIER_TEAM_NONE, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, incineroar, NULL, NULL, FRONTIER_TEAM_PIVOT_BALANCE, NULL),
              DraftHouseTestScoreMon(0, incineroar, NULL, NULL, FRONTIER_TEAM_NONE, NULL));
    EXPECT_GT(DraftHouseTestScoreMon(0, whimsicott, torkoal, NULL, FRONTIER_TEAM_TAILROOM, NULL),
              DraftHouseTestScoreMon(0, whimsicott, torkoal, NULL, FRONTIER_TEAM_NONE, NULL));
}

TEST("Draft House trainer portraits load their battle graphics and palettes")
{
    u8 *tiles = Alloc(TRAINER_PIC_SIZE);
    EXPECT(tiles != NULL);
    ResetSpriteData();
    FreeAllSpritePalettes();

    for (u32 i = 0; i < FRONTIER_TRAINER_COUNT; i++)
    {
        enum TrainerPicID pic = gFrontierTrainers[i].trainer.trainerPic;
        EXPECT_NE(pic, TRAINER_PIC_NONE);
        EXPECT_EQ(SanitizeFrontTrainerPic(pic), pic);
        EXPECT_EQ(GetDecompressedDataSize(GetTrainerFrontPicData(pic)), TRAINER_PIC_SIZE);
        u8 id = CreateTrainerSprite(pic, 64, 64, 0, tiles);
        EXPECT_LT(id, MAX_SPRITES);

        u16 tag = GetTrainerPicTag(pic, TRUE);
        u16 tileStart = GetSpriteTileStartByTag(tag);
        u8 palette = IndexOfSpritePaletteTag(tag);
        EXPECT_NE(tileStart, TAG_NONE);
        EXPECT_LT(palette, 16);
        EXPECT_EQ((u16)gSprites[id].oam.tileNum, tileStart);
        EXPECT_EQ((u8)gSprites[id].oam.paletteNum, palette);
        EXPECT_EQ(memcmp((const u8 *)OBJ_VRAM0 + tileStart * TILE_SIZE_4BPP, tiles, TRAINER_PIC_SIZE), 0);
        EXPECT_EQ(memcmp(&gPlttBufferUnfaded[OBJ_PLTT_ID(palette)], GetTrainerFrontPicPalette(pic), PLTT_SIZE_4BPP), 0);

        DestroySprite(&gSprites[id]);
        FreeSpriteTilesByTag(tag);
        FreeSpritePaletteByTag(tag);
    }
    Free(tiles);
}

static void CheckDraftHousePool(void)
{
    const u32 rankedSetCount = 48;
    EXPECT_GT(FRONTIER_MON_COUNT, rankedSetCount);
    EXPECT_EQ((enum Type)gFrontierMons[FRONTIER_MON_TYPHLOSION].teraType, TYPE_FIRE);
    EXPECT_EQ((enum Type)gFrontierMons[FRONTIER_MON_TYPHLOSION_HISUI].teraType, TYPE_FIRE);
    EXPECT_EQ((enum Type)gFrontierMons[FRONTIER_MON_DONDOZO].teraType, TYPE_DRAGON);
    for (u32 id = 0; id < FRONTIER_MON_COUNT; id++)
    {
        const struct TrainerMon *mon = &gFrontierMons[id];
        EXPECT_EQ(gFrontierMonPoints[id], id < rankedSetCount ? (s32)(rankedSetCount - id) : 0);
        EXPECT_EQ(mon->lvl, 50);
        EXPECT_NE(mon->heldItem, ITEM_NONE);
        EXPECT_NE(mon->tags, 0);
        EXPECT(gFrontierMonDraftTags[id].add != 0);
        EXPECT(mon->ev != NULL);
        enum HoldEffect effect = GetItemHoldEffect(mon->heldItem);
        if (effect == HOLD_EFFECT_MEGA_STONE || effect == HOLD_EFFECT_APEX_METEORITE)
            EXPECT_EQ((enum Type)mon->teraType, TYPE_NONE);
        else
            EXPECT_NE((enum Type)mon->teraType, TYPE_NONE);
        if (effect == HOLD_EFFECT_MEGA_STONE)
        {
            struct FormChangeContext ctx =
            {
                .method = FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM,
                .currentSpecies = mon->species,
                .heldItem = mon->heldItem,
            };
            EXPECT_NE(GetFormChangeTargetSpecies_Internal(ctx), mon->species);
        }

        u32 totalEvs = 0;
        for (u32 stat = 0; stat < NUM_STATS; stat++)
        {
            EXPECT_LE(mon->ev[stat], 252);
            totalEvs += mon->ev[stat];
        }
        EXPECT_GT(totalEvs, 0);
        EXPECT_LE(totalEvs, 510);
        bool32 hasAbility = FALSE;
        for (u32 slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
            hasAbility |= (GetAbilityBySpecies(mon->species, slot) == mon->ability);
        EXPECT(hasAbility);
        if (mon->species == SPECIES_DITTO)
        {
            EXPECT_EQ(mon->moves[0], MOVE_TRANSFORM);
            for (u32 move = 1; move < MAX_MON_MOVES; move++)
                EXPECT_EQ(mon->moves[move], MOVE_NONE);
        }
        else
        {
            for (u32 move = 0; move < MAX_MON_MOVES; move++)
                EXPECT_NE(mon->moves[move], MOVE_NONE);
        }

        for (u32 other = 0; other < id; other++)
            if (mon->species == gFrontierMons[other].species)
                EXPECT_NE(mon->heldItem, gFrontierMons[other].heldItem);
    }
}

static void ExpectDraftHouseBoardArt(void)
{
    const u16 *map = (const u16 *)BG_SCREEN_ADDR(31);
    const u8 *tiles = (const u8 *)BG_CHAR_ADDR(2);
    const u32 columns = DISPLAY_WIDTH / 8;
    const u32 rows = DISPLAY_HEIGHT / 8;
    u8 *original = Alloc(columns * rows * TILE_SIZE_4BPP);
    EXPECT(original != NULL);
    DecompressDataWithHeaderWram(sExpectedDraftBoardTiles, original);

    for (u32 y = 0; y < rows; y++)
    {
        for (u32 x = 0; x < columns; x++)
        {
            u16 entry = map[y * 32 + x];
            EXPECT_EQ(entry >> 12, 2);
            EXPECT_EQ(memcmp(tiles + (entry & 0x3FF) * TILE_SIZE_4BPP,
                             original + (y * columns + x) * TILE_SIZE_4BPP, TILE_SIZE_4BPP), 0);
        }
    }
    Free(original);
}

static void OpenDraftHouseFromDebugMenu(void)
{
    static const struct BgTemplate bg = {.bg = 0, .mapBaseIndex = 31};
    MainCallback previousCallback = gMain.callback2;
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, &bg, 1);
    InitStandardTextBoxWindows();
    SetVBlankCallback(TransferPlttBuffer);
    Debug_ShowMainMenu();

    // Select Scripts in the main menu, then Draft House in its submenu.
    for (u32 step = 0; step < 7; step++)
    {
        gMain.newKeys = gMain.newAndRepeatedKeys = step < 5 ? DPAD_DOWN : A_BUTTON;
        RunTasks();
        VBlankIntrWait();
    }
    EXPECT(ScriptContext_IsEnabled());

    gMain.newKeys = gMain.newAndRepeatedKeys = 0;
    for (u32 frame = 0; gMain.callback2 == previousCallback; frame++)
    {
        EXPECT_LT(frame, 128);
        ScriptContext_RunScript();
        RunTasks();
        UpdatePaletteFade();
        VBlankIntrWait();
    }
    EXPECT(!ScriptContext_IsEnabled());
}

static void CheckDraftHouseFromDebugMenuThroughBracket(void)
{
    MainCallback callback1 = gMain.callback1, callback = gMain.callback2;
    IntrCallback vblank = gMain.vblankCallback, hblank = gMain.hblankCallback;
    u8 state = gMain.state;
    u16 keys = gMain.newKeys, heldKeys = gMain.heldKeys;
    u16 repeatKeys = gMain.newAndRepeatedKeys;
    u16 previousMusic = GetCurrentMapMusic();
    struct PaletteFadeControl fade = gPaletteFade;
    u8 savedName[sizeof(gSaveData.playerName)];
    struct Pokemon savedParty[PARTY_SIZE];
    u8 savedPartyCount = gPartiesCount[B_TRAINER_PLAYER];
    memcpy(savedName, gSaveData.playerName, sizeof(savedName));
    StringCopy(gSaveData.playerName, COMPOUND_STRING("May"));
    memcpy(savedParty, gParties[B_TRAINER_PLAYER], sizeof(savedParty));

    CheckDraftHousePool();
    PlayNewMapMusic(MUS_PETALBURG);
    MapMusicMain();

    ClearRiggedRng();
    SET_RNG(RNG_DRAFT_HOUSE_SHUFFLE, 0);
    SET_RNG(RNG_DRAFT_HOUSE_CPU_DELAY, 30);
    SET_RNG(RNG_DRAFT_HOUSE_CPU_PRE_DELAY, 24);
    SET_RNG(RNG_DRAFT_HOUSE_TRAINER, 0);
    SET_RNG(RNG_NONE, 0);
    OpenDraftHouseFromDebugMenu();

    const struct FrontierTrainer *opponents[8];
    for (u32 slot = 0; slot < ARRAY_COUNT(opponents); slot++)
    {
        opponents[slot] = GetDraftHouseCpuTrainer(slot);
        if (slot == 0)
        {
            EXPECT_EQ(opponents[slot], NULL);
            continue;
        }
        EXPECT_NE(opponents[slot], NULL);
        for (u32 earlier = 0; earlier < slot; earlier++)
            EXPECT_NE(opponents[slot], opponents[earlier]);
    }

    DraftHouseFrame(0);
    EXPECT_EQ(GetCurrentMapMusic(), MUS_CASINO_NIGHT);
    EXPECT_EQ(gMPlayInfo_BGM.songHeader, gSongTable[MUS_CASINO_NIGHT].header);
    EXPECT(gPaletteFade.active);
    for (u32 i = 0; i < PLTT_SIZE / sizeof(u16); i++)
        EXPECT_EQ(gPlttBufferFaded[i], RGB_BLACK);
    DraftHouseFrame(B_BUTTON | R_BUTTON);
    FinishDraftHouseFade();

    EXPECT_EQ(GetGpuReg(REG_OFFSET_DISPCNT) & DISPCNT_BG0_ON, DISPCNT_BG0_ON);
    EXPECT_EQ(GetGpuReg(REG_OFFSET_DISPCNT) & DISPCNT_BG1_ON, DISPCNT_BG1_ON);
    EXPECT_EQ(GetGpuReg(REG_OFFSET_DISPCNT) & DISPCNT_BG2_ON, DISPCNT_BG2_ON);
    EXPECT_LT(GetBgAttribute(2, BG_ATTR_PRIORITY), GetBgAttribute(0, BG_ATTR_PRIORITY));
    EXPECT_GT(GetBgAttribute(1, BG_ATTR_PRIORITY), GetBgAttribute(0, BG_ATTR_PRIORITY));
    EXPECT_EQ(GetBgAttribute(0, BG_ATTR_PALETTEMODE), 0);
    EXPECT_EQ(GetBgAttribute(1, BG_ATTR_PALETTEMODE), 1);
    EXPECT_EQ(GetGpuReg(REG_OFFSET_DISPCNT) & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON), 0);

    MainCallback boardCallback = gMain.callback2;
    DraftHouseFrame(B_BUTTON);
    EXPECT_EQ(gMain.callback2, boardCallback);
    EXPECT(!gPaletteFade.active);
    EXPECT_EQ(GetCurrentMapMusic(), MUS_CASINO_NIGHT);
    ExpectDraftHousePage(0);
    ExpectDraftHouseCursorAt(32, 32);
    ExpectDraftHouseOrder(0, 0);
    ExpectDraftHouseTurn(0, 0);
    ExpectDraftHouseRoster(NULL, 0);

    ExpectDraftHouseBoardArt();
    const u16 *backgroundMap = (const u16 *)BG_SCREEN_ADDR(30);
    EXPECT_EQ(backgroundMap[0], 0);
    EXPECT_EQ(backgroundMap[32], 30);
    EXPECT_EQ(backgroundMap[19 * 32 + 29], 599);
    CheckDraftHouseSnake();
    CheckDraftHouseBracket();
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], savedPartyCount);
    EXPECT_EQ(memcmp(savedParty, gParties[B_TRAINER_PLAYER], sizeof(savedParty)), 0);
    memcpy(gSaveData.playerName, savedName, sizeof(savedName));
    ClearRiggedRng();
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    SetMainCallback1(callback1);
    SetMainCallback2(callback);
    gMain.state = state;
    gMain.newKeys = keys;
    gMain.heldKeys = heldKeys;
    gMain.newAndRepeatedKeys = repeatKeys;
    SetVBlankCallback(vblank);
    SetHBlankCallback(hblank);
    gPaletteFade = fade;
    PlayNewMapMusic(previousMusic);
    MapMusicMain();
}

TEST("Draft House completes the snake draft and returns from a best-of-three bracket")
{
    PARAMETRIZE_LABEL("championship") { sDraftHouseTestWins = TRUE; }
    PARAMETRIZE_LABEL("elimination") { sDraftHouseTestWins = FALSE; }
    RunDraftHouseTestWithStack(CheckDraftHouseFromDebugMenuThroughBracket, sDraftHouseTestStack + sizeof(sDraftHouseTestStack));
}
