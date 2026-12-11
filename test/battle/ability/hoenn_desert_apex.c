#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_switch.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"

static u32 CoreMaskCount(u32 mask)
{
    u32 count = 0;
    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) count += !!(mask & (1u << stat));
    return count;
}

SINGLE_BATTLE_TEST("Desert Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_TORKOAL; ability = ABILITY_FAN_THE_FLAMES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SPOINK; ability = ABILITY_PEARL_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GRUMPIG; ability = ABILITY_PEARL_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SPINDA; ability = ABILITY_DIZZYING_DANCE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_TRAPINCH; ability = ABILITY_SAND_TRAP; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_VIBRAVA; ability = ABILITY_SONIC_SANDRIDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_FLYGON; ability = ABILITY_SONIC_SANDRIDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CACNEA; ability = ABILITY_SANDSTALKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CACTURNE; ability = ABILITY_SANDSTALKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SWABLU; ability = ABILITY_LIVING_CLOUD; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ALTARIA; ability = ABILITY_LIVING_CLOUD; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ALTARIA_MEGA; ability = ABILITY_LIVING_CLOUD; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ZANGOOSE; ability = ABILITY_RIP_AND_TEAR; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SEVIPER; ability = ABILITY_NEUROTOXIC; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

DOUBLE_BATTLE_TEST("Fan the Flames lowers both foes' Accuracy and plays its centered smoke animation once")
{
    GIVEN {
        PLAYER(SPECIES_TORKOAL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_FAN_THE_FLAMES); ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FAN_THE_FLAMES, playerLeft); }
    THEN {
        EXPECT_EQ(opponentLeft->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(playerRight->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Fan the Flames Accuracy drop respects Clear Body and Contrary")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; }
    GIVEN { PLAYER(SPECIES_TORKOAL) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(opponent->statStages[STAT_ACC], DEFAULT_STAT_STAGE + (ability == ABILITY_CONTRARY)); }
}

SINGLE_BATTLE_TEST("Fan the Flames Fire moves grant an omniboost, even into Protect")
{
    enum Move move;
    bool32 protect;
    PARAMETRIZE { move = MOVE_EMBER; protect = FALSE; }
    PARAMETRIZE { move = MOVE_SUNNY_DAY; protect = FALSE; }
    PARAMETRIZE { move = MOVE_EMBER; protect = TRUE; }
    GIVEN {
        PLAYER(SPECIES_TORKOAL) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, move); if (protect) MOVE(opponent, MOVE_PROTECT); } }
    THEN { for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1); }
}

DOUBLE_BATTLE_TEST("Fan the Flames grants one omniboost for a spread Fire move")
{
    GIVEN {
        PLAYER(SPECIES_TORKOAL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_HEAT_WAVE, hit: TRUE); } }
    THEN { for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(playerLeft->statStages[stat], DEFAULT_STAT_STAGE + 1); }
}

static u8 sPearlMasks[4];
extern AiScoreFunc sDynamicAiFunc;
static s32 ObservePearlPairs(u32 attacker, u32 defender, u32 move, s32 score)
{
    if (attacker == B_BATTLER_1 && gBattleResults.battleTurnCounter < 4 && !gAiLogicData->aiPredictionInProgress)
        sPearlMasks[gBattleResults.battleTurnCounter] = gBattleStruct->pearlPowerStats[B_BATTLER_1];
    return score;
}

