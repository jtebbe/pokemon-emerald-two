#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Tangled Feet gives one effective evasion stage when statused")
{
    PASSES_RANDOMLY(3, 4, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_DODRIO) { Ability(ABILITY_TANGLED_FEET); Status1(STATUS1_BURN); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
    }
}
