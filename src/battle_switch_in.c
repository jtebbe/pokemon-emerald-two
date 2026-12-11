#include "global.h"
#include "battle.h"
#include "battle_hold_effects.h"
#include "battle_stat_change.h"
#include "battle_util.h"
#include "battle_scripts.h"
#include "battle_switch_in.h"
#include "battle_controllers.h"
#include "battle_ai_record.h"
#include "battle_main.h"
#include "malloc.h"
#include "config_changes.h"
#include "constants/battle.h"
#include "constants/moves.h"

static bool32 FirstEventBlockEvents(struct BattleCalcValues *calcValues);
static bool32 TryHazardsOnSwitchIn(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum Hazards hazardType);
static bool32 SecondEventBlockEvents(struct BattleCalcValues *calcValues);

// An entry attack interrupts the send-out/pivot script, not a selected action.
// Keep its control state on the heap only while that extra move is running.
struct SwitchInAbilityMoveState
{
    void (*callback)(void);
    const u8 *script;
    struct EventStates events;
    struct BattleScripting scripting;
    struct BattleScriptsStack scriptStack;
    struct SpecialStatus statuses[MAX_BATTLERS_COUNT];
    enum PartySlot partySlots[MAX_BATTLERS_COUNT];
    enum BattlerId speedOrder[MAX_BATTLERS_COUNT];
    enum BattlerId rawSpeedOrder[MAX_BATTLERS_COUNT];
    u16 moveTargets[MAX_BATTLERS_COUNT];
    u32 moveResults[MAX_BATTLERS_COUNT];
    u32 moveDamage[MAX_BATTLERS_COUNT];
    s32 hpUpdates[MAX_BATTLERS_COUNT];
    enum BattlerId attacker, target, effectBattler, abilityBattler, faintedBattler;
    enum Move move, chosenMove, calledMove;
    enum Type moveType;
    u32 hitMarker;
    u8 action, actionNumber, moveSlot, multiHitCounter;
    u8 switchCounter, switchMask, actionSwitchMask, hazardsCounter;
    bool8 battlersSorted;
};

static void FinishSwitchInAbilityMove(void)
{
    // Resolve replacements here. Setting this while launching the move would
    // make RunTurnActionsFunctions advance to end-of-turn before Blizzard runs.
    gCurrentTurnActionNumber = gBattlersCount;
    if (gBattleControllerExecFlags != 0 || HandleFaintedMonActions())
        return;

    struct SwitchInAbilityMoveState *state = gBattleStruct->switchInAbilityMove;
    gBattleMainFunc = state->callback;
    gBattlescriptCurrInstr = state->script;
    gBattleStruct->eventState = state->events;
    gBattleScripting = state->scripting;
    *gBattleResources->battleScriptsStack = state->scriptStack;
    gBattleStruct->switchInBattlerCounter = state->switchCounter;
    gBattleStruct->actionSwitchInMask = state->actionSwitchMask;
    gBattleStruct->hazardsCounter = state->hazardsCounter;
    gBattleStruct->battlersSorted = state->battlersSorted;
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (gBattlerPartyIndexes[battler] == state->partySlots[battler])
        {
            gSpecialStatuses[battler] = state->statuses[battler];
            gBattleStruct->battlerState[battler].switchIn = (state->switchMask >> battler) & 1;
        }
    }
    memcpy(gBattlersBySpeed, state->speedOrder, sizeof(state->speedOrder));
    memcpy(gBattlersByRawSpeed, state->rawSpeedOrder, sizeof(state->rawSpeedOrder));
    memcpy(gBattleStruct->moveTarget, state->moveTargets, sizeof(state->moveTargets));
    memcpy(gBattleStruct->moveResultFlags, state->moveResults, sizeof(state->moveResults));
    memcpy(gBattleStruct->moveDamage, state->moveDamage, sizeof(state->moveDamage));
    memcpy(gBattleStruct->passiveHpUpdate, state->hpUpdates, sizeof(state->hpUpdates));
    gBattlerAttacker = state->attacker;
    gBattlerTarget = state->target;
    gEffectBattler = state->effectBattler;
    gBattlerAbility = state->abilityBattler;
    gBattlerFainted = state->faintedBattler;
    gCurrentMove = state->move;
    gChosenMove = state->chosenMove;
    gCalledMove = state->calledMove;
    gBattleStruct->dynamicMoveType = state->moveType;
    gCurrentActionFuncId = state->action;
    gCurrentTurnActionNumber = state->actionNumber;
    gCurrMovePos = state->moveSlot;
    gMultiHitCounter = state->multiHitCounter;
    u32 faintedMask = 0;
    for (enum BattlerId battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
        faintedMask |= HITMARKER_FAINTED(battler);
    gHitMarker = (state->hitMarker & ~faintedMask) | (gHitMarker & faintedMask);
    gBattleStruct->switchInAbilityMove = NULL;
    Free(state);
}