AI_SINGLE_BATTLE_TEST("Pearl Power rolls on entry and every turn, excluding both previous stats")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        sDynamicAiFunc = ObservePearlPairs;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SPOINK) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} TURN {} TURN {} TURN {} }
    THEN {
        sDynamicAiFunc = NULL;
        for (u32 turn = 0; turn < 4; turn++) {
            EXPECT_EQ(CoreMaskCount(sPearlMasks[turn]), 2);
            if (turn) EXPECT_EQ(sPearlMasks[turn] & sPearlMasks[turn - 1], 0);
        }
        EXPECT_EQ(sPearlMasks[3] & gBattleStruct->pearlPowerStats[B_BATTLER_1], 0);
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
            EXPECT_EQ(opponent->statStages[stat], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Pearl Power doubles exactly its two selected stats without changing stages or HP")
{
    GIVEN { PLAYER(SPECIES_GRUMPIG) { Item(ITEM_APEX_METEORITE); Speed(100); HP(800); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { Speed(50); } }
    WHEN { TURN {} }
    THEN {
        u32 mask = gBattleStruct->pearlPowerStats[B_BATTLER_0];
        EXPECT_EQ(CoreMaskCount(mask), 2);
        EXPECT_EQ(mask & ((1u << STAT_HP) | (1u << STAT_ACC) | (1u << STAT_EVASION)), 0);
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
            EXPECT_EQ(ApplyApexRawStatModifiers(B_BATTLER_0, ABILITY_PEARL_POWER, stat, 100), mask & (1u << stat) ? 200 : 100);
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_PEARL_POWER, HOLD_EFFECT_NONE), mask & (1u << STAT_SPEED) ? 200 : 100);
        EXPECT_EQ(player->hp, 800);
    }
}

SINGLE_BATTLE_TEST("Pearl Power clears its selection on switching out")
{
    GIVEN { PLAYER(SPECIES_SPOINK) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(gBattleStruct->pearlPowerStats[B_BATTLER_0], 0); }
}

DOUBLE_BATTLE_TEST("Dizzying Dance confuses every eligible battler including itself")
{
    GIVEN {
        PLAYER(SPECIES_SPINDA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_OWN_TEMPO); }
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_DIZZYING_DANCE); }
    THEN { EXPECT(playerLeft->volatiles.confusionTimer); EXPECT(playerRight->volatiles.confusionTimer); EXPECT(opponentLeft->volatiles.confusionTimer); EXPECT(!opponentRight->volatiles.confusionTimer); }
}

SINGLE_BATTLE_TEST("Dizzying Dance never naturally snaps out of confusion")
{
    GIVEN {
        PLAYER(SPECIES_SPINDA) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { for (u32 turn = 0; turn < 8; turn++) TURN { MOVE(player, MOVE_CELEBRATE, WITH_RNG(RNG_CONFUSION, FALSE)); } }
    THEN { EXPECT_GE((u32)player->volatiles.confusionTimer, 2); }
}

SINGLE_BATTLE_TEST("Dizzying Dance doubles offensive stats only while confused", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SCRATCH; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
    }
    GIVEN {
        PLAYER(SPECIES_SPINDA) { Item(item); Ability(ABILITY_PRESSURE); Attack(item == ITEM_APEX_METEORITE ? 100 : 200); SpAttack(item == ITEM_APEX_METEORITE ? 100 : 200); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); Defense(100); SpDefense(100); }
    } WHEN { TURN { MOVE(player, move, criticalHit: FALSE, WITH_RNG(RNG_CONFUSION, FALSE)); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, move, player); HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[2].damage); EXPECT_EQ(results[1].damage, results[3].damage); }
}

SINGLE_BATTLE_TEST("Dizzying Dance doubles both defenses while confused", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SCRATCH; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
    }
    GIVEN {
        PLAYER(SPECIES_SPINDA) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); Defense(100); SpDefense(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(100); SpAttack(100); }
    } WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE, WITH_RNG(RNG_CONFUSION, FALSE)); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, move, opponent); HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_MUL_EQ(results[0].damage, Q_4_12(0.5), results[2].damage); EXPECT_MUL_EQ(results[1].damage, Q_4_12(0.5), results[3].damage); }
}

