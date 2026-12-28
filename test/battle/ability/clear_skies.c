#include "global.h"
#include "test/battle.h"

TEST("Clear Skies is Mega Corviknight's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseHP, 98);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseAttack, 137);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseDefense, 120);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseSpAttack, 58);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseSpDefense, 95);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].baseSpeed, 87);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].abilities[0], ABILITY_CLEAR_SKIES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].abilities[1], ABILITY_CLEAR_SKIES);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CORVIKNIGHT_MEGA].abilities[2], ABILITY_CLEAR_SKIES);
}

DOUBLE_BATTLE_TEST("Clear Skies removes allied hazards, opposing screens, terrain, and weather on Mega Evolution")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STEALTH_ROCK) == EFFECT_STEALTH_ROCK);
        PLAYER(SPECIES_CORVIKNIGHT) { Item(ITEM_CORVIKNIGHTITE); Speed(10); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(9); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(8); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(7); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_REFLECT); MOVE(opponentRight, MOVE_LIGHT_SCREEN); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_STEALTH_ROCK); MOVE(opponentRight, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_ELECTRIC_TERRAIN); MOVE(opponentRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_CELEBRATE); MOVE(opponentRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_CLEAR_SKIES);
        MESSAGE("Corviknight cleared the skies!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DEFOG, playerLeft);
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_CORVIKNIGHT_MEGA);
        EXPECT(!AreAnyHazardsOnSide(B_SIDE_PLAYER));
        EXPECT(!(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SCREEN_ANY));
        EXPECT(!(gFieldStatuses & STATUS_FIELD_TERRAIN_ANY));
        EXPECT(!(gBattleWeather & B_WEATHER_ANY));
    }
}

SINGLE_BATTLE_TEST("Clear Skies removes hazards from its side when Mega Corviknight switches in")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STEALTH_ROCK) == EFFECT_STEALTH_ROCK);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_CORVIKNIGHT_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_CLEAR_SKIES);
        MESSAGE("Corviknight cleared the skies!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DEFOG, player);
    } THEN {
        EXPECT(!AreAnyHazardsOnSide(B_SIDE_PLAYER));
    }
}

DOUBLE_BATTLE_TEST("Clear Skies leaves allied screens and opposing hazards intact")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STEALTH_ROCK) == EFFECT_STEALTH_ROCK);
        PLAYER(SPECIES_CORVIKNIGHT) { Item(ITEM_CORVIKNIGHTITE); Speed(10); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(9); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(8); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(7); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_REFLECT); MOVE(playerRight, MOVE_STEALTH_ROCK); MOVE(opponentLeft, MOVE_SUNNY_DAY); MOVE(opponentRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_CELEBRATE); MOVE(opponentRight, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_CLEAR_SKIES);
        MESSAGE("Corviknight cleared the skies!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DEFOG, playerLeft);
    } THEN {
        EXPECT(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_REFLECT);
        EXPECT(AreAnyHazardsOnSide(B_SIDE_OPPONENT));
        EXPECT(!(gBattleWeather & B_WEATHER_ANY));
    }
}
