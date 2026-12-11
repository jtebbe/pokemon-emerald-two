#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_main.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_ai_switch.h"

SINGLE_BATTLE_TEST("River and fossil Apex assignments require their Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_LUNATONE; ability = ABILITY_LUNAR_MAGIC; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SOLROCK; ability = ABILITY_SOLAR_PULL; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BARBOACH; ability = ABILITY_PONDSHAKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WHISCASH; ability = ABILITY_PONDSHAKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CORPHISH; ability = ABILITY_CLAW_BASHER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CRAWDAUNT; ability = ABILITY_CLAW_BASHER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BALTOY; ability = ABILITY_ANCIENT_EFFIGY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CLAYDOL; ability = ABILITY_ANCIENT_EFFIGY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LILEEP; ability = ABILITY_IMMOBILE_FEEDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CRADILY; ability = ABILITY_IMMOBILE_FEEDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ANORITH; ability = ABILITY_PRIMAL_PREDATOR; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ARMALDO; ability = ABILITY_PRIMAL_PREDATOR; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_FEEBAS; ability = ABILITY_DREAMS_OF_BEAUTY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MILOTIC; ability = ABILITY_OTHERWORDLY; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_KECLEON; ability = ABILITY_HIGHLY_ADAPTIVE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

SINGLE_BATTLE_TEST("Lunar Magic and Solar Pull set five-turn Gravity on entry")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_LUNATONE; }
    PARAMETRIZE { species = SPECIES_SOLROCK; }
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_GRAVITY, player); MESSAGE("Gravity intensified!"); }
    THEN { EXPECT(gFieldStatuses & STATUS_FIELD_GRAVITY); EXPECT_EQ(gFieldTimers.gravityTimer, 4); }
}

SINGLE_BATTLE_TEST("Lunar and solar auras affect both combatants' Fire and Water damage", s16 damage)
{
    enum Species species;
    enum Move move;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_LUNATONE; move = MOVE_WATER_GUN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LUNATONE; move = MOVE_EMBER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SOLROCK; move = MOVE_WATER_GUN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SOLROCK; move = MOVE_EMBER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY {
        EXPECT_EQ(results[4].damage, results[0].damage * 2);
        EXPECT_EQ(results[5].damage, max(1, results[1].damage / 2));
        EXPECT_EQ(results[6].damage, max(1, results[2].damage / 2));
        EXPECT_EQ(results[7].damage, results[3].damage * 2);
    }
}

DOUBLE_BATTLE_TEST("Lunar and solar auras stack each holder and cancel opposing multipliers", s16 damage)
{
    enum Species species;
    enum Item item;
    PARAMETRIZE { species = SPECIES_LUNATONE; item = ITEM_NONE; }
    PARAMETRIZE { species = SPECIES_LUNATONE; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_SOLROCK; item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_LUNATONE) { Item(item); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(species) { Item(item); Ability(ABILITY_PRESSURE); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_WATER_GUN, target: opponentLeft, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponentLeft, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 4); EXPECT_EQ(results[2].damage, results[0].damage); }
}

SINGLE_BATTLE_TEST("A lunar aura ends when its holder switches out")
{
    GIVEN {
        PLAYER(SPECIES_LUNATONE) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_WATER_GUN, criticalHit: FALSE); } TURN { SWITCH(player, 1); } }
    THEN { struct DamageContext ctx = { .move = MOVE_WATER_GUN, .moveType = TYPE_WATER }; EXPECT_EQ(ApplyApexHitDamageModifiers(&ctx, 100), 100); }
}