SINGLE_BATTLE_TEST("Dizzying Dance doubles Speed, Accuracy, and Evasion while confused")
{
    GIVEN { PLAYER(SPECIES_SPINDA) { Item(ITEM_APEX_METEORITE); Speed(100); } OPPONENT(SPECIES_WOBBUFFET) { Speed(50); } }
    WHEN { TURN {} }
    THEN {
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_DIZZYING_DANCE, HOLD_EFFECT_NONE), 200);
        struct BattleCalcValues cv = { .battlerAtk = B_BATTLER_0, .battlerDef = B_BATTLER_1, .move = MOVE_SING };
        cv.abilities[B_BATTLER_0] = ABILITY_DIZZYING_DANCE;
        EXPECT_EQ(GetTotalAccuracy(&cv, B_WEATHER_NONE), GetMoveAccuracy(MOVE_SING) * 2);
        cv.battlerAtk = B_BATTLER_1; cv.battlerDef = B_BATTLER_0; cv.move = MOVE_SCRATCH;
        EXPECT_EQ(GetTotalAccuracy(&cv, B_WEATHER_NONE), 50);
        player->volatiles.confusionTimer = 0;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_DIZZYING_DANCE, HOLD_EFFECT_NONE), 100);
        EXPECT_EQ(GetTotalAccuracy(&cv, B_WEATHER_NONE), 100);
    }
}

SINGLE_BATTLE_TEST("Dizzying Dance respects Misty Terrain on entry")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_SPINDA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_MISTY_TERRAIN); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT(!player->volatiles.confusionTimer); EXPECT(!opponent->volatiles.confusionTimer); }
}

DOUBLE_BATTLE_TEST("Sand Trap binds both opponents in Sand Tomb without trapping its ally")
{
    GIVEN {
        PLAYER(SPECIES_TRAPINCH) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_SAND_TRAP); HP_BAR(opponentLeft, damage: 100); HP_BAR(opponentRight, damage: 100); }
    THEN {
        EXPECT_EQ((u32)opponentLeft->volatiles.wrappedMove, MOVE_SAND_TOMB);
        EXPECT_EQ((u32)opponentRight->volatiles.wrappedMove, MOVE_SAND_TOMB);
        EXPECT(!playerRight->volatiles.wrapped);
    }
}

SINGLE_BATTLE_TEST("Sand Trap includes Strong Jaw", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_TRAPINCH) { Item(item); Ability(ABILITY_STRONG_JAW); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_BITE, criticalHit: FALSE); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, player); HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Sand Trap binding ends when its source leaves")
{
    GIVEN { PLAYER(SPECIES_TRAPINCH) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); } }
    WHEN { TURN {} TURN { SWITCH(player, 1); } }
    THEN { EXPECT(!opponent->volatiles.wrapped); EXPECT_EQ(opponent->hp, 700); }
}

SINGLE_BATTLE_TEST("Sonic Sandrider Ground moves hit Flying types with correct secondary-type effectiveness")
{
    enum Species target;
    PARAMETRIZE { target = SPECIES_TORNADUS_INCARNATE; }
    PARAMETRIZE { target = SPECIES_ZAPDOS; }
    PARAMETRIZE { target = SPECIES_TROPIUS; }
    GIVEN {
        PLAYER(SPECIES_FLYGON) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(target) { Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_EARTH_POWER); } }
    SCENE { HP_BAR(opponent); }
    THEN {
        EXPECT(gBattleWeather & B_WEATHER_SANDSTORM);
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .battlerDef = B_BATTLER_1, .move = MOVE_EARTH_POWER, .moveType = TYPE_GROUND };
        ctx.abilities[B_BATTLER_0] = ABILITY_SONIC_SANDRIDER;
        EXPECT_EQ(CalcTypeEffectivenessMultiplier(&ctx), target == SPECIES_ZAPDOS ? UQ_4_12(2.0) : target == SPECIES_TROPIUS ? UQ_4_12(0.5) : UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("Sonic Sandrider bypasses airborne immunity from Levitate, Air Balloon, Magnet Rise, and Telekinesis")
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    PARAMETRIZE { mode = 3; }
    GIVEN {
        PLAYER(SPECIES_VIBRAVA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(mode == 0 ? ABILITY_LEVITATE : ABILITY_PRESSURE); Item(mode == 1 ? ITEM_AIR_BALLOON : ITEM_NONE); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { if (mode == 2) MOVE(opponent, MOVE_MAGNET_RISE); if (mode == 3) MOVE(player, MOVE_TELEKINESIS); }
        TURN { MOVE(player, MOVE_EARTH_POWER); }
    } SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_EARTH_POWER, player); HP_BAR(opponent); }
}