static bool32 TrySwitchInAbilityMove(void)
{
    if (!gBattleStruct->pendingSwitchInAbilityMoves || gBattleStruct->endTurnAbilityMoveActive
     || gBattleStruct->switchInAbilityMove != NULL)
        return FALSE;

    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (!(gBattleStruct->pendingSwitchInAbilityMoves & (1u << battler)))
            continue;
        gBattleStruct->pendingSwitchInAbilityMoves &= ~(1u << battler);
        if (!IsBattlerPresent(battler) || GetBattlerAbility(battler) != ABILITY_WINTERS_CARESS
         || (!IsBattlerPresent(GetBattlerLeftFoe(battler))
          && !(IsDoubleBattle() && IsBattlerPresent(GetBattlerRightFoe(battler)))))
            continue;

        struct SwitchInAbilityMoveState *state = AllocZeroed(sizeof(*state));
        state->callback = gBattleMainFunc;
        state->script = gBattlescriptCurrInstr;
        state->events = gBattleStruct->eventState;
        state->scripting = gBattleScripting;
        state->scriptStack = *gBattleResources->battleScriptsStack;
        memcpy(state->statuses, gSpecialStatuses, sizeof(state->statuses));
        memcpy(state->partySlots, gBattlerPartyIndexes, sizeof(state->partySlots));
        memcpy(state->speedOrder, gBattlersBySpeed, sizeof(state->speedOrder));
        memcpy(state->rawSpeedOrder, gBattlersByRawSpeed, sizeof(state->rawSpeedOrder));
        memcpy(state->moveTargets, gBattleStruct->moveTarget, sizeof(state->moveTargets));
        memcpy(state->moveResults, gBattleStruct->moveResultFlags, sizeof(state->moveResults));
        memcpy(state->moveDamage, gBattleStruct->moveDamage, sizeof(state->moveDamage));
        memcpy(state->hpUpdates, gBattleStruct->passiveHpUpdate, sizeof(state->hpUpdates));
        state->attacker = gBattlerAttacker;
        state->target = gBattlerTarget;
        state->effectBattler = gEffectBattler;
        state->abilityBattler = gBattlerAbility;
        state->faintedBattler = gBattlerFainted;
        state->move = gCurrentMove;
        state->chosenMove = gChosenMove;
        state->calledMove = gCalledMove;
        state->moveType = gBattleStruct->dynamicMoveType;
        state->hitMarker = gHitMarker;
        state->action = gCurrentActionFuncId;
        state->actionNumber = gCurrentTurnActionNumber;
        state->moveSlot = gCurrMovePos;
        state->multiHitCounter = gMultiHitCounter;
        state->switchCounter = gBattleStruct->switchInBattlerCounter;
        state->actionSwitchMask = gBattleStruct->actionSwitchInMask;
        state->hazardsCounter = gBattleStruct->hazardsCounter;
        state->battlersSorted = gBattleStruct->battlersSorted;
        for (enum BattlerId other = 0; other < gBattlersCount; other++)
        {
            if (gBattleStruct->battlerState[other].switchIn)
                state->switchMask |= 1u << other;
            gBattleStruct->battlerState[other].switchIn = FALSE;
        }
        gBattleStruct->switchInAbilityMove = state;
        gBattleStruct->eventState = (struct EventStates) { .switchIn = SWITCH_IN_EVENTS_COUNT };
        gBattleScripting = (struct BattleScripting) {
            .battleStyle = state->scripting.battleStyle,
            .windowsType = state->scripting.windowsType,
            .specialTrainerBattleType = state->scripting.specialTrainerBattleType,
            .multiplayerId = state->scripting.multiplayerId,
            .expOnCatch = state->scripting.expOnCatch,
        };
        gBattleMainFunc = FinishSwitchInAbilityMove;
        StartAbilityCalledMove(battler, ABILITY_WINTERS_CARESS, MOVE_BLIZZARD, MOVESLOT_0);
        gSpecialStatuses[battler].postActionAbilityMove = TRUE;
        return TRUE;
    }
    return FALSE;
}

