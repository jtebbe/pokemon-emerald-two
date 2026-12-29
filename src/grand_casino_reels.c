#include "global.h"
#include "grand_casino.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define REEL_COUNT 3
#define SYMBOLS_PER_REEL 4
#define REEL_PITCH 48
#define REEL_SPEED 10
#define TRICK_ROOM_SYMBOL_TAG 0xCA51
#define RAIN_SYMBOL_TAG 0xCA52
#define SUN_SYMBOL_TAG 0xCA53
#define SWAP_TEAMS_SYMBOL_TAG 0xCA54
#define SWAP_HALF_SYMBOL_TAG 0xCA55
#define INVERSE_SYMBOL_TAG 0xCA56
#define CLASSIC_SPLIT_SYMBOL_TAG 0xCA57
#define SEA_OF_FIRE_SYMBOL_TAG 0xCA58
#define NO_GIMMICKS_SYMBOL_TAG 0xCA59
#define SNOW_SYMBOL_TAG 0xCA5A
#define SAND_SYMBOL_TAG 0xCA5B
#define GRAVITY_SYMBOL_TAG 0xCA5C
#define INVERT_STATS_SYMBOL_TAG 0xCA5D
#define SHUFFLE_ITEMS_SYMBOL_TAG 0xCA5E
#define ALWAYS_CRIT_SYMBOL_TAG 0xCA5F
#define CABINET_SCREEN_BLOCK 30
#define REEL_CENTER_Y 80
#define SYMBOL_CENTER_ADJUSTMENT 8

static const ALIGNED(4) u8 sCabinetTiles[] = INCBIN_U8("graphics/grand_casino/slot_machine.4bpp");
static const u16 sCabinetPalette[] = INCBIN_U16("graphics/grand_casino/slot_machine.gbapal");
static const u8 sTrickRoomTiles[] = INCBIN_U8("graphics/grand_casino/trick_room_reel.4bpp");
static const u16 sTrickRoomPalette[] = INCBIN_U16("graphics/grand_casino/trick_room_reel.gbapal");
static const u8 sRainTiles[] = INCBIN_U8("graphics/grand_casino/infinite_rain_reel.4bpp");
static const u16 sRainPalette[] = INCBIN_U16("graphics/grand_casino/infinite_rain_reel.gbapal");
static const u8 sSunTiles[] = INCBIN_U8("graphics/grand_casino/infinite_sun_reel.4bpp");
static const u16 sSunPalette[] = INCBIN_U16("graphics/grand_casino/infinite_sun_reel.gbapal");
static const u8 sSwapTeamsTiles[] = INCBIN_U8("graphics/grand_casino/swap_teams_all_reel.4bpp");
static const u16 sSwapTeamsPalette[] = INCBIN_U16("graphics/grand_casino/swap_teams_all_reel.gbapal");
static const u8 sSwapHalfTiles[] = INCBIN_U8("graphics/grand_casino/swap_teams_half_reel.4bpp");
static const u16 sSwapHalfPalette[] = INCBIN_U16("graphics/grand_casino/swap_teams_half_reel.gbapal");
static const u8 sInverseTiles[] = INCBIN_U8("graphics/grand_casino/inverse_reel.4bpp");
static const u16 sInversePalette[] = INCBIN_U16("graphics/grand_casino/inverse_reel.gbapal");
static const u8 sClassicSplitTiles[] = INCBIN_U8("graphics/grand_casino/revert_split_reel.4bpp");
static const u16 sClassicSplitPalette[] = INCBIN_U16("graphics/grand_casino/revert_split_reel.gbapal");
static const u8 sSeaOfFireTiles[] = INCBIN_U8("graphics/grand_casino/sea_of_fire_reel.4bpp");
static const u16 sSeaOfFirePalette[] = INCBIN_U16("graphics/grand_casino/sea_of_fire_reel.gbapal");
static const u8 sNoGimmicksTiles[] = INCBIN_U8("graphics/grand_casino/no_gimmicks_reel.4bpp");
static const u16 sNoGimmicksPalette[] = INCBIN_U16("graphics/grand_casino/no_gimmicks_reel.gbapal");
static const u8 sSnowTiles[] = INCBIN_U8("graphics/grand_casino/infinite_snow_reel.4bpp");
static const u16 sSnowPalette[] = INCBIN_U16("graphics/grand_casino/infinite_snow_reel.gbapal");
static const u8 sSandTiles[] = INCBIN_U8("graphics/grand_casino/infinite_sand_reel.4bpp");
static const u16 sSandPalette[] = INCBIN_U16("graphics/grand_casino/infinite_sand_reel.gbapal");
static const u8 sGravityTiles[] = INCBIN_U8("graphics/grand_casino/infinite_gravity_reel.4bpp");
static const u16 sGravityPalette[] = INCBIN_U16("graphics/grand_casino/infinite_gravity_reel.gbapal");
static const u8 sInvertStatsTiles[] = INCBIN_U8("graphics/grand_casino/inverted_stat_changes_reel.4bpp");
static const u16 sInvertStatsPalette[] = INCBIN_U16("graphics/grand_casino/inverted_stat_changes_reel.gbapal");
static const u8 sShuffleItemsTiles[] = INCBIN_U8("graphics/grand_casino/held_item_shuffle_reel.4bpp");
static const u16 sShuffleItemsPalette[] = INCBIN_U16("graphics/grand_casino/held_item_shuffle_reel.gbapal");
static const u8 sAlwaysCritTiles[] = INCBIN_U8("graphics/grand_casino/guaranteed_crit_reel.4bpp");
static const u16 sAlwaysCritPalette[] = INCBIN_U16("graphics/grand_casino/guaranteed_crit_reel.gbapal");
static const u8 sReelCenters[REEL_COUNT] = {56, 120, 184};