SINGLE_BATTLE_TEST("Sonic Sandrider preserves Earth Eater's Ground immunity")
{
    GIVEN { PLAYER(SPECIES_FLYGON) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_ORTHWORM) { Ability(ABILITY_EARTH_EATER); HP(400); MaxHP(800); } }
    WHEN { TURN { MOVE(player, MOVE_EARTH_POWER); } }
    SCENE { ABILITY_POPUP(opponent, ABILITY_EARTH_EATER); HP_BAR(opponent, damage: -200); }
}

SINGLE_BATTLE_TEST("Sonic Sandrider supplies Levitate and immunity to sandstorm after losing its Ground type")
{
    GIVEN {
        PLAYER(SPECIES_FLYGON) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SANDSTORM); MOVE(opponent, MOVE_EARTH_POWER); }
    } THEN { EXPECT_EQ(player->hp, 800); }
}

SINGLE_BATTLE_TEST("Sonic Sandrider grants Ground STAB after its types are changed", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_FLYGON) { Item(item); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(opponent, MOVE_SOAK); } TURN { MOVE(player, MOVE_EARTH_POWER, criticalHit: FALSE); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_EARTH_POWER, player); HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage); }
}

SINGLE_BATTLE_TEST("Sandstalker heals one eighth in sand instead of taking sandstorm damage")
{
    GIVEN { PLAYER(SPECIES_CACTURNE) { Item(ITEM_APEX_METEORITE); HP(400); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_SANDSTORM); } TURN {} }
    THEN { EXPECT_EQ(player->hp, 600); }
}

SINGLE_BATTLE_TEST("Sandstalker moves first within its bracket in sand without beating priority moves")
{
    GIVEN { PLAYER(SPECIES_CACNEA) { Item(ITEM_APEX_METEORITE); Speed(1); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { Speed(200); HP(4000); MaxHP(4000); } }
    WHEN {
        TURN { MOVE(player, MOVE_SANDSTORM); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_QUICK_ATTACK); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SANDSTORM, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_QUICK_ATTACK, opponent); ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
    }
}

SINGLE_BATTLE_TEST("Living Cloud creates a four-turn rainbow and adds Tailwind to Flying moves")
{
    GIVEN { PLAYER(SPECIES_ALTARIA) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_AERIAL_ACE); } }
    THEN {
        EXPECT(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_RAINBOW);
        EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].rainbowTimer, 3);
        EXPECT(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_TAILWIND);
        EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].tailwindTimer, 3);
    }
}

SINGLE_BATTLE_TEST("Living Cloud's rainbow expires after four turns and Flying status moves also set Tailwind")
{
    GIVEN { PLAYER(SPECIES_SWABLU) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_ROOST); } TURN {} TURN {} TURN {} }
    THEN { EXPECT(!(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_RAINBOW)); EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].tailwindTimer, 0); }
}

SINGLE_BATTLE_TEST("Rip and Tear keeps Sharpness and gains Speed after a slicing attack", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_ZANGOOSE) { Item(item); Ability(ABILITY_SHARPNESS); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_SLASH, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    THEN { EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (item == ITEM_APEX_METEORITE)); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Rip and Tear slicing moves fully bypass protection without contact retaliation")
{
    enum Move protection;
    PARAMETRIZE { protection = MOVE_PROTECT; }
    PARAMETRIZE { protection = MOVE_SPIKY_SHIELD; }
    PARAMETRIZE { protection = MOVE_BANEFUL_BUNKER; }
    GIVEN { PLAYER(SPECIES_ZANGOOSE) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(opponent, protection); MOVE(player, MOVE_SLASH); } }
    SCENE { HP_BAR(opponent); NOT HP_BAR(player); }
    THEN { EXPECT_EQ(player->hp, 800); EXPECT_EQ(player->status1, 0); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Rip and Tear leaves non-slicing moves blocked by Protect")
{
    GIVEN { PLAYER(SPECIES_ZANGOOSE) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_PROTECT); MOVE(player, MOVE_SCRATCH); } }
    SCENE { NOT HP_BAR(opponent); }
    THEN { EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE); }
}