bool32 DoSwitchInEvents(void)
{
    if (TrySwitchInAbilityMove())
        return TRUE;

    enum BattlerId battler;

    struct BattleCalcValues calcValues = {0};
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlive(battler))
            continue;
        calcValues.abilities[battler] = GetBattlerAbility(battler);
        calcValues.holdEffects[battler] = GetBattlerHoldEffect(battler);
    }

    switch (gBattleStruct->eventState.switchIn)
    {
    case SWITCH_IN_EVENTS_ORDER_BY_SPEED:
        for (enum BattlerId i = 0; i < gBattlersCount; i++)
            gBattlersBySpeed[i] = i;
        SortBattlersBySpeed(gBattlersBySpeed, FALSE);
        SortBattlersByRawSpeed(gBattlersByRawSpeed);
        gBattleStruct->battlersSorted = TRUE;
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.battlerSwitchIn = 0;
        gBattleStruct->eventState.switchIn++;
        // fallthrough
    case SWITCH_IN_EVENTS_APEX_METEORITE:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            if (!IsBattlerAlive(battler) || !gBattleStruct->battlerState[battler].switchIn || !HasApexAbility(battler))
                continue;

            RecordItemEffectBattle(battler, HOLD_EFFECT_APEX_METEORITE);
            RecordAbilityBattle(battler, GetBattlerApexAbility(battler));
            struct AiPartyMon *aiMon = &gAiPartyData->mons[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
            aiMon->item = gBattleMons[battler].item;
            aiMon->holdEffect = HOLD_EFFECT_APEX_METEORITE;
            aiMon->ability = GetBattlerApexAbility(battler);
            if (!GetBattlerPartyState(battler)->apexRevealed)
            {
                GetBattlerPartyState(battler)->apexRevealed = TRUE;
                gBattleScripting.battler = battler;
                gLastUsedItem = gBattleMons[battler].item;
                BattleScriptCall(BattleScript_ApexMeteoriteRevealed);
                return TRUE;
            }
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        // fallthrough
    case SWITCH_IN_EVENTS_MULTIVOLVE:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            if (calcValues.abilities[battler] != ABILITY_MULTIVOLVE
             || !gBattleStruct->battlerState[battler].switchIn
             || gBattleMons[battler].species != SPECIES_EEVEE)
                continue;

            gBattleMons[battler].ability = ABILITY_MULTIVOLVE;
            gBattleScripting.battler = gBattlerAbility = battler;
            BattleScriptCall(BattleScript_MultivolveActivates);
            return TRUE;
        }
        // Resolve the incoming abilities and hazards using the new Speed stats.
        for (battler = 0; battler < gBattlersCount; battler++)
        {
            if (gBattleStruct->battlerState[battler].switchIn && gBattleMons[battler].volatiles.multivolved)
            {
                SortBattlersBySpeed(gBattlersBySpeed, FALSE);
                SortBattlersByRawSpeed(gBattlersByRawSpeed);
                break;
            }
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_TERA_SHIFT:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersByRawSpeed[gBattleStruct->switchInBattlerCounter++];
            if (AbilityBattleEffects(ABILITYEFFECT_TERA_SHIFT, battler, calcValues.abilities[battler], 0, gBattleStruct->battlerState[battler].switchIn))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_NEUTRALIZING_GAS:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            if (AbilityBattleEffects(ABILITYEFFECT_NEUTRALIZINGGAS, battler, calcValues.abilities[battler], 0, gBattleStruct->battlerState[battler].switchIn))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_UNNERVE:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            if (AbilityBattleEffects(ABILITYEFFECT_UNNERVE, battler, calcValues.abilities[battler], 0, gBattleStruct->battlerState[battler].switchIn))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_HAZARD_CLEARING:
        // Clear the side before hazards can affect any Pokémon entering together.
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            enum BattleSide side = GetBattlerSide(battler);
            if (calcValues.abilities[battler] == ABILITY_GEM_GREMLIN && TryGemGremlin(battler))
                return TRUE;
            if (calcValues.abilities[battler] == ABILITY_BOULDER_BREAKER
             && IsBattlerAlive(battler) && gBattleStruct->battlerState[battler].switchIn
             && IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
            {
                RemoveHazardFromField(side, HAZARDS_STEALTH_ROCK);
                gBattleMons[battler].volatiles.boulderBreakerBoosted = TRUE;
                gBattleScripting.battler = gBattlerAbility = battler;
                gLastUsedAbility = ABILITY_BOULDER_BREAKER;
                RecordAbilityBattle(battler, gLastUsedAbility);
                BattleScriptCall(BattleScript_BoulderBreakerClearsRocks);
                return TRUE;
            }
            if (calcValues.abilities[battler] != ABILITY_ROCKY_CARAPACE
             || !gBattleStruct->battlerState[battler].switchIn
             || !AreAnyHazardsOnSide(side))
                continue;

            for (enum Hazards hazard = HAZARDS_NONE + 1; hazard < HAZARDS_MAX_COUNT; hazard++)
                RemoveHazardFromField(side, hazard);

            gBattleScripting.battler = gBattlerAbility = battler;
            gLastUsedAbility = ABILITY_ROCKY_CARAPACE;
            RecordAbilityBattle(battler, gLastUsedAbility);
            BattleScriptCall(BattleScript_RockyCarapaceClearsHazards);
            return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_MAGMA:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            enum BattlerId target = gBattleStruct->switchInBattlerCounter++;
            if (!IsBattlerAlive(target))
                continue;
            for (enum BattlerId source = 0; source < gBattlersCount; source++)
            {
                if (source == target || !IsBattlerAlive(source) || GetBattlerAbility(source) != ABILITY_MAGMA_18000F
                 || (!gBattleStruct->battlerState[source].switchIn && !gBattleStruct->battlerState[target].switchIn)
                 || !CanBeBurned(source, target, GetBattlerAbility(target)))
                    continue;
                gEffectBattler = target;
                gBattleScripting.battler = gBattlerAbility = source;
                gLastUsedAbility = ABILITY_MAGMA_18000F;
                gBattleScripting.moveEffect = MOVE_EFFECT_BURN;
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                return TRUE;
            }
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_FIRST_BLOCK:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter];

            if (!IsBattlerAlive(battler) && gBattleStruct->eventState.battlerSwitchIn != FIRST_EVENT_BLOCK_HAZARDS)
            {
                gBattleStruct->switchInBattlerCounter++;
                gBattleStruct->eventState.battlerSwitchIn = 0;
                continue;
            }

            calcValues.battlerAtk = battler;
            while (gBattleStruct->eventState.battlerSwitchIn < FIRST_EVENT_BLOCK_COUNT)
            {
                if (FirstEventBlockEvents(&calcValues))
                    return TRUE;
            }

            gBattleStruct->switchInBattlerCounter++;
            gBattleStruct->eventState.battlerSwitchIn = 0;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_FORM_CHANGE:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersBySpeed[gBattleStruct->switchInBattlerCounter++];
            if (AbilityBattleEffects(ABILITYEFFECT_SWITCH_IN_FORM_CHANGE, battler, calcValues.abilities[battler], 0, gBattleStruct->battlerState[battler].switchIn))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_SECOND_BLOCK:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            battler = gBattlersByRawSpeed[gBattleStruct->switchInBattlerCounter];

            if (!IsBattlerAlive(battler))
            {
                gBattleStruct->switchInBattlerCounter++;
                gBattleStruct->eventState.battlerSwitchIn = 0;
                continue;
            }

            calcValues.battlerAtk = battler;
            while (gBattleStruct->eventState.battlerSwitchIn < SECOND_EVENT_BLOCK_COUNT)
            {
                if (SecondEventBlockEvents(&calcValues))
                    return TRUE;
            }

            gBattleStruct->switchInBattlerCounter++;
            gBattleStruct->eventState.battlerSwitchIn = 0;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_WHITE_HERB:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            enum BattlerId battler = gBattlersByRawSpeed[gBattleStruct->switchInBattlerCounter++];
            if (ItemBattleEffects(battler, 0, calcValues.holdEffects[battler], IsWhiteHerbActivation))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_OPPORTUNIST:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            enum BattlerId battler = gBattlersByRawSpeed[gBattleStruct->switchInBattlerCounter++];
            if (AbilityBattleEffects(ABILITYEFFECT_OPPORTUNIST, battler, calcValues.abilities[battler], MOVE_NONE, TRUE))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_MIRROR_HERB:
        while (gBattleStruct->switchInBattlerCounter < gBattlersCount)
        {
            enum BattlerId battler = gBattlersByRawSpeed[gBattleStruct->switchInBattlerCounter++];
            if (ItemBattleEffects(battler, 0, calcValues.holdEffects[battler], IsMirrorHerbActivation))
                return TRUE;
        }
        gBattleStruct->switchInBattlerCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_CLEAR_SET_VALUES:
        for (battler = 0; battler < gBattlersCount; battler++)
        {
            if (gBattleStruct->battlerState[battler].switchIn)
            {
                gBattleStruct->battlerState[battler].hpOnSwitchout = gBattleMons[battler].hp;
                gBattleStruct->battlerState[battler].switchIn = FALSE;
                gBattleStruct->actionSwitchInMask &= ~(1u << battler);
            }
        }

        gBattleStruct->intimidateActivated = FALSE;
        gBattleStruct->adrenalineOrbActivated = FALSE;
        gBattleStruct->battlersSorted = FALSE;
        gBattleStruct->hazardsCounter = 0;
        gBattleStruct->eventState.switchIn++;
        break;
    case SWITCH_IN_EVENTS_EJECT_PACK:
        if (TryScaredyMawSwitch())
            return TRUE;
        gBattleStruct->eventState.switchIn++;
        if (TrySwitchInEjectPack(START_OF_TURN))
            return TRUE;
        break;
    case SWITCH_IN_EVENTS_COUNT:
        break;
    }
    return FALSE;
}

