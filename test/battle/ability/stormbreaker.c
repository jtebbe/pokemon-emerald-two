#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"

SINGLE_BATTLE_TEST("Stormbreaker fires Electro Shot on the Mega turn and on later turns without rain")
{
    bool32 megaTurn;
    PARAMETRIZE { megaTurn = TRUE; }
    PARAMETRIZE { megaTurn = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { SpDefense(400); }
        OPPONENT(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); Ability(ABILITY_BERSERK); }
    } WHEN {
        if (megaTurn)
            TURN { MOVE(opponent, MOVE_ELECTRO_SHOT, gimmick: GIMMICK_MEGA); }
        else
        {
            TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
            TURN { MOVE(opponent, MOVE_ELECTRO_SHOT); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ELECTRO_SHOT, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(opponent->ability, ABILITY_STORMBREAKER);
        EXPECT_EQ(opponent->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT(!opponent->volatiles.multipleTurns);
        EXPECT(!(gBattleWeather & B_WEATHER_RAIN));
        EXPECT(!IsTwoTurnNotSemiInvulnerableMove(B_POSITION_OPPONENT_LEFT, MOVE_ELECTRO_SHOT));
    }
}

DOUBLE_BATTLE_TEST("Stormbreaker fires Electro Shot in doubles through Cloud Nine")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { SpDefense(400); }
        PLAYER(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
    } WHEN {
        TURN { MOVE(opponentRight, MOVE_ELECTRO_SHOT, target: playerLeft, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ELECTRO_SHOT, opponentRight);
        HP_BAR(playerLeft);
    } THEN {
        EXPECT_EQ(opponentRight->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT(!opponentRight->volatiles.multipleTurns);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker does not skip Electro Shot's charge turn when suppressed")
{
    GIVEN {
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_ELECTRO_SHOT, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ELECTRO_SHOT, opponent);
        NOT HP_BAR(player);
    } THEN {
        EXPECT(opponent->volatiles.multipleTurns);
        EXPECT(IsTwoTurnNotSemiInvulnerableMove(B_POSITION_OPPONENT_LEFT, MOVE_ELECTRO_SHOT));
    }
}

SINGLE_BATTLE_TEST("Stormbreaker activates on Mega Evolution without setting field weather or terrain")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_BERSERK; }
    PARAMETRIZE { ability = ABILITY_SAP_SIPPER; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; }
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SPORE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        STATUS_ICON(opponent, sleep: TRUE);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DRAMPA_MEGA);
        EXPECT_EQ(player->ability, ABILITY_STORMBREAKER);
        EXPECT(!(gBattleWeather & B_WEATHER_ANY));
        EXPECT(!(gFieldStatuses & STATUS_FIELD_TERRAIN_ANY));
    }
}

SINGLE_BATTLE_TEST("Stormbreaker boosts Water and Electric moves and weakens Fire on the Mega turn", s16 boosted, s16 normal)
{
    u32 move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_EMBER; }
    PARAMETRIZE { move = MOVE_THUNDER_SHOCK; }
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, move); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &results[i].boosted);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, opponent);
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &results[i].normal);
    } THEN {
        if (move == MOVE_EMBER)
            EXPECT_MUL_EQ(results[i].normal, Q_4_12(0.5), results[i].boosted);
        else if (move == MOVE_THUNDER_SHOCK && B_TERRAIN_TYPE_BOOST >= GEN_8)
            EXPECT_MUL_EQ(results[i].normal, Q_4_12(1.3), results[i].boosted);
        else
            EXPECT_MUL_EQ(results[i].normal, Q_4_12(1.5), results[i].boosted);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker keeps rain damage in sunlight and does not stack with real rain", s16 damage)
{
    u32 weather;
    PARAMETRIZE { weather = MOVE_CELEBRATE; }
    PARAMETRIZE { weather = MOVE_SUNNY_DAY; }
    PARAMETRIZE { weather = MOVE_RAIN_DANCE; }
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, weather); }
        TURN { MOVE(player, MOVE_WEATHER_BALL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WEATHER_BALL, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker bypasses accuracy checks for Thunder and Hurricane even through Cloud Nine")
{
    u32 move;
    PARAMETRIZE { move = MOVE_THUNDER; }
    PARAMETRIZE { move = MOVE_HURRICANE; }
    PASSES_RANDOMLY(100, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
        OPPONENT(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker gives Terrain Pulse and Rising Voltage their full Electric Terrain power", s16 personal, s16 field)
{
    u32 move;
    PARAMETRIZE { move = MOVE_TERRAIN_PULSE; }
    PARAMETRIZE { move = MOVE_RISING_VOLTAGE; }
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
        OPPONENT(SPECIES_WOBBUFFET) { SpDefense(300); }
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_SKILL_SWAP); }
        TURN { MOVE(opponent, MOVE_ELECTRIC_TERRAIN); }
        TURN { MOVE(player, move); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].personal);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ELECTRIC_TERRAIN, opponent);
        HP_BAR(opponent, captureDamage: &results[i].field);
    } THEN {
        EXPECT_EQ(results[i].personal, results[i].field);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker makes Nature Power call Thunderbolt even in Misty Terrain")
{
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_MISTY_TERRAIN); }
        TURN { MOVE(player, MOVE_NATURE_POWER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_THUNDERBOLT, player);
    }
}

SINGLE_BATTLE_TEST("Stormbreaker blocks sleep including Yawn started before Mega Evolution")
{
    bool32 earlyYawn;
    PARAMETRIZE { earlyYawn = TRUE; }
    PARAMETRIZE { earlyYawn = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DRAMPA) { Item(ITEM_DRAMPANITE); Ability(ABILITY_BERSERK); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (earlyYawn)
            TURN { MOVE(opponent, MOVE_YAWN); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_SPORE); }
    } SCENE {
        if (earlyYawn)
            ANIMATION(ANIM_TYPE_MOVE, MOVE_YAWN, opponent);
        NOT STATUS_ICON(player, sleep: TRUE);
    } THEN {
        EXPECT(!(player->status1 & STATUS1_SLEEP));
    }
}
