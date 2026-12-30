#include "global.h"
#include "battle_tower.h"
#include "frontier_facility.h"
#include "bg.h"
#include "tv.h"
#include "window.h"
#include "battle_setup.h"
#include "trig.h"
#include "constants/rgb.h"
#include "battle_main.h"
#include "constants/songs.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "sprite.h"
#include "palette.h"
#include "data.h"
#include "pokemon_icon.h"
#include "scanline_effect.h"
#include "sound.h"
#include "item.h"
#include "string_util.h"
#include "overworld.h"
#include "menu_helpers.h"
#include "malloc.h"
#include "task.h"
#include "international_string_util.h"
#include "text.h"
#include "text_window.h"
#include "menu.h"
#include "bxpy.h"
#include "bxpy_ai.h"

static void Task_BXPY_PartySelection(u8 taskId);
static void Task_BXPY_SwitchPage(u8 taskId);
static void BXPY_AddRemoveSelectedMon(void);
static void BXPY_RemoveIndexFromSelected(u32 currentIndex);
static void BXPY_ChangePosition(s32 delta);
static void BXPY_SetPosition(u32 position);
static u8 BXPY_GetPosition(void);
static u8 BXPY_GetBringSize(void);
static void BXPY_SetBringSize(u32 bringSize);
static u8 BXPY_GetPickSize(void);
static void BXPY_SetPickSize(u32 pickSize);
static void BXPY_SetBattleFlags(u32 battleFlags);
static u32 BXPY_GetBattleFlags(void);
static void BXPY_SetPage(enum BXPYPages page);
static u32 BXPY_GetPage(void);
static bool8 BXPY_IsOnPartnerPage(void);
static void BXPY_TogglePage(void);
static void BXPY_SetSelectedMons(u32 monIndex, u32 order);
static u8 BXPY_GetSelectedMons(u32 monIndex);
static void BXPY_VBlankCB(void);
static void BXPY_MainCB(void);
static bool8 BXPY_InitalizeBackgrounds(void);
static bool8 AllocZeroedTilemapBuffers(void);
static void HandleAndShowBgs(void);
static void SetScheduleBgs(enum BXPYBackgrounds backgroundId);
static bool8 AreTilesOrTilemapEmpty(enum BXPYBackgrounds backgroundId);
static void LoadGraphics(void);
static void LoadBXPYPalettes(void);
static void PlaySoundStartFadeQuitApp(u8 taskId);
static void Task_WaitFadeAndExitGracefully(u8 taskId);
static void FreeSpritePalettesResetSpriteData(void);
static void BXPY_FreeResources(void);
static void BXPY_FreeStructs(void);
static void BXPY_FreeBackgrounds(void);
static bool8 BXPY_AllocateStructs(void);
static void SpriteCB_BXPYCursor(struct Sprite *sprite);
static void BXPY_CreateCursorSprite(void);
static void ClearWindowCopyToVram(u32 windowId);
static void BXPY_InitWindows(void);
static void BXPY_DisplayParty(enum BattleSide side, bool32 cursorMove);
static void BXPY_CreateSelectionSprite(u32 partyMonIndex, enum BattleSide side);
static void BXPY_CreateSelectionSpriteTail(u32 partyMonIndex, enum BattleSide side);
static void SpriteCB_SelectionSprite(struct Sprite *sprite);
static void BXPY_DrawOrderOnSelectionSprite(u32 spriteId, u32 index);
static u8 BXPY_GetOrderForMon(u32 monIndex);
static bool8 BXPY_IsMonAlreadySelected(u32 partyMonIndex);
static void BXPY_DisplayPlayerParty(void);
static void BXPY_DisplayPlayerPartyCursorMove(void);
static void BXPY_DisplayPartyMonText(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_DisplayPartyMonIcons(enum BXPYWindows windowId, struct Pokemon *mon, u32 partyMonIndex, enum BattleSide side, u32 species);
static void BXPY_PrintNickname(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_PrintItemName(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_PrintLevel(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_PrintGender(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_PrintMonIcon(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex, u32 species);
static void BXPY_PrintHP(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_DisplayEnemyParty(void);
static void BXPY_DisplayEnemyName(void);
static void BXPY_PrintEnemyName(enum BXPYWindows windowId);
static void BXPY_DisplayHelpBar(enum BXPYWindows windowId);
static void BXPY_PrintHelpBarText(enum BXPYWindows windowId);
static bool8 BXPY_HasSelectedEnough(void);
static u32 BXPY_CalculateCursorMonValue(enum BattleSide side);
static u16 BXPY_GetSpeciesFromPosition(enum BattleTrainer trainer, u32 cursorMon);
static bool8 BXPY_IsCursorOnEmpty(void);
static bool8 BXPY_IsCursorOnEnemy(void);
static bool8 BXPY_IsCursorOnPartner(void);
static void BXPY_ResetAllSpriteIds(void);
static u32 BXPY_CountNumberSelected(void);
static void SpriteCB_HighlightSprite(struct Sprite *sprite);
static void BXPY_CreateHighlightSprite(void);
static void BXPY_GoToPokemonSummary(u8 taskId);
static void Task_LoadPokemonSummary(u8 taskId);
static void CB2_ReturnToBXPYInterface(void);
static bool8 BXPY_IsCursorOnSelectedMon(void);
static void BXPY_SelectMonAndShowMenu(u8 taskId);
static void BXPY_HandleMonClearMenu(u8 taskId);
static void BXPY_ClearMenuReturnToMainTask(u8 taskId);
static void Task_HandleMonMenu(u8 taskId);
static bool8 BXPY_ShouldHandleMonsWithFullMenu(void);
static void BXPY_CreateMonMenu(void);
static enum BattleTrainer BXPY_DetermineTrainer(enum BattleSide side, enum BXPYPages page);
static void BXPY_DrawPage(void);
static void BXPY_RemoveAllSprites(void);
static void SpriteCB_BXPYType(struct Sprite *sprite);
static void BXPY_PrintTypes(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex);
static void BXPY_RefreshSelectedSprites(void);

struct BXPYState *sBXPYState = NULL;
static u8 *sBgTilemapBuffer[BG_BXPY_COUNT] = {NULL};

static void Task_BXPY_PartySelection(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    if (JOY_NEW(DPAD_LEFT) || JOY_REPEAT(DPAD_LEFT))
    {
        PlaySE(SE_BXPY_GENERIC);
        BXPY_ChangePosition(-6);
        BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
        BXPY_DisplayPlayerPartyCursorMove();
        return;
    }

    if (JOY_NEW(DPAD_RIGHT) || JOY_REPEAT(DPAD_RIGHT))
    {
        PlaySE(SE_BXPY_GENERIC);
        BXPY_ChangePosition(6);
        BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
        BXPY_DisplayPlayerPartyCursorMove();
        return;
    }

    if (JOY_NEW(DPAD_UP) || JOY_REPEAT(DPAD_UP))
    {
        PlaySE(SE_BXPY_GENERIC);
        BXPY_ChangePosition(-1);
        BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
        BXPY_DisplayPlayerPartyCursorMove();
        return;
    }

    if (JOY_NEW(DPAD_DOWN) || JOY_REPEAT(DPAD_DOWN))
    {
        PlaySE(SE_BXPY_GENERIC);
        BXPY_ChangePosition(1);
        BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
        BXPY_DisplayPlayerPartyCursorMove();
        return;
    }

    if (JOY_NEW(A_BUTTON) || JOY_REPEAT(A_BUTTON))
    {
        if (BXPY_IsCursorOnEmpty())
        {
            PlaySE(SE_BXPY_ERROR);
        }
        else if (BXPY_IsCursorOnEnemy() && BXPY_IsOpenTeamSheetOn())
        {
            BXPY_GoToPokemonSummary(taskId);
        }
        else if (BXPY_IsCursorOnPartner())
        {
            BXPY_GoToPokemonSummary(taskId);
        }
        else if (BXPY_IsCursorOnEnemy() && !BXPY_IsOpenTeamSheetOn())
        {
            return;
        }
        else
        {
            BXPY_SelectMonAndShowMenu(taskId);
        }
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        // Room scripts are already in a match. Back undoes the last pick
        // without forfeiting the series or leaving a link partner waiting.
        if (BXPY_GetBattleFlags() & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_PREPARED_FACILITY))
        {
            u32 count = BXPY_CountNumberSelected();
            if (count)
            {
                BXPY_RemoveIndexFromSelected(BXPY_GetSelectedMons(count - 1));
                BXPY_RefreshSelectedSprites();
                BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
            }
            else
                PlaySE(SE_BXPY_ERROR);
            return;
        }
        PlaySE(SE_BXPY_REMOVE);
        PlaySoundStartFadeQuitApp(taskId);
        gTasks[taskId].data[0] = TRUE;
        return;
    }

    if (JOY_NEW(START_BUTTON) || JOY_REPEAT(START_BUTTON))
    {
        if (!BXPY_HasSelectedEnough())
            return;

        PlaySoundStartFadeQuitApp(taskId);
        return;
    }

    if (JOY_NEW(SELECT_BUTTON) || JOY_REPEAT(SELECT_BUTTON))
    {
        if (!BXPY_BattleGreaterThanTwoTrainers())
        {
            PlaySE(SE_BXPY_ERROR);
            return;
        }
        PlaySE(SE_BXPY_SWITCH_PAGE);
        BeginNormalPaletteFade(PALETTES_ALL, -4, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_BXPY_SwitchPage;
    }
}

static void Task_BXPY_SwitchPage(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    BXPY_TogglePage();
    BXPY_DrawPage();
    BXPY_CreateCursorSprite();
    BXPY_CreateHighlightSprite();
    CpuFill32(RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);
    BeginNormalPaletteFade(PALETTES_ALL, -4, 16, 0, RGB_BLACK);
    gTasks[taskId].func = Task_BXPY_PartySelection;
}

static void BXPY_AddRemoveSelectedMon(void)
{
    u32 currentIndex = BXPY_GetPosition();

    if (BXPY_IsCursorOnSelectedMon())
    {
        BXPY_RemoveIndexFromSelected(currentIndex);
    }
    else if (!BXPY_HasSelectedEnough())
    {
        BXPY_SetSelectedMons(BXPY_CountNumberSelected(), currentIndex);
    }

    BXPY_RefreshSelectedSprites();
    BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
}

static void BXPY_RemoveIndexFromSelected(u32 currentIndex)
{
    PlaySE(SE_BXPY_REMOVE);
    u32 bringSize = min(BXPY_GetBringSize(),NUM_BXPY_MAX_MONS_SHOWED);
    u32 selectedIndex = 0;

    for (selectedIndex = 0; selectedIndex < bringSize; selectedIndex++)
        if (BXPY_GetSelectedMons(selectedIndex) == currentIndex)
            BXPY_SetSelectedMons(selectedIndex,BXPY_EMPTY_MON);

    u32 i, last;
    for (i = 0, last = 0; i < bringSize; i++)
    {
        u32 mon = (BXPY_GetSelectedMons(i));

        if (mon != BXPY_EMPTY_MON)
        {
            if (i != last)
                BXPY_SetSelectedMons(last,mon);
            last++;
        }
    }

    for (; last < bringSize; last++)
        BXPY_SetSelectedMons(last,BXPY_EMPTY_MON);
}

static void BXPY_ChangePosition(s32 delta)
{
    u32 current = BXPY_GetPosition();
    s32 new = delta + current;
    u32 max = (PARTY_SIZE * 2) - 1;

    // Tower Multis show one three-slot column per trainer. Skip the
    // unused rows, preserving the normal wrap to the other column.
    if (BXPY_GetBringSize() == MULTI_PARTY_SIZE && (BXPY_GetBattleFlags() & BATTLE_TYPE_FRONTIER))
    {
        if (delta == 1 && current % PARTY_SIZE == MULTI_PARTY_SIZE - 1)
            new = current < PARTY_SIZE ? PARTY_SIZE : 0;
        if (delta == -1 && current % PARTY_SIZE == 0)
            new = (current < PARTY_SIZE ? PARTY_SIZE : 0) + MULTI_PARTY_SIZE - 1;
    }

    if (delta == 6)
    {
        if (new > max)
            new = current - 6;
    }
    else if (delta == -6)
    {
        if (new < 0)
            new = current + 6;
    }

    if (new < 0)
        new = max;

    if (new > max)
        new = 0;

    BXPY_SetPosition(new);
}

static void BXPY_SetPosition(u32 position)
{
    sBXPYState->position = position;
}

static u8 BXPY_GetPosition(void)
{
    return sBXPYState->position;
}

static u8 BXPY_GetBringSize(void)
{
    return sBXPYState->bringSize;
}

static void BXPY_SetBringSize(u32 bringSize)
{
    sBXPYState->bringSize = bringSize;
}

static u8 BXPY_GetPickSize(void)
{
    return sBXPYState->pickSize;
}

static void BXPY_SetPickSize(u32 pickSize)
{
    sBXPYState->pickSize = pickSize;
}

static void BXPY_SetBattleFlags(u32 battleFlags)
{
    sBXPYState->battleFlags = battleFlags;
}

static u32 BXPY_GetBattleFlags(void)
{
    return sBXPYState->battleFlags;
}

static void BXPY_SetPage(enum BXPYPages page)
{
    sBXPYState->page = page;
}

static u32 BXPY_GetPage(void)
{
    return sBXPYState->page;
}

static bool8 BXPY_IsOnPartnerPage(void)
{
    return (BXPY_GetPage() == BXPY_PAGE_OPPONENT_B);
}

static void BXPY_TogglePage(void)
{
    u32 newPage = (BXPY_GetPage() == BXPY_PAGE_OPPONENT_A) ? BXPY_PAGE_OPPONENT_B : BXPY_PAGE_OPPONENT_A;

    BXPY_SetPage(newPage);
}

static void BXPY_SetMonSpriteId(u32 side, u32 partyIndex, u32 spriteId)
{
    sBXPYState->monSpriteId[side][partyIndex] = spriteId;
}

static u8 BXPY_GetMonSpriteId(u32 side, u32 partyIndex)
{
    return sBXPYState->monSpriteId[side][partyIndex];
}

static void BXPY_SetPlayerHpSpriteId(u32 partyIndex, u32 spriteId)
{
    sBXPYState->playerHpSpriteId[partyIndex] = spriteId;
}

static u8 BXPY_GetPlayerHpSpriteId(u32 partyIndex)
{
    return sBXPYState->playerHpSpriteId[partyIndex];
}

static void BXPY_SetGenderSpriteId(u32 side, u32 partyIndex, u32 spriteId)
{
    sBXPYState->genderSpriteId[side][partyIndex] = spriteId;
}

static u8 BXPY_GetGenderSpriteId(u32 side, u32 partyIndex)
{
    return sBXPYState->genderSpriteId[side][partyIndex];
}

static void BXPY_SetPlayerSelectedSpriteId(u32 partyIndex, u32 spriteId)
{
    sBXPYState->playerSelectedSpriteId[partyIndex] = spriteId;
}

static u8 BXPY_GetPlayerSelectedSpriteId(u32 partyIndex)
{
    return sBXPYState->playerSelectedSpriteId[partyIndex];
}

static void BXPY_SetPlayerSelectedTailSpriteId(u32 partyIndex, u32 spriteId)
{
    sBXPYState->playerSelectedTailSpriteId[partyIndex] = spriteId;
}

static u8 BXPY_GetPlayerSelectedTailSpriteId(u32 partyIndex)
{
    return sBXPYState->playerSelectedTailSpriteId[partyIndex];
}

static void BXPY_SetEnemyTypeSpriteId(u32 partyIndex, u32 typeIndex, u32 spriteId)
{
    sBXPYState->enemyTypeSpriteId[partyIndex][typeIndex] = spriteId;
}

static u8 BXPY_GetEnemyTypeSpriteId(u32 partyIndex, u32 typeIndex)
{
    return sBXPYState->enemyTypeSpriteId[partyIndex][typeIndex];
}

static void BXPY_SetCursorSpriteId(u32 spriteId)
{
    sBXPYState->cursorSpriteId = spriteId;
}

static u8 BXPY_GetCursorSpriteId(void)
{
    return sBXPYState->cursorSpriteId;
}

static void BXPY_SetHighlightSpriteId(u32 index, u32 spriteId)
{
    sBXPYState->highlightSpriteId[index] = spriteId;
}

static u8 BXPY_GetHighlightSpriteId(u32 index)
{
    return sBXPYState->highlightSpriteId[index];
}

static void BXPY_SetSelectedMons(u32 monIndex, u32 order)
{
    sBXPYState->selectedMons[monIndex] = order;
}

static u8 BXPY_GetSelectedMons(u32 monIndex)
{
    return sBXPYState->selectedMons[monIndex];
}

u32 IsDoingBringXPickYSelection(void)
{
    return (FindTaskIdByFunc(Task_BXPY_PartySelection) != TASK_NONE);
}

static const struct BgTemplate sBXPYBgTemplates[] =
{
    [BG0_BXPY_TEXT] =
    {
        .bg = BG0_BXPY_TEXT,
        .charBaseIndex = 2,
        .mapBaseIndex = 17,
        .priority = 0,
    },
    [BG1_BXPY_INFO] =
    {
        .bg = BG1_BXPY_INFO,
        .charBaseIndex = 3,
        .mapBaseIndex = 31,
        .priority = 1,
    },
    [BG2_BXPY_PARTY_BG] =
    {
        .bg = BG2_BXPY_PARTY_BG,
        .charBaseIndex = 0,
        .mapBaseIndex = 5,
        .priority = 2,
    },
    [BG3_BXPY_WALLPAPER] =
    {
        .bg = BG3_BXPY_WALLPAPER,
        .charBaseIndex = 1,
        .mapBaseIndex = 9,
        .priority = 2,
    },
};
#if BXPY_SKIN == BXPY_CHAMPIONS
#include "data/bxpy_graphics_champions.h"
#else
#include "data/bxpy_graphics_emerald.h"
#endif

static const u16 bxpyTypesPalette[] = INCBIN_U16("graphics/bxpy/types.gbapal");

static const struct {
    const u32 *tiles;
    const u32 *tilemap;
} sBXPY_BackgroundGraphics[BG_BXPY_COUNT] =
{
    [BG0_BXPY_TEXT] =
    {
        .tiles = NULL,
        .tilemap = NULL,
    },
    [BG1_BXPY_INFO] =
    {
        .tiles = NULL,
        .tilemap = NULL,
    },
    [BG2_BXPY_PARTY_BG] =
    {
        .tiles = bxpyPartyBgTiles,
        .tilemap = bxpyPartyBgTilemap,
    },
    [BG3_BXPY_WALLPAPER] =
    {
        .tiles = bxpyWallpaperTiles,
        .tilemap = bxpyWallpaperTilemap,
    },
};

static const struct BXPYSpriteSheet sBXPYSpriteSheets[BXPY_SPRITEID_COUNT] =
{
    [BXPY_SPRITEID_CURSOR] =
    {
        {
            .data = bxpyCursorTiles,
            .size = TILE_OFFSET_4BPP(4),
            .tag = BXPY_SPRITETAG_CURSOR,
        },
        {
            .data = bxpyCursorPalette,
            .tag = BXPY_PALTAG_SPRITE,
        },
    },
    [BXPY_SPRITEID_PLAYER_GENDER_0] =
    {
        {
            .data = (const u16[])INCBIN_U16("graphics/bxpy/gender.4bpp"),
            .size = TILE_OFFSET_4BPP(12),
            .tag = BXPY_SPRITETAG_GENDER,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_0] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_0,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_1] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_1,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_2] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_2,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_3] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_3,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_4] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_4,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_5] =
    {
        {
            .data = bxpySelectedTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_5,
        },
    },
    [BXPY_SPRITEID_PLAYER_HP_0] =
    {
        {
            .data = (const u16[])INCBIN_U16("graphics/bxpy/hp.4bpp"),
            .size = TILE_OFFSET_4BPP(128),
            .tag = BXPY_SPRITETAG_HP,
        },
    },
    [BXPY_SPRITEID_HIGHLIGHT_LEFT] =
    {
        {
            .data = bxpyHighlightTiles,
            .size = TILE_OFFSET_4BPP(96),
            .tag = BXPY_SPRITETAG_HIGHLIGHT,
        },
        {
            .data = bxpyHighlightPalette,
            .tag = BXPY_PALTAG_HIGHLIGHT,
        },
    },
    [BXPY_SPRITEID_ENEMY_TYPE_0_MON_0] =
    {
        {
            .data = (const u16[])INCBIN_U16("graphics/bxpy/types.4bpp"),
            .size = TILE_OFFSET_4BPP(84),
            .tag = BXPY_SPRITETAG_TYPE,
        },
    },
    [BXPY_SPRITEID_PLAYER_SELECTED_TAIL_0] =
    {
        {
            .data = bxpySelectedTailTiles,
            .size = TILE_OFFSET_4BPP(8),
            .tag = BXPY_SPRITETAG_SELECTED_TAIL,
        },
    },
};

static const struct WindowTemplate sBXPYWindows[] =
{
    [WIN_BXPY_PLAYER_INFO] =
    {
        .bg = BG1_BXPY_INFO,
        .tilemapLeft = 2,
        .tilemapTop = 0,
        .width = 12,
        .height = 18,
        .paletteNum = BXPY_PALETTE_TEXT_ID,
    },
    [WIN_BXPY_ENEMY_NAME] =
    {
        .bg = BG1_BXPY_INFO,
        .tilemapLeft = 19,
        .tilemapTop = 0,
        .width = 9,
        .height = 2,
        .paletteNum = BXPY_PALETTE_TEXT_ID,
    },
    [WIN_BXPY_ENEMY_LEVELS] =
    {
        .bg = BG1_BXPY_INFO,
        .tilemapLeft = 23,
        .tilemapTop = 2,
        .width = 4,
        .height = 16,
        .paletteNum = BXPY_PALETTE_TEXT_ID,
    },
    [WIN_BXPY_HELP_BAR] =
    {
        .bg = BG1_BXPY_INFO,
        .tilemapLeft = 0,
        .tilemapTop = 18,
        .width = 30,
        .height = 2,
        .paletteNum = BXPY_PALETTE_TEXT_ID,
    },
    [WIN_BXPY_MENU] =
    {
        .bg = BG0_BXPY_TEXT,
        .tilemapLeft = 21,
        .tilemapTop = 12,
        .width = 8,
        .height = 6,
        .paletteNum = BXPY_PALETTE_MENU_ID,
    },
    [WIN_BXPY_MENU_FULL]
    {
        .bg = BG0_BXPY_TEXT,
        .tilemapLeft = 21,
        .tilemapTop = 14,
        .width = 8,
        .height = 4,
        .paletteNum = BXPY_PALETTE_MENU_ID,
    },
    // Scratch window for the selection sprite. Never placed on a BG.
    [WIN_BXPY_ORDER] =
    {
        .bg = BG1_BXPY_INFO,
        .width = 2,
        .height = 2,
    },
    DUMMY_WIN_TEMPLATE
};

const u8 sBXPYWindowFontColors[BXPY_FONT_COLOR_COUNT][3] =
{
    [BXPY_FONT_COLOR_PLAYER] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_PALETTE_WHITE,
        BXPY_TEXT_PALETTE_PLAYER_HIGHLIGHT,
    },
    [BXPY_FONT_COLOR_PLAYER_SELECTED] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_PALETTE_BLACK,
        BXPY_TEXT_PALETTE_PLAYER_SELECTED_HIGHLIGHT,
    },
    [BXPY_FONT_COLOR_ENEMY_NAME] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_PALETTE_WHITE,
        BXPY_TEXT_PALETTE_ENEMY_HIGHLIGHT,
    },
    [BXPY_FONT_COLOR_ENEMY] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_PALETTE_WHITE,
        BXPY_TEXT_PALETTE_ENEMY_HIGHLIGHT,
    },
    [BXPY_FONT_COLOR_HELP_BAR] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_PALETTE_WHITE,
        BXPY_TEXT_PALETTE_BLACK,
    },
    [BXPY_FONT_COLOR_SELECT_SPRITE] =
    {
        BXPY_TEXT_PALETTE_TRANSPERANT,
        BXPY_TEXT_SELECT_PALETTE_BLACK,
        BXPY_TEXT_SELECT_PALETTE_GRAY
    },
};

