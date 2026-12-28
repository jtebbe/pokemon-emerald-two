#ifndef GUARD_DRAFT_HOUSE_DATA_H
#define GUARD_DRAFT_HOUSE_DATA_H

#define DRAFT_HOUSE_PAGE_COUNT 2
#define DRAFT_HOUSE_GRID_COLUMNS 6
#define DRAFT_HOUSE_GRID_ROWS 4
#define DRAFT_HOUSE_MONS_PER_PAGE (DRAFT_HOUSE_GRID_COLUMNS * DRAFT_HOUSE_GRID_ROWS)
#define DRAFT_HOUSE_SLOT_COUNT (DRAFT_HOUSE_PAGE_COUNT * DRAFT_HOUSE_MONS_PER_PAGE)
#define DRAFT_HOUSE_CELL_SIZE 32
#define DRAFT_HOUSE_GRID_X 16
#define DRAFT_HOUSE_GRID_Y 16

#define DRAFT_HOUSE_ROSTER_CAPACITY 6
#define DRAFT_HOUSE_ROSTER_ICON_SIZE 24
#define DRAFT_HOUSE_ROSTER_CANVAS_SIZE 32
#define DRAFT_HOUSE_ROSTER_ICON_BYTES (DRAFT_HOUSE_ROSTER_CANVAS_SIZE * DRAFT_HOUSE_ROSTER_CANVAS_SIZE / 2)
#define DRAFT_HOUSE_ROSTER_X 224
#define DRAFT_HOUSE_ROSTER_FIRST_FOOT_Y 28
#define DRAFT_HOUSE_ROSTER_ROW_STEP 26

#define DRAFT_HOUSE_ORDER_SLOTS 8
#define DRAFT_HOUSE_ORDER_ICON_SIZE 16
#define DRAFT_HOUSE_ORDER_ICON_CENTER_X 7
#define DRAFT_HOUSE_ORDER_FIRST_FILL_COLOR 1
#define DRAFT_HOUSE_ORDER_ACTIVE_COLOR 15
#define DRAFT_HOUSE_ORDER_INACTIVE_COLOR 10
#define DRAFT_HOUSE_ORDER_LABEL_COLOR 9
#define DRAFT_HOUSE_ORDER_PALETTE 4

// BG VRAM uses 0x0000-0x95FF for the background, 0x9800 for the overlay map,
// 0xA000-0xDFFF for the compacted board art, and 0xE000-0xEFFF for overlay tiles.
// The other tilemaps start at 0xF000.
#define DRAFT_HOUSE_BOARD_TILE_START 256
#define DRAFT_HOUSE_BOARD_PALETTE 2
#define DRAFT_HOUSE_OVERLAY_TILE_START 768
#define DRAFT_HOUSE_PAGE_TEXT_TILE_START 856
#define DRAFT_HOUSE_PAGE_TEXT_PALETTE 3
#define DRAFT_HOUSE_PAGE_TEXT_COLOR 1
#define DRAFT_HOUSE_MENU_PALETTE 5
#define DRAFT_HOUSE_MENU_FRAME_PALETTE 6
#define DRAFT_HOUSE_MENU_FRAME_TILES 9
#define DRAFT_HOUSE_MENU_WIDTH 8
#define DRAFT_HOUSE_MENU_HEIGHT 6
#define DRAFT_HOUSE_COMPLETE_WIDTH 16
#define DRAFT_HOUSE_COMPLETE_HEIGHT 3
#define DRAFT_HOUSE_MESSAGE_BOX_TILES 25
#define DRAFT_HOUSE_COMPLETE_TILE_END (DRAFT_HOUSE_MESSAGE_BOX_TILES + DRAFT_HOUSE_COMPLETE_WIDTH * DRAFT_HOUSE_COMPLETE_HEIGHT)
#define DRAFT_HOUSE_TURN_CENTER_X 25

STATIC_ASSERT(DRAFT_HOUSE_OVERLAY_TILE_START + DRAFT_HOUSE_COMPLETE_TILE_END + 6 * 2 <= DRAFT_HOUSE_PAGE_TEXT_TILE_START, DraftHouseCompletionFitsOverlay);

static const u32 sDraftHouseBoardTiles[] = INCBIN_U32("graphics/frontier/draft_house/board.4bpp.lz");
static const u16 sDraftHouseBoardPalette[] = INCBIN_U16("graphics/frontier/draft_house/board.gbapal");
static const u16 sDraftHouseBoardTilemap[] = INCBIN_U16("graphics/frontier/draft_house/board.bin");
static const u32 sDraftHouseBackgroundTiles[] = INCBIN_U32("graphics/frontier/draft_house/background.8bpp.lz");
static const u16 sDraftHouseBackgroundPalette[] = INCBIN_U16("graphics/frontier/draft_house/background.gbapal");
static const u8 sDraftHouseOrderIconTiles[] = INCBIN_U8("graphics/frontier/draft_house/trainericon.4bpp");
static const u16 sDraftHouseOrderIconPalette[] = INCBIN_U16("graphics/frontier/draft_house/trainericon.gbapal");

enum
{
    DRAFT_HOUSE_WINDOW_PAGE,
    DRAFT_HOUSE_WINDOW_ORDER,
    DRAFT_HOUSE_WINDOW_MENU,
    DRAFT_HOUSE_WINDOW_TURN,
    DRAFT_HOUSE_WINDOW_ROSTER_MENU,
    DRAFT_HOUSE_WINDOW_COMPLETE,
};

