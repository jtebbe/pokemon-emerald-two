#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Steam Engine absorbs Fire and Water moves to maximize Speed")
{
    enum Move move;

    PARAMETRIZE { move = MOVE_EMBER; }
    PARAMETRIZE { move = MOVE_WATER_GUN; }

    GIVEN {
        PLAYER(SPECIES_COALOSSAL) { Ability(ABILITY_STEAM_ENGINE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        NOT HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_STEAM_ENGINE);
        MESSAGE("Coalossal's Speed rose drastically!");
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 6);
    }
}