static void BXPY_VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();

    if (BXPY_SKIN != BXPY_CHAMPIONS)
        return;

    if (!BXPY_SCROLLING_BACKGROUND)
        return;

    ChangeBgX(BG3_BXPY_WALLPAPER, 64, BG_COORD_ADD);
    ChangeBgY(BG3_BXPY_WALLPAPER, 64, BG_COORD_ADD);
}

static void BXPY_MainCB(void)
{
    RunTasks();
    if (gMain.callback2 != BXPY_MainCB)
        return;
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static bool8 BXPY_InitalizeBackgrounds(void)
{
    ResetAllBgsCoordinates();

    if (!AllocZeroedTilemapBuffers())
        return FALSE;

    HandleAndShowBgs();

    return TRUE;
}

static bool8 AllocZeroedTilemapBuffers(void)
{
    for (enum BXPYBackgrounds backgroundId = 0; backgroundId < BG_BXPY_COUNT; backgroundId++)
    {
        sBgTilemapBuffer[backgroundId] = AllocZeroed(BG_SCREEN_SIZE);

        if (sBgTilemapBuffer[backgroundId] == NULL)
            return FALSE;

        memset(sBgTilemapBuffer[backgroundId],0,BG_SCREEN_SIZE);
    }
    return TRUE;
}

static void HandleAndShowBgs(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBXPYBgTemplates, NELEMS(sBXPYBgTemplates));
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);

    for (enum BXPYBackgrounds backgroundId = 0; backgroundId < BG_BXPY_COUNT; backgroundId++)
    {
        SetScheduleBgs(backgroundId);
        ShowBg(backgroundId);
    }
}

