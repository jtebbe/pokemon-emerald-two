#ifndef GUARD_PARTY_MENU_ACTIONS_H
#define GUARD_PARTY_MENU_ACTIONS_H

// Summary, EVs/IVs, optional relearn, Switch, Item/Mail and Cancel.
#define MAX_PARTY_MENU_ACTIONS (6 + MAX_PARTY_FIELD_MOVES)
#define PARTY_ACTIONS_BOTTOM_ROW 19
#define PARTY_ACTIONS_MAX_HEIGHT (PARTY_ACTIONS_BOTTOM_ROW - 1)

STATIC_ASSERT(MAX_PARTY_MENU_ACTIONS * 12 <= PARTY_ACTIONS_MAX_HEIGHT * TILE_HEIGHT, PartyActionsWindowTooTall);

struct PartyActionLayout
{
    u8 font;
    u8 rowHeight;
    u8 height;
};

// Keep the normal 16-pixel rows unless the full list would leave the screen.
static struct PartyActionLayout GetPartyActionLayout(u32 count)
{
    bool32 compact = count * 16 > PARTY_ACTIONS_MAX_HEIGHT * TILE_HEIGHT;
    u32 rowHeight = compact ? 12 : 16;
    return (struct PartyActionLayout) {
        .font = compact ? FONT_SMALL : FONT_NORMAL,
        .rowHeight = rowHeight,
        .height = (count * rowHeight + TILE_HEIGHT - 1) / TILE_HEIGHT,
    };
}

static void AppendPartyFieldMoves(struct Pokemon *mon, u8 *actions, u8 *numActions)
{
    enum FieldMove moves[MAX_PARTY_FIELD_MOVES];
    u32 count = FieldMove_GetPartyMoves(mon, moves);
    for (u32 i = 0; i < count; i++)
        AppendToList(actions, numActions, MENU_FIELD_MOVES + moves[i]);
}

#endif