static bool32 CanBattlerBeHealed(enum BattlerId battler)
{
    if (GetConfig(B_HEALING_WISH_SWITCH) < GEN_8)
        return TRUE;

    if (gBattleMons[battler].hp != gBattleMons[battler].maxHP || gBattleMons[battler].status1)
        return TRUE;

    if (gBattleStruct->battlerState[battler].storedLunarDance
     && (gBattleMons[battler].pp[0] < GetMovePP(gBattleMons[battler].moves[0])
      || gBattleMons[battler].pp[1] < GetMovePP(gBattleMons[battler].moves[1])
      || gBattleMons[battler].pp[2] < GetMovePP(gBattleMons[battler].moves[2])
      || gBattleMons[battler].pp[3] < GetMovePP(gBattleMons[battler].moves[3])))
    {
        return TRUE;
    }

    return FALSE;
}

static bool32 FirstEventBlockEvents(struct BattleCalcValues *calcValues)
{
    bool32 effect = FALSE;
    enum BattlerId battler = calcValues->battlerAtk;

    switch (gBattleStruct->eventState.battlerSwitchIn)
    {
    case FIRST_EVENT_BLOCK_HEALING_WISH:
        if (!gBattleStruct->battlerState[battler].switchIn || !CanBattlerBeHealed(battler))
        {
            effect = FALSE;
        }
        else if (gBattleStruct->battlerState[battler].storedHealingWish)
        {
            gBattleStruct->battlerState[battler].storedHealingWish = FALSE;
            SetHealAmount(battler, GetBattlerMaxHP(battler));
            gBattleScripting.battler = battler;
            BattleScriptCall(BattleScript_HealingWishActivates);
            effect = TRUE;
        }
        else if (gBattleStruct->battlerState[battler].storedLunarDance)
        {
            gBattleStruct->battlerState[battler].storedLunarDance = FALSE;
            SetHealAmount(battler, GetBattlerMaxHP(battler));
            gBattleScripting.battler = battler;
            BattleScriptCall(BattleScript_LunarDanceActivates);
            effect = TRUE;
        }
        else ;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case FIRST_EVENT_BLOCK_SACRIFICIAL_CARP:
        gBattleStruct->eventState.battlerSwitchIn++;
        if (gBattleStruct->battlerState[battler].switchIn && gBattleStruct->battlerState[battler].storedSacrificialCarp)
        {
            gBattleStruct->battlerState[battler].storedSacrificialCarp = FALSE;
            gEffectBattler = battler;
            for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                SetStatChange(battler, stat, 1);
            BattleScriptCall(BattleScript_SacrificialCarpBoost);
            effect = TRUE;
        }
        break;
    case FIRST_EVENT_BLOCK_HAZARDS:
        if (!gBattleStruct->battlerState[battler].switchIn)
        {
            gBattleStruct->eventState.battlerSwitchIn++;
        }
        else if (EmergencyExitCanBeTriggered(battler, calcValues->abilities[battler]))
        {
            gBattleScripting.battler = gBattlerAbility = battler;
            gBattleStruct->battlerState[battler].forcedSwitch = FALSE;
            gBattleStruct->eventState.switchIn = 0;
            BattleScriptCall(BattleScript_EmergencyExitSendReplacement);
            effect = TRUE;
        }
        else
        {
            enum Hazards hazard = gBattleStruct->hazardsQueue[GetBattlerSide(battler)][gBattleStruct->hazardsCounter];
            if (hazard == HAZARDS_NONE || gBattleStruct->hazardsCounter >= HAZARDS_MAX_COUNT)
            {
                gBattleStruct->hazardsCounter = 0;
                gBattleStruct->eventState.battlerSwitchIn++;
            }
            else
            {
                effect = TryHazardsOnSwitchIn(battler, calcValues->abilities[battler], calcValues->holdEffects[battler], hazard);
            }
        }
        break;
    case FIRST_EVENT_BLOCK_GENERAL_ABILITIES:
        if (TryPrimalReversion(battler)
         || AbilityBattleEffects(ABILITYEFFECT_ON_SWITCHIN, battler, calcValues->abilities[battler], MOVE_NONE, gBattleStruct->battlerState[battler].switchIn)
         || TryClearIllusion(battler, calcValues->abilities[battler]))
            effect = TRUE;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case FIRST_EVENT_BLOCK_IMMUNITY_ABILITIES:
        if (AbilityBattleEffects(ABILITYEFFECT_IMMUNITY, battler, calcValues->abilities[battler], MOVE_NONE, TRUE))
            effect = TRUE;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case FIRST_EVENT_BLOCK_ITEMS:
        if (ItemBattleEffects(battler, 0, calcValues->holdEffects[battler], IsOnSwitchInActivation))
            effect = TRUE;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case FIRST_EVENT_BLOCK_COUNT:
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    }

    return effect;
}

