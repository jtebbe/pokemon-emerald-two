#include "global.h"
#include "test/battle.h"

TEST("Rock Launcher is Mega Drednaw's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseHP, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseAttack, 145);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseDefense, 140);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseSpAttack, 48);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseSpDefense, 88);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].baseSpeed, 74);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].abilities[0], ABILITY_ROCK_LAUNCHER);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].abilities[1], ABILITY_ROCK_LAUNCHER);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DREDNAW_MEGA].abilities[2], ABILITY_ROCK_LAUNCHER);
}

SINGLE_BATTLE_TEST("Rock Launcher sets Stealth Rock followed by three layers of Spikes")
{
    GIVEN {
        PLAYER(SPECIES_DREDNAW_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ROCK_LAUNCHER);
        MESSAGE("Drednaw launched a barrage of rocks!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STEALTH_ROCK, player);
        MESSAGE("Pointed stones float in the air around the opposing team!");
        ABILITY_POPUP(player, ABILITY_ROCK_LAUNCHER);
        MESSAGE("Drednaw launched a barrage of spikes!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPIKES, player);
        MESSAGE("Spikes were scattered on the ground all around the opposing team!");
        ABILITY_POPUP(player, ABILITY_ROCK_LAUNCHER);
        MESSAGE("Drednaw launched a barrage of spikes!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPIKES, player);
        MESSAGE("Spikes were scattered on the ground all around the opposing team!");
        ABILITY_POPUP(player, ABILITY_ROCK_LAUNCHER);
        MESSAGE("Drednaw launched a barrage of spikes!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPIKES, player);
        MESSAGE("Spikes were scattered on the ground all around the opposing team!");
    } THEN {
        EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_STEALTH_ROCK));
        EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_SPIKES));
        EXPECT_EQ((u32)gSideTimers[B_SIDE_OPPONENT].spikesAmount, 3);
    }
}

SINGLE_BATTLE_TEST("Rock Launcher does not activate for a non-damaging move")
{
    GIVEN {
        PLAYER(SPECIES_DREDNAW_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_ROCK_LAUNCHER);
    } THEN {
        EXPECT(!AreAnyHazardsOnSide(B_SIDE_OPPONENT));
    }
}