SINGLE_BATTLE_TEST("Pondshaker sets both sports with its mixed animation and heals one quarter")
{
    GIVEN { PLAYER(SPECIES_WHISCASH) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    SCENE { ABILITY_POPUP(player, ABILITY_PONDSHAKER); ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_PONDSHAKER, player); HP_BAR(player, hp: 300); }
    THEN {
        EXPECT(gFieldStatuses & STATUS_FIELD_WATERSPORT); EXPECT(gFieldStatuses & STATUS_FIELD_MUDSPORT);
        EXPECT_EQ(gFieldTimers.waterSportTimer, 4); EXPECT_EQ(gFieldTimers.mudSportTimer, 4);
        gFieldStatuses &= ~STATUS_FIELD_WATERSPORT; EXPECT(IsPondshakerSportActive(B_BATTLER_0));
        gFieldStatuses &= ~STATUS_FIELD_MUDSPORT; EXPECT(!IsPondshakerSportActive(B_BATTLER_0));
    }
}

SINGLE_BATTLE_TEST("Pondshaker healing respects Heal Block")
{
    GIVEN { PLAYER(SPECIES_BARBOACH) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_HEAL_BLOCK); } }
    THEN { EXPECT_EQ(player->hp, 100); }
}

SINGLE_BATTLE_TEST("Claw Basher shares Huge Power damage and trades Attack for Speed after attacking", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_CORPHISH) { Item(item); Ability(ABILITY_HUGE_POWER); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_SCRATCH, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE - (item != ITEM_NONE)); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (item != ITEM_NONE)); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Claw Basher changes stages once for a multi-hit move")
{
    GIVEN { PLAYER(SPECIES_CRAWDAUNT) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_DOUBLE_HIT, hit: TRUE); } }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Claw Basher does not change stages for status or charging turns")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_SOLARBEAM; }
    GIVEN { PLAYER(SPECIES_CORPHISH) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, move); } }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Ancient Effigy absorbs Dark and Ghost moves and damages the opponent by one quarter")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_DARK_PULSE; }
    PARAMETRIZE { move = MOVE_SHADOW_BALL; }
    GIVEN { PLAYER(SPECIES_CLAYDOL) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); } }
    WHEN { TURN { MOVE(opponent, move); } }
    SCENE { ABILITY_POPUP(player, ABILITY_ANCIENT_EFFIGY); NOT HP_BAR(player); HP_BAR(opponent, damage: 200); }
    THEN { EXPECT_EQ(player->hp, 800); EXPECT_EQ(opponent->hp, 600); }
}

DOUBLE_BATTLE_TEST("Ancient Effigy retaliation hits both opponents, respecting indirect-damage immunity")
{
    GIVEN {
        PLAYER(SPECIES_BALTOY) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_GUARD); HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponentLeft, MOVE_SHADOW_BALL, target: playerLeft); } }
    THEN { EXPECT_EQ(playerRight->hp, 800); EXPECT_EQ(opponentLeft->hp, 600); EXPECT_EQ(opponentRight->hp, 800); }
}

SINGLE_BATTLE_TEST("Immobile Feeder doubles draining damage and doubles healing from that damage", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_CRADILY) { Item(item); Ability(ABILITY_PRESSURE); HP(1); MaxHP(4000); SpAttack(item == ITEM_NONE ? 200 : 100); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_GIGA_DRAIN, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); HP_BAR(player); }
    THEN { EXPECT_EQ(player->hp, 1 + ((results[i].damage + 1) * 50 / 100) * (item == ITEM_APEX_METEORITE ? 2 : 1)); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Immobile Feeder blocks Roar and damaging phasing")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ROAR; }
    PARAMETRIZE { move = MOVE_DRAGON_TAIL; }
    GIVEN { PLAYER(SPECIES_LILEEP) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, move, hit: TRUE); } }
    THEN { EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 0); }
}

DOUBLE_BATTLE_TEST("Immobile Feeder ignores Follow Me redirection")
{
    GIVEN {
        PLAYER(SPECIES_CRADILY) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_FOLLOW_ME); MOVE(playerLeft, MOVE_GIGA_DRAIN, target: opponentRight); } }
    SCENE { NOT HP_BAR(opponentLeft); HP_BAR(opponentRight); }
}

