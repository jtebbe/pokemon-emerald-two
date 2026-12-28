#include "global.h"
#include "test/battle.h"

TEST("Sweet Treat is Mega Appletun's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseHP, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseAttack, 105);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseDefense, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseSpAttack, 120);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseSpDefense, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].baseSpeed, 30);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].abilities[0], ABILITY_SWEET_TREAT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].abilities[1], ABILITY_SWEET_TREAT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_APPLETUN_MEGA].abilities[2], ABILITY_SWEET_TREAT);
}

SINGLE_BATTLE_TEST("Sweet Treat restores 1/16 of the user's maximum HP at the end of each turn")
{
    GIVEN {
        PLAYER(SPECIES_APPLETUN) { Ability(ABILITY_SWEET_TREAT); HP(80); MaxHP(160); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_SWEET_TREAT);
        MESSAGE("Appletun served up a sweet treat!");
        HP_BAR(player, damage: -10);
    }
}

DOUBLE_BATTLE_TEST("Sweet Treat restores 1/16 of the user's and ally's maximum HP")
{
    GIVEN {
        PLAYER(SPECIES_APPLETUN) { Ability(ABILITY_SWEET_TREAT); HP(80); MaxHP(160); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { HP(80); MaxHP(160); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(80); MaxHP(160); Speed(20); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(80); MaxHP(160); Speed(10); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_SWEET_TREAT);
        MESSAGE("Appletun served up a sweet treat!");
        HP_BAR(playerLeft, damage: -10);
        ABILITY_POPUP(playerLeft, ABILITY_SWEET_TREAT);
        MESSAGE("Appletun served up a sweet treat!");
        HP_BAR(playerRight, damage: -10);
    } THEN {
        EXPECT_EQ(opponentLeft->hp, 80);
        EXPECT_EQ(opponentRight->hp, 80);
    }
}

SINGLE_BATTLE_TEST("Sweet Treat does not heal through Heal Block")
{
    GIVEN {
        PLAYER(SPECIES_APPLETUN) { Ability(ABILITY_SWEET_TREAT); HP(80); MaxHP(160); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_HEAL_BLOCK); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SWEET_TREAT);
            HP_BAR(player, damage: -10);
        }
    } THEN {
        EXPECT_EQ(player->hp, 80);
    }
}
