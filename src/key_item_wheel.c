#include "global.h"
#include "item_menu.h"
#include "key_item_wheel.h"
#include "battle_pyramid.h"
#include "battle_pike.h"
#include "frontier_util.h"
#include "bg.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_player_avatar.h"
#include "field_specials.h"
#include "gpu_regs.h"
#include "item.h"
#include "item_icon.h"
#include "map_name_popup.h"
#include "menu.h"
#include "link.h"
#include "palette.h"
#include "overworld.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "window.h"
#include "constants/items.h"
#include "constants/songs.h"

#define PAL_TAG_KEY_ITEM_WHEEL 0x9000

static void Task_KeyItemWheel(u8 taskId);
static EWRAM_DATA ALIGNED(4) u16 sKeyItemWheelExtraPalette[16] = {0};

static const u32 sKeyItemBoxGfx[] = INCBIN_U32("graphics/bag/key_item_box.4bpp");
static const u16 sKeyItemBoxPal[] = INCBIN_U16("graphics/bag/key_item_box.gbapal");

static const struct SpritePalette sSpritePalette_KeyItemBox =
{
    .data = sKeyItemBoxPal,
    .tag = PAL_TAG_KEY_ITEM_WHEEL,
};

static const struct SpriteFrameImage sPicTable_KeyItemBox[] =
{
    obj_frame_tiles(sKeyItemBoxGfx),
};

static const struct OamData sOam_KeyItemBox =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 1,
    .objMode = ST_OAM_OBJ_BLEND,
    .affineMode = ST_OAM_AFFINE_DOUBLE,
};

static const struct OamData sOam_KeyItemBoxWin =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 1,
    .objMode = ST_OAM_OBJ_WINDOW,
    .affineMode = ST_OAM_AFFINE_OFF,
};

static const union AnimCmd sSpriteAnim_KeyItemBox[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END,
};

