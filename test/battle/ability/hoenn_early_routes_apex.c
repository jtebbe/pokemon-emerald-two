#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_ai_switch.h"

SINGLE_BATTLE_TEST("Early-route Hoenn Apex abilities require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 useItem = 0; useItem < 2; useItem++)
    {
        PARAMETRIZE { species = SPECIES_ZIGZAGOON; ability = ABILITY_SLIPSTREAM; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LINOONE; ability = ABILITY_SLIPSTREAM; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ZIGZAGOON_GALAR; ability = ABILITY_RAGEBAITER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LINOONE_GALAR; ability = ABILITY_RAGEBAITER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_OBSTAGOON; ability = ABILITY_RAGEBAITER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WURMPLE; ability = ABILITY_SILK_SPRAYER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SILCOON; ability = ABILITY_SILK_SHIELD; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CASCOON; ability = ABILITY_SILK_SHIELD; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BEAUTIFLY; ability = ABILITY_NECTAR_HOARDER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DUSTOX; ability = ABILITY_TOXIC_DUST; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN {
        PLAYER(species) { Item(item); HP(2000); MaxHP(2000); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_TACKLE); }
    } WHEN { TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_TACKLE); } } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE);
    }
}

SINGLE_BATTLE_TEST("Slipstream starts Tailwind for the current turn only")
{
    GIVEN {
        PLAYER(SPECIES_ZIGZAGOON) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_QUICK_ATTACK); } }
    SCENE {
        ABILITY_POPUP(player, ABILITY_SLIPSTREAM);
        MESSAGE("A tailwind started blowing on your side!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_QUICK_ATTACK, player);
        MESSAGE("Your side's tailwind petered out!");
    } THEN { EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].tailwindTimer, 0); }
}

SINGLE_BATTLE_TEST("Slipstream preserves an existing Tailwind duration")
{
    ResetStartingStatuses();
    SetStartingStatus(STARTING_STATUS_TAILWIND_PLAYER_TEMPORARY);
    GIVEN {
        WITH_CONFIG(B_TAILWIND_TURNS, GEN_9);
        PLAYER(SPECIES_LINOONE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_QUICK_ATTACK); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_SLIPSTREAM); }
    THEN { EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].tailwindTimer, 3); }
}

SINGLE_BATTLE_TEST("Slipstream does not activate on ordinary moves or a flinch")
{
    bool32 flinch;
    PARAMETRIZE { flinch = FALSE; }
    PARAMETRIZE { flinch = TRUE; }
    GIVEN {
        PLAYER(SPECIES_ZIGZAGOON) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, flinch ? MOVE_QUICK_ATTACK : MOVE_TACKLE); if (flinch) MOVE(opponent, MOVE_FAKE_OUT); }
    } SCENE { NOT ABILITY_POPUP(player, ABILITY_SLIPSTREAM); }
}

SINGLE_BATTLE_TEST("Slipstream multiplies evasion by 1.33 during Tailwind")
{
    PASSES_RANDOMLY(75, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_ZIGZAGOON) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TAILWIND); }
        TURN { MOVE(opponent, MOVE_POUND); }
    }
    SCENE { HP_BAR(player); }
}

DOUBLE_BATTLE_TEST("Ragebaiter taunts every battler including itself and Oblivious foes")
{
    GIVEN {
        PLAYER(SPECIES_OBSTAGOON) { Item(ITEM_APEX_METEORITE); Moves(MOVE_GROWL, MOVE_TACKLE); }
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_GROWL, MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_OBLIVIOUS); Moves(MOVE_GROWL, MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_GROWL, MOVE_TACKLE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_GROWL, allowed: FALSE); MOVE(playerLeft, MOVE_TACKLE, target: opponentLeft);
            MOVE(playerRight, MOVE_GROWL, allowed: FALSE); MOVE(playerRight, MOVE_TACKLE, target: opponentLeft);
            MOVE(opponentLeft, MOVE_GROWL, allowed: FALSE); MOVE(opponentLeft, MOVE_TACKLE, target: playerLeft);
            MOVE(opponentRight, MOVE_GROWL, allowed: FALSE); MOVE(opponentRight, MOVE_TACKLE, target: playerLeft);
        }
    }
}

SINGLE_BATTLE_TEST("Ragebaiter's aura ends immediately when its holder switches out")
{
    GIVEN {
        PLAYER(SPECIES_OBSTAGOON) { Item(ITEM_APEX_METEORITE); Moves(MOVE_TACKLE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_INNER_FOCUS); Moves(MOVE_GROWL, MOVE_TACKLE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_GROWL, allowed: FALSE); MOVE(opponent, MOVE_TACKLE); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_TACKLE); }
        TURN { MOVE(opponent, MOVE_GROWL); }
    } THEN { EXPECT(!IsRagebaiterActive()); }
}

