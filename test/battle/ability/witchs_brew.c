#include "global.h"
#include "test/battle.h"

TEST("Witch's Brew is Mega Hatterene's ability")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_HATTERENE_MEGA].abilities[0], ABILITY_WITCHS_BREW);
    EXPECT_EQ(gSpeciesInfo[SPECIES_HATTERENE_MEGA].abilities[1], ABILITY_WITCHS_BREW);
    EXPECT_EQ(gSpeciesInfo[SPECIES_HATTERENE_MEGA].abilities[2], ABILITY_WITCHS_BREW);
}

SINGLE_BATTLE_TEST("Witch's Brew lowers an opposing Pokemon's accuracy and evasion on entry")
{
    GIVEN {
        PLAYER(SPECIES_HATTERENE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_WITCHS_BREW);
        MESSAGE("Hatterene concocted a witch's brew!");
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponent->statStages[STAT_EVASION], DEFAULT_STAT_STAGE - 1);
    }
}

DOUBLE_BATTLE_TEST("Witch's Brew raises its partner and lowers both opponents on entry")
{
    GIVEN {
        PLAYER(SPECIES_HATTERENE_MEGA);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_CELEBRATE); MOVE(opponentRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_WITCHS_BREW);
        MESSAGE("Hatterene concocted a witch's brew!");
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerLeft->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(playerRight->statStages[STAT_EVASION], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_EVASION], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_EVASION], DEFAULT_STAT_STAGE - 1);
    }
}

DOUBLE_BATTLE_TEST("Witch's Brew activates when Hatterene Mega Evolves")
{
    GIVEN {
        PLAYER(SPECIES_HATTERENE) { Item(ITEM_HATTERENITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_CELEBRATE); MOVE(opponentRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_WITCHS_BREW);
        MESSAGE("Hatterene concocted a witch's brew!");
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_HATTERENE_MEGA);
        EXPECT_EQ(playerRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(playerRight->statStages[STAT_EVASION], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_EVASION], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_EVASION], DEFAULT_STAT_STAGE - 1);
    }
}
