#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"

AI_DOUBLE_BATTLE_TEST("AI avoids spread attacks into Stout Shield")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_NOSEPASS) { Ability(ABILITY_STOUT_SHIELD); }
        PLAYER(SPECIES_PROBOPASS) { Ability(ABILITY_STOUT_SHIELD); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MUDDY_WATER, MOVE_WATER_PULSE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SPLASH); }
    } WHEN {
        TURN { EXPECT_MOVE(opponentLeft, MOVE_WATER_PULSE); }
    }
}

AI_SINGLE_BATTLE_TEST("AI with Heavy Armor can only choose its damaging move")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SQUIRTLE) { Ability(ABILITY_HEAVY_ARMOR); Moves(MOVE_TACKLE, MOVE_GROWL, MOVE_PROTECT, MOVE_TOXIC); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_TACKLE); }
    }
}