static const struct WindowTemplate sDraftHouseWindows[] =
{
    [DRAFT_HOUSE_WINDOW_PAGE] = {
        .bg = 2,
        .tilemapLeft = 13,
        .tilemapTop = 18,
        .width = 2,
        .height = 2,
        .paletteNum = DRAFT_HOUSE_PAGE_TEXT_PALETTE,
        .baseBlock = DRAFT_HOUSE_PAGE_TEXT_TILE_START - DRAFT_HOUSE_OVERLAY_TILE_START + 1,
    },
    [DRAFT_HOUSE_WINDOW_ORDER] = {
        .bg = 2,
        .tilemapLeft = 0,
        .tilemapTop = 2,
        .width = DRAFT_HOUSE_ORDER_ICON_SIZE / 8,
        .height = DRAFT_HOUSE_ORDER_SLOTS * (DRAFT_HOUSE_ORDER_ICON_SIZE / 8),
        .paletteNum = DRAFT_HOUSE_ORDER_PALETTE,
        .baseBlock = DRAFT_HOUSE_PAGE_TEXT_TILE_START - DRAFT_HOUSE_OVERLAY_TILE_START + 5,
    },
    [DRAFT_HOUSE_WINDOW_MENU] = {
        .bg = 2,
        .tilemapLeft = 17,
        .tilemapTop = 7,
        .width = DRAFT_HOUSE_MENU_WIDTH,
        .height = DRAFT_HOUSE_MENU_HEIGHT,
        .paletteNum = DRAFT_HOUSE_MENU_PALETTE,
        .baseBlock = DRAFT_HOUSE_MENU_FRAME_TILES,
    },
    [DRAFT_HOUSE_WINDOW_TURN] = {
        .bg = 2,
        .tilemapLeft = 11,
        .tilemapTop = 0,
        .width = 6,
        .height = 2,
        .paletteNum = DRAFT_HOUSE_PAGE_TEXT_PALETTE,
        .baseBlock = DRAFT_HOUSE_COMPLETE_TILE_END,
    },
    [DRAFT_HOUSE_WINDOW_ROSTER_MENU] = {
        .bg = 2,
        .tilemapLeft = 3,
        .tilemapTop = 7,
        .width = DRAFT_HOUSE_MENU_WIDTH,
        .height = 4,
        .paletteNum = DRAFT_HOUSE_MENU_PALETTE,
        // Only one action menu can be open, so both can use the same VRAM tiles.
        .baseBlock = DRAFT_HOUSE_MENU_FRAME_TILES,
    },
    [DRAFT_HOUSE_WINDOW_COMPLETE] = {
        .bg = 2,
        .tilemapLeft = 7,
        .tilemapTop = 15,
        .width = DRAFT_HOUSE_COMPLETE_WIDTH,
        .height = DRAFT_HOUSE_COMPLETE_HEIGHT,
        .paletteNum = DRAFT_HOUSE_MENU_FRAME_PALETTE,
        .baseBlock = DRAFT_HOUSE_MESSAGE_BOX_TILES,
    },
    DUMMY_WIN_TEMPLATE,
};

static const u8 sDraftHousePageLabels[DRAFT_HOUSE_PAGE_COUNT][2] =
{
    _("1"),
    _("2"),
};

// Tighten the space and lower the apostrophe to fit the top badge.
static const u8 sDraftHousePlayerTurn[] = _("Your{CLEAR 1}Go!");
static const u8 sDraftHouseCpuTurn[] = _("C1{SHIFT_DOWN 2}'{SHIFT_DOWN 0}s{CLEAR 1}Go!");
static const u8 sDraftHouseComplete[] = _("Done!");

static const u8 sDraftHousePageTextColors[] =
{
    TEXT_COLOR_TRANSPARENT,
    DRAFT_HOUSE_PAGE_TEXT_COLOR,
    TEXT_COLOR_TRANSPARENT,
};

static const u8 sDraftHouseOrderLabelColors[] =
{
    TEXT_COLOR_TRANSPARENT,
    DRAFT_HOUSE_ORDER_LABEL_COLOR,
    TEXT_COLOR_TRANSPARENT,
};

enum DraftHouseAction
{
    DRAFT_HOUSE_ACTION_SUMMARY,
    DRAFT_HOUSE_ACTION_PICK,
    DRAFT_HOUSE_ACTION_EXIT,
};

static const u8 sDraftHouseActionSummary[] = _("Summary");
static const u8 sDraftHouseActionExit[] = _("Exit");

static const struct MenuAction sDraftHouseActions[] =
{
    [DRAFT_HOUSE_ACTION_SUMMARY] = {sDraftHouseActionSummary},
    [DRAFT_HOUSE_ACTION_PICK] = {COMPOUND_STRING("Pick")},
    [DRAFT_HOUSE_ACTION_EXIT] = {sDraftHouseActionExit},
};

static const struct MenuAction sDraftHouseRosterActions[] =
{
    [DRAFT_HOUSE_ACTION_SUMMARY] = {sDraftHouseActionSummary},
    {sDraftHouseActionExit},
};

static const struct OamData sDraftHouseRosterOam =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
};

static const struct SpriteFrameImage sDraftHouseRosterFrame =
{
    .size = DRAFT_HOUSE_ROSTER_ICON_BYTES,
};

static const struct SpriteTemplate sDraftHouseRosterSprite =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sDraftHouseRosterOam,
    .anims = gDummySpriteAnimTable,
    .images = &sDraftHouseRosterFrame,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct BgTemplate sDraftHouseBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = DRAFT_HOUSE_BOARD_TILE_START,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 1,
        .priority = 2,
        .baseTile = 0,
    },
    {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 19,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = DRAFT_HOUSE_OVERLAY_TILE_START,
    },
};

#endif // GUARD_DRAFT_HOUSE_DATA_H
