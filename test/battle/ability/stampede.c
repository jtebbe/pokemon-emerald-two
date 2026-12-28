#include "global.h"
#include "test/battle.h"

TEST("Stampede is Mega Copperajah's ability")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_COPPERAJAH_MEGA].abilities[0], ABILITY_STAMPEDE);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COPPERAJAH_MEGA].abilities[1], ABILITY_STAMPEDE);
    EXPECT_EQ(gSpeciesInfo[SPECIES_COPPERAJAH_MEGA].abilities[2], ABILITY_STAMPEDE);
}

SINGLE_BATTLE_TEST("Stampede deals 1/8 max HP scaled by Steel effectiveness on entry", s16 damage)
{
    u32 species;

    PARAMETRIZE { species = SPECIES_AURORUS; }
    PARAMETRIZE { species = SPECIES_GLACEON; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    PARAMETRIZE { species = SPECIES_SCORBUNNY; }
    PARAMETRIZE { species = SPECIES_HEATRAN; }

    GIVEN {
        PLAYER(SPECIES_COPPERAJAH_MEGA);
        OPPONENT(species) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STAMPEDE);
        MESSAGE("Copperajah trampled over its opponents!");
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, 400);
        EXPECT_EQ(results[1].damage, 200);
        EXPECT_EQ(results[2].damage, 100);
        EXPECT_EQ(results[3].damage, 50);
        EXPECT_EQ(results[4].damage, 25);
    }
}

DOUBLE_BATTLE_TEST("Stampede damages both opposing Pokemon on entry")
{
    GIVEN {
        PLAYER(SPECIES_COPPERAJAH_MEGA);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_GLACEON) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_CELEBRATE); MOVE(opponentRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_STAMPEDE);
        MESSAGE("Copperajah trampled over its opponents!");
        HP_BAR(opponentLeft);
        HP_BAR(opponentRight);
    } THEN {
        EXPECT_EQ(opponentLeft->hp, 700);
        EXPECT_EQ(opponentRight->hp, 600);
    }
}

SINGLE_BATTLE_TEST("Stampede activates when Copperajah Mega Evolves")
{
    GIVEN {
        PLAYER(SPECIES_COPPERAJAH) { Item(ITEM_COPPERAJITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STAMPEDE);
        MESSAGE("Copperajah trampled over its opponents!");
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_COPPERAJAH_MEGA);
        EXPECT_EQ(opponent->hp, 700);
    }
}

SINGLE_BATTLE_TEST("Stampede only activates once per battle")
{
    GIVEN {
        PLAYER(SPECIES_COPPERAJAH_MEGA);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STAMPEDE);
        MESSAGE("Copperajah trampled over its opponents!");
        HP_BAR(opponent);
        MESSAGE("Copperajah, that's enough! Come back!");
        MESSAGE("Wobbuffet, that's enough! Come back!");
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_STAMPEDE);
            HP_BAR(opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->hp, 700);
    }
}

SINGLE_BATTLE_TEST("Stampede damage is prevented by Magic Guard")
{
    GIVEN {
        PLAYER(SPECIES_COPPERAJAH_MEGA);
        OPPONENT(SPECIES_CLEFABLE) { Ability(ABILITY_MAGIC_GUARD); HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STAMPEDE);
        MESSAGE("Copperajah trampled over its opponents!");
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(opponent->hp, 800);
    }
}
