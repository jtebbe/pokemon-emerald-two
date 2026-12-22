#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Water Compaction absorbs Water moves and raises Defense two stages")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_SURGING_STRIKES; }
    GIVEN {
        PLAYER(SPECIES_SANDYGAST) { Ability(ABILITY_WATER_COMPACTION); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_WATER_COMPACTION);
        NOT HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
    }
}