static void SetScheduleBgs(enum BXPYBackgrounds backgroundId)
{
    SetBgTilemapBuffer(backgroundId, sBgTilemapBuffer[backgroundId]);
    ScheduleBgCopyTilemapToVram(backgroundId);
}

static bool8 AreTilesOrTilemapEmpty(enum BXPYBackgrounds backgroundId)
{
    return (sBXPY_BackgroundGraphics[backgroundId].tiles == NULL || sBXPY_BackgroundGraphics[backgroundId].tilemap == NULL);
}

static void LoadGraphics(void)
{
    ResetTempTileDataBuffers();

    for (enum BXPYBackgrounds backgroundId = BG0_BXPY_TEXT; backgroundId < BG_BXPY_COUNT; backgroundId++)
    {
        if (AreTilesOrTilemapEmpty(backgroundId))
            continue;

        DecompressAndLoadBgGfxUsingHeap(backgroundId, sBXPY_BackgroundGraphics[backgroundId].tiles,0,0,0);
        CopyToBgTilemapBuffer(backgroundId, sBXPY_BackgroundGraphics[backgroundId].tilemap,0,0);
    }

    LoadBXPYPalettes();

    for (u32 spriteId = 0; spriteId < BXPY_SPRITEID_COUNT; spriteId++)
    {
        if (!BXPY_SHOW_HP_BARS && spriteId == BXPY_SPRITEID_PLAYER_HP_0)
            continue;

        if (sBXPYSpriteSheets[spriteId].spriteSheet.tag == 0)
            continue;

        LoadSpriteSheet(&sBXPYSpriteSheets[spriteId].spriteSheet);

        if (sBXPYSpriteSheets[spriteId].palette.tag == 0)
            continue;

        LoadSpritePalette(&sBXPYSpriteSheets[spriteId].palette);
    }
}

static void LoadBXPYPalettes(void)
{
    LoadMonIconPalettes();
    LoadPalette(bxpyPartyBgPalette, BXPY_PALETTE_PARTYBG_SLOT, PLTT_SIZE_4BPP*2);
    LoadPalette(bxpyWallpaperPalette, BXPY_PALETTE_WALLPAPER_SLOT, PLTT_SIZE_4BPP);
    LoadPalette(bxpyTextPalettes, BXPY_PALETTE_TEXT_SLOT, PLTT_SIZE_4BPP);
    LoadPalette(bxpyTypesPalette, BXPY_PALETTE_TYPES_SLOT, PLTT_SIZE_4BPP*3);
}

static void PlaySoundStartFadeQuitApp(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].data[0] = FALSE;
    gTasks[taskId].func = Task_WaitFadeAndExitGracefully;
}

static void Task_WaitFadeAndExitGracefully(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    u8 slots[MAX_BATTLE_TRAINERS][PARTY_SIZE];
    u32 flags = BXPY_GetBattleFlags();
    u32 pick = BXPY_GetPickSize();
    bool32 confirmed = !gTasks[taskId].data[0] && BXPY_HasSelectedEnough();
    memcpy(slots[B_TRAINER_PLAYER], sBXPYState->selectedMons, PARTY_SIZE);
    DestroyTask(taskId);
    SetVBlankHBlankCallbacksToNull();
    BXPY_FreeResources();
    if (confirmed)
    {
        gBattleTypeFlags = flags;
        if (!BXPY_SetupAIData())
        {
            BXPY_ClearAIData();
            BXPY_Exit(flags, FALSE);
            return;
        }
        // Score against the entire preview before either roster is shortened.
        struct BXPYAiPartyData trainers[MAX_BATTLE_TRAINERS] = {0};
        for (u32 i = 1; i < MAX_BATTLE_TRAINERS; ++i)
        {
            if (!BXPY_PartySize(i))
                continue;
            u32 count = pick;
            if (flags & BATTLE_TYPE_FRONTIER)
            {
                // Tower picks are per trainer. Split a Pike pair's three
                // choices across the two trainers, keeping both leads.
                if ((flags & BATTLE_TYPE_TWO_OPPONENTS) && !(flags & BATTLE_TYPE_MULTI))
                    count = max(1, (pick + (i == B_TRAINER_OPPONENT_A)) / 2);
            }
            else if (i != B_TRAINER_PARTNER)
            {
                if (flags & BATTLE_TYPE_INGAME_PARTNER)
                    count *= 2;
                if (flags & BATTLE_TYPE_TWO_OPPONENTS)
                    count /= 2;
            }
            BXPY_PrepareTrainer(i, &trainers[i], count);
        }
        BXPY_ClearAIData();
        BXPY_ChooseParty(&trainers[B_TRAINER_OPPONENT_A], slots[B_TRAINER_OPPONENT_A],
                         &trainers[B_TRAINER_OPPONENT_B], slots[B_TRAINER_OPPONENT_B]);
        if (trainers[B_TRAINER_PARTNER].count)
            BXPY_ChooseParty(&trainers[B_TRAINER_PARTNER], slots[B_TRAINER_PARTNER], NULL, NULL);
        for (u32 i = 0; i < MAX_BATTLE_TRAINERS; ++i)
            if (BXPY_PartySize(i))
                BXPY_SelectPartyMembers(BXPY_GetParty(i), slots[i], i);
    }
    BXPY_Exit(flags, confirmed);
}