DOUBLE_BATTLE_TEST("Silk Sprayer lowers both foes even after a knockout")
{
    bool32 ko;
    PARAMETRIZE { ko = FALSE; }
    PARAMETRIZE { ko = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WURMPLE) { Item(ITEM_APEX_METEORITE); HP(ko ? 1 : 2000); MaxHP(2000); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TACKLE, target: playerLeft); if (ko) SEND_OUT(playerLeft, 2); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_SILK_SPRAYER);
    } THEN {
        EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentLeft->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - 1);
    }
}

DOUBLE_BATTLE_TEST("Silk Sprayer ignores friendly fire")
{
    GIVEN {
        PLAYER(SPECIES_WURMPLE) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerRight, MOVE_TACKLE, target: playerLeft); } }
    SCENE { NOT ABILITY_POPUP(playerLeft, ABILITY_SILK_SPRAYER); }
    THEN { EXPECT_EQ(opponentLeft->statStages[STAT_DEF], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Silk Sprayer respects Substitute and normal stat protection")
{
    enum Ability ability;
    bool32 sub;
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; sub = FALSE; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; sub = FALSE; }
    PARAMETRIZE { ability = ABILITY_SHADOW_TAG; sub = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WURMPLE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Speed(1); }
    } WHEN {
        TURN { if (sub) MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_TACKLE); }
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE + (ability == ABILITY_CONTRARY ? 1 : 0));
    }
}

SINGLE_BATTLE_TEST("Silk Shield combines Fur Coat and Thick Fat", s16 damage)
{
    enum Item item;
    enum Move move;
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_TACKLE; }
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_EMBER; }
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_ICE_BEAM; }
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_POWDER_SNOW; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_TACKLE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_EMBER; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_ICE_BEAM; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_POWDER_SNOW; }
    GIVEN {
        PLAYER(SPECIES_SILCOON) { Item(item); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY {
        for (u32 j = 0; j < 4; j++)
            EXPECT_MUL_EQ(results[j].damage, Q_4_12(0.5), results[j + 4].damage);
    }
}

SINGLE_BATTLE_TEST("Silk Shield prevents critical hits even through Mold Breaker")
{
    GIVEN {
        PLAYER(SPECIES_CASCOON) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, MOVE_FROST_BREATH); } }
    SCENE { NOT MESSAGE("A critical hit!"); }
}

SINGLE_BATTLE_TEST("Nectar Hoarder heals an eighth and raises exactly one core stat")
{
    GIVEN {
        PLAYER(SPECIES_BEAUTIFLY) { Item(ITEM_APEX_METEORITE); HP(400); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} } THEN {
        EXPECT_EQ(player->hp, 500);
        EXPECT_EQ(player->item, ITEM_APEX_METEORITE);
        s32 total = 0;
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            total += player->statStages[stat] - DEFAULT_STAT_STAGE;
        EXPECT_EQ(total, 1);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Nectar Hoarder chooses uniformly among the five core stats")
{
    PASSES_RANDOMLY(1, 5, RNG_NECTAR_HOARDER);
    GIVEN {
        PLAYER(SPECIES_BEAUTIFLY) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} } SCENE {
        ABILITY_POPUP(player, ABILITY_NECTAR_HOARDER);
        MESSAGE("Beautifly's Attack rose!");
    }
}

SINGLE_BATTLE_TEST("Nectar Hoarder still boosts at full HP or through Heal Block")
{
    bool32 block;
    PARAMETRIZE { block = FALSE; }
    PARAMETRIZE { block = TRUE; }
    GIVEN {
        PLAYER(SPECIES_BEAUTIFLY) { Item(ITEM_APEX_METEORITE); HP(block ? 400 : 800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { if (block) MOVE(opponent, MOVE_HEAL_BLOCK); } }
    THEN {
        s32 total = 0;
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            total += player->statStages[stat] - DEFAULT_STAT_STAGE;
        EXPECT_EQ(total, 1);
        EXPECT_EQ(player->hp, block ? 400 : 800);
    }
}

DOUBLE_BATTLE_TEST("Toxic Dust poisons allies and foes while respecting immunities")
{
    GIVEN {
        PLAYER(SPECIES_DUSTOX) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_IMMUNITY); }
    } WHEN { TURN {} } THEN {
        EXPECT_EQ(playerLeft->status1, STATUS1_NONE);
        EXPECT(playerRight->status1 & STATUS1_POISON);
        EXPECT(opponentLeft->status1 & STATUS1_POISON);
        EXPECT_EQ(opponentRight->status1, STATUS1_NONE);
        EXPECT_EQ(GetToxicDustDivisor(), 3);
    }
}

SINGLE_BATTLE_TEST("Toxic Dust counts ordinary and bad poison for fixed damage")
{
    u32 status;
    PARAMETRIZE { status = STATUS1_NONE; }
    PARAMETRIZE { status = STATUS1_POISON; }
    PARAMETRIZE { status = STATUS1_TOXIC_POISON; }
    GIVEN {
        PLAYER(SPECIES_DUSTOX) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_REGISTEEL) { Status1(status); Level(100); }
    } WHEN { TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); } }
    THEN { EXPECT_EQ(player->hp, 2000 - (status ? 50 : 100)); }
}

