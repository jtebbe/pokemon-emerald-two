#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Bulletproof makes ballistic moves fail against the ability user")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ELECTRO_BALL; }
    PARAMETRIZE { move = MOVE_MOONBLAST; }
    GIVEN {
        ASSUME(IsBallisticMove(move));
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CHESPIN) { Ability(ABILITY_BULLETPROOF); }
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_BULLETPROOF);
        MESSAGE("It doesn't affect the opposing Chespin…");
        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, move, player);
            HP_BAR(opponent);
        }
    }
}
