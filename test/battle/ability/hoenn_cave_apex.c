#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"

SINGLE_BATTLE_TEST("Cave Hoenn Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item = ITEM_NONE;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_NINCADA; ability = ABILITY_CONSTANT_MOLT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_NINJASK; ability = ABILITY_HYPERSONIC_WINGS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHEDINJA; ability = ABILITY_SACRED_GUARD; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WHISMUR; ability = ABILITY_REVERBERATION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LOUDRED; ability = ABILITY_REVERBERATION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_EXPLOUD; ability = ABILITY_REVERBERATION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MAKUHITA; ability = ABILITY_SUMO_STRIKES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_HARIYAMA; ability = ABILITY_SUMO_STRIKES; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_NOSEPASS; ability = ABILITY_SNOT_ROCKS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_PROBOPASS; ability = ABILITY_SNOT_ROCKS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN {
        PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

SINGLE_BATTLE_TEST("Constant Molt replaces weak, lethal, fixed, and OHKO damage with a quarter max HP")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_POUND; }
    PARAMETRIZE { move = MOVE_HYDRO_PUMP; }
    PARAMETRIZE { move = MOVE_DRAGON_RAGE; }
    PARAMETRIZE { move = MOVE_FISSURE; }
    GIVEN {
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); Defense(1); SpDefense(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(1000); SpAttack(1000); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE { HP_BAR(player, damage: 200); }
    THEN { EXPECT_EQ(player->hp, 600); }
}

SINGLE_BATTLE_TEST("Constant Molt applies on each hit and can be knocked out on the fourth hit")
{
    GIVEN {
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_FURY_SWIPES, hit: TRUE, WITH_RNG(RNG_HITS, 5)); SEND_OUT(player, 1); } }
    SCENE {
        HP_BAR(player, damage: 200); HP_BAR(player, damage: 200);
        HP_BAR(player, damage: 200); HP_BAR(player, damage: 200);
        NOT HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Constant Molt preserves immunity, Protect, misses, and Substitute")
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    PARAMETRIZE { mode = 3; }
    GIVEN {
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(10); Speed(100); }
    } WHEN { TURN {
        if (mode == 1) MOVE(player, MOVE_PROTECT);
        if (mode == 3) MOVE(player, MOVE_SUBSTITUTE);
        MOVE(opponent, mode == 0 ? MOVE_THUNDERBOLT : mode == 2 ? MOVE_ROCK_THROW : MOVE_TACKLE, hit: mode != 2);
    } } THEN {
        EXPECT_EQ(player->hp, mode == 3 ? 1500 : 2000);
        if (mode == 3) { EXPECT(player->volatiles.substitute); EXPECT_GT((u32)player->volatiles.substituteHP, 0); }
    }
}

SINGLE_BATTLE_TEST("Constant Molt does not prevent residual poison damage")
{
    GIVEN {
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(player->hp, 700); }
}

SINGLE_BATTLE_TEST("Sacred Guard combines Wonder Guard with immunity to indirect damage")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_EMBER; }
    GIVEN {
        PLAYER(SPECIES_SHEDINJA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE {
        if (move == MOVE_EMBER) HP_BAR(player);
        else ABILITY_POPUP(player, ABILITY_SACRED_GUARD);
        NOT HP_BAR(player);
    }
    THEN {
        EXPECT_EQ(HasWonderGuardAbility(GetBattlerAbility(B_BATTLER_0)), TRUE);
        EXPECT_EQ(HasMagicGuardAbility(GetBattlerAbility(B_BATTLER_0)), TRUE);
    }
}

SINGLE_BATTLE_TEST("Sacred Guard ignores hazards and sand while still allowing status")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_SHEDINJA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); Status1(STATUS1_BURN); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_SANDSTORM); }
    } THEN { EXPECT_EQ(player->hp, 800); EXPECT(player->status1 & STATUS1_BURN); }
}

SINGLE_BATTLE_TEST("Hypersonic Wings blocks contact but respects Long Reach and noncontact attacks")
{
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; move = MOVE_POUND; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; move = MOVE_AERIAL_ACE; }
    PARAMETRIZE { ability = ABILITY_LONG_REACH; move = MOVE_POUND; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; move = MOVE_SWIFT; }
    GIVEN {
        PLAYER(SPECIES_NINJASK) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE {
        if (ability == ABILITY_LONG_REACH || move == MOVE_SWIFT) HP_BAR(player);
        else { ABILITY_POPUP(player, ABILITY_HYPERSONIC_WINGS); NOT HP_BAR(player); }
    }
}