static const union AnimCmd *const sSpriteAnimTable_KeyItemBox[] =
{
    sSpriteAnim_KeyItemBox,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBox0[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBox1[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0xC0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBox2[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x80, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBox3[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x40, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBoxGrow0[] =
{
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0, 0),
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0, 0),
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x120, 0, 0),
    AFFINEANIMCMD_FRAME(0x120, 0x120, 0, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x110, 0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBoxGrow1[] =
{
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x120, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x120, 0x120, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x110, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0xC0, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0xC0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBoxGrow2[] =
{
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0x80, 0),
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0x80, 0),
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x120, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x120, 0x120, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x110, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x80, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x80, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_KeyItemBoxGrow3[] =
{
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0x40, 0),
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0x40, 0),
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x120, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x120, 0x120, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x110, 0x110, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x40, 0),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0x40, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_KeyItemBox[] =
{
    sAffineAnim_KeyItemBox0,
    sAffineAnim_KeyItemBox1,
    sAffineAnim_KeyItemBox2,
    sAffineAnim_KeyItemBox3,
    sAffineAnim_KeyItemBoxGrow0,
    sAffineAnim_KeyItemBoxGrow1,
    sAffineAnim_KeyItemBoxGrow2,
    sAffineAnim_KeyItemBoxGrow3,
};

static const struct SpriteTemplate sSpriteTemplate_KeyItemBox =
{
    .tileTag = PAL_TAG_KEY_ITEM_WHEEL,
    .paletteTag = PAL_TAG_KEY_ITEM_WHEEL,
    .oam = &sOam_KeyItemBox,
    .anims = sSpriteAnimTable_KeyItemBox,
    .images = sPicTable_KeyItemBox,
    .affineAnims = sAffineAnims_KeyItemBox,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_KeyItemBoxWin =
{
    .tileTag = PAL_TAG_KEY_ITEM_WHEEL,
    .paletteTag = PAL_TAG_KEY_ITEM_WHEEL,
    .oam = &sOam_KeyItemBoxWin,
    .anims = sSpriteAnimTable_KeyItemBox,
    .images = sPicTable_KeyItemBox,
    .affineAnims = sAffineAnims_KeyItemBox,
    .callback = SpriteCallbackDummy,
};

static const u8 sKeyItemBoxXPos[MAX_REGISTERED_ITEMS] =
{
    DISPLAY_WIDTH / 2,
    DISPLAY_WIDTH / 2 + 32,
    DISPLAY_WIDTH / 2,
    DISPLAY_WIDTH / 2 - 32,
};

static const u8 sKeyItemBoxYPos[MAX_REGISTERED_ITEMS] =
{
    DISPLAY_HEIGHT / 2 - 32,
    DISPLAY_HEIGHT / 2,
    DISPLAY_HEIGHT / 2 + 32,
    DISPLAY_HEIGHT / 2,
};

u16 GetRegisteredKeyItem(u32 index)
{
    if (index == 0)
        return gSaveBlock1Ptr->registeredItem;
    if (index < MAX_REGISTERED_ITEMS)
        return gSaveBlock1Ptr->registeredItemsExtra[index - 1];
    return ITEM_NONE;
}

void SetRegisteredKeyItem(u32 index, u16 item)
{
    if (index == 0)
        gSaveBlock1Ptr->registeredItem = item;
    else if (index < MAX_REGISTERED_ITEMS)
        gSaveBlock1Ptr->registeredItemsExtra[index - 1] = item;
}

u32 CountRegisteredItems(void)
{
    u32 i;
    u32 count = 0;
    u16 item;

    for (i = 0; i < MAX_REGISTERED_ITEMS; i++)
    {
        item = GetRegisteredKeyItem(i);
        if (item != ITEM_NONE && CheckBagHasItem(item, 1))
            count++;
        else
            SetRegisteredKeyItem(i, ITEM_NONE);
    }

    return count;
}

s32 RegisteredItemIndex(u16 item)
{
    s32 i;
    u16 registeredItem;

    for (i = 0; i < MAX_REGISTERED_ITEMS; i++)
    {
        registeredItem = GetRegisteredKeyItem(i);
        if (registeredItem != ITEM_NONE && (item == ITEM_NONE || registeredItem == item))
            return i;
    }

    return -1;
}

u32 DpadInputToRegisteredItemIndex(bool32 check)
{
    u32 i = 0;

    if (JOY_NEW(DPAD_UP))
        i = 1;
    else if (JOY_NEW(DPAD_RIGHT))
        i = 2;
    else if (JOY_NEW(DPAD_DOWN))
        i = 3;
    else if (JOY_NEW(DPAD_LEFT))
        i = 4;

    if (i && check && GetRegisteredKeyItem(i - 1) == ITEM_NONE)
        i = 0;

    return i;
}

#define tUsingRegisteredKeyItem data[3] // See usage in item_use.c

bool8 UseRegisteredKeyItemOnField(void)
{
    u32 taskId;
    u32 count;
    s32 index;
    u16 item;
    ItemUseFunc func = NULL;

    if (InUnionRoom() == TRUE || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || InBattlePike() || InMultiPartnerRoom() == TRUE)
        return FALSE;
    HideMapNamePopUpWindow();
    ChangeBgY_ScreenOff(0, 0, BG_COORD_SET);

    count = CountRegisteredItems();
    if (count > 1)
    {
        func = Task_KeyItemWheel;
    }
    else if (count > 0 && (index = RegisteredItemIndex(ITEM_NONE)) >= 0)
    {
        item = GetRegisteredKeyItem(index);
        gSpecialVar_ItemId = item;
        func = GetItemFieldFunc(item);
    }

    if (func)
    {
        LockPlayerFieldControls();
        FreezeObjectEvents();
        PlayerFreeze();
        StopPlayerAvatar();
        taskId = CreateTask(func, 8);
        gTasks[taskId].tUsingRegisteredKeyItem = TRUE;
        return TRUE;
    }

    ScriptContext_SetupScript(EventScript_SelectWithoutRegisteredItem);
    return TRUE;
}

static void HBlankCB_KeyItemWheel(void)
{
    u32 vCount = REG_VCOUNT;

    if (vCount >= DISPLAY_HEIGHT)
    {
        sKeyItemWheelExtraPalette[0] = 0;
        return;
    }

    if (vCount >= 64 && sKeyItemWheelExtraPalette[0] == 0)
    {
        CpuFastCopy(sKeyItemWheelExtraPalette, (u32 *)(BG_PLTT + PLTT_ID(13) * 2), PLTT_SIZE_4BPP);
        sKeyItemWheelExtraPalette[0] = 0x8000;
    }
}

#define tState data[0]
#define tBoxSprite (data + 1)
#define tBoxWinSprite (data + 1 + MAX_REGISTERED_ITEMS)
#define tIconWindow (data + 1 + 2 * MAX_REGISTERED_ITEMS)

static void FreeKeyItemWheelGfx(s16 *data)
{
    u32 i;
    struct Sprite *sprite;

    FreeSpriteTilesByTag(PAL_TAG_KEY_ITEM_WHEEL);
    FreeSpritePaletteByTag(PAL_TAG_KEY_ITEM_WHEEL);

    for (i = 0; i < 2 * MAX_REGISTERED_ITEMS; i++)
    {
        if (tBoxSprite[i] >= MAX_SPRITES)
            continue;
        sprite = &gSprites[tBoxSprite[i]];
        FreeSpriteOamMatrix(sprite);
        DestroySprite(sprite);
    }

    for (i = 0; i < MAX_REGISTERED_ITEMS; i++)
    {
        if (tIconWindow[i] == WINDOW_NONE)
            continue;
        FillWindowPixelBuffer(tIconWindow[i], 0);
        ClearWindowTilemap(tIconWindow[i]);
        CopyWindowToVram(tIconWindow[i], COPYWIN_MAP);
        RemoveWindow(tIconWindow[i]);
    }

    SetHBlankCallback(NULL);
    DisableInterrupts(INTR_FLAG_HBLANK);
}

static void Task_KeyItemWheel(u8 taskId)
{
    u32 i;
    u32 spriteId;
    u16 item;
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        LoadSpritePalette(&sSpritePalette_KeyItemBox);
        LoadSpriteSheetByTemplateKeyItem(&sSpriteTemplate_KeyItemBox, 0);

        for (i = 0; i < MAX_REGISTERED_ITEMS; i++)
        {
            tBoxSprite[i] = spriteId = CreateSprite(&sSpriteTemplate_KeyItemBox, sKeyItemBoxXPos[i], sKeyItemBoxYPos[i], 0);
            if (spriteId < MAX_SPRITES)
                StartSpriteAffineAnim(&gSprites[spriteId], i);
            tBoxWinSprite[i] = MAX_SPRITES;
            tIconWindow[i] = WINDOW_NONE;

            item = GetRegisteredKeyItem(i);
            if (item == ITEM_NONE || !CheckBagHasItem(item, 1))
                continue;

            tIconWindow[i] = AddWindowParameterized(0, sKeyItemBoxXPos[i] / 8 - 2, sKeyItemBoxYPos[i] / 8 - 2, 4, 4, i == 3 ? 13 : 13 + i, 16 * (i + 9));
            if (tIconWindow[i] == WINDOW_NONE)
                continue;
            PutWindowTilemap(tIconWindow[i]);
            BlitItemIconToWindow(item, tIconWindow[i], 4, 4, i == 3 ? sKeyItemWheelExtraPalette : NULL);
            CopyWindowToVram(tIconWindow[i], COPYWIN_FULL);
        }

        SetHBlankCallback(HBlankCB_KeyItemWheel);
        EnableInterrupts(INTR_FLAG_HBLANK);
        PlaySE(SE_WIN_OPEN);
        tState = (gSaveBlock1Ptr->flashLevel > 1) ? 4 : 1;
        break;
    case 1:
        if (JOY_NEW(B_BUTTON) || JOY_NEW(SELECT_BUTTON))
        {
            PlaySE(SE_SELECT);
            tState = 3;
            break;
        }

        i = DpadInputToRegisteredItemIndex(TRUE);
        if (i == 0 || tBoxSprite[i - 1] == MAX_SPRITES)
            break;

        gSpecialVar_ItemId = GetRegisteredKeyItem(i - 1);
        PlaySE(SE_SELECT);
        StartSpriteAffineAnim(&gSprites[tBoxSprite[i - 1]], i + 3);
        data[15] = tBoxSprite[i - 1];
        tState = 2;
        break;
    case 2:
        if (!gSprites[data[15]].affineAnimEnded)
            break;
        FreeKeyItemWheelGfx(data);
        i = CreateTask(GetItemFieldFunc(gSpecialVar_ItemId), 8);
        gTasks[i].tUsingRegisteredKeyItem = TRUE;
        DestroyTask(taskId);
        break;
    case 3:
        FreeKeyItemWheelGfx(data);
        ScriptUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        break;
    case 4:
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJWIN_ON);
        SetGpuRegBits(REG_OFFSET_WINOUT, WINOUT_WINOBJ_OBJ);
        for (i = 0; i < MAX_REGISTERED_ITEMS; i++)
            tBoxWinSprite[i] = CreateSprite(&sSpriteTemplate_KeyItemBoxWin, sKeyItemBoxXPos[i], sKeyItemBoxYPos[i], 0);
        tState = 1;
        break;
    }
}

#undef tState
#undef tBoxSprite
#undef tBoxWinSprite
#undef tIconWindow

#undef tUsingRegisteredKeyItem
