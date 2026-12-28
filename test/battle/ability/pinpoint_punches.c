#include "global.h"
#include "test/battle.h"

TEST("Pinpoint Punches is Mega Machamp's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseHP, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseAttack, 180);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseDefense, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseSpAttack, 75);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseSpDefense, 105);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].baseSpeed, 55);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].abilities[0], ABILITY_PINPOINT_PUNCHES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].abilities[1], ABILITY_PINPOINT_PUNCHES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_MACHAMP_MEGA].abilities[2], ABILITY_PINPOINT_PUNCHES);
}

SINGLE_BATTLE_TEST("Pinpoint Punches guarantees critical hits only for punching moves")
{
    u32 move;
    u32 critConfig;

    PARAMETRIZE { move = MOVE_BULLET_PUNCH; critConfig = GEN_1; }
    PARAMETRIZE { move = MOVE_SCRATCH;      critConfig = GEN_1; }
    PARAMETRIZE { move = MOVE_BULLET_PUNCH; critConfig = GEN_LATEST; }
    PARAMETRIZE { move = MOVE_SCRATCH;      critConfig = GEN_LATEST; }

    GIVEN {
        WITH_CONFIG(CONFIG_CRIT_CHANCE, critConfig);
        ASSUME(IsPunchingMove(MOVE_BULLET_PUNCH));
        ASSUME(!IsPunchingMove(MOVE_SCRATCH));
        PLAYER(SPECIES_MACHAMP_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        if (IsPunchingMove(move)) {
            MESSAGE("A critical hit!");
        } else {
            NOT MESSAGE("A critical hit!");
        }
    }
}

SINGLE_BATTLE_TEST("Pinpoint Punches is blocked by Battle Armor and Shell Armor")
{
    u16 species;
    enum Ability ability;

    PARAMETRIZE { species = SPECIES_ARMALDO; ability = ABILITY_BATTLE_ARMOR; }
    PARAMETRIZE { species = SPECIES_KINGLER; ability = ABILITY_SHELL_ARMOR; }

    GIVEN {
        ASSUME(IsPunchingMove(MOVE_BULLET_PUNCH));
        PLAYER(SPECIES_MACHAMP_MEGA);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_BULLET_PUNCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BULLET_PUNCH, player);
        NOT MESSAGE("A critical hit!");
    }
}

SINGLE_BATTLE_TEST("Pinpoint Punches is blocked by Lucky Chant")
{
    GIVEN {
        ASSUME(IsPunchingMove(MOVE_FIRE_PUNCH));
        ASSUME(GetMoveEffect(MOVE_LUCKY_CHANT) == EFFECT_LUCKY_CHANT);
        PLAYER(SPECIES_MACHAMP_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_LUCKY_CHANT); MOVE(player, MOVE_FIRE_PUNCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FIRE_PUNCH, player);
        NOT MESSAGE("A critical hit!");
    }
}