static void SetDmgHazardsBattlescript(enum BattlerId battler, u8 multistringId)
{
    gBattleScripting.battler = battler;
    gBattleCommunication[MULTISTRING_CHOOSER] = multistringId;
    BattleScriptCall(BattleScript_DmgHazardsOnBattler);
}

static bool32 TryHazardsOnSwitchIn(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum Hazards hazardType)
{
    if (ability == ABILITY_RAPID_RUNNER)
    {
        gBattleStruct->hazardsCounter++;
        return FALSE;
    }

    bool32 effect = FALSE;
    enum BattleSide side = GetBattlerSide(battler);
    bool32 clearedToxicSpikes = FALSE;

    switch (hazardType)
    {
    case HAZARDS_NONE:
        break;
    case HAZARDS_SPIKES:
        if (!IsAbilityAndRecord(battler, ability, ABILITY_MAGIC_GUARD)
         && IsBattlerAffectedByHazards(battler, holdEffect, FALSE)
         && IsBattlerGrounded(battler, ability, holdEffect))
        {
            s32 spikesDmg = GetBattlerMaxHP(battler) / ((5 - gSideTimers[side].spikesAmount) * 2);
            SetPassiveDamageAmount(battler, spikesDmg);
            SetDmgHazardsBattlescript(battler, B_MSG_PKMNHURTBYSPIKES);
            effect = TRUE;
        }
        break;
    case HAZARDS_FRIGID_SPIKES:
        if (IsBattlerAffectedByHazards(battler, holdEffect, FALSE)
         && IsBattlerGrounded(battler, ability, holdEffect))
        {
            gBattleScripting.battler = battler;
            if (!HasMagicGuardAbility(ability))
                SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) * gSideTimers[side].frigidSpikesAmount / 16);
            BattleScriptCall(BattleScript_FrigidSpikesOnBattler);
            effect = TRUE;
        }
        break;
    case HAZARDS_MALIGNED_WEB:
    case HAZARDS_STICKY_WEB:
        if (IsBattlerAffectedByHazards(battler, holdEffect, FALSE) && IsBattlerGrounded(battler, ability, holdEffect))
        {
            gEffectBattler = battler;
            SetStatChange(battler, STAT_SPEED, -1);
            if (hazardType == HAZARDS_MALIGNED_WEB)
            {
                SetStatChange(battler, STAT_DEF, -1);
                SetStatChange(battler, STAT_SPDEF, -1);
            }
            BattleScriptCall(BattleScript_StickyWebOnSwitchIn);
            effect = TRUE;
        }
        break;
    case HAZARDS_TOXIC_SPIKES:
        if (!IsBattlerGrounded(battler, ability, holdEffect))
        {
            effect = FALSE;
        }
        else if (IS_BATTLER_OF_TYPE(battler, TYPE_POISON)) // Absorb the toxic spikes.
        {
            gSideTimers[side].toxicSpikesAmount = 0;
            RemoveHazardFromField(side, HAZARDS_TOXIC_SPIKES);
            gEffectBattler = battler;
            BattleScriptCall(BattleScript_ToxicSpikesAbsorbed);
            clearedToxicSpikes = TRUE;
            effect = TRUE;
        }
        else if (IsBattlerAffectedByHazards(battler, holdEffect, TRUE)
              && CanBePoisoned(battler, battler, ABILITY_NONE, ability))
        {
            gBattleScripting.battler = battler;
            BattleScriptPushCursor();
            if (gSideTimers[GetBattlerSide(battler)].toxicSpikesAmount >= 2)
            {
                gBattlescriptCurrInstr = BattleScript_ToxicSpikesBadlyPoisoned;
                gBattleMons[battler].status1 |= STATUS1_TOXIC_POISON;
            }
            else
            {
                gBattlescriptCurrInstr = BattleScript_ToxicSpikesPoisoned;
                gBattleMons[battler].status1 |= STATUS1_POISON;
            }

            BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0, sizeof(gBattleMons[battler].status1), &gBattleMons[battler].status1);
            MarkBattlerForControllerExec(battler);
            effect = TRUE;
        }
        break;
    case HAZARDS_STEALTH_ROCK:
        if (IsBattlerAffectedByHazards(battler, holdEffect, FALSE) && !HasMagicGuardAbility(ability))
        {
            gBattleStruct->passiveHpUpdate[battler] = GetStealthHazardDamage(TYPE_SIDE_HAZARD_POINTED_STONES, battler);
            if (gBattleStruct->passiveHpUpdate[battler] != 0)
            {
                SetDmgHazardsBattlescript(battler, B_MSG_STEALTHROCKDMG);
                effect = TRUE;
            }
        }
        break;
    case HAZARDS_MAX_COUNT:
        break;
    }

    if (!clearedToxicSpikes)
        gBattleStruct->hazardsCounter++;

    return effect;
}

