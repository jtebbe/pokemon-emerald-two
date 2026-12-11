#include "global.h"
#include "test/battle.h"
#include "battle_util.h"

SINGLE_BATTLE_TEST("Afterimage Slash repeats slicing moves for 30 percent damage, or full damage after a critical")
{
    bool32 crit;
    s16 first, second;
    PARAMETRIZE { crit = FALSE; }
    PARAMETRIZE { crit = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SCEPTILE) { Item(ITEM_APEX_METEORITE); MovesWithPP({MOVE_SLASH, 5}); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SLASH, criticalHit: crit, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &first);
        HP_BAR(opponent, captureDamage: &second);
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(second, crit ? first : uq4_12_multiply_by_int_half_down(UQ_4_12(0.3), first));
        EXPECT_EQ(player->pp[0], 4);
    }
}

SINGLE_BATTLE_TEST("Afterimage Slash's second strike does not trigger contact punishment")
{
    GIVEN {
        PLAYER(SPECIES_TREECKO) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_ROCKY_HELMET); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SLASH); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(player, damage: 1000 / 6);
        HP_BAR(opponent);
        NOT HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Afterimage Slash preserves native multi-hit counts and ignores nonslicing attacks")
{
    enum Move move;
    u32 hits;
    PARAMETRIZE { move = MOVE_FURY_SWIPES; hits = 5; }
    PARAMETRIZE { move = MOVE_TACHYON_CUTTER; hits = 2; }
    PARAMETRIZE { move = MOVE_SCRATCH; hits = 1; }
    GIVEN {
        PLAYER(SPECIES_GROVYLE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        for (u32 i = 0; i < hits; i++)
            HP_BAR(opponent);
        NOT HP_BAR(opponent);
    }
}

DOUBLE_BATTLE_TEST("Afterimage Slash tracks critical afterimages separately for both spread targets")
{
    s16 first[2], second[2];
    GIVEN {
        PLAYER(SPECIES_SCEPTILE) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_LASER_FOCUS); }
        TURN { MOVE(playerLeft, MOVE_RAZOR_LEAF, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &first[0]);
        HP_BAR(opponentRight, captureDamage: &first[1]);
        HP_BAR(opponentLeft, captureDamage: &second[0]);
        HP_BAR(opponentRight, captureDamage: &second[1]);
    } THEN {
        // Afterimage is applied before STAB, so final rounding can differ by one.
        EXPECT_LE(abs((s32)second[0] - (s32)uq4_12_multiply_by_int_half_down(UQ_4_12(0.3), first[0])), 1);
        EXPECT_EQ(second[1], first[1]);
    }
}

SINGLE_BATTLE_TEST("Claws Ablaze absorbs Fire and gains Flash Fire's boost")
{
    GIVEN {
        PLAYER(SPECIES_TORCHIC) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_EMBER); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_CLAWS_ABLAZE);
        NOT HP_BAR(player);
    } THEN {
        EXPECT(player->volatiles.flashFireBoosted);
    }
}

SINGLE_BATTLE_TEST("Claws Ablaze burns on half of damaging contact attacks")
{
    PASSES_RANDOMLY(1, 2, RNG_CLAWS_ABLAZE);
    GIVEN {
        PLAYER(SPECIES_COMBUSKEN) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_CLAWS_ABLAZE);
        STATUS_ICON(opponent, burn: TRUE);
    }
}

SINGLE_BATTLE_TEST("Claws Ablaze only guarantees critical hits for contact against burned targets")
{
    enum Move move;
    u32 status;
    bool32 crit;
    PARAMETRIZE { move = MOVE_SCRATCH; status = STATUS1_BURN; crit = TRUE; }
    PARAMETRIZE { move = MOVE_SWIFT; status = STATUS1_BURN; crit = FALSE; }
    PARAMETRIZE { move = MOVE_SCRATCH; status = STATUS1_NONE; crit = FALSE; }
    GIVEN {
        PLAYER(SPECIES_BLAZIKEN) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(status); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, move, WITH_RNG(RNG_CRITICAL_HIT, 0)); }
    } SCENE {
        if (crit)
            MESSAGE("A critical hit!");
        else
            NOT MESSAGE("A critical hit!");
    }
}