static void FreeSpritePalettesResetSpriteData(void)
{
    ResetSpriteData();
    FreeSpriteTileRanges();
    FreeAllSpritePalettes();
    ClearDma3Requests();
}

static void BXPY_FreeResources(void)
{
    FreeSpritePalettesResetSpriteData();
    BXPY_FreeStructs();
    BXPY_FreeBackgrounds();
    FreeAllWindowBuffers();
    ResetSpriteData();
}

static void BXPY_FreeStructs(void)
{
    TRY_FREE_AND_SET_NULL(sBXPYState);
}

static void BXPY_FreeBackgrounds(void)
{
    for (enum BXPYBackgrounds backgroundId = 0; backgroundId < BG_BXPY_COUNT; backgroundId++)
        if (sBgTilemapBuffer[backgroundId] != NULL)
            TRY_FREE_AND_SET_NULL(sBgTilemapBuffer[backgroundId]);
}

static bool8 BXPY_AllocateStructs(void)
{
    sBXPYState = AllocZeroed(sizeof(struct BXPYState));

    return (sBXPYState == NULL);
}


void BXPY_SetupCallback(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();
        ScanlineEffect_Stop();
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        ClearScheduledBgCopiesToVram();
        DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
        // Keep the current track and playback position through preview and summaries.
        gMain.state++;
        break;
    case 1:
        ResetPaletteFade();
        ResetTasks();
        FreeSpritePalettesResetSpriteData();
        BXPY_ResetAllSpriteIds();
        gMain.state++;
        break;
    case 2:
        if (BXPY_InitalizeBackgrounds())
            LoadGraphics();
        else
        {
            u32 flags = BXPY_GetBattleFlags();
            BXPY_FreeResources();
            BXPY_Exit(flags, FALSE);
            return;
        }
        gMain.state++;
        break;
    case 3:
        if (FreeTempTileDataBuffersIfPossible())
            return;
        BXPY_InitWindows();
        BXPY_DrawPage();
        BXPY_CreateCursorSprite();
        BXPY_CreateHighlightSprite();
        gMain.state++;
        break;
    case 4:
        if (IsDma3ManagerBusyWithBgCopy())
            return;
        CreateTask(Task_BXPY_PartySelection,0);
        // Sprite creation can reload palettes after the backgrounds load.
        CpuFill32(RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetVBlankCallback(BXPY_VBlankCB);
        SetMainCallback2(BXPY_MainCB);
        break;
    }
}

static void SpriteCB_BXPYCursor(struct Sprite *sprite)
{
    u32 position = BXPY_GetPosition();

    if (BXPY_IsCursorOnEnemy())
    {
        u32 enemyPos = position - PARTY_SIZE;
        sprite->y = BXPY_Y_POSITION_INITAL_ENEMY + (enemyPos * BXPY_Y_POSITION_OFFSET_ENEMY);
        sprite->x2 = (gSineTable[(u8)sprite->data[0]] / 128) + BXPY_X_POSITION_OFFSET_ENEMY;
        sprite->data[0] += 8;
    }
    else
    {
        sprite->y = BXPY_Y_POSITION_INITAL_PLAYER + (position * BXPY_Y_POSITION_OFFSET_PLAYER);
        sprite->x2 = gSineTable[(u8)sprite->data[0]] / 128;
        sprite->data[0] += 8;
    }
}

static void BXPY_CreateCursorSprite(void)
{
    struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

    TempSpriteTemplate.tileTag = BXPY_SPRITETAG_CURSOR;
    TempSpriteTemplate.callback = SpriteCB_BXPYCursor;
    TempSpriteTemplate.paletteTag = BXPY_PALTAG_SPRITE;

    u32 spriteId = CreateSprite(&TempSpriteTemplate, 6, BXPY_Y_POSITION_INITAL_PLAYER, 0);
    gSprites[spriteId].oam.shape = SPRITE_SHAPE(16x16);
    gSprites[spriteId].oam.size = SPRITE_SIZE(16x16);
    gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].oam.priority = 0;
    gSprites[spriteId].subpriority = 0;

    BXPY_SetCursorSpriteId(spriteId);
}

