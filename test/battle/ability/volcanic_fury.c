#include "global.h"
#include "test/battle.h"

TEST("Volcanic Fury is Mega Coalossal's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseHP, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseAttack, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseDefense, 135);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseSpAttack, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseSpDefense, 135);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].baseSpeed, 30);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].abilities[0], ABILITY_VOLCANIC_FURY);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].abilities[1], ABILITY_VOLCANIC_FURY);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COALOSSAL_MEGA].abilities[2], ABILITY_VOLCANIC_FURY);
}

SINGLE_BATTLE_TEST("Volcanic Fury sets a Sea of Fire when Mega Coalossal deals damage")
{
    GIVEN {
        PLAYER(SPECIES_COALOSSAL_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_VOLCANIC_FURY);
        MESSAGE("Coalossal unleashed its volcanic fury!");
        MESSAGE("A sea of fire enveloped the opposing team!");
    } THEN {
        EXPECT(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SEA_OF_FIRE);
    }
}

SINGLE_BATTLE_TEST("Volcanic Fury sets a Sea of Fire when Mega Coalossal is struck")
{
    GIVEN {
        PLAYER(SPECIES_COALOSSAL_MEGA) { HP(9999); MaxHP(9999); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_VOLCANIC_FURY);
        MESSAGE("Coalossal unleashed its volcanic fury!");
        MESSAGE("A sea of fire enveloped the opposing team!");
    } THEN {
        EXPECT(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SEA_OF_FIRE);
    }
}

SINGLE_BATTLE_TEST("Volcanic Fury adds one turn for every subsequent hit")
{
    u16 move, expectedTimer;

    PARAMETRIZE { move = MOVE_TACKLE; expectedTimer = 1; }
    PARAMETRIZE { move = MOVE_DOUBLE_HIT; expectedTimer = 2; }

    GIVEN {
        ASSUME(GetMoveStrikeCount(MOVE_DOUBLE_HIT) == 2);
        PLAYER(SPECIES_COALOSSAL_MEGA) { HP(9999); MaxHP(9999); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } THEN {
        EXPECT(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SEA_OF_FIRE);
        EXPECT_EQ(gSideTimers[B_SIDE_OPPONENT].seaOfFireTimer, expectedTimer);
    }
}