SINGLE_BATTLE_TEST("Immobile Feeder cannot be flinched")
{
    GIVEN { PLAYER(SPECIES_CRADILY) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); Speed(1); } OPPONENT(SPECIES_WOBBUFFET) { Speed(200); HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(opponent, MOVE_FAKE_OUT); MOVE(player, MOVE_GIGA_DRAIN); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_GIGA_DRAIN, player); }
}

SINGLE_BATTLE_TEST("Primal Predator boosts slicing damage like Sharpness", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_ARMALDO) { Item(item); Ability(ABILITY_SHARPNESS); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_SLASH, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Primal Predator prevents critical hits and doubles Speed in rain")
{
    GIVEN { PLAYER(SPECIES_ANORITH) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); Speed(100); } OPPONENT(SPECIES_WOBBUFFET) { Speed(200); } }
    WHEN { TURN { MOVE(opponent, MOVE_RAIN_DANCE); } TURN { MOVE(opponent, MOVE_WICKED_BLOW); } }
    SCENE { NONE_OF { MESSAGE("A critical hit!"); } }
    THEN { EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_PRIMAL_PREDATOR, HOLD_EFFECT_APEX_METEORITE), 200); }
}

SINGLE_BATTLE_TEST("Dreams of Beauty grants an omniboost at each sleeping turn end")
{
    GIVEN { PLAYER(SPECIES_FEEBAS) { Item(ITEM_APEX_METEORITE); Status1(STATUS1_SLEEP_TURN(3)); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN {} }
    THEN { for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 2); }
}

SINGLE_BATTLE_TEST("Dreams of Beauty halves calculated accuracy only while asleep")
{
    GIVEN { PLAYER(SPECIES_FEEBAS) { Item(ITEM_APEX_METEORITE); Status1(STATUS1_SLEEP_TURN(3)); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        struct BattleCalcValues cv = { .battlerAtk = B_BATTLER_1, .battlerDef = B_BATTLER_0, .move = MOVE_TACKLE };
        cv.abilities[B_BATTLER_0] = ABILITY_DREAMS_OF_BEAUTY;
        cv.abilities[B_BATTLER_1] = ABILITY_SHADOW_TAG;
        EXPECT_EQ(GetTotalAccuracy(&cv, B_WEATHER_NONE), 50);
        player->status1 = 0;
        EXPECT_EQ(GetTotalAccuracy(&cv, B_WEATHER_NONE), 100);
    }
}

SINGLE_BATTLE_TEST("Dreams of Beauty keeps guaranteed-hit moves guaranteed")
{
    GIVEN { PLAYER(SPECIES_FEEBAS) { Item(ITEM_APEX_METEORITE); Status1(STATUS1_SLEEP_TURN(3)); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_SWIFT); } }
    SCENE { HP_BAR(player); }
}

DOUBLE_BATTLE_TEST("Otherwordly infatuates both opponents on entry without gender restrictions")
{
    GIVEN { PLAYER(SPECIES_MILOTIC) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_STARMIE); OPPONENT(SPECIES_MAGNEZONE); }
    WHEN { TURN {} }
    THEN { EXPECT(opponentLeft->volatiles.infatuation); EXPECT(opponentRight->volatiles.infatuation); EXPECT(!playerRight->volatiles.infatuation); }
}

SINGLE_BATTLE_TEST("Otherwordly retains Competitive")
{
    GIVEN { PLAYER(SPECIES_MILOTIC) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_GROWL, WITH_RNG(RNG_INFATUATION, FALSE)); } }
    THEN { EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 2); }
}

