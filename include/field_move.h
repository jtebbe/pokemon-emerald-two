#ifndef GUARD_FIELD_MOVE_H
#define GUARD_FIELD_MOVE_H

#include "global.h"
#include "constants/field_move.h"

struct FieldMoveInfo
{
    bool32 (*fieldMoveFunc)(void);
    bool32 (*isUnlockedFunc)(void);
    u16 moveID;
    u16 showMonSpecies;
    u8 partyMsgID;
};

extern const struct FieldMoveInfo gFieldMoveInfo[];

// Four learned moves plus the Fly and Flash shortcuts.
#define MAX_PARTY_FIELD_MOVES (MAX_MON_MOVES + 2)
u32 FieldMove_GetPartyMoves(struct Pokemon *mon, enum FieldMove moves[MAX_PARTY_FIELD_MOVES]);
void FieldMove_SetCurrent(enum FieldMove fieldMove);
u16 FieldMove_GetShowMonSpecies(void);

static inline bool32 SetUpFieldMove(enum FieldMove fieldMove)
{
    return gFieldMoveInfo[fieldMove].fieldMoveFunc();
}

static inline bool32 IsFieldMoveUnlocked(enum FieldMove fieldMove)
{
    return gFieldMoveInfo[fieldMove].isUnlockedFunc();
}

static inline u32 FieldMove_GetMoveId(enum FieldMove fieldMove)
{
    return gFieldMoveInfo[fieldMove].moveID;
}

static inline u32 FieldMove_GetPartyMsgID(enum FieldMove fieldMove)
{
    return gFieldMoveInfo[fieldMove].partyMsgID;
}

#endif //GUARD_FIELD_MOVE_H
