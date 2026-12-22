#include "global.h"
#include "test/battle.h"

DOUBLE_BATTLE_TEST("Rivalry copies the first stat increase from an ally or foe")
{
    bool32 ally;
    PARAMETRIZE { ally = TRUE; }
    PARAMETRIZE { ally = FALSE; }
    GIVEN {
        PLAYER(SPECIES_SHINX) { Ability(ABILITY_RIVALRY); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (ally)
            TURN { MOVE(playerRight, MOVE_CALM_MIND); }
        else
            TURN { MOVE(opponentLeft, MOVE_CALM_MIND); }
        TURN { MOVE(opponentRight, MOVE_SWORDS_DANCE); }
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(playerLeft->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Rivalry can copy another boost after switching in again")
{
    GIVEN {
        PLAYER(SPECIES_SHINX) { Ability(ABILITY_RIVALRY); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SWORDS_DANCE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_AGILITY); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2);
    }
}
