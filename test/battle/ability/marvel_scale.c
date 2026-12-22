#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Marvel Scale increases both defenses while statused", s16 damage)
{
    enum Move move;
    u32 status;
    PARAMETRIZE { move = MOVE_SCRATCH; status = 0; }
    PARAMETRIZE { move = MOVE_SCRATCH; status = STATUS1_PARALYSIS; }
    PARAMETRIZE { move = MOVE_SWIFT; status = 0; }
    PARAMETRIZE { move = MOVE_SWIFT; status = STATUS1_PARALYSIS; }
    GIVEN {
        PLAYER(SPECIES_MILOTIC) { Ability(ABILITY_MARVEL_SCALE); Status1(status); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[1].damage, Q_4_12(1.5), results[0].damage);
        EXPECT_MUL_EQ(results[3].damage, Q_4_12(1.5), results[2].damage);
    }
}
