#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Magma Armor blocks the icy status from Ice Beam")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ICE_BEAM; }
    PARAMETRIZE { move = MOVE_FRIGID_CLAWS; }
    GIVEN {
        PLAYER(SPECIES_MAGCARGO) { Ability(ABILITY_MAGMA_ARMOR); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move, WITH_RNG(RNG_SECONDARY_EFFECT, TRUE)); }
    } THEN {
        EXPECT_EQ(player->status1 & STATUS1_ICY_ANY, 0);
    }
}