// Reuse entry hazards without advancing the switch-in event iterator.
// Magic Guard prevents the forced hazard activation, including status hazards.
bool32 TryScrapBrawlerHazard(enum BattlerId battler, enum Hazards hazard)
{
    enum Ability ability = GetBattlerAbility(battler);
    if (!IsBattlerAlive(battler) || HasMagicGuardAbility(ability))
        return FALSE;
    u32 savedCounter = gBattleStruct->hazardsCounter;
    bool32 effect = TryHazardsOnSwitchIn(battler, ability, GetBattlerHoldEffect(battler), hazard);
    gBattleStruct->hazardsCounter = savedCounter;
    return effect;
}

static bool32 SecondEventBlockEvents(struct BattleCalcValues *calcValues)
{
    bool32 effect = FALSE;
    enum BattlerId battler = calcValues->battlerAtk;

    switch (gBattleStruct->eventState.battlerSwitchIn)
    {
    case SECOND_EVENT_ABILITIES:
        if (AbilityBattleEffects(ABILITYEFFECT_ON_WEATHER, battler, calcValues->abilities[battler], MOVE_NONE, TRUE)
         || AbilityBattleEffects(ABILITYEFFECT_ON_TERRAIN, battler, calcValues->abilities[battler], MOVE_NONE, TRUE)
         || AbilityBattleEffects(ABILITYEFFECT_DEPENDS_ON_ALLY, battler, calcValues->abilities[battler], MOVE_NONE, gBattleStruct->battlerState[battler].switchIn))
            effect = TRUE;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case SECOND_EVENT_BOOSTER_ENERGY:
        if (ItemBattleEffects(battler, 0, calcValues->holdEffects[battler], IsBoosterEnergyActivation))
            effect = TRUE;
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    case SECOND_EVENT_BLOCK_COUNT:
        gBattleStruct->eventState.battlerSwitchIn++;
        break;
    }

    return effect;
}