SINGLE_BATTLE_TEST("Reverberation echoes at thirty percent then full damage on consecutive uses")
{
    s16 hits[6];
    GIVEN {
        PLAYER(SPECIES_EXPLOUD) { Item(ITEM_APEX_METEORITE); MovesWithPP({MOVE_HYPER_VOICE, 10}); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &hits[0]); HP_BAR(opponent, captureDamage: &hits[1]);
        HP_BAR(opponent, captureDamage: &hits[2]); HP_BAR(opponent, captureDamage: &hits[3]);
        HP_BAR(opponent, captureDamage: &hits[4]); HP_BAR(opponent, captureDamage: &hits[5]);
    } THEN {
        EXPECT_MUL_EQ(hits[0], Q_4_12(0.3), hits[1]);
        EXPECT_EQ(hits[2], hits[3]); EXPECT_EQ(hits[4], hits[5]);
        EXPECT_EQ(player->pp[0], 7);
    }
}

SINGLE_BATTLE_TEST("Reverberation resets the full echo after another move or switching")
{
    bool32 switching;
    PARAMETRIZE { switching = FALSE; }
    PARAMETRIZE { switching = TRUE; }
    s16 first, echo;
    GIVEN {
        PLAYER(SPECIES_LOUDRED) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
        if (switching) { TURN { SWITCH(player, 1); } TURN { SWITCH(player, 0); } }
        else TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent); HP_BAR(opponent);
        HP_BAR(opponent, captureDamage: &first); HP_BAR(opponent, captureDamage: &echo);
    } THEN { EXPECT_MUL_EQ(first, Q_4_12(0.3), echo); }
}

DOUBLE_BATTLE_TEST("Reverberation echoes both foes without affecting its ally")
{
    s16 first[2], echo[2];
    GIVEN {
        PLAYER(SPECIES_WHISMUR) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(3000); MaxHP(3000); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE {
        HP_BAR(opponentLeft, captureDamage: &first[0]); HP_BAR(opponentRight, captureDamage: &first[1]);
        HP_BAR(opponentLeft, captureDamage: &echo[0]); HP_BAR(opponentRight, captureDamage: &echo[1]);
        NONE_OF { HP_BAR(playerRight); HP_BAR(opponentLeft); HP_BAR(opponentRight); }
    } THEN { EXPECT_MUL_EQ(first[0], Q_4_12(0.3), echo[0]); EXPECT_MUL_EQ(first[1], Q_4_12(0.3), echo[1]); }
}

SINGLE_BATTLE_TEST("Reverberation retains status echoes and unrepeatable sound bans")
{
    GIVEN {
        PLAYER(SPECIES_WHISMUR) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_GROWL); } TURN { MOVE(player, MOVE_SING); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_GROWL, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_GROWL, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_SING, player); NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_SING, player); }
    THEN { EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 2); }
}

SINGLE_BATTLE_TEST("Sumo Strikes boosts dealt damage and reduces received damage", s16 damage)
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    GIVEN {
        PLAYER(SPECIES_MAKUHITA) { Item(mode == 1 ? ITEM_APEX_METEORITE : ITEM_NONE); Ability(ABILITY_PRESSURE); Attack(100); }
        OPPONENT(SPECIES_HARIYAMA) { Item(mode == 2 ? ITEM_APEX_METEORITE : ITEM_NONE); Ability(ABILITY_BATTLE_ARMOR); HP(2000); MaxHP(2000); Defense(100); }
    } WHEN { TURN { MOVE(player, MOVE_POUND, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY {
        EXPECT_EQ(results[1].damage, uq4_12_multiply_by_int_half_down(UQ_4_12(1.3), results[0].damage));
        EXPECT_EQ(results[2].damage, uq4_12_multiply_by_int_half_down(UQ_4_12(0.7), results[0].damage));
    }
}

SINGLE_BATTLE_TEST("Sumo Strikes applies to fixed damage too")
{
    bool32 attacker;
    PARAMETRIZE { attacker = FALSE; }
    PARAMETRIZE { attacker = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MAKUHITA) { Item(attacker ? ITEM_APEX_METEORITE : ITEM_NONE); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_HARIYAMA) { Item(attacker ? ITEM_NONE : ITEM_APEX_METEORITE); Ability(ABILITY_PRESSURE); HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(player, MOVE_DRAGON_RAGE); } }
    SCENE { HP_BAR(opponent, damage: attacker ? 52 : 28); }
}

SINGLE_BATTLE_TEST("Sumo Strikes lowers each move's native priority by one")
{
    enum Move move, other;
    PARAMETRIZE { move = MOVE_POUND; other = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_QUICK_ATTACK; other = MOVE_QUICK_ATTACK; }
    GIVEN {
        PLAYER(SPECIES_MAKUHITA) { Item(ITEM_APEX_METEORITE); Speed(200); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, move); MOVE(opponent, other); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, other, opponent); ANIMATION(ANIM_TYPE_MOVE, move, player); }
}

