#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Big Pecks grants a critical-hit stage to physical Flying moves")
{
    PASSES_RANDOMLY(1, 8, RNG_CRITICAL_HIT);
    GIVEN {
        WITH_CONFIG(CONFIG_CRIT_CHANCE, GEN_7);
        PLAYER(SPECIES_PIDOVE) { Ability(ABILITY_BIG_PECKS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_PECK); }
    } SCENE {
        MESSAGE("A critical hit!");
    }
}

SINGLE_BATTLE_TEST("Big Pecks boosts a physical Flying move's accuracy by 50 percent")
{
    PASSES_RANDOMLY(71, 100, RNG_ACCURACY);
    GIVEN {
        ASSUME(GetMoveAccuracy(MOVE_DUAL_WINGBEAT) == 95);
        PLAYER(SPECIES_PIDOVE) { Ability(ABILITY_BIG_PECKS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_DOUBLE_TEAM); }
        TURN { MOVE(opponent, MOVE_DOUBLE_TEAM); }
        TURN { MOVE(opponent, MOVE_DOUBLE_TEAM); }
        TURN { MOVE(player, MOVE_DUAL_WINGBEAT); }
    } SCENE {
        HP_BAR(opponent);
    }
}

SINGLE_BATTLE_TEST("Big Pecks permits Defense loss")
{
    GIVEN {
        PLAYER(SPECIES_PIDOVE) { Ability(ABILITY_BIG_PECKS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_LEER); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
    }
}