enum ReelArt
{
    REEL_ART_TRICK_ROOM,
    REEL_ART_RAIN,
    REEL_ART_SUN,
    REEL_ART_SWAP_TEAMS,
    REEL_ART_SWAP_HALF,
    REEL_ART_INVERSE,
    REEL_ART_CLASSIC_SPLIT,
    REEL_ART_SEA_OF_FIRE,
    REEL_ART_NO_GIMMICKS,
    REEL_ART_SNOW,
    REEL_ART_SAND,
    REEL_ART_GRAVITY,
    REEL_ART_INVERT_STATS,
    REEL_ART_SHUFFLE_ITEMS,
    REEL_ART_ALWAYS_CRIT,
    REEL_ART_COUNT,
};

static const struct
{
    struct SpriteSheet sheet;
    struct SpritePalette palette;
} sReelArt[REEL_ART_COUNT] =
{
    [REEL_ART_TRICK_ROOM] =
    {
        .sheet = {sTrickRoomTiles, sizeof(sTrickRoomTiles), TRICK_ROOM_SYMBOL_TAG},
        .palette = {sTrickRoomPalette, TRICK_ROOM_SYMBOL_TAG},
    },
    [REEL_ART_RAIN] =
    {
        .sheet = {sRainTiles, sizeof(sRainTiles), RAIN_SYMBOL_TAG},
        .palette = {sRainPalette, RAIN_SYMBOL_TAG},
    },
    [REEL_ART_SUN] =
    {
        .sheet = {sSunTiles, sizeof(sSunTiles), SUN_SYMBOL_TAG},
        .palette = {sSunPalette, SUN_SYMBOL_TAG},
    },
    [REEL_ART_SWAP_TEAMS] =
    {
        .sheet = {sSwapTeamsTiles, sizeof(sSwapTeamsTiles), SWAP_TEAMS_SYMBOL_TAG},
        .palette = {sSwapTeamsPalette, SWAP_TEAMS_SYMBOL_TAG},
    },
    [REEL_ART_SWAP_HALF] =
    {
        .sheet = {sSwapHalfTiles, sizeof(sSwapHalfTiles), SWAP_HALF_SYMBOL_TAG},
        .palette = {sSwapHalfPalette, SWAP_HALF_SYMBOL_TAG},
    },
    [REEL_ART_INVERSE] =
    {
        .sheet = {sInverseTiles, sizeof(sInverseTiles), INVERSE_SYMBOL_TAG},
        .palette = {sInversePalette, INVERSE_SYMBOL_TAG},
    },
    [REEL_ART_CLASSIC_SPLIT] =
    {
        .sheet = {sClassicSplitTiles, sizeof(sClassicSplitTiles), CLASSIC_SPLIT_SYMBOL_TAG},
        .palette = {sClassicSplitPalette, CLASSIC_SPLIT_SYMBOL_TAG},
    },
    [REEL_ART_SEA_OF_FIRE] =
    {
        .sheet = {sSeaOfFireTiles, sizeof(sSeaOfFireTiles), SEA_OF_FIRE_SYMBOL_TAG},
        .palette = {sSeaOfFirePalette, SEA_OF_FIRE_SYMBOL_TAG},
    },
    [REEL_ART_NO_GIMMICKS] =
    {
        .sheet = {sNoGimmicksTiles, sizeof(sNoGimmicksTiles), NO_GIMMICKS_SYMBOL_TAG},
        .palette = {sNoGimmicksPalette, NO_GIMMICKS_SYMBOL_TAG},
    },
    [REEL_ART_SNOW] =
    {
        .sheet = {sSnowTiles, sizeof(sSnowTiles), SNOW_SYMBOL_TAG},
        .palette = {sSnowPalette, SNOW_SYMBOL_TAG},
    },
    [REEL_ART_SAND] =
    {
        .sheet = {sSandTiles, sizeof(sSandTiles), SAND_SYMBOL_TAG},
        .palette = {sSandPalette, SAND_SYMBOL_TAG},
    },
    [REEL_ART_GRAVITY] =
    {
        .sheet = {sGravityTiles, sizeof(sGravityTiles), GRAVITY_SYMBOL_TAG},
        .palette = {sGravityPalette, GRAVITY_SYMBOL_TAG},
    },
    [REEL_ART_INVERT_STATS] =
    {
        .sheet = {sInvertStatsTiles, sizeof(sInvertStatsTiles), INVERT_STATS_SYMBOL_TAG},
        .palette = {sInvertStatsPalette, INVERT_STATS_SYMBOL_TAG},
    },
    [REEL_ART_SHUFFLE_ITEMS] =
    {
        .sheet = {sShuffleItemsTiles, sizeof(sShuffleItemsTiles), SHUFFLE_ITEMS_SYMBOL_TAG},
        .palette = {sShuffleItemsPalette, SHUFFLE_ITEMS_SYMBOL_TAG},
    },
    [REEL_ART_ALWAYS_CRIT] =
    {
        .sheet = {sAlwaysCritTiles, sizeof(sAlwaysCritTiles), ALWAYS_CRIT_SYMBOL_TAG},
        .palette = {sAlwaysCritPalette, ALWAYS_CRIT_SYMBOL_TAG},
    },
};

