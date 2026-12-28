#include "global.h"
#include "test/battle.h"

ASSUMPTIONS
{
    ASSUME(gSpeciesInfo[SPECIES_BISHARP].evolutions[0].method == EVO_LEVEL);
    ASSUME(gSpeciesInfo[SPECIES_BISHARP].evolutions[0].param == 52);
    ASSUME(gSpeciesInfo[SPECIES_BISHARP].evolutions[0].targetSpecies == SPECIES_KINGAMBIT);
}

WILD_BATTLE_TEST("Evolution Tracker: Bisharp's level evolution does not use the KO tracker")
{
    GIVEN {
        PLAYER(SPECIES_BISHARP);
        OPPONENT(SPECIES_BISHARP) { Item(ITEM_LEADERS_CREST); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, hp: 0);
    } THEN {
        EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_EVOLUTION_TRACKER), 0);
    }
}