DOUBLE_BATTLE_TEST("Boulder Breaker removes only its side's Stealth Rock before either entrant takes damage")
{
    ResetStartingStatuses();
    SetStartingStatus(STARTING_STATUS_STEALTH_ROCK_PLAYER);
    SetStartingStatus(STARTING_STATUS_STEALTH_ROCK_OPPONENT);
    SetStartingStatus(STARTING_STATUS_SPIKES_PLAYER_L1);
    GIVEN {
        PLAYER(SPECIES_MUDKIP) { Item(ITEM_APEX_METEORITE); Speed(1); HP(1000); MaxHP(1000); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); HP(1000); MaxHP(1000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(30); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(30); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_STEALTH_ROCK));
        EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_STEALTH_ROCK));
        EXPECT(IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_SPIKES));
        EXPECT_EQ(playerLeft->hp, 875);
        EXPECT_EQ(playerRight->hp, 875);
        EXPECT(playerLeft->volatiles.boulderBreakerBoosted);
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Boulder Breaker doubles Attack after a survived Rock attack and resets on switching")
{
    s16 damage[3];
    GIVEN {
        PLAYER(SPECIES_MARSHTOMP) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(20); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); MOVE(opponent, MOVE_ROCK_THROW); }
        TURN { MOVE(player, MOVE_SCRATCH, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_SCRATCH, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &damage[0]);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_BOULDER_BREAKER);
        HP_BAR(opponent, captureDamage: &damage[1]);
        HP_BAR(opponent, captureDamage: &damage[2]);
    } THEN {
        EXPECT_GT(damage[1], damage[0] * 18 / 10);
        EXPECT_EQ(damage[0], damage[2]);
        EXPECT(!player->volatiles.boulderBreakerBoosted);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

AI_SINGLE_BATTLE_TEST("Afterimage Slash AI recognizes a slicing double hit through Focus Sash")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_FOCUS_SASH); HP(100); MaxHP(100); Defense(100); }
        OPPONENT(SPECIES_SCEPTILE) { Item(ITEM_APEX_METEORITE); Attack(500); Moves(MOVE_SLASH, MOVE_CELEBRATE); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_SLASH); }
    } SCENE {
        MESSAGE("Wobbuffet hung on using its Focus Sash!");
        MESSAGE("Wobbuffet fainted!");
    }
}

SINGLE_BATTLE_TEST("Afterimage Slash forgets the previous move's critical afterimages")
{
    s16 first, second;
    GIVEN {
        PLAYER(SPECIES_SCEPTILE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SLASH, criticalHit: TRUE); }
        TURN { MOVE(player, MOVE_SLASH, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(opponent);
        HP_BAR(opponent, captureDamage: &first);
        HP_BAR(opponent, captureDamage: &second);
    } THEN {
        EXPECT_EQ(second, uq4_12_multiply_by_int_half_down(UQ_4_12(0.3), first));
    }
}

SINGLE_BATTLE_TEST("Claws Ablaze respects noncontact moves, burn immunity, and Shield Dust")
{
    enum Move move;
    enum Ability ability;
    PARAMETRIZE { move = MOVE_SCRATCH; ability = ABILITY_SHIELD_DUST; }
    PARAMETRIZE { move = MOVE_SCRATCH; ability = ABILITY_WATER_VEIL; }
    PARAMETRIZE { move = MOVE_SWIFT; ability = ABILITY_SHADOW_TAG; }
    GIVEN {
        PLAYER(SPECIES_TORCHIC) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, move, WITH_RNG(RNG_CLAWS_ABLAZE, TRUE)); }
    } SCENE {
        NOT STATUS_ICON(opponent, burn: TRUE);
    } THEN {
        EXPECT_EQ(opponent->status1, STATUS1_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("Claws Ablaze AI recognizes its Fire immunity")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_TORCHIC) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_EMBER, MOVE_WATER_GUN); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_WATER_GUN); }
    }
}

AI_SINGLE_BATTLE_TEST("Boulder Breaker switch AI values clearing rocks and the temporary Attack boost")
{
    ResetStartingStatuses();
    SetStartingStatus(STARTING_STATUS_STEALTH_ROCK_OPPONENT);
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_SMART_MON_CHOICES | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); HP(2000); MaxHP(2000); Moves(MOVE_SEISMIC_TOSS); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); HP(100); MaxHP(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SWAMPERT) { Speed(10); Attack(100); Item(ITEM_APEX_METEORITE); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_SWAMPERT) { Speed(10); Attack(100); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); EXPECT_SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT(opponent->volatiles.boulderBreakerBoosted);
        EXPECT(!IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_STEALTH_ROCK));
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}
