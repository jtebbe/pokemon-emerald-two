#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Perish Body only gives the attacker a perish count")
{
    GIVEN {
        PLAYER(SPECIES_CURSOLA) { Ability(ABILITY_PERISH_BODY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_BITE); }
    } THEN {
        EXPECT(!player->volatiles.perishSong);
        EXPECT(opponent->volatiles.perishSong);
    }
}