SINGLE_BATTLE_TEST("Toxic Dust divides normal attack damage by poisoned battlers plus one", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_DUSTOX) { Item(item); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_TOXIC_POISON); }
    } WHEN { TURN { MOVE(opponent, MOVE_SCRATCH); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, max(1, results[0].damage / 2)); }
}

AI_SINGLE_BATTLE_TEST("Ragebaiter AI avoids status moves while the aura is active")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_OBSTAGOON) { Item(ITEM_APEX_METEORITE); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_GROWL, MOVE_TACKLE); }
    } WHEN { TURN { MOVE(player, MOVE_TACKLE); EXPECT_MOVE(opponent, MOVE_TACKLE); } }
}

AI_SINGLE_BATTLE_TEST("Toxic Dust AI forecasts both ordinary and fixed damage exactly once")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_SEISMIC_TOSS; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_DUSTOX) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_TOXIC_POISON); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = move };
        struct SimulatedDamage shielded = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_TOXIC_DUST;
        EXPECT_EQ(shielded.minimum, max(1, normal.minimum / 2));
        EXPECT_EQ(shielded.median, max(1, normal.median / 2));
        EXPECT_EQ(shielded.maximum, max(1, normal.maximum / 2));
    }
}

static bool8 sDustCandidatesSeen[PARTY_SIZE];
static u32 sDustCandidateStatuses[PARTY_SIZE];
static struct SimulatedDamage sDustIncoming[PARTY_SIZE];

static void ObserveDustCandidate(struct SwitchAiContext *context)
{
    enum PartySlot slot = context->partyMonIndex;
    if (gBattlerPartyIndexes[context->battler] != 0 || slot == 0 || slot > 2)
        return;
    sDustCandidatesSeen[slot] = TRUE;
    sDustCandidateStatuses[slot] = gBattleMons[B_BATTLER_0].status1;
    sDustIncoming[slot] = gAiLogicData->simulatedDmg[B_BATTLER_0][context->battler][0];
}

AI_SINGLE_BATTLE_TEST("Toxic Dust switch forecasts poison without leaking into another candidate or the real battle")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_SMART_MON_CHOICES | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); HP(2000); MaxHP(2000); Moves(MOVE_SEISMIC_TOSS); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_DUSTOX) { Item(ITEM_APEX_METEORITE); Speed(2); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_DUSTOX) { Speed(2); Moves(MOVE_SCRATCH); }
    } WHEN {
        memset(sDustCandidatesSeen, 0, sizeof(sDustCandidatesSeen));
        gDynamicAiMonChoiceFunc = ObserveDustCandidate;
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); EXPECT_SEND_OUT(opponent, 1); }
    } THEN {
        gDynamicAiMonChoiceFunc = NULL;
        EXPECT(sDustCandidatesSeen[1]);
        EXPECT(sDustCandidatesSeen[2]);
        EXPECT_EQ(sDustCandidateStatuses[1], STATUS1_NONE);
        EXPECT_EQ(sDustCandidateStatuses[2], STATUS1_NONE);
        EXPECT_EQ(sDustIncoming[1].median, sDustIncoming[2].median / 2);
    }
}

SINGLE_BATTLE_TEST("Ragebaiter's aura ends immediately when its holder faints")
{
    GIVEN {
        PLAYER(SPECIES_OBSTAGOON) { Item(ITEM_APEX_METEORITE); HP(1); Speed(1); Moves(MOVE_TACKLE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); Moves(MOVE_TACKLE, MOVE_GROWL); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); }
        TURN { MOVE(opponent, MOVE_GROWL); }
    } THEN { EXPECT(!IsRagebaiterActive()); }
}

DOUBLE_BATTLE_TEST("Toxic Dust does not count poisoned battlers that have fainted")
{
    GIVEN {
        PLAYER(SPECIES_DUSTOX) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_REGISTEEL);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); } }
    THEN {
        EXPECT_EQ(opponentLeft->hp, 0);
        EXPECT_EQ(GetToxicDustDivisor(), 2);
    }
}
