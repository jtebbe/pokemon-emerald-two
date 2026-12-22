#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Wimp Out triggers at exactly a quarter HP")
{
    u32 startingHp;
    PARAMETRIZE { startingHp = 100; }
    PARAMETRIZE { startingHp = 102; }
    GIVEN {
        PLAYER(SPECIES_WIMPOD) { Ability(ABILITY_WIMP_OUT); MaxHP(200); HP(startingHp); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (startingHp == 100)
            TURN { MOVE(opponent, MOVE_SUPER_FANG); SEND_OUT(player, 1); }
        else
            TURN { MOVE(opponent, MOVE_SUPER_FANG); }
    } THEN {
        EXPECT_EQ(player->species, startingHp == 100 ? SPECIES_WOBBUFFET : SPECIES_WIMPOD);
    }
}