DOUBLE_BATTLE_TEST("Neurotoxic doubles opposing regular and bad poison damage without affecting allies")
{
    GIVEN {
        PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_TOXIC_POISON); HP(800); MaxHP(800); }
    } WHEN { TURN {} TURN {} }
    THEN { EXPECT_EQ(playerRight->hp, 600); EXPECT_EQ(opponentLeft->hp, 400); EXPECT_EQ(opponentRight->hp, 500); }
}

SINGLE_BATTLE_TEST("Neurotoxic poison amplification ends when its holder leaves")
{
    GIVEN { PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(800); MaxHP(800); } }
    WHEN { TURN {} TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(opponent->hp, 500); }
}

SINGLE_BATTLE_TEST("Neurotoxic halves poisoned opponents' Special Attack but not Attack or Mind Crush", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SWIFT; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_SCRATCH; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_MIND_CRUSH; }
    }
    GIVEN {
        PLAYER(SPECIES_SEVIPER) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(4000); MaxHP(4000); Attack(200); SpAttack(item == ITEM_APEX_METEORITE ? 200 : 100); SpDefense(200); }
    } WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[3].damage); EXPECT_EQ(results[1].damage, results[4].damage); EXPECT_EQ(results[2].damage, results[5].damage); }
}

SINGLE_BATTLE_TEST("Neurotoxic respects Magic Guard and Poison Heal")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_MAGIC_GUARD; }
    PARAMETRIZE { ability = ABILITY_POISON_HEAL; }
    GIVEN { PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Status1(STATUS1_POISON); HP(400); MaxHP(800); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(opponent->hp, ability == ABILITY_MAGIC_GUARD ? 400 : 500); }
}

AI_SINGLE_BATTLE_TEST("Sonic Sandrider AI recognizes Ground damage against Flying targets")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_ZAPDOS) { Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_FLYGON) { Item(ITEM_APEX_METEORITE); Moves(MOVE_EARTH_POWER, MOVE_CELEBRATE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_EARTH_POWER); SCORE_GT(opponent, MOVE_EARTH_POWER, MOVE_CELEBRATE); } }
}

AI_SINGLE_BATTLE_TEST("Rip and Tear AI recognizes slicing Protect bypass")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); Moves(MOVE_PROTECT); }
        OPPONENT(SPECIES_ZANGOOSE) { Item(ITEM_APEX_METEORITE); Moves(MOVE_SLASH, MOVE_SCRATCH); }
    } WHEN { TURN { MOVE(player, MOVE_PROTECT); EXPECT_MOVE(opponent, MOVE_SLASH); SCORE_GT(opponent, MOVE_SLASH, MOVE_SCRATCH); } }
    THEN { EXPECT(AI_CanBypassProtect(B_BATTLER_1, B_BATTLER_0, MOVE_SLASH)); }
}

AI_SINGLE_BATTLE_TEST("Neurotoxic AI forecasts halved Special Attack and doubled poison damage")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(4000); MaxHP(4000); Moves(MOVE_SWIFT); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_SWIFT };
        struct SimulatedDamage weakened = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        EXPECT_EQ(GetBattlerSecondaryDamage(B_BATTLER_1), 1000);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        EXPECT_MUL_EQ(normal.median, Q_4_12(0.5), weakened.median);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_NEUROTOXIC;
    }
}

