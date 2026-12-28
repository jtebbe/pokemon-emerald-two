#include "global.h"
#include "test/battle.h"

TEST("What Goes Up is Mega Flapple's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseHP, 70);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseAttack, 140);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseDefense, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseSpAttack, 130);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseSpDefense, 70);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].baseSpeed, 85);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].abilities[0], ABILITY_WHAT_GOES_UP);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].abilities[1], ABILITY_WHAT_GOES_UP);
    EXPECT_EQ(gSpeciesInfo[SPECIES_FLAPPLE_MEGA].abilities[2], ABILITY_WHAT_GOES_UP);
}

SINGLE_BATTLE_TEST("What Goes Up boosts damage by 50% only during Gravity", s16 damage)
{
    enum Ability ability;
    u32 setupMove;

    PARAMETRIZE { ability = ABILITY_KLUTZ; setupMove = MOVE_CELEBRATE; }
    PARAMETRIZE { ability = ABILITY_WHAT_GOES_UP; setupMove = MOVE_CELEBRATE; }
    PARAMETRIZE { ability = ABILITY_KLUTZ; setupMove = MOVE_GRAVITY; }
    PARAMETRIZE { ability = ABILITY_WHAT_GOES_UP; setupMove = MOVE_GRAVITY; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_GRAVITY) == EFFECT_GRAVITY);
        PLAYER(SPECIES_FLAPPLE) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, setupMove); MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
        EXPECT_MUL_EQ(results[2].damage, Q_4_12(1.5), results[3].damage);
    }
}