SINGLE_BATTLE_TEST("Otherwordly empowers attacks against infatuated targets", s16 damage)
{
    enum Item item;
    enum Move move;
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_SURF; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_WATER_PULSE; }
    GIVEN { PLAYER(SPECIES_MILOTIC) { Item(item); Ability(ABILITY_PRESSURE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, move, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Highly Adaptive changes to one resistant or immune type before damage")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_FLAMETHROWER; }
    PARAMETRIZE { move = MOVE_THUNDERBOLT; }
    PARAMETRIZE { move = MOVE_SCRATCH; }
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, move, criticalHit: FALSE); } }
    THEN {
        EXPECT_EQ(player->types[0], player->types[1]); EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_LT(GetTypeModifier(GetMoveType(move), player->types[0]), UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("Highly Adaptive's offensive Protean can activate every turn")
{
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN); } TURN { MOVE(player, MOVE_EMBER); } }
    SCENE { ABILITY_POPUP(player, ABILITY_HIGHLY_ADAPTIVE); ABILITY_POPUP(player, ABILITY_HIGHLY_ADAPTIVE); }
    THEN { EXPECT_EQ(player->types[0], TYPE_FIRE); EXPECT_EQ(player->types[1], TYPE_FIRE); EXPECT(!player->volatiles.usedProteanLibero); }
}

SINGLE_BATTLE_TEST("Highly Adaptive does not activate defensively through Protect or on misses")
{
    bool32 protect;
    PARAMETRIZE { protect = TRUE; }
    PARAMETRIZE { protect = FALSE; }
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { if (protect) MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_FIRE_BLAST, hit: protect); } }
    THEN { EXPECT_EQ(player->types[0], TYPE_NORMAL); EXPECT_EQ(player->types[1], TYPE_NORMAL); }
}

SINGLE_BATTLE_TEST("Highly Adaptive falls back to all least-effective types if no type can resist")
{
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_DELCATTY) { Item(ITEM_APEX_METEORITE); } }
    WHEN { TURN { MOVE(opponent, MOVE_SWIFT); } }
    THEN {
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_1, .battlerDef = B_BATTLER_0, .move = MOVE_SWIFT, .moveType = TYPE_NORMAL };
        ctx.abilities[B_BATTLER_0] = ABILITY_HIGHLY_ADAPTIVE;
        ctx.abilities[B_BATTLER_1] = ABILITY_LAP_OF_LUXURY;
        u32 mask = GetHighlyAdaptiveTypeMask(&ctx);
        EXPECT(mask & (1u << TYPE_GHOST)); EXPECT(mask & (1u << TYPE_NORMAL));
        EXPECT_EQ(player->types[0], player->types[1]); EXPECT_LT(player->hp, 4000);
    }
}

AI_SINGLE_BATTLE_TEST("Highly Adaptive AI averages possible defensive types without changing the real type")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        enum Type type = player->types[0];
        struct AiCalcValues calc = { .move = MOVE_WATER_GUN };
        struct SimulatedDamage damage = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        EXPECT_GT(damage.median, 0); EXPECT_EQ(calc.typeEffectiveness, UQ_4_12(0.5)); EXPECT_EQ(player->types[0], type);
        calc.move = MOVE_SCRATCH;
        damage = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        EXPECT_EQ(damage.minimum, 0); EXPECT_GT(damage.maximum, 0); EXPECT_EQ(player->types[0], type);
    }
}

AI_SINGLE_BATTLE_TEST("Immobile Feeder AI recognizes its redirection immunity")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_CRADILY) { Item(ITEM_APEX_METEORITE); Moves(MOVE_GIGA_DRAIN); } }
    WHEN { TURN {} }
    THEN { EXPECT(IsMoveRedirectionPrevented(B_BATTLER_1, MOVE_GIGA_DRAIN, ABILITY_IMMOBILE_FEEDER)); }
}

SINGLE_BATTLE_TEST("Lunar and solar entry abilities do not refresh existing Gravity")
{
    GIVEN { PLAYER(SPECIES_LUNATONE) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_SOLROCK) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN { SWITCH(player, 1); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_GRAVITY, player); NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_GRAVITY, player); }
    THEN { EXPECT_EQ(gFieldTimers.gravityTimer, 3); }
}

SINGLE_BATTLE_TEST("Pondshaker sets a missing sport without refreshing the other")
{
    GIVEN { PLAYER(SPECIES_WOBBUFFET); PLAYER(SPECIES_BARBOACH) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_WATER_SPORT); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(gFieldTimers.waterSportTimer, 3); EXPECT_EQ(gFieldTimers.mudSportTimer, 4); }
}