static void ClearWindowCopyToVram(u32 windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void BXPY_InitWindows(void)
{
    const struct WindowTemplate *templates = sBXPYWindows;

    InitWindows(templates);

    u32 baseBlock = 1;
    for (enum BXPYWindows windowId = 0; windowId < WIN_BXPY_COUNT; windowId++)
    {
        if (windowId == WIN_BXPY_ORDER)
            continue;
        SetWindowAttribute(windowId, WINDOW_BASE_BLOCK, baseBlock);
        ClearWindowCopyToVram(windowId);
        baseBlock += (templates[windowId].width * templates[windowId].height);
    }
    DeactivateAllTextPrinters();
}

static void BXPY_DisplayParty(enum BattleSide side, bool32 cursorMove)
{
    u32 bringSize = min(BXPY_GetBringSize(),NUM_BXPY_MAX_MONS_SHOWED);
    enum BXPYWindows windowId = (side == B_SIDE_PLAYER) ? WIN_BXPY_PLAYER_INFO : WIN_BXPY_ENEMY_LEVELS;

    enum BattleTrainer trainer = BXPY_DetermineTrainer(side, BXPY_GetPage());

    FillWindowPixelBuffer(windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));

    bringSize = min(bringSize, BXPY_PartySize(trainer));
    for (u32 partyMonIndex = 0; partyMonIndex < bringSize; partyMonIndex++)
    {
        struct Pokemon *mon = &BXPY_GetParty(trainer)[partyMonIndex];

        if (!BXPY_IsValid(mon))
            continue;

        BXPY_DisplayPartyMonText(windowId, mon, side, partyMonIndex);

        if (cursorMove == TRUE)
            continue;

        BXPY_DisplayPartyMonIcons(windowId, mon, partyMonIndex, side, GetMonData(mon, MON_DATA_SPECIES_OR_EGG));
    }

    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static const union AnimCmd sAnim_Selected[] =
{
    ANIMCMD_FRAME(BXPY_SELECTED_FRAME_0,4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_SelectedHighlight[] =
{
    ANIMCMD_FRAME(BXPY_SELECTED_FRAME_1,4),
    ANIMCMD_END,
};

static const union AnimCmd * const sSpriteAnimTable_Selected[] =
{
    sAnim_Selected,
    sAnim_SelectedHighlight,
};

static void BXPY_CreateSelectionSprite(u32 partyMonIndex, enum BattleSide side)
{
    if (side == B_SIDE_OPPONENT)
        return;

    if (BXPY_GetPlayerSelectedSpriteId(partyMonIndex) != SPRITE_NONE)
        return;

    struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

    TempSpriteTemplate.tileTag = BXPY_SPRITETAG_SELECTED_0 + partyMonIndex;
    TempSpriteTemplate.callback = SpriteCB_SelectionSprite;
    TempSpriteTemplate.paletteTag = BXPY_PALTAG_HIGHLIGHT;
    TempSpriteTemplate.anims = sSpriteAnimTable_Selected;

    u32 y = 10 + (24 * partyMonIndex);
    u32 spriteId = CreateSprite(&TempSpriteTemplate, 15, y, 0);
    gSprites[spriteId].data[1] = spriteId;
    gSprites[spriteId].data[2] = partyMonIndex;
    gSprites[spriteId].oam.shape = SPRITE_SHAPE(16x16);
    gSprites[spriteId].oam.size = SPRITE_SIZE(16x16);
    gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].oam.priority = 0;
    gSprites[spriteId].subpriority = 0;

    BXPY_SetPlayerSelectedSpriteId(partyMonIndex,spriteId);
}

static void BXPY_CreateSelectionSpriteTail(u32 partyMonIndex, enum BattleSide side)
{
    if (side == B_SIDE_OPPONENT)
        return;

    if (BXPY_GetPlayerSelectedTailSpriteId(partyMonIndex) != SPRITE_NONE)
        return;

    struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

    TempSpriteTemplate.tileTag = BXPY_SPRITETAG_SELECTED_TAIL;
    TempSpriteTemplate.callback = SpriteCB_SelectionSprite;
    TempSpriteTemplate.paletteTag = BXPY_PALTAG_HIGHLIGHT;
    TempSpriteTemplate.anims = sSpriteAnimTable_Selected;

    u32 y = 11 + (24 * partyMonIndex);
    u32 spriteId = CreateSprite(&TempSpriteTemplate, 129, y, 0);
    gSprites[spriteId].data[1] = spriteId;
    gSprites[spriteId].data[2] = partyMonIndex;
    gSprites[spriteId].data[3] = TRUE;
    gSprites[spriteId].oam.shape = SPRITE_SHAPE(16x16);
    gSprites[spriteId].oam.size = SPRITE_SIZE(16x16);
    gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].oam.priority = 2;
    gSprites[spriteId].subpriority = 0;

    BXPY_SetPlayerSelectedTailSpriteId(partyMonIndex, spriteId);
}

static void SpriteCB_SelectionSprite(struct Sprite *sprite)
{
    if (BXPY_IsOnPartnerPage())
    {
        sprite->invisible = TRUE;
        return;
    }

    u32 mon = sprite->data[2];
    bool32 isAlreadySelected = BXPY_IsMonAlreadySelected(mon);
    sprite->invisible = (!isAlreadySelected);

    u32 anim = (BXPY_GetPosition() != mon) ? BXPY_SELECTED : BXPY_SELECTED_HIGHLIGHT;
        StartSpriteAnimIfDifferent(sprite,anim);

    if (sprite->data[3])
        return;

    u32 spriteId = sprite->data[1];
    BXPY_DrawOrderOnSelectionSprite(spriteId,BXPY_GetOrderForMon(mon));
}

static void BXPY_DrawOrderOnSelectionSprite(u32 spriteId, u32 index)
{
    if (index >= min(BXPY_GetBringSize(), NUM_BXPY_MAX_MONS_SHOWED))
        return;

    struct Sprite *sprite = &gSprites[spriteId];
    if (sprite->data[4] == index + 1)
        return;
    sprite->data[4] = index + 1;

    // This text engine prints to windows. Composite the level font over each
    // original badge frame so moving the cursor keeps the number and shading.
    u8 order[BXPY_ORDER_STR_LENGTH];
    ConvertIntToDecimalStringN(order, index + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
    const u32 frameSize = 4 * TILE_SIZE_4BPP;
    for (u32 frame = 0; frame < 2; frame++)
    {
        CopyToWindowPixelBuffer(WIN_BXPY_ORDER, (const u8 *)bxpySelectedTiles + frame * frameSize, frameSize, 0);
        AddTextPrinterParameterized3(WIN_BXPY_ORDER, FONT_BXPY_LEVEL, 2, 0,
                                     sBXPYWindowFontColors[BXPY_FONT_COLOR_SELECT_SPRITE], TEXT_SKIP_DRAW, order);
        CpuCopy16((const void *)GetWindowAttribute(WIN_BXPY_ORDER, WINDOW_TILE_DATA),
                  (u8 *)OBJ_VRAM0 + sprite->sheetTileStart * TILE_SIZE_4BPP + frame * frameSize, frameSize);
    }
}

static u8 BXPY_GetOrderForMon(u32 monIndex)
{
    u32 bringSize = min(BXPY_GetBringSize(),NUM_BXPY_MAX_MONS_SHOWED);
    for (u32 selectedIndex = 0; selectedIndex < bringSize; selectedIndex++)
        if (BXPY_GetSelectedMons(selectedIndex) == monIndex)
            return selectedIndex;

    return bringSize;
}

static bool8 BXPY_IsMonAlreadySelected(u32 partyMonIndex)
{
    u32 bringSize = min(BXPY_GetBringSize(),NUM_BXPY_MAX_MONS_SHOWED);
    for (u32 selectedIndex = 0; selectedIndex < bringSize; selectedIndex++)
        if (BXPY_GetSelectedMons(selectedIndex) == partyMonIndex)
            return TRUE;

    return FALSE;
}

static void BXPY_DisplayPlayerParty(void)
{
    BXPY_DisplayParty(B_SIDE_PLAYER,FALSE);
}

static void BXPY_DisplayPlayerPartyCursorMove(void)
{
    BXPY_DisplayParty(B_SIDE_PLAYER,TRUE);
}

static void BXPY_DisplayPartyMonText(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    BXPY_PrintNickname(windowId, mon, side, partyMonIndex);
    BXPY_PrintItemName(windowId, mon, side, partyMonIndex);
    BXPY_PrintLevel(windowId, mon, side, partyMonIndex);
}

static void BXPY_DisplayPartyMonIcons(enum BXPYWindows windowId, struct Pokemon *mon, u32 partyMonIndex, enum BattleSide side, u32 species)
{
    BXPY_PrintGender(windowId, mon, side, partyMonIndex);
    BXPY_PrintTypes(windowId, mon, side, partyMonIndex);
    BXPY_PrintMonIcon(windowId, mon, side, partyMonIndex,species);
    if (BXPY_SHOW_HP_BARS)
        BXPY_PrintHP(windowId, mon, side, partyMonIndex);
    BXPY_CreateSelectionSprite(partyMonIndex, side);
    BXPY_CreateSelectionSpriteTail(partyMonIndex, side);
}

static void BXPY_PrintNickname(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    if (side == B_SIDE_OPPONENT)
        return;

    u32 x = 8;
    u32 y = 2 + (partyMonIndex * 24);
    u32 fontId = FONT_BXPY_SPECIES_NAME;
    u32 letterSpacing = GetFontAttribute(fontId, FONTATTR_LETTER_SPACING);
    u32 lineSpacing = GetFontAttribute(fontId, FONTATTR_LINE_SPACING);
    u32 windowWidth = BXPY_SPECIES_NICKNAME_WIDTH * TILE_SIZE_1BPP;
    u32 color = (BXPY_GetPosition() == partyMonIndex) ? BXPY_FONT_COLOR_PLAYER_SELECTED : BXPY_FONT_COLOR_PLAYER;

    GetMonData(mon,MON_DATA_NICKNAME,gStringVar1);
    fontId = GetFontIdToFit(gStringVar1,fontId,letterSpacing,windowWidth);

    AddTextPrinterParameterized4(windowId, fontId, x, y, letterSpacing, lineSpacing, sBXPYWindowFontColors[color], TEXT_SKIP_DRAW, gStringVar1);
}

static void BXPY_PrintItemName(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    if (side == B_SIDE_OPPONENT)
        return;

    u32 heldItem = GetMonData(mon,MON_DATA_HELD_ITEM);
    if (heldItem == ITEM_NONE)
        return;

    u32 x = 8;
    u32 y = 12 + (partyMonIndex * 24);
    u32 fontId = FONT_BXPY_SPECIES_NAME;
    u32 letterSpacing = GetFontAttribute(fontId, FONTATTR_LETTER_SPACING);
    u32 lineSpacing = GetFontAttribute(fontId, FONTATTR_LINE_SPACING);
    u32 windowWidth = BXPY_SPECIES_ITEM_WIDTH * TILE_SIZE_1BPP;
    u32 color = (BXPY_GetPosition() == partyMonIndex) ? BXPY_FONT_COLOR_PLAYER_SELECTED : BXPY_FONT_COLOR_PLAYER;

    StringCopy(gStringVar1, GetItemName(heldItem));
    fontId = GetFontIdToFit(gStringVar1,fontId,letterSpacing,windowWidth);

    AddTextPrinterParameterized4(windowId, fontId, x, y, letterSpacing, lineSpacing, sBXPYWindowFontColors[color], TEXT_SKIP_DRAW, gStringVar1);
}

static void BXPY_PrintLevel(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    u32 x = (side == B_SIDE_PLAYER) ? 74 : 6;
    u32 y = (side == B_SIDE_PLAYER) ? 2 + (partyMonIndex * 24) : 6 + (partyMonIndex * 22);
    u32 fontId = FONT_BXPY_LEVEL;
    u32 letterSpacing = GetFontAttribute(fontId, FONTATTR_LETTER_SPACING);
    u32 lineSpacing = GetFontAttribute(fontId, FONTATTR_LINE_SPACING);
    u32 color = 0;

    if (side == B_SIDE_OPPONENT)
        color = BXPY_FONT_COLOR_ENEMY;
    else if (BXPY_GetPosition() == partyMonIndex)
        color = BXPY_FONT_COLOR_PLAYER_SELECTED;
    else
        color = BXPY_FONT_COLOR_PLAYER;

    if (BXPY_TeamPreview_ShouldHideEnemyLevel(side))
        StringCopy(gStringVar2, COMPOUND_STRING("?"));
    else
        ConvertIntToDecimalStringN(gStringVar2,GetMonData(mon,MON_DATA_LEVEL),STR_CONV_MODE_LEFT_ALIGN,CountDigits(MAX_LEVEL));

    StringExpandPlaceholders(gStringVar1,COMPOUND_STRING("{LV}{STR_VAR_2}"));

    AddTextPrinterParameterized4(windowId, fontId, x, y, letterSpacing, lineSpacing, sBXPYWindowFontColors[color], TEXT_SKIP_DRAW, gStringVar1);
}

static const union AnimCmd sAnim_MonGenderFemale[] =
{
    ANIMCMD_FRAME(BXPY_GENDER_FRAME_FEMALE,4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_MonGenderMale[] =
{
    ANIMCMD_FRAME(BXPY_GENDER_FRAME_MALE,4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_MonGenderHidden[] =
{
    ANIMCMD_FRAME(BXPY_GENDER_FRAME_HIDDEN,4),
    ANIMCMD_END,
};

static const union AnimCmd * const sSpriteAnimTable_MonGenderIcon[] =
{
    sAnim_MonGenderFemale,
    sAnim_MonGenderMale,
    sAnim_MonGenderHidden,
};

static void BXPY_PrintGender(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    u32 gender = GetMonGender(mon);

    struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

    TempSpriteTemplate.tileTag = BXPY_SPRITETAG_GENDER;
    TempSpriteTemplate.callback = SpriteCallbackDummy;
    TempSpriteTemplate.paletteTag = BXPY_PALTAG_SPRITE;
    TempSpriteTemplate.anims = sSpriteAnimTable_MonGenderIcon;

    u32 x = (side == B_SIDE_PLAYER) ? 103 : 220;
    u32 y = (side == B_SIDE_PLAYER) ?  19 + (partyMonIndex * 24) : 29 + (partyMonIndex * 22);
    u32 spriteId = CreateSprite(&TempSpriteTemplate, x, y, 0);
    gSprites[spriteId].oam.shape = SPRITE_SHAPE(16x16);
    gSprites[spriteId].oam.size = SPRITE_SIZE(16x16);
    gSprites[spriteId].oam.priority = 1;

    u32 animState = 0;

    if (BXPY_TeamPreview_ShouldHideEnemyGender(side))
    {
        animState = BXPY_GENDER_HIDDEN;
    }
    else
    {
        animState = (gender == MON_FEMALE) ? BXPY_GENDER_FEMALE : BXPY_GENDER_MALE;
        gSprites[spriteId].invisible = (gender == MON_GENDERLESS);
    }

    StartSpriteAnimIfDifferent(&gSprites[spriteId],animState);
    BXPY_SetGenderSpriteId(side,partyMonIndex,spriteId);
}

static void BXPY_PrintMonIcon(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex, u32 species)
{
    u32 x = (side == B_SIDE_PLAYER) ? 126: 170;
    u32 y = (side == B_SIDE_PLAYER) ? 10 + (partyMonIndex * 24) : 20 + (partyMonIndex * 22);
    species = BXPY_TeamPreview_TransformSpeciesId(species, side);

    u32 spriteId = CreateMonIcon(species,SpriteCB_MonIcon,x,y,0,0);
    gSprites[spriteId].subpriority = 1;
    BXPY_SetMonSpriteId(side,partyMonIndex,spriteId);
}

static const union AnimCmd sAnim_MonHP0[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_0,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP1[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_1,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP2[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_2,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP3[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_3,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP4[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_4,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP5[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_5,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP6[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_6,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP7[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_7,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP8[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_8,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP9[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_9,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP10[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_10,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP11[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_11,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP12[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_12,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP13[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_13,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP14[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_14,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP15[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_15,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP16[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_16,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP17[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_17,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP18[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_18,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP19[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_19,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP20[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_20,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP21[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_21,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP22[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_22,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP23[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_23,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP24[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_24,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP25[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_25,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP26[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_26,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP27[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_27,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP28[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_28,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP29[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_29,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP30[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_30,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonHP31[] =
{
    ANIMCMD_FRAME(BXPY_HP_FRAME_31,4),
    ANIMCMD_END,
};

static const union AnimCmd * const sSpriteAnimTable_MonHP[] =
{
    sAnim_MonHP0,
    sAnim_MonHP1,
    sAnim_MonHP2,
    sAnim_MonHP3,
    sAnim_MonHP4,
    sAnim_MonHP5,
    sAnim_MonHP6,
    sAnim_MonHP7,
    sAnim_MonHP8,
    sAnim_MonHP9,
    sAnim_MonHP10,
    sAnim_MonHP11,
    sAnim_MonHP12,
    sAnim_MonHP13,
    sAnim_MonHP14,
    sAnim_MonHP15,
    sAnim_MonHP16,
    sAnim_MonHP17,
    sAnim_MonHP18,
    sAnim_MonHP19,
    sAnim_MonHP20,
    sAnim_MonHP21,
    sAnim_MonHP22,
    sAnim_MonHP23,
    sAnim_MonHP24,
    sAnim_MonHP25,
    sAnim_MonHP26,
    sAnim_MonHP27,
    sAnim_MonHP28,
    sAnim_MonHP29,
    sAnim_MonHP30,
    sAnim_MonHP31,
};

static void BXPY_PrintHP(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    if (side == B_SIDE_OPPONENT)
        return;

    u32 current = GetMonData(mon, MON_DATA_HP);
    u32 maxHp = GetMonData(mon, MON_DATA_MAX_HP);
    if (maxHp == 0)
        return;
    u32 step = max(1, current * BXPY_HP_STEP_COUNT / maxHp) - 1;

    struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

    TempSpriteTemplate.tileTag = BXPY_SPRITETAG_HP;
    TempSpriteTemplate.callback = SpriteCallbackDummy;
    TempSpriteTemplate.paletteTag = BXPY_PALTAG_SPRITE;
    TempSpriteTemplate.anims = sSpriteAnimTable_MonHP;

    u32 y = 23 + (partyMonIndex * 24);
    u32 spriteId = CreateSprite(&TempSpriteTemplate, 113, y, 0);
    if (spriteId == MAX_SPRITES)
        return;
    gSprites[spriteId].oam.shape = SPRITE_SHAPE(32x8);
    gSprites[spriteId].oam.size = SPRITE_SIZE(32x8);
    gSprites[spriteId].oam.priority = 1;
    gSprites[spriteId].subpriority = 0;

    StartSpriteAnimIfDifferent(&gSprites[spriteId], step);
    BXPY_SetPlayerHpSpriteId(partyMonIndex, spriteId);
}

static void BXPY_DisplayEnemyParty(void)
{
    BXPY_DisplayEnemyName();
    BXPY_DisplayParty(B_SIDE_OPPONENT,FALSE);
}

static void BXPY_DisplayEnemyName(void)
{
    enum BXPYWindows windowId = WIN_BXPY_ENEMY_NAME;

    FillWindowPixelBuffer(windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    BXPY_PrintEnemyName(windowId);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void BXPY_PrintEnemyName(enum BXPYWindows windowId)
{
    u32 y = 0;
    u32 fontId = FONT_BXPY_LEVEL;
    u32 lineSpacing = GetFontAttribute(fontId, FONTATTR_LINE_SPACING);
    u32 letterSpacing = GetFontAttribute(fontId, FONTATTR_LETTER_SPACING);
    u32 windowWidth = TILE_SIZE_1BPP * GetWindowAttribute(windowId, WINDOW_WIDTH);
    u32 trainerId = BXPY_IsOnPartnerPage() ? TRAINER_BATTLE_PARAM.opponentB : TRAINER_BATTLE_PARAM.opponentA;

    if (BXPY_GetBattleFlags() & BATTLE_TYPE_FRONTIER)
    {
        GetFrontierTrainerDisplayName(gStringVar4, trainerId);
        FrontierAppendScore(gStringVar4);
    }
    else
        StringCopy(gStringVar4, trainerId == TRAINER_NONE || trainerId == 0xFFFF ? COMPOUND_STRING("") : GetTrainerNameFromId(trainerId));
    fontId = GetFontIdToFit(gStringVar4,fontId,letterSpacing,windowWidth);
    u32 x = GetStringRightAlignXOffset(fontId,gStringVar4,windowWidth);

    AddTextPrinterParameterized4(windowId, fontId, x, y, letterSpacing, lineSpacing, sBXPYWindowFontColors[BXPY_FONT_COLOR_ENEMY_NAME], TEXT_SKIP_DRAW, gStringVar4);
}

static void BXPY_DisplayHelpBar(enum BXPYWindows windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    BXPY_PrintHelpBarText(windowId);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void BXPY_PrintHelpBarText(enum BXPYWindows windowId)
{
    u32 x = 4;
    u32 y = 0;
    u32 fontId = FONT_BXPY_HELPBAR;
    u32 lineSpacing = GetFontAttribute(fontId, FONTATTR_LINE_SPACING);
    u32 letterSpacing = GetFontAttribute(fontId, FONTATTR_LETTER_SPACING);

    bool32 onEnemy = BXPY_IsCursorOnEnemy();
    bool32 isOTSOn = BXPY_IsOpenTeamSheetOn();
    bool32 isPartnerPage = BXPY_IsOnPartnerPage();
    bool32 isMultiBattle = BXPY_BattleGreaterThanTwoTrainers();
    bool32 hasSelectedEnough = BXPY_HasSelectedEnough();

    StringCopy(gStringVar4, COMPOUND_STRING(""));

    if (hasSelectedEnough)
    {
        StringAppend(gStringVar4, COMPOUND_STRING("{START_BUTTON} Start Battle"));
    }
    else
    {
        u32 pickSize = BXPY_GetPickSize();
        ConvertIntToDecimalStringN(gStringVar1,pickSize,STR_CONV_MODE_LEFT_ALIGN,CountDigits(pickSize));
        StringAppend(gStringVar4, COMPOUND_STRING("Select {STR_VAR_1} Pokémon."));
    }

    if ((!onEnemy) && (!isPartnerPage))
        StringAppend(gStringVar4,COMPOUND_STRING(" {A_BUTTON} Select"));
    else if (isOTSOn == TRUE)
        StringAppend(gStringVar4,COMPOUND_STRING(" {A_BUTTON} Summary"));

    if (isMultiBattle && (gBattleTypeFlags & BATTLE_TYPE_FRONTIER) && !(gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER))
        StringAppend(gStringVar4, isPartnerPage ? COMPOUND_STRING(" {SELECT_BUTTON} Back") : COMPOUND_STRING(" {SELECT_BUTTON} Next foe"));
    else if ((isMultiBattle == TRUE) && (!isPartnerPage))
        StringAppend(gStringVar4,COMPOUND_STRING(" {SELECT_BUTTON} See Partners"));
    else if ((isMultiBattle == TRUE) && (isPartnerPage == TRUE))
        StringAppend(gStringVar4,COMPOUND_STRING(" {SELECT_BUTTON} See {PLAYER}"));

    StringExpandPlaceholders(gStringVar2,gStringVar4);

    AddTextPrinterParameterized4(windowId, fontId, x, y, letterSpacing, lineSpacing, sBXPYWindowFontColors[BXPY_FONT_COLOR_HELP_BAR], TEXT_SKIP_DRAW, gStringVar2);
}

static bool8 BXPY_HasSelectedEnough(void)
{
    return (BXPY_CountNumberSelected() == BXPY_GetPickSize());
}

static u32 BXPY_CalculateCursorMonValue(enum BattleSide side)
{
    u32 position = BXPY_GetPosition();
    return (BXPY_IsCursorOnEnemy()) ? position - PARTY_SIZE : position;
}

static u16 BXPY_GetSpeciesFromPosition(enum BattleTrainer trainer, u32 cursorMon)
{
    if (cursorMon >= BXPY_PartySize(trainer))
        return SPECIES_NONE;
    return (GetMonData(&BXPY_GetParty(trainer)[cursorMon],MON_DATA_SPECIES_OR_EGG));
}

static bool8 BXPY_IsCursorOnEmpty(void)
{
    enum BattleSide side = BXPY_IsCursorOnEnemy() ? B_SIDE_OPPONENT : B_SIDE_PLAYER;
    enum BattleTrainer trainer = BXPY_DetermineTrainer(side, BXPY_GetPage());
    u32 cursorMon = BXPY_CalculateCursorMonValue(side);
    u16 species = BXPY_GetSpeciesFromPosition(trainer,cursorMon);

    if (species == SPECIES_NONE)
        return TRUE;

    return (species == SPECIES_EGG);
}

static bool8 BXPY_IsCursorOnEnemy(void)
{
    return BXPY_GetPosition() >= PARTY_SIZE;
}

static bool8 BXPY_IsCursorOnPartner(void)
{
    if (!BXPY_IsOnPartnerPage())
        return FALSE;

    return (!BXPY_IsCursorOnEnemy());
}

bool8 BXPY_BattleGreaterThanTwoTrainers(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER)
        return (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) != 0;
    if ((TRAINER_BATTLE_PARAM.opponentB != TRAINER_NONE) && TRAINER_BATTLE_PARAM.opponentB != 0xFFFF)
        return TRUE;

    return ((gPartnerTrainerId != TRAINER_NONE) && (gPartnerTrainerId != 0xFFFF));
}

static void BXPY_ResetHighlightSprites(void)
{
    for (u32 highlightIndex = 0; highlightIndex < BXPY_HIGHLIGHT_COUNT; highlightIndex++)
    {
        BXPY_SetHighlightSpriteId(highlightIndex,SPRITE_NONE);
    }
}

static void BXPY_ResetCursorSprite(void)
{
    BXPY_SetCursorSpriteId(SPRITE_NONE);
}

static void BXPY_ResetAllSpriteIds(void)
{
    for (u32 partyIndex = 0; partyIndex < PARTY_SIZE; partyIndex++)
    {
        BXPY_SetPlayerSelectedTailSpriteId(partyIndex,SPRITE_NONE);
        BXPY_SetPlayerSelectedSpriteId(partyIndex,SPRITE_NONE);
        BXPY_SetPlayerHpSpriteId(partyIndex, SPRITE_NONE);

        for (u32 sideIndex = 0; sideIndex < NUM_BATTLE_SIDES; sideIndex++)
        {
            BXPY_SetGenderSpriteId(sideIndex, partyIndex, SPRITE_NONE);
            BXPY_SetMonSpriteId(sideIndex, partyIndex,SPRITE_NONE);
        }

        for (u32 typeIndex = 0; typeIndex < 2; typeIndex++)
        {
            BXPY_SetEnemyTypeSpriteId(partyIndex,typeIndex,SPRITE_NONE);
        }
    }

    BXPY_ResetCursorSprite();
    BXPY_ResetHighlightSprites();
}

static u32 BXPY_CountNumberSelected(void)
{
    u32 count = 0;
    u32 bringSize = min(BXPY_GetBringSize(),NUM_BXPY_MAX_MONS_SHOWED);
    for (u32 selectedIndex = 0; selectedIndex < bringSize; selectedIndex++)
        if (BXPY_GetSelectedMons(selectedIndex) != BXPY_EMPTY_MON)
            count++;

    return count;
}

static void SpriteCB_HighlightSprite(struct Sprite *sprite)
{
    sprite->invisible = BXPY_IsCursorOnEnemy();
    sprite->y = 7 + (24 * BXPY_GetPosition());
}

static const union AnimCmd sAnim_HighlightLeft[] =
{
    ANIMCMD_FRAME(BXPY_HIGHLIGHT_FRAME_LEFT,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_HighlightCenter[] =
{
    ANIMCMD_FRAME(BXPY_HIGHLIGHT_FRAME_CENTER,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_HighlightRight[] =
{
    ANIMCMD_FRAME(BXPY_HIGHLIGHT_FRAME_RIGHT,4),
    ANIMCMD_END,
};

static const union AnimCmd * const sSpriteAnimTable_Highlight[] =
{
    sAnim_HighlightLeft,
    sAnim_HighlightCenter,
    sAnim_HighlightRight,
};

static void BXPY_CreateHighlightSprite(void)
{
    for (u32 highlightIndex = 0; highlightIndex < BXPY_HIGHLIGHT_COUNT; highlightIndex++)
    {
        struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;

        TempSpriteTemplate.tileTag = BXPY_SPRITETAG_HIGHLIGHT;
        TempSpriteTemplate.callback = SpriteCB_HighlightSprite;
        TempSpriteTemplate.paletteTag = BXPY_PALTAG_HIGHLIGHT;
        TempSpriteTemplate.anims = sSpriteAnimTable_Highlight;

        u32 x = (64 * highlightIndex) + 12;
        u32 spriteId = CreateSprite(&TempSpriteTemplate, x, 12, 0);
        gSprites[spriteId].oam.shape = SPRITE_SHAPE(64x32);
        gSprites[spriteId].oam.size = SPRITE_SIZE(64x32);
        gSprites[spriteId].oam.priority = 2;
        gSprites[spriteId].subpriority = 1;

        BXPY_SetHighlightSpriteId(highlightIndex,spriteId);
        StartSpriteAnim(&gSprites[spriteId],highlightIndex);
    }
}

static void BXPY_GoToPokemonSummary(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_LoadPokemonSummary,0);
    DestroyTask(taskId);
}

static void Task_LoadPokemonSummary(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    DestroyTask(taskId);
    SetVBlankHBlankCallbacksToNull();
    FreeAllWindowBuffers();

    enum BattleSide side = BXPY_IsCursorOnEnemy() ? B_SIDE_OPPONENT : B_SIDE_PLAYER;
    enum BattleTrainer trainer = BXPY_DetermineTrainer(side, BXPY_GetPage());
    u32 cursorMon = BXPY_CalculateCursorMonValue(side);
    u32 mode = (side == B_SIDE_PLAYER) ? SUMMARY_MODE_LOCK_MOVES : SUMMARY_MODE_BXPY;
    u32 partySize = BXPY_PartySize(trainer) - 1;
    ShowPokemonSummaryScreen(mode, BXPY_GetParty(trainer), cursorMon, partySize, CB2_ReturnToBXPYInterface);
}

static void CB2_ReturnToBXPYInterface(void)
{
    u32 bringSize = BXPY_GetBringSize();
    u32 pickSize = BXPY_GetPickSize();
    u32 battleFlags = BXPY_GetBattleFlags();
    enum BXPYPages page = BXPY_GetPage();

    u32 old = BXPY_GetPosition();
    u32 new = gLastViewedMonIndex;
    u32 position = (old >= PARTY_SIZE) ? (new + PARTY_SIZE) : new;

    u8 playerEnteredMons[PARTY_SIZE];
    for (u32 partyIndex = 0; partyIndex < ARRAY_COUNT(playerEnteredMons); partyIndex++)
        playerEnteredMons[partyIndex] = BXPY_GetSelectedMons(partyIndex);

    BXPY_FreeResources();
    BXPY_PreparePartiesAndInit(bringSize,pickSize,battleFlags,playerEnteredMons,position,page,FALSE);
}

void BXPY_InitializeAndSaveCallback(u32 bringSize, u32 pickSize, u32 battleFlags, u8* playerEnteredMons, u32 position, enum BXPYPages page)
{
    if (BXPY_AllocateStructs())
    {
        BXPY_Exit(battleFlags, FALSE);
        return;
    }

    BXPY_SetPickSize(pickSize);
    BXPY_SetBringSize(bringSize);
    BXPY_SetBattleFlags(battleFlags);
    BXPY_SetPosition(position);
    BXPY_SetPage(page);

    for (u32 partyIndex = 0; partyIndex < PARTY_SIZE; partyIndex++)
         BXPY_SetSelectedMons(partyIndex,playerEnteredMons[partyIndex]);

    SetMainCallback2(BXPY_SetupCallback);
}

static const u8 sText_RemoveMenu[] = _("Remove\nSummary\nCancel");
static const u8 sText_AddMenu[] = _("Add\nSummary\nCancel");
static const u8 sText_FullMenu[] = _("Summary\nCancel");

static bool8 BXPY_IsCursorOnSelectedMon(void)
{
    u32 currentIndex = BXPY_GetPosition();
    return BXPY_IsMonAlreadySelected(currentIndex);
}

static void BXPY_SelectMonAndShowMenu(u8 taskId)
{
    PlaySE(SE_BXPY_GENERIC);
    BXPY_CreateMonMenu();
    gTasks[taskId].func = Task_HandleMonMenu;
}

static void BXPY_HandleMonClearMenu(u8 taskId)
{
    BXPY_AddRemoveSelectedMon();
    BXPY_ClearMenuReturnToMainTask(taskId);
}

static void BXPY_ClearMenuReturnToMainTask(u8 taskId)
{
    ClearStdWindowAndFrameToTransparent(WIN_BXPY_MENU_FULL,TRUE);
    ClearStdWindowAndFrameToTransparent(WIN_BXPY_MENU,TRUE);
    gTasks[taskId].func = Task_BXPY_PartySelection;
}

static void Task_HandleMonMenu(u8 taskId)
{
    //s8 input = Menu_ProcessInputNoWrapClearOnChoose();
    s8 input = Menu_ProcessInput();

    if (input == MENU_B_PRESSED || input == BXPY_MENU_CANCEL)
    {
        BXPY_ClearMenuReturnToMainTask(taskId);
    }
    else if (input == BXPY_MENU_SUMMARY_MON)
    {
        if (BXPY_ShouldHandleMonsWithFullMenu())
            BXPY_ClearMenuReturnToMainTask(taskId);
        else
            BXPY_GoToPokemonSummary(taskId);
    }
    else if (input == BXPY_MENU_ADD_MON)
    {
        if (BXPY_ShouldHandleMonsWithFullMenu())
            BXPY_GoToPokemonSummary(taskId);
        else
            BXPY_HandleMonClearMenu(taskId);
    }
}

static bool8 BXPY_ShouldHandleMonsWithFullMenu(void)
{
    return ((!BXPY_IsCursorOnSelectedMon()) && (BXPY_HasSelectedEnough()));
}

static void BXPY_CreateMonMenu(void)
{
    struct TextPrinterTemplate printer = {0};
    u32 baseTileNum = 1;
    u32 windowId = BXPY_ShouldHandleMonsWithFullMenu() ? WIN_BXPY_MENU_FULL : WIN_BXPY_MENU;

    LoadUserWindowBorderGfx(windowId,baseTileNum,BXPY_PALETTE_BORDER_SLOT);
    DrawStdFrameWithCustomTileAndPalette(windowId, TRUE, baseTileNum, BXPY_PALETTE_BORDER_ID);

    if (BXPY_IsCursorOnSelectedMon())
        printer.currentChar = sText_RemoveMenu;
    else if (BXPY_HasSelectedEnough())
        printer.currentChar = sText_FullMenu;
    else
        printer.currentChar = sText_AddMenu;

    printer.windowId = windowId;
    printer.fontId = FONT_NORMAL;
    printer.x = 8;
    printer.y = 1;
    printer.currentX = printer.x;
    printer.currentY = printer.y;
    printer.fgColor = GetFontAttribute(FONT_NORMAL, FONTATTR_COLOR_FOREGROUND);
    printer.bgColor = GetFontAttribute(FONT_NORMAL, FONTATTR_COLOR_BACKGROUND);
    printer.shadowColor = GetFontAttribute(FONT_NORMAL, FONTATTR_COLOR_SHADOW);
    printer.letterSpacing = 0;
    printer.lineSpacing = 0;

    u32 menuCount = BXPY_ShouldHandleMonsWithFullMenu() ? BXPY_MENU_COUNT - 1 : BXPY_MENU_COUNT;
    AddTextPrinter(&printer, TEXT_SKIP_DRAW, NULL);
    InitMenuInUpperLeftCornerNormal(windowId, menuCount, 0);
}

bool8 BXPY_IsOpenTeamSheetOn(void)
{
    return BXPY_OPEN_TEAM_SHEET;
}

static enum BattleTrainer BXPY_DetermineTrainer(enum BattleSide side, enum BXPYPages page)
{
    if (side == B_SIDE_PLAYER)
    {
        if (page == BXPY_PAGE_OPPONENT_A)
            return B_TRAINER_PLAYER;
        else
            return B_TRAINER_PARTNER;
    }
    else
    {
        if (page == BXPY_PAGE_OPPONENT_A)
            return B_TRAINER_OPPONENT_A;
        else
            return B_TRAINER_OPPONENT_B;
    }
}

static void BXPY_DrawPage(void)
{
    BXPY_RemoveAllSprites();
    BXPY_DisplayPlayerParty();
    BXPY_DisplayEnemyParty();
    BXPY_DisplayHelpBar(WIN_BXPY_HELP_BAR);
}

static void BXPY_RemoveMonSprites(enum BattleSide sideIndex, u32 partyIndex)
{
    u32 spriteId = BXPY_GetMonSpriteId(sideIndex,partyIndex);
    if (spriteId == SPRITE_NONE)
        return;

    FreeAndDestroyMonIconSprite(&gSprites[spriteId]);
    BXPY_SetMonSpriteId(sideIndex,partyIndex,SPRITE_NONE);
}


static void BXPY_RemovePlayerHPSprites(u32 partyIndex)
{
    u32 spriteId = BXPY_GetPlayerHpSpriteId(partyIndex);
    if (spriteId == SPRITE_NONE)
        return;

    // The sheet and palette are shared across rows and preview pages.
    DestroySprite(&gSprites[spriteId]);
    BXPY_SetPlayerHpSpriteId(partyIndex,SPRITE_NONE);
}

static void BXPY_RemoveGenderSprites(enum BattleSide sideIndex, u32 partyIndex)
{
    u32 spriteId = BXPY_GetGenderSpriteId(sideIndex, partyIndex);
    if (spriteId == SPRITE_NONE)
        return;

    DestroySpriteAndFreeResources(&gSprites[spriteId]);
    BXPY_SetGenderSpriteId(sideIndex,partyIndex,SPRITE_NONE);
}

static void BXPY_RemoveHighlightSprites(void)
{
    for (enum BXPYHighlight highlightIndex = BXPY_HIGHLIGHT_LEFT; highlightIndex < BXPY_HIGHLIGHT_COUNT; highlightIndex++)
    {
        u32 highlightSpriteId = BXPY_GetHighlightSpriteId(highlightIndex);
        if (highlightSpriteId == SPRITE_NONE)
            continue;

        DestroySpriteAndFreeResources(&gSprites[highlightSpriteId]);
        BXPY_SetHighlightSpriteId(highlightIndex,SPRITE_NONE);
    }
}

static void BXPY_RemoveCursorSprite(void)
{
    u32 cursorSpriteId = BXPY_GetCursorSpriteId();
    if (cursorSpriteId == SPRITE_NONE)
        return;

    DestroySpriteAndFreeResources(&gSprites[cursorSpriteId]);
    BXPY_SetCursorSpriteId(SPRITE_NONE);
}

static void BXPY_RemoveEnemyTypeSprites(u32 partyIndex, u32 typeIndex)
{
    u32 spriteId = BXPY_GetEnemyTypeSpriteId(partyIndex,typeIndex);
    if (spriteId == SPRITE_NONE)
        return;

    DestroySpriteAndFreeResources(&gSprites[spriteId]);
    BXPY_SetEnemyTypeSpriteId(partyIndex,typeIndex,SPRITE_NONE);
}

static void BXPY_RemovePlayerSelectedSprites(u32 partyIndex)
{
    u32 spriteId = BXPY_GetPlayerSelectedSpriteId(partyIndex);
    if (spriteId == SPRITE_NONE)
        return;

    DestroySpriteAndFreeResources(&gSprites[spriteId]);
    BXPY_SetPlayerSelectedSpriteId(partyIndex,SPRITE_NONE);
}

static void BXPY_RemovePlayerSelectedTailSprites(u32 partyIndex)
{
    u32 spriteId = BXPY_GetPlayerSelectedTailSpriteId(partyIndex);
    if (spriteId == SPRITE_NONE)
        return;

    DestroySpriteAndFreeResources(&gSprites[spriteId]);
    BXPY_SetPlayerSelectedTailSpriteId(partyIndex,SPRITE_NONE);
}

static void BXPY_RemoveAllSprites(void)
{
    for (u32 partyIndex = 0; partyIndex < PARTY_SIZE; partyIndex++)
    {
        BXPY_RemovePlayerSelectedTailSprites(partyIndex);
        BXPY_RemovePlayerSelectedSprites(partyIndex);
        BXPY_RemovePlayerHPSprites(partyIndex);

        for (u32 sideIndex = 0; sideIndex < NUM_BATTLE_SIDES; sideIndex++)
        {
            BXPY_RemoveGenderSprites(sideIndex, partyIndex);
            BXPY_RemoveMonSprites(sideIndex, partyIndex);
        }

        for (u32 typeIndex = 0; typeIndex < 2; typeIndex++)
        {
            BXPY_RemoveEnemyTypeSprites(partyIndex,typeIndex);
        }
    }

    BXPY_RemoveCursorSprite();
    BXPY_RemoveHighlightSprites();
}

static const union AnimCmd sAnim_MonTypeNone[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_NONE,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeNormal[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_NORMAL,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeFighting[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_FIGHTING,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeFlying[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_FLYING,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypePoison[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_POISON,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeGround[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_GROUND,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeRock[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_ROCK,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeBug[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_BUG,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeGhost[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_GHOST,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeSteel[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_STEEL,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeMystery[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_MYSTERY,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeFire[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_FIRE,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeWater[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_WATER,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeGrass[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_GRASS,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeElectric[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_ELECTRIC,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypePsychic[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_PSYCHIC,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeIce[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_ICE,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeDragon[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_DRAGON,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeDark[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_DARK,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeFairy[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_FAIRY,4),
    ANIMCMD_END,
};
static const union AnimCmd sAnim_MonTypeStellar[] =
{
    ANIMCMD_FRAME(BXPY_TYPE_FRAME_STELLAR,4),
    ANIMCMD_END,
};

static const union AnimCmd * const sSpriteAnimTable_MonTypeIcon[] =
{
    sAnim_MonTypeNone,
    sAnim_MonTypeNormal,
    sAnim_MonTypeFighting,
    sAnim_MonTypeFlying,
    sAnim_MonTypePoison,
    sAnim_MonTypeGround,
    sAnim_MonTypeRock,
    sAnim_MonTypeBug,
    sAnim_MonTypeGhost,
    sAnim_MonTypeSteel,
    sAnim_MonTypeMystery,
    sAnim_MonTypeFire,
    sAnim_MonTypeWater,
    sAnim_MonTypeGrass,
    sAnim_MonTypeElectric,
    sAnim_MonTypePsychic,
    sAnim_MonTypeIce,
    sAnim_MonTypeDragon,
    sAnim_MonTypeDark,
    sAnim_MonTypeFairy,
    sAnim_MonTypeStellar,
};

static void SpriteCB_BXPYType(struct Sprite *sprite)
{
    u32 partyMonIndex = sprite->data[1];
    u32 typeIndex = sprite->data[0];

    enum BattleSide side = B_SIDE_OPPONENT;
    enum BattleTrainer trainer = BXPY_DetermineTrainer(side, BXPY_GetPage());
    u16 species = BXPY_GetSpeciesFromPosition(trainer,partyMonIndex);
    species = BXPY_TeamPreview_TransformSpeciesId(species,side);

    enum Type type[] = {GetSpeciesType(species,0), GetSpeciesType(species,1)};

    sprite->invisible = ((species == SPECIES_EGG) || (species == SPECIES_NONE));

    if (typeIndex == 1)
        sprite->invisible = (type[0] == type[1]);

    sprite->oam.paletteNum = gTypesInfo[type[typeIndex]].palette;
    StartSpriteAnimIfDifferent(sprite,type[typeIndex]);
}

static void BXPY_PrintTypes(enum BXPYWindows windowId, struct Pokemon *mon, enum BattleSide side, u32 partyMonIndex)
{
    if (side == B_SIDE_PLAYER)
        return;

    for (u32 typeIndex = 0; typeIndex < 2; typeIndex++)
    {
        if (BXPY_GetEnemyTypeSpriteId(partyMonIndex, typeIndex) != SPRITE_NONE)
            continue;

        struct SpriteTemplate TempSpriteTemplate = gDummySpriteTemplate;
        TempSpriteTemplate.tileTag = BXPY_SPRITETAG_TYPE;
        TempSpriteTemplate.callback = SpriteCB_BXPYType;
        TempSpriteTemplate.paletteTag = BXPY_PALTAG_TYPE;
        TempSpriteTemplate.anims = sSpriteAnimTable_MonTypeIcon;

        u32 x = 210 + (10 * typeIndex);
        u32 y = 16 + (partyMonIndex * 22);
        u32 spriteId = CreateSprite(&TempSpriteTemplate, x, y, 0);
        gSprites[spriteId].oam.shape = SPRITE_SHAPE(16x16);
        gSprites[spriteId].oam.size = SPRITE_SIZE(16x16);
        gSprites[spriteId].oam.priority = 1;
        gSprites[spriteId].data[1] = partyMonIndex;
        gSprites[spriteId].data[0] = typeIndex;

        BXPY_SetEnemyTypeSpriteId(partyMonIndex,typeIndex,spriteId);
    }
}

static void BXPY_RefreshSelectedSprites(void)
{
    for (u32 partyMonIndex = 0; partyMonIndex < NUM_BXPY_MAX_MONS_SHOWED; partyMonIndex++)
        BXPY_RemovePlayerSelectedSprites(partyMonIndex);

    for (u32 partyMonIndex = 0; partyMonIndex < NUM_BXPY_MAX_MONS_SHOWED; partyMonIndex++)
    {
        BXPY_RemovePlayerSelectedSprites(partyMonIndex);
        FreeSpriteTilesByTag(BXPY_SPRITETAG_SELECTED_0 + partyMonIndex);
        LoadSpriteSheet(&sBXPYSpriteSheets[BXPY_SPRITEID_PLAYER_SELECTED_0 + partyMonIndex].spriteSheet);
        BXPY_CreateSelectionSprite(partyMonIndex,B_SIDE_PLAYER);
        u32 spriteId = BXPY_GetPlayerSelectedSpriteId(partyMonIndex);
        BXPY_DrawOrderOnSelectionSprite(spriteId, BXPY_GetOrderForMon(partyMonIndex));
    }
}
