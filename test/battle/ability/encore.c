#include "global.h"
#include "test/battle.h"

TEST("Mega Toxtricity's Encore is its ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseHP, 75);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseAttack, 98);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseDefense, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseSpAttack, 144);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseSpDefense, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].baseSpeed, 125);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].abilities[0], ABILITY_ENCORE);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].abilities[1], ABILITY_ENCORE);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_MEGA].abilities[2], ABILITY_ENCORE);
}

SINGLE_BATTLE_TEST("Mega Toxtricity's Encore randomly raises Special Attack or Speed after a sound move")
{
    PASSES_RANDOMLY(1, 2, RNG_ENCORE);
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_TOXTRICITY_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_ENCORE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Mega Toxtricity's Encore raises both Special Attack and Speed after a critical-hit sound move")
{
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_TOXTRICITY_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE, criticalHit: TRUE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_ENCORE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Mega Toxtricity's Encore does not activate after a non-sound critical hit")
{
    GIVEN {
        ASSUME(!IsSoundMove(MOVE_TACKLE));
        PLAYER(SPECIES_TOXTRICITY_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE, criticalHit: TRUE); }
    } SCENE {
        HP_BAR(opponent);
        NOT ABILITY_POPUP(player, ABILITY_ENCORE);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}
