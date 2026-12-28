#include "global.h"
#include "test/battle.h"

TEST("Energy Overload is Mega Melmetal's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseHP, 135);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseAttack, 158);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseDefense, 153);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseSpAttack, 140);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseSpDefense, 65);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].baseSpeed, 49);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].abilities[0], ABILITY_ENERGY_OVERLOAD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].abilities[1], ABILITY_ENERGY_OVERLOAD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MELMETAL_MEGA].abilities[2], ABILITY_ENERGY_OVERLOAD);
}

SINGLE_BATTLE_TEST("Energy Overload grants STAB to physical and special Electric-type moves", s16 damage)
{
    u32 move;
    enum Ability ability;

    PARAMETRIZE { move = MOVE_SCRATCH; ability = ABILITY_KLUTZ; }
    PARAMETRIZE { move = MOVE_SCRATCH; ability = ABILITY_ENERGY_OVERLOAD; }
    PARAMETRIZE { move = MOVE_WILD_CHARGE; ability = ABILITY_KLUTZ; }
    PARAMETRIZE { move = MOVE_WILD_CHARGE; ability = ABILITY_ENERGY_OVERLOAD; }
    PARAMETRIZE { move = MOVE_THUNDER_SHOCK; ability = ABILITY_KLUTZ; }
    PARAMETRIZE { move = MOVE_THUNDER_SHOCK; ability = ABILITY_ENERGY_OVERLOAD; }

    GIVEN {
        ASSUME(GetMoveType(MOVE_SCRATCH) != TYPE_ELECTRIC);
        ASSUME(GetMoveType(MOVE_WILD_CHARGE) == TYPE_ELECTRIC);
        ASSUME(GetMoveType(MOVE_THUNDER_SHOCK) == TYPE_ELECTRIC);
        ASSUME(GetMoveCategory(MOVE_WILD_CHARGE) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveCategory(MOVE_THUNDER_SHOCK) == DAMAGE_CATEGORY_SPECIAL);
        PLAYER(SPECIES_MELMETAL) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_MUL_EQ(results[2].damage, Q_4_12(1.5), results[3].damage);
        EXPECT_MUL_EQ(results[4].damage, Q_4_12(1.5), results[5].damage);
    }
}
