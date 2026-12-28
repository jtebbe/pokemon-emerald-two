#include "global.h"
#include "test/battle.h"

TEST("Jungle Beats is Mega Rillaboom's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseHP, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseAttack, 145);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseDefense, 120);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseSpAttack, 75);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseSpDefense, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].baseSpeed, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].abilities[0], ABILITY_JUNGLE_BEATS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].abilities[1], ABILITY_JUNGLE_BEATS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_RILLABOOM_MEGA].abilities[2], ABILITY_JUNGLE_BEATS);
}

SINGLE_BATTLE_TEST("Jungle Beats raises a random stat by three stages after a sound move")
{
    PASSES_RANDOMLY(1, 5, RNG_JUNGLE_BEATS);
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_RILLABOOM_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HYPER_VOICE, player);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_JUNGLE_BEATS);
        MESSAGE("Rillaboom played its jungle beats!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 3);
    }
}

SINGLE_BATTLE_TEST("Jungle Beats does not activate after a non-sound move")
{
    GIVEN {
        ASSUME(!IsSoundMove(MOVE_TACKLE));
        PLAYER(SPECIES_RILLABOOM_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, player);
        HP_BAR(opponent);
        NOT ABILITY_POPUP(player, ABILITY_JUNGLE_BEATS);
    } THEN {
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE);
    }
}

DOUBLE_BATTLE_TEST("Jungle Beats activates only once after a spread sound move")
{
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        ASSUME(GetMoveTarget(MOVE_HYPER_VOICE) == MOVE_TARGET_BOTH);
        PLAYER(SPECIES_RILLABOOM_MEGA);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
        OPPONENT(SPECIES_WYNAUT) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_HYPER_VOICE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_JUNGLE_BEATS);
        MESSAGE("Rillaboom played its jungle beats!");
        NOT ABILITY_POPUP(playerLeft, ABILITY_JUNGLE_BEATS);
    } THEN {
        u32 totalStagesRaised = 0;

        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            totalStagesRaised += playerLeft->statStages[stat] - DEFAULT_STAT_STAGE;
        EXPECT_EQ(totalStagesRaised, 3);
    }
}
