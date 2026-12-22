#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Justified raises Attack and Special Attack when hit by a Dark move")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Ability(ABILITY_JUSTIFIED); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_BITE); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
    }
}
