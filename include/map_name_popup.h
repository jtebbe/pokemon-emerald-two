#ifndef GUARD_MAP_NAME_POPUP_H
#define GUARD_MAP_NAME_POPUP_H

// Exported type declarations

// Exported RAM declarations

// Exported ROM declarations
void HideMapNamePopUpWindow(void);
void ShowMapNamePopup(void);
u8 *GetPopUpMapName(u8 *dest, const struct MapHeader *mapHeader);

#define MAP_POPUP_STRING_BUFFER_LENGTH 27
#define MAP_POPUP_PREFIX_BUFFER_LENGTH 6
#define MAP_POPUP_SWSH_WIDTH_TILES 14
#define MAP_POPUP_SWSH_LEFT_INSET 8
// Allow room for the slanted edge of the frame.
#define MAP_POPUP_SWSH_TEXT_WIDTH (MAP_POPUP_SWSH_WIDTH_TILES * 8 - MAP_POPUP_SWSH_LEFT_INSET)

#endif //GUARD_MAP_NAME_POPUP_H