SINGLE_BATTLE_TEST("Snot Rocks randomly sets one hazard and immediately deals that hazard's damage")
{
    u32 choice;
    PARAMETRIZE { choice = 0; }
    PARAMETRIZE { choice = 1; }
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_SNOT_ROCKS, choice)); } }
    SCENE { ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); HP_BAR(opponent, damage: 100); }
    THEN {
        EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, choice ? HAZARDS_STEALTH_ROCK : HAZARDS_SPIKES));
        EXPECT(!IsHazardOnSide(B_SIDE_OPPONENT, choice ? HAZARDS_SPIKES : HAZARDS_STEALTH_ROCK));
    }
}

SINGLE_BATTLE_TEST("Snot Rocks triggers for every hit and deals only one Spikes layer worth each time")
{
    GIVEN {
        PLAYER(SPECIES_PROBOPASS) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponent, MOVE_TRIPLE_KICK, WITH_RNG(RNG_SNOT_ROCKS, 0)); } }
    SCENE {
        ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); HP_BAR(opponent, damage: 100);
        ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); HP_BAR(opponent, damage: 100);
        ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); HP_BAR(opponent, damage: 100);
    } THEN { EXPECT_EQ((u32)gSideTimers[B_SIDE_OPPONENT].spikesAmount, 3); EXPECT_EQ(opponent->hp, 500); }
}

SINGLE_BATTLE_TEST("Snot Rocks still deals damage when its hazard is already fully stacked")
{
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1600); MaxHP(1600); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRIPLE_KICK, WITH_RNG(RNG_SNOT_ROCKS, 0)); }
        TURN { MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_SNOT_ROCKS, 0)); }
    } THEN { EXPECT_EQ((u32)gSideTimers[B_SIDE_OPPONENT].spikesAmount, 3); EXPECT_EQ(opponent->hp, 800); EXPECT_EQ(gBattleStruct->numHazards[B_SIDE_OPPONENT], 1); }
}

SINGLE_BATTLE_TEST("Snot Rocks also retaliates on a hit that knocks out its holder")
{
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_SNOT_ROCKS, 0)); SEND_OUT(player, 1); } }
    SCENE { ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); HP_BAR(opponent, damage: 100); }
    THEN { EXPECT_EQ(opponent->hp, 700); }
}

DOUBLE_BATTLE_TEST("Snot Rocks damages both opponents and never its ally")
{
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponentLeft, MOVE_TACKLE, target: playerLeft, WITH_RNG(RNG_SNOT_ROCKS, 0)); } }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_SNOT_ROCKS); HP_BAR(opponentLeft, damage: 100); HP_BAR(opponentRight, damage: 100); NOT HP_BAR(playerRight); }
}

SINGLE_BATTLE_TEST("Snot Rocks respects hazard immunity, grounding, and Rock effectiveness")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    u32 choice, damage;
    PARAMETRIZE { species = SPECIES_WOBBUFFET; ability = ABILITY_MAGIC_GUARD; item = ITEM_NONE; choice = 0; damage = 0; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; ability = ABILITY_PRESSURE; item = ITEM_HEAVY_DUTY_BOOTS; choice = 1; damage = 0; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; ability = ABILITY_LEVITATE; item = ITEM_NONE; choice = 0; damage = 0; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; ability = ABILITY_PRESSURE; item = ITEM_NONE; choice = 0; damage = 0; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; ability = ABILITY_PRESSURE; item = ITEM_NONE; choice = 1; damage = 400; }
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(species) { Ability(ability); Item(item); HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_SNOT_ROCKS, choice)); } }
    SCENE { ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); if (damage) HP_BAR(opponent, damage: damage); else NOT HP_BAR(opponent); }
    THEN { EXPECT_EQ(opponent->hp, 800 - damage); }
}