SINGLE_BATTLE_TEST("Claw Basher still changes stages after attacking into Protect")
{
    GIVEN { PLAYER(SPECIES_CORPHISH) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_PROTECT); } }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Ancient Effigy retaliation can knock out an opponent and resume battle")
{
    GIVEN { PLAYER(SPECIES_BALTOY) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_SHADOW_BALL); SEND_OUT(opponent, 1); } TURN {} }
    SCENE { HP_BAR(opponent, hp: 0); }
    THEN { EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_1], 1); EXPECT_GT(opponent->hp, 0); }
}

SINGLE_BATTLE_TEST("Immobile Feeder cannot be forced out by Red Card")
{
    GIVEN { PLAYER(SPECIES_LILEEP) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_RED_CARD); HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_SCRATCH); } }
    THEN { EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 0); }
}

SINGLE_BATTLE_TEST("Otherwordly attacks bypass accuracy and evasion against infatuated opponents")
{
    GIVEN { PLAYER(SPECIES_MILOTIC) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_ZAP_CANNON); } }
    SCENE { HP_BAR(opponent); }
    THEN { EXPECT(opponent->status1 & STATUS1_PARALYSIS); }
}

SINGLE_BATTLE_TEST("Otherwordly entry charm respects Oblivious and Mental Herb")
{
    enum Ability ability;
    enum Item item;
    PARAMETRIZE { ability = ABILITY_OBLIVIOUS; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; item = ITEM_MENTAL_HERB; }
    GIVEN { PLAYER(SPECIES_MILOTIC) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); } }
    WHEN { TURN {} }
    THEN { EXPECT(!opponent->volatiles.infatuation); }
}

DOUBLE_BATTLE_TEST("Highly Adaptive preserves the other targets of a spread move")
{
    GIVEN {
        PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(opponentLeft, MOVE_BOOMBURST); } }
    THEN { EXPECT_LT(playerRight->hp, 4000); EXPECT_LT(opponentRight->hp, 4000); EXPECT_LT(GetTypeModifier(TYPE_NORMAL, playerLeft->types[0]), UQ_4_12(1.0)); }
}

SINGLE_BATTLE_TEST("Highly Adaptive accounts for both types of Soultorch Swing")
{
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_SOULTORCH_SWING); } }
    THEN {
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_1, .battlerDef = B_BATTLER_0, .move = MOVE_SOULTORCH_SWING, .moveType = TYPE_FIRE };
        ctx.abilities[B_BATTLER_0] = ABILITY_HIGHLY_ADAPTIVE;
        EXPECT_LT(CalcTypeEffectivenessMultiplier(&ctx), UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("Highly Adaptive does not change its own type when Substitute takes the attack")
{
    GIVEN { PLAYER(SPECIES_KECLEON) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_SUBSTITUTE); } TURN { MOVE(opponent, MOVE_WATER_GUN); } }
    THEN { EXPECT_EQ(player->types[0], TYPE_NORMAL); EXPECT_EQ(player->types[1], TYPE_NORMAL); }
}

AI_DOUBLE_BATTLE_TEST("Lunar Magic AI forecasts its field aura between other battlers")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_LUNATONE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_WATER_GUN };
        struct SimulatedDamage doubled = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_2] = ABILITY_NONE;
        struct SimulatedDamage regular = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_2] = ABILITY_LUNAR_MAGIC;
        EXPECT_EQ(doubled.median, regular.median * 2);
    }
}

AI_SINGLE_BATTLE_TEST("Otherwordly AI recognizes perfect accuracy against its infatuated target")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } OPPONENT(SPECIES_MILOTIC) { Item(ITEM_APEX_METEORITE); Moves(MOVE_ZAP_CANNON); } }
    WHEN { TURN { EXPECT_MOVE(opponent, MOVE_ZAP_CANNON); } }
    THEN { EXPECT_EQ(gAiLogicData->moveAccuracy[B_BATTLER_1][B_BATTLER_0][0], 101); }
}