AI_SINGLE_BATTLE_TEST("Sandstalker AI recognizes moving first within its priority bracket")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_CACTURNE) { Item(ITEM_APEX_METEORITE); Speed(1); Moves(MOVE_SCRATCH); }
    } WHEN { TURN { MOVE(player, MOVE_SANDSTORM); } TURN {} }
    THEN { EXPECT(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_SCRATCH, MOVE_SCRATCH, CONSIDER_PRIORITY)); EXPECT(!AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_SCRATCH, MOVE_QUICK_ATTACK, CONSIDER_PRIORITY)); }
}

DOUBLE_BATTLE_TEST("Multiple Neurotoxic holders do not stack their poison multiplier")
{
    GIVEN {
        PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(opponentLeft->hp, 600); }
}

SINGLE_BATTLE_TEST("Pearl Power AI preserves known pairs when another battler is the switch candidate")
{
    GIVEN { PLAYER(SPECIES_SPOINK) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        bool32 oldSwitch = gAiLogicData->switchInCalc;
        enum BattlerId oldCandidate = AI_SetStatBoostSwitchCandidate(B_BATTLER_1);
        gAiLogicData->switchInCalc = TRUE;
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
            EXPECT_EQ(ApplyApexRawStatModifiers(B_BATTLER_0, ABILITY_PEARL_POWER, stat, 100), gBattleStruct->pearlPowerStats[B_BATTLER_0] & (1u << stat) ? 200 : 100);
        AI_SetStatBoostSwitchCandidate(oldCandidate);
        gAiLogicData->switchInCalc = oldSwitch;
    }
}

SINGLE_BATTLE_TEST("Neurotoxic remains a field aura while a delayed attack marks its slot")
{
    GIVEN { PLAYER(SPECIES_SEVIPER) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        gSpecialStatuses[B_BATTLER_0].attackerInParty = TRUE;
        EXPECT(HasOpposingNeurotoxic(B_BATTLER_1, NULL));
        gSpecialStatuses[B_BATTLER_0].attackerInParty = FALSE;
        player->hp = 0;
        EXPECT(!HasOpposingNeurotoxic(B_BATTLER_1, NULL));
    }
}

static bool32 sDesertCandidatesSeen[PARTY_SIZE];
static u32 sDesertCandidateSpeeds[PARTY_SIZE];

static void ObserveDesertCandidate(struct SwitchAiContext *context)
{
    u32 slot = context->partyMonIndex;
    if (slot < 1 || slot > 2)
        return;
    sDesertCandidatesSeen[slot] = TRUE;
    sDesertCandidateSpeeds[slot] = gAiLogicData->speedStats[context->battler];
}

AI_SINGLE_BATTLE_TEST("Pearl Power and Dizzying Dance switch forecasts include Sticky Web before boosted Speed")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_SMART_MON_CHOICES | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_JELLICENT) { Ability(ABILITY_CURSED_BODY); HP(4000); MaxHP(4000); Speed(100); Moves(MOVE_STICKY_WEB, MOVE_SHADOW_SNEAK); }
        OPPONENT(SPECIES_PONYTA) { HP(1); Level(1); Speed(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SPOINK) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); Speed(150); Moves(MOVE_SWIFT); }
        OPPONENT(SPECIES_SPINDA) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); Speed(150); Moves(MOVE_SWIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_STICKY_WEB); }
        memset(sDesertCandidatesSeen, 0, sizeof(sDesertCandidatesSeen));
        gDynamicAiMonChoiceFunc = ObserveDesertCandidate;
        TURN { MOVE(player, MOVE_SHADOW_SNEAK); }
    } THEN {
        gDynamicAiMonChoiceFunc = NULL;
        EXPECT(sDesertCandidatesSeen[1]); EXPECT(sDesertCandidatesSeen[2]);
        EXPECT_EQ(sDesertCandidateSpeeds[1], 140);
        EXPECT_EQ(sDesertCandidateSpeeds[2], 200);
        EXPECT(!gAiLogicData->switchInCalc);
    }
}
