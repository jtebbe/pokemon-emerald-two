#include "global.h"
#include "test/battle.h"

TEST("Piercing Shot is Mega Inteleon's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseHP, 70);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseAttack, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseDefense, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseSpAttack, 145);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseSpDefense, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].baseSpeed, 135);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].abilities[0], ABILITY_PIERCING_SHOT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].abilities[1], ABILITY_PIERCING_SHOT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_INTELEON_MEGA].abilities[2], ABILITY_PIERCING_SHOT);
}

SINGLE_BATTLE_TEST("Piercing Shot critical hits ignore Protect")
{
    u32 critConfig;

    PARAMETRIZE { critConfig = GEN_1; }
    PARAMETRIZE { critConfig = GEN_LATEST; }

    GIVEN {
        WITH_CONFIG(CONFIG_CRIT_CHANCE, critConfig);
        ASSUME(MoveAlwaysCrits(MOVE_FROST_BREATH));
        PLAYER(SPECIES_INTELEON_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_PROTECT); MOVE(player, MOVE_FROST_BREATH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, opponent);
        MESSAGE("The opposing Wobbuffet protected itself!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FROST_BREATH, player);
        HP_BAR(opponent);
        MESSAGE("A critical hit!");
    }
}

SINGLE_BATTLE_TEST("Piercing Shot does not ignore Protect when the critical hit is blocked")
{
    GIVEN {
        ASSUME(MoveAlwaysCrits(MOVE_FROST_BREATH));
        PLAYER(SPECIES_INTELEON_MEGA);
        OPPONENT(SPECIES_KINGLER) { Ability(ABILITY_SHELL_ARMOR); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_PROTECT); MOVE(player, MOVE_FROST_BREATH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, opponent);
        MESSAGE("The opposing Kingler protected itself!");
        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_FROST_BREATH, player);
            HP_BAR(opponent);
            MESSAGE("A critical hit!");
        }
    }
}

SINGLE_BATTLE_TEST("Piercing Shot increases critical hit damage by 30 percent", s16 damage)
{
    enum Ability ability;

    PARAMETRIZE { ability = ABILITY_KLUTZ; }
    PARAMETRIZE { ability = ABILITY_PIERCING_SHOT; }

    GIVEN {
        ASSUME(MoveAlwaysCrits(MOVE_FROST_BREATH));
        PLAYER(SPECIES_INTELEON_MEGA) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_FROST_BREATH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
        MESSAGE("A critical hit!");
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.3), results[1].damage);
    }
}
