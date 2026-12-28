#include "global.h"
#include "test/test.h"
#include "field_move.h"
#include "event_data.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "constants/field_move.h"
#include "constants/species.h"

TEST("Field move slide-in uses the configured species")
{
    FieldMove_SetCurrent(FIELD_MOVE_CUT);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_BINACLE);

    FieldMove_SetCurrent(FIELD_MOVE_FLY);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_ALTARIA);

    FieldMove_SetCurrent(FIELD_MOVE_SURF);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_SNORLAX);

    FieldMove_SetCurrent(FIELD_MOVE_STRENGTH);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_EMBOAR);

    FieldMove_SetCurrent(FIELD_MOVE_FLASH);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_MEDITITE);

    FieldMove_SetCurrent(FIELD_MOVE_ROCK_SMASH);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_FLAAFFY);

    FieldMove_SetCurrent(FIELD_MOVE_WATERFALL);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_LAPRAS);

    FieldMove_SetCurrent(FIELD_MOVE_DIVE);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_STARMIE);

    FieldMove_SetCurrent(FIELD_MOVE_DIG);
    EXPECT_EQ(FieldMove_GetShowMonSpecies(), SPECIES_DITTO);
}

TEST("Field move menu offers Fly without a badge or a learned move, and Flash after badge two")
{
    struct Pokemon mon = {0};
    enum FieldMove moves[MAX_PARTY_FIELD_MOVES];

    mon.box.species = SPECIES_SILCOON;
    mon.box.hasSpecies = TRUE;
    SetMonMoveSlot(&mon, MOVE_HARDEN, 0);
    FlagClear(FLAG_BADGE06_GET);
    FlagClear(FLAG_BADGE02_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLY));
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 1);
    EXPECT_EQ(moves[0], FIELD_MOVE_FLY);

    FlagSet(FLAG_BADGE02_GET);
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 2);
    EXPECT_EQ(moves[0], FIELD_MOVE_FLY);
    EXPECT_EQ(moves[1], FIELD_MOVE_FLASH);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_MOVE1), MOVE_HARDEN);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_MOVE2), MOVE_NONE);
}

TEST("Field move menu keeps learned move order without duplicate shortcuts or bypassing other badges")
{
    struct Pokemon mon = {0};
    enum FieldMove moves[MAX_PARTY_FIELD_MOVES];

    mon.box.species = SPECIES_PELIPPER;
    mon.box.hasSpecies = TRUE;
    SetMonMoveSlot(&mon, MOVE_FLASH, 0);
    SetMonMoveSlot(&mon, MOVE_SURF, 1);
    SetMonMoveSlot(&mon, MOVE_FLY, 2);
    FlagClear(FLAG_BADGE02_GET);
    FlagClear(FLAG_BADGE05_GET);
    FlagClear(FLAG_BADGE06_GET);
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 3);
    EXPECT_EQ(moves[0], FIELD_MOVE_FLASH);
    EXPECT_EQ(moves[1], FIELD_MOVE_SURF);
    EXPECT_EQ(moves[2], FIELD_MOVE_FLY);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_SURF));
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLY));

    FlagSet(FLAG_BADGE02_GET);
    FlagSet(FLAG_BADGE05_GET);
    FlagSet(FLAG_BADGE06_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_SURF));
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 3);
}

TEST("Field move menu fits both shortcuts with four learned field moves and excludes eggs")
{
    struct Pokemon mon = {0};
    enum FieldMove moves[MAX_PARTY_FIELD_MOVES];

    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 0);
    mon.box.species = SPECIES_LINOONE;
    mon.box.hasSpecies = TRUE;
    FlagSet(FLAG_BADGE02_GET);
    SetMonMoveSlot(&mon, MOVE_CUT, 0);
    SetMonMoveSlot(&mon, MOVE_ROCK_SMASH, 1);
    SetMonMoveSlot(&mon, MOVE_STRENGTH, 2);
    SetMonMoveSlot(&mon, MOVE_SURF, 3);
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 6);
    EXPECT_EQ(moves[0], FIELD_MOVE_CUT);
    EXPECT_EQ(moves[3], FIELD_MOVE_SURF);
    EXPECT_EQ(moves[4], FIELD_MOVE_FLY);
    EXPECT_EQ(moves[5], FIELD_MOVE_FLASH);
    mon.box.isEgg = TRUE;
    EXPECT_EQ(FieldMove_GetPartyMoves(&mon, moves), 0);
}
