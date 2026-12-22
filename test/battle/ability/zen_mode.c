#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Zen Mode transforms both Darmanitan forms on entry at full HP")
{
    enum Species standard, zen;
    PARAMETRIZE { standard = SPECIES_DARMANITAN_STANDARD; zen = SPECIES_DARMANITAN_ZEN; }
    PARAMETRIZE { standard = SPECIES_DARMANITAN_GALAR_STANDARD; zen = SPECIES_DARMANITAN_GALAR_ZEN; }
    GIVEN {
        PLAYER(standard) { Ability(ABILITY_ZEN_MODE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
        MESSAGE("Go! Wobbuffet!");
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
    } THEN {
        EXPECT_EQ(player->species, zen);
        EXPECT_EQ(player->hp, player->maxHP);
    }
}
