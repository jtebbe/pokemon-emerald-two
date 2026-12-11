#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"

SINGLE_BATTLE_TEST("Winter's Caress sets snow rather than hail and requires the Apex Meteorite")
{
    enum Species species;
    enum Item item;
    PARAMETRIZE { species = SPECIES_SNOVER; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_ABOMASNOW; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_ABOMASNOW_MEGA; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_SNOVER; item = ITEM_NONE; }
    GIVEN {
        WITH_CONFIG(B_SNOW_WARNING, GEN_8);
        WITH_CONFIG(B_ABILITY_WEATHER, GEN_6);
        PLAYER(species) { Item(item); Ability(ABILITY_SNOW_WARNING); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    SCENE { NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, player); }
    THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), item == ITEM_APEX_METEORITE ? ABILITY_WINTERS_CARESS : ABILITY_SNOW_WARNING);
        EXPECT_EQ(GetWeather(), item == ITEM_APEX_METEORITE ? B_WEATHER_SNOW : B_WEATHER_HAIL);
        EXPECT_EQ(gBattleStruct->weatherDuration, 4);
    }
}

SINGLE_BATTLE_TEST("Winter's Caress uses a free entry Blizzard in existing snow and keeps its normal action")
{
    GIVEN {
        WITH_CONFIG(B_SNOW_WARNING, GEN_9);
        WITH_CONFIG(B_ABILITY_WEATHER, GEN_6);
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Speed(100); MovesWithPP({MOVE_CELEBRATE, 3}, {MOVE_BLIZZARD, 0}); }
        OPPONENT(SPECIES_ABOMASNOW) { Ability(ABILITY_SNOW_WARNING); Speed(200); HP(3000); MaxHP(3000); }
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); } }
    SCENE {
        ABILITY_POPUP(opponent, ABILITY_SNOW_WARNING);
        ABILITY_POPUP(player, ABILITY_WINTERS_CARESS);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    }
    THEN {
        EXPECT_EQ(player->pp[0], 2);
        EXPECT_EQ(player->pp[1], 0);
        EXPECT_EQ(gBattleStruct->weatherDuration, 4);
        EXPECT(gBattleStruct->switchInAbilityMove == NULL);
    }
}

DOUBLE_BATTLE_TEST("Winter's Caress Blizzard hits both opponents without hurting its ally")
{
    GIVEN {
        WITH_CONFIG(B_SNOW_WARNING, GEN_9);
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Speed(100); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_ABOMASNOW) { Ability(ABILITY_SNOW_WARNING); Speed(200); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(25); HP(3000); MaxHP(3000); }
    } WHEN { TURN {} }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, playerLeft);
        HP_BAR(opponentLeft);
        HP_BAR(opponentRight);
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, playerLeft);
    }
    THEN {
        EXPECT_EQ(playerRight->hp, 3000);
        EXPECT_LT(opponentLeft->hp, 3000);
        EXPECT_LT(opponentRight->hp, 3000);
    }
}

SINGLE_BATTLE_TEST("Winter's Caress triggers again on switching in without refreshing snow or spending PP")
{
    GIVEN {
        WITH_CONFIG(B_ABILITY_WEATHER, GEN_6);
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); MovesWithPP({MOVE_CELEBRATE, 3}); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHIELD_DUST); HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_TACKLE); }
    }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, opponent);
        HP_BAR(player);
    }
    THEN {
        // Switching reloads this game's full-PP party data; Blizzard must leave it alone.
        EXPECT_EQ(player->pp[0], 3);
        EXPECT_EQ(gBattleStruct->weatherDuration, 2);
        EXPECT(gBattleStruct->switchInAbilityMove == NULL);
    }
}

SINGLE_BATTLE_TEST("Winter's Caress respects Protect when entering through Baton Pass")
{
    GIVEN {
        WITH_CONFIG(B_SNOW_WARNING, GEN_9);
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Moves(MOVE_BATON_PASS); }
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_ABOMASNOW) { Ability(ABILITY_SNOW_WARNING); Speed(200); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_PROTECT); MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
    }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BATON_PASS, player);
        ABILITY_POPUP(player, ABILITY_WINTERS_CARESS);
        MESSAGE("Snover used Blizzard!");
        NOT HP_BAR(opponent);
    }
    THEN { EXPECT(gBattleStruct->switchInAbilityMove == NULL); }
}

SINGLE_BATTLE_TEST("Winter's Caress resolves entry Blizzard KOs and sends out a replacement")
{
    GIVEN {
        WITH_CONFIG(B_SNOW_WARNING, GEN_9);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_ABOMASNOW) { Ability(ABILITY_SNOW_WARNING); HP(1); }
        OPPONENT(SPECIES_BLISSEY) { HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { SWITCH(player, 1); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, player);
        HP_BAR(opponent);
        MESSAGE("The opposing Abomasnow fainted!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    }
    THEN {
        EXPECT_EQ(opponent->species, SPECIES_BLISSEY);
        EXPECT(gBattleStruct->switchInAbilityMove == NULL);
    }
}

DOUBLE_BATTLE_TEST("Two Winter's Caress holders set snow then use just one entry Blizzard")
{
    GIVEN {
        PLAYER(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Speed(200); }
        PLAYER(SPECIES_ABOMASNOW) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(25); HP(3000); MaxHP(3000); }
    } WHEN { TURN {} }
    SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_WINTERS_CARESS);
        ABILITY_POPUP(playerRight, ABILITY_WINTERS_CARESS);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, playerRight);
        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, playerLeft);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_BLIZZARD, playerRight);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Winter's Caress AI forecasts snow and recognizes the extra benefit of existing snow")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_SMART_TRAINER);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNOVER) { Item(ITEM_APEX_METEORITE); Moves(MOVE_BLIZZARD); }
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(AI_GetSwitchinWeather(B_BATTLER_1), B_WEATHER_SNOW);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_1, ABILITY_WINTERS_CARESS, gAiLogicData), BEST_EFFECT);
    }
}
