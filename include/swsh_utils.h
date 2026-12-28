#ifndef GUARD_SWSH_UTILS_H
#define GUARD_SWSH_UTILS_H

#include "sprite.h"

struct SwShTextColor
{
    u8 background, foreground, shadow;
};
#include "constants/party_menu.h"

bool32 BeginBoxMonScene(void);
void FinishBoxMonScene(void);
struct BoxPokemon *GetSelectedBoxMonFromPcOrParty(u32 slot);
bool32 SwShCanRelearnMoves(struct Pokemon *mon, u32 state);
u32 SwShFindRelearnerState(struct Pokemon *mon, u32 current, s32 delta);
u16 SwShGetMaxCandyCount(struct Pokemon *mon, u16 item, u16 inBag);
void SwShBufferCandyLevelUpMessage(u16 item, u16 count, u8 initialLevel, u8 finalLevel);
bool32 SwShHasIncubator(void);
#define SwShHasBattleFlags(flags) ((gBattleTypeFlags & (flags)) != 0)
void SetupSpriteTextRow(u8 *ids, const u32 **sources, u32 columns);
void FillSpriteRectColor(u32 id, u32 x, u32 y, u32 width, u32 height, u32 color);
void RestoreSpriteTextBackground(u32 id);
void PrintSpriteText(u8 id, u8 font, u8 x, u8 y, struct SwShTextColor color, const u8 *str);

#define MAX_DESCRIPTION_LINES   2

// see graphics/interface/swsh/status_icons.png
enum StatusIcon
{
    STATUS_ICON_PSN,
    STATUS_ICON_PRZ,
    STATUS_ICON_SLP,
    STATUS_ICON_FRZ,
    STATUS_ICON_BRN,
    STATUS_ICON_FNT = 6, // The graphics sheet reserves index 5.
    STATUS_ICON_FRB,
    STATUS_ICON_TOX,
    STATUS_ICON_COUNT,
    STATUS_ICON_NONE = STATUS_ICON_COUNT,
};

// see graphics/types/swsh/move_types.png
#define MOVE_TYPE_ICON_SIZE         (32 * 16 / 2)

// shared sprite tags
#define TAG_SWSH_UI_PAL                 55300   // status_icons.png
#define TAG_SWSH_QUANTITY_FRAME         55301
#define TAG_SWSH_SPINNER_ARROW          55302
#define TAG_SWSH_STATUS_ICONS           55303
#define TAG_SWSH_MON_SHADOW             55140   // palette plus (unloaded) tile tag

#define MON_SHADOW_BLEND_COLOR          RGB(5, 5, 5)

#define QUANTITY_FRAME_SPRITES_COUNT    2

enum
{
    SPINNER_ARROW_UP,
    SPINNER_ARROW_DOWN,
    SPINNER_ARROW_SPRITES_COUNT,
};

enum
{
    SPINNER_ARROW_STATIC,
    SPINNER_ARROW_ANIM,
    SPINNER_ARROW_LOOP,
};

#define SPINNER_ARROW_Y_OFFSET      10

extern const struct SpritePalette gSpritePalette_SwShUI;
extern const struct OamData gOamData_StatusIconsSwSh;
extern const union AnimCmd *const gSpriteAnimTable_StatusIconsSwSh[];
extern const struct CompressedSpriteSheet gSpriteSheet_StatusIconsSwSh;
extern const struct SpriteTemplate gSpriteTemplate_StatusIconsSwSh;
extern const struct CompressedSpriteSheet gSpriteSheet_QuantityFrameSwSh;
extern const struct CompressedSpriteSheet gSpriteSheet_SpinnerArrowSwSh;

u8 FormatDescriptionByWidth(u8 *result, s32 resultSize, s32 maxWidth, u8 fontId, const u8 *str, s16 letterSpacing);
void ConvertMoneyToCommaString(u8 *dest, u32 amount);
enum StatusIcon GetStatusIconFromStatus(u32 status);
u8 *LoadMoveTypeIconCache(void);
void CopyMoveTypeIconTiles(const u8 *cache, u32 iconId, void *dest);
void CreateSpinnerArrowSprites(u8 *spriteIds, s16 x, s16 y, u8 mode, u8 priority, u8 subpriority);
void DestroySpinnerArrowSprites(u8 *spriteIds);
void AnimateQuantitySpinner(const u8 *spriteIds);
void CreateQuantityFrameSprites(u8 *frameSpriteIds, u8 *spinnerSpriteIds, s16 x, s16 y, u8 priority, u8 subpriority);
void DestroyQuantityFrameSprites(u8 *frameSpriteIds, u8 *spinnerSpriteIds);
void PrintQuantityFrameCount(u8 spriteId, u16 quantity);
void PrintQuantityFrameTotal(u8 spriteId, const u8 *str);
void StartCursorBob(u8 spriteId, u32 *animId);
void UpdateCursorBob(struct Sprite *sprite, u32 animId);
u8 CreateMonShadowSprite(u8 frontSpriteId, bool32 blend);
void DestroyMonShadowSprite(u8 spriteId);

#endif // GUARD_SWSH_UTILS_H