SINGLE_BATTLE_TEST("Snot Rocks does not trigger for status, misses, Protect, or Substitute damage")
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    PARAMETRIZE { mode = 3; }
    GIVEN {
        PLAYER(SPECIES_NOSEPASS) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN {
        if (mode == 2) MOVE(player, MOVE_PROTECT);
        if (mode == 3) MOVE(player, MOVE_SUBSTITUTE);
        MOVE(opponent, mode == 0 ? MOVE_GROWL : mode == 1 ? MOVE_ROCK_THROW : MOVE_TACKLE, hit: mode != 1);
    } } SCENE { NOT ABILITY_POPUP(player, ABILITY_SNOT_ROCKS); }
    THEN { EXPECT_EQ(gBattleStruct->numHazards[B_SIDE_OPPONENT], 0); }
}

AI_SINGLE_BATTLE_TEST("Sacred Guard and Hypersonic Wings AI avoid blocked attacks")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_SHEDINJA; }
    PARAMETRIZE { species = SPECIES_NINJASK; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(species) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_POUND, MOVE_EMBER); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_EMBER); SCORE_LT(opponent, MOVE_POUND, MOVE_EMBER); } }
}

AI_SINGLE_BATTLE_TEST("Constant Molt AI forecasts each hit's quarter HP cost")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_POUND; }
    PARAMETRIZE { move = MOVE_DOUBLE_KICK; }
    PARAMETRIZE { move = MOVE_DRAGON_RAGE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(move); }
    } WHEN { TURN { EXPECT_MOVE(opponent, move); } }
    THEN {
        uq4_12_t effectiveness;
        struct SimulatedDamage forecast = AI_CalcDamageSaveBattlers(move, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(forecast.minimum, move == MOVE_DOUBLE_KICK ? 400 : 200);
        EXPECT_EQ(forecast.maximum, forecast.minimum);
    }
}

AI_SINGLE_BATTLE_TEST("Reverberation AI forecasts a full echo after using the same move")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_EXPLOUD) { Item(ITEM_APEX_METEORITE); Moves(MOVE_HYPER_VOICE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_HYPER_VOICE); } }
    THEN {
        uq4_12_t effectiveness;
        struct SimulatedDamage full = AI_CalcDamageSaveBattlers(MOVE_HYPER_VOICE, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        gBattleStruct->reverberationLastMoves[B_BATTLER_1] = MOVE_NONE;
        struct SimulatedDamage weak = AI_CalcDamageSaveBattlers(MOVE_HYPER_VOICE, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_GT(full.median, weak.median * 3 / 2);
    }
}

AI_SINGLE_BATTLE_TEST("Sumo Strikes AI accounts for damage and reduced priority")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_HARIYAMA) { Item(ITEM_APEX_METEORITE); Speed(200); Moves(MOVE_POUND); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_POUND); } }
    THEN {
        EXPECT(!AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_POUND, MOVE_POUND, CONSIDER_PRIORITY));
        uq4_12_t effectiveness;
        struct SimulatedDamage boosted = AI_CalcDamageSaveBattlers(MOVE_POUND, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamageSaveBattlers(MOVE_POUND, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_GT(boosted.median, normal.median);
    }
}

SINGLE_BATTLE_TEST("Reverberation's move history survives a turn skipped due to sleep")
{
    s16 first, echo;
    GIVEN {
        PLAYER(SPECIES_EXPLOUD) { Item(ITEM_APEX_METEORITE); Speed(1); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); Speed(200); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
        TURN { MOVE(opponent, MOVE_SPORE); MOVE(player, MOVE_HYPER_VOICE); }
        TURN { MOVE(opponent, MOVE_WAKE_UP_SLAP); MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent); HP_BAR(opponent);
        HP_BAR(player);
        HP_BAR(opponent, captureDamage: &first); HP_BAR(opponent, captureDamage: &echo);
    } THEN { EXPECT_EQ(first, echo); }
}

AI_SINGLE_BATTLE_TEST("Constant Molt AI counts ability-generated hits at full quarter HP each")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_PARENTAL_BOND; }
    PARAMETRIZE { ability = ABILITY_GREAT_MINDS; }
    PARAMETRIZE { ability = ABILITY_REVERBERATIONS; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_NINCADA) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        uq4_12_t effectiveness;
        struct SimulatedDamage forecast = AI_CalcDamageSaveBattlers(ability == ABILITY_REVERBERATIONS ? MOVE_SNARL : MOVE_POUND, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(forecast.minimum, ability == ABILITY_GREAT_MINDS ? 2500 : 1000);
        EXPECT_EQ(forecast.maximum, forecast.minimum);
    }
}