static const struct OamData sSymbolOam =
{
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 1,
};

static const struct SpriteTemplate sSymbolTemplate =
{
    .tileTag = TRICK_ROOM_SYMBOL_TAG,
    .paletteTag = TRICK_ROOM_SYMBOL_TAG,
    .oam = &sSymbolOam,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static EWRAM_DATA struct
{
    u8 sprites[REEL_COUNT][SYMBOLS_PER_REEL];
    u8 symbols[REEL_COUNT][CASINO_RULE_COUNT];
    u16 offsets[REEL_COUNT];
    u16 tileStarts[REEL_ART_COUNT];
    u8 palettes[REEL_ART_COUNT];
    u8 symbolCount;
    u16 cycle;
    u16 stopDistance;
    u8 stoppedReels;
    u8 timer;
    bool8 stopping;
    bool8 started;
    bool8 fadingOut;
} sReels = {0};

static enum ReelArt GetReelArtForSymbol(u32 symbol)
{
    switch (GetGrandCasinoReelRule(symbol))
    {
    case CASINO_RULE_RAIN:
        return REEL_ART_RAIN;
    case CASINO_RULE_SUN:
        return REEL_ART_SUN;
    case CASINO_RULE_SWAP_TEAMS:
        return REEL_ART_SWAP_TEAMS;
    case CASINO_RULE_SWAP_HALF:
        return REEL_ART_SWAP_HALF;
    case CASINO_RULE_INVERSE:
        return REEL_ART_INVERSE;
    case CASINO_RULE_CLASSIC:
        return REEL_ART_CLASSIC_SPLIT;
    case CASINO_RULE_SEA_OF_FIRE:
        return REEL_ART_SEA_OF_FIRE;
    case CASINO_RULE_NO_GIMMICKS:
        return REEL_ART_NO_GIMMICKS;
    case CASINO_RULE_SNOW:
        return REEL_ART_SNOW;
    case CASINO_RULE_SAND:
        return REEL_ART_SAND;
    case CASINO_RULE_GRAVITY:
        return REEL_ART_GRAVITY;
    case CASINO_RULE_INVERT_STATS:
        return REEL_ART_INVERT_STATS;
    case CASINO_RULE_SHUFFLE_ITEMS:
        return REEL_ART_SHUFFLE_ITEMS;
    case CASINO_RULE_ALWAYS_CRIT:
        return REEL_ART_ALWAYS_CRIT;
    default:
        return REEL_ART_TRICK_ROOM;
    }
}

static u32 PickReelSymbol(u32 *usedArt)
{
    u32 choices = 0;
    for (u32 symbol = 0; symbol < sReels.symbolCount; symbol++)
    {
        // Several rules share placeholder art, so compare the artwork itself.
        if (!(*usedArt & (1u << GetReelArtForSymbol(symbol))))
            choices |= 1u << symbol;
    }
    u32 index = RandomUniform(RNG_NONE, 0, __builtin_popcount(choices) - 1);
    for (u32 i = 0; i < index; i++)
        choices &= choices - 1;
    u32 symbol = __builtin_ctz(choices);
    *usedArt |= 1u << GetReelArtForSymbol(symbol);
    return symbol;
}

static u32 FindReelSymbolPosition(u32 reel, u32 symbol)
{
    u32 position = 0;
    while (sReels.symbols[reel][position] != symbol)
        position++;
    return position;
}

static void InitReelOrders(void)
{
    u32 rain = 0;
    while (GetGrandCasinoReelRule(rain) != CASINO_RULE_RAIN)
        rain++;

    u32 usedNeighborArt = 1u << REEL_ART_RAIN;
    u32 usedStartArt = 0;
    for (u32 reel = 0; reel < REEL_COUNT; reel++)
    {
        u8 *order = sReels.symbols[reel];
        // Distinct neighbors of rain guarantee different orders around the loop.
        u32 neighbor = PickReelSymbol(&usedNeighborArt);
        order[0] = rain;
        order[1] = neighbor;
        for (u32 symbol = 0, position = 2; symbol < sReels.symbolCount; symbol++)
        {
            if (symbol != rain && symbol != neighbor)
                order[position++] = symbol;
        }
        Shuffle8(&order[2], sReels.symbolCount - 2);
        sReels.offsets[reel] = FindReelSymbolPosition(reel, PickReelSymbol(&usedStartArt)) * REEL_PITCH;
    }
}

static void UpdateReelSprites(void)
{
    for (u32 reel = 0; reel < REEL_COUNT; reel++)
    {
        s32 offset = sReels.offsets[reel] % REEL_PITCH;
        u32 centerPosition = sReels.offsets[reel] / REEL_PITCH;
        for (u32 slot = 0; slot < SYMBOLS_PER_REEL; slot++)
        {
            struct Sprite *sprite = &gSprites[sReels.sprites[reel][slot]];
            s32 row = (s32)slot - 2;
            // As the reel scrolls down, the next symbol enters from above.
            u32 position = (centerPosition + sReels.symbolCount - row) % sReels.symbolCount;
            enum ReelArt art = GetReelArtForSymbol(sReels.symbols[reel][position]);
            sprite->y = REEL_CENTER_Y + SYMBOL_CENTER_ADJUSTMENT + row * REEL_PITCH + offset;
            sprite->oam.tileNum = sReels.tileStarts[art];
            sprite->oam.paletteNum = sReels.palettes[art];
        }
    }
}

static void BeginStoppingNextReel(void)
{
    u32 reel = sReels.stoppedReels;
    u32 target = FindReelSymbolPosition(reel, GetGrandCasinoReelResult(reel)) * REEL_PITCH;
    sReels.stopDistance = (target + sReels.cycle - sReels.offsets[reel]) % sReels.cycle;
    if (sReels.stopDistance < REEL_PITCH)
        sReels.stopDistance += sReels.cycle;
    sReels.stopping = TRUE;
}

static void AdvanceReels(void)
{
    if (sReels.stoppedReels == REEL_COUNT)
    {
        if (++sReels.timer == 30)
        {
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sReels.fadingOut = TRUE;
        }
        return;
    }

    if (!sReels.stopping)
    {
        u32 wait = sReels.stoppedReels == 0 ? max(48, (sReels.cycle + REEL_SPEED - 1) / REEL_SPEED) : 22;
        if (++sReels.timer >= wait || (sReels.timer >= 12 && JOY_NEW(A_BUTTON)))
            BeginStoppingNextReel();
    }

    for (u32 reel = sReels.stoppedReels; reel < REEL_COUNT; reel++)
    {
        u32 speed = REEL_SPEED;
        if (sReels.stopping && reel == sReels.stoppedReels)
        {
            speed = min(REEL_SPEED, (sReels.stopDistance + 3) / 4);
            sReels.stopDistance -= speed;
            if (sReels.stopDistance == 0)
            {
                sReels.stoppedReels++;
                sReels.stopping = FALSE;
                sReels.timer = 0;
                PlaySE(SE_CONTEST_PLACE);
            }
        }
        sReels.offsets[reel] = (sReels.offsets[reel] + speed) % sReels.cycle;
    }
    UpdateReelSprites();
}

static void VBlankCB_GrandCasinoReels(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void BlankReelDisplay(void)
{
    // Keep the backdrop black while either screen rebuilds its graphics.
    SetVBlankHBlankCallbacksToNull();
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    TransferPlttBuffer();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
}

static void CloseReels(void)
{
    BlankReelDisplay();
    ResetSpriteData();
    FreeAllSpritePalettes();
    SetMainCallback2(CB2_ReturnToFieldContinueScript);
}

static void CB2_GrandCasinoReels(void)
{
    if (!gPaletteFade.active)
    {
        if (sReels.fadingOut)
        {
            CloseReels();
            return;
        }
        if (!sReels.started)
        {
            sReels.started = TRUE;
            PlaySE(SE_SHOP);
        }
        AdvanceReels();
    }
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void CB2_InitGrandCasinoReels(void)
{
    BlankReelDisplay();
    ScanlineEffect_Stop();
    ClearScheduledBgCopiesToVram();
    ResetBgsAndClearDma3BusyFlags(0);
    FreeAllWindowBuffers();
    DeactivateAllTextPrinters();
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    CpuFill16(0, (void *)VRAM, VRAM_SIZE);
    CpuFill32(0, (void *)OAM, OAM_SIZE);
    memset(&sReels, 0, sizeof(sReels));
    sReels.symbolCount = GetGrandCasinoReelSymbolCount();
    sReels.cycle = sReels.symbolCount * REEL_PITCH;
    InitReelOrders();

    CpuCopy16(sCabinetTiles, (void *)BG_CHAR_ADDR(0), sizeof(sCabinetTiles));
    u16 *tilemap = (u16 *)BG_SCREEN_ADDR(CABINET_SCREEN_BLOCK);
    for (u32 y = 0; y < DISPLAY_HEIGHT / 8; y++)
        for (u32 x = 0; x < DISPLAY_WIDTH / 8; x++)
            tilemap[y * 32 + x] = y * (DISPLAY_WIDTH / 8) + x;
    LoadPalette(sCabinetPalette, 0, sizeof(sCabinetPalette));

    for (u32 art = 0; art < REEL_ART_COUNT; art++)
    {
        LoadSpriteSheet(&sReelArt[art].sheet);
        sReels.tileStarts[art] = GetSpriteTileStartByTag(sReelArt[art].sheet.tag);
        sReels.palettes[art] = LoadSpritePalette(&sReelArt[art].palette);
        if (sReels.tileStarts[art] == TAG_NONE || sReels.palettes[art] == 0xFF)
        {
            CloseReels();
            return;
        }
    }
    for (u32 reel = 0; reel < REEL_COUNT; reel++)
    {
        for (u32 slot = 0; slot < SYMBOLS_PER_REEL; slot++)
        {
            u8 sprite = CreateSprite(&sSymbolTemplate, sReelCenters[reel] + SYMBOL_CENTER_ADJUSTMENT, 0, slot);
            if (sprite == MAX_SPRITES)
            {
                CloseReels();
                return;
            }
            sReels.sprites[reel][slot] = sprite;
        }
    }
    UpdateReelSprites();
    BuildOamBuffer();
    LoadOam();

    SetGpuReg(REG_OFFSET_BG0CNT, CABINET_SCREEN_BLOCK << 8);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(32, 208));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(17, 143));
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_OBJ);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0);
    // The first fade step updates only backgrounds. Start the symbols at black too.
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_BG0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_WIN0_ON);
    SetVBlankCallback(VBlankCB_GrandCasinoReels);
    SetMainCallback2(CB2_GrandCasinoReels);
}

void SpinGrandCasinoReels(void)
{
    SetMainCallback2(CB2_InitGrandCasinoReels);
}
