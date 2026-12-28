#include "global.h"
#include "test/battle.h"

TEST("Toxic Fumes is Mega Garbodor's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseHP, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseAttack, 125);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseDefense, 102);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseSpAttack, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseSpDefense, 112);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].baseSpeed, 45);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].abilities[0], ABILITY_TOXIC_FUMES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].abilities[1], ABILITY_TOXIC_FUMES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GARBODOR_MEGA].abilities[2], ABILITY_TOXIC_FUMES);
}

SINGLE_BATTLE_TEST("Toxic Fumes badly poisons the other Pokemon at the end of the turn")
{
    GIVEN {
        PLAYER(SPECIES_GARBODOR_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_TOXIC_FUMES);
        MESSAGE("Garbodor released toxic fumes!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponent);
        MESSAGE("The opposing Wobbuffet was badly poisoned!");
        STATUS_ICON(opponent, badPoison: TRUE);
    } THEN {
        EXPECT_EQ(player->status1, STATUS1_NONE);
        EXPECT(opponent->status1 & STATUS1_TOXIC_POISON);
    }
}

DOUBLE_BATTLE_TEST("Toxic Fumes badly poisons allies and opponents but not its owner")
{
    GIVEN {
        PLAYER(SPECIES_GARBODOR_MEGA);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_TOXIC_FUMES);
        MESSAGE("Garbodor released toxic fumes!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponentLeft);
        STATUS_ICON(opponentLeft, badPoison: TRUE);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, playerRight);
        STATUS_ICON(playerRight, badPoison: TRUE);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponentRight);
        STATUS_ICON(opponentRight, badPoison: TRUE);
    } THEN {
        EXPECT_EQ(playerLeft->status1, STATUS1_NONE);
        EXPECT(playerRight->status1 & STATUS1_TOXIC_POISON);
        EXPECT(opponentLeft->status1 & STATUS1_TOXIC_POISON);
        EXPECT(opponentRight->status1 & STATUS1_TOXIC_POISON);
    }
}

SINGLE_BATTLE_TEST("Toxic Fumes respects poison type, ability, and existing status immunities")
{
    u16 species;
    enum Ability ability;
    u32 status;

    PARAMETRIZE { species = SPECIES_GENGAR;    ability = ABILITY_NONE;     status = STATUS1_NONE; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; ability = ABILITY_IMMUNITY; status = STATUS1_NONE; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; ability = ABILITY_NONE;     status = STATUS1_BURN; }

    GIVEN {
        PLAYER(SPECIES_GARBODOR_MEGA);
        OPPONENT(species) { Ability(ability); Status1(status); }
    } WHEN {
        TURN {}
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_TOXIC_FUMES);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->status1, status);
    }
}

DOUBLE_BATTLE_TEST("Toxic Fumes skips immune Pokemon while poisoning eligible Pokemon")
{
    GIVEN {
        PLAYER(SPECIES_GARBODOR_MEGA);
        PLAYER(SPECIES_BELDUM);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_IMMUNITY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_TOXIC_FUMES);
        MESSAGE("Garbodor released toxic fumes!");
        NONE_OF {
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, playerRight);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponentLeft);
        }
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponentRight);
        STATUS_ICON(opponentRight, badPoison: TRUE);
    } THEN {
        EXPECT_EQ(playerLeft->status1, STATUS1_NONE);
        EXPECT_EQ(playerRight->status1, STATUS1_NONE);
        EXPECT_EQ(opponentLeft->status1, STATUS1_NONE);
        EXPECT(opponentRight->status1 & STATUS1_TOXIC_POISON);
    }
}
