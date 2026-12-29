#include "global.h"
#include "main.h"
#include "malloc.h"
#include "battle.h"
#include "battle_main.h"
#include "battle_gimmick.h"
#include "battle_util.h"
#include "battle_ai_util.h"
#include "battle_ai_main.h"
#include "battle_ai_switch_items.h"
#include "bxpy.h"
#include "battle_setup.h"
#include "battle_controllers.h"
#include "bxpy_ai.h"
#include "grand_casino.h"
#include "item.h"
#include "random.h"
#include "constants/battle_ai.h"

static bool32 BXPY_CanCandidateWin1v1(enum BattlerId battler, enum BattlerId opposingBattler);

// Use the opening flags without scheduling battle scripts or animations.
static void ApplyPreviewStartingStatus(void)
{
    static const u32 field[] = {
        [STARTING_STATUS_ELECTRIC_TERRAIN] = STATUS_FIELD_ELECTRIC_TERRAIN,
        [STARTING_STATUS_MISTY_TERRAIN] = STATUS_FIELD_MISTY_TERRAIN,
        [STARTING_STATUS_GRASSY_TERRAIN] = STATUS_FIELD_GRASSY_TERRAIN,
        [STARTING_STATUS_PSYCHIC_TERRAIN] = STATUS_FIELD_PSYCHIC_TERRAIN,
        [STARTING_STATUS_TRICK_ROOM] = STATUS_FIELD_TRICK_ROOM,
        [STARTING_STATUS_MAGIC_ROOM] = STATUS_FIELD_MAGIC_ROOM,
        [STARTING_STATUS_WONDER_ROOM] = STATUS_FIELD_WONDER_ROOM,
    };
    static const u32 side[] = {
        [STARTING_STATUS_TAILWIND_PLAYER] = SIDE_STATUS_TAILWIND,
        [STARTING_STATUS_TAILWIND_OPPONENT] = SIDE_STATUS_TAILWIND,
        [STARTING_STATUS_RAINBOW_PLAYER] = SIDE_STATUS_RAINBOW,
        [STARTING_STATUS_RAINBOW_OPPONENT] = SIDE_STATUS_RAINBOW,
        [STARTING_STATUS_SEA_OF_FIRE_PLAYER] = SIDE_STATUS_SEA_OF_FIRE,
        [STARTING_STATUS_SEA_OF_FIRE_OPPONENT] = SIDE_STATUS_SEA_OF_FIRE,
        [STARTING_STATUS_SWAMP_PLAYER] = SIDE_STATUS_SWAMP,
        [STARTING_STATUS_SWAMP_OPPONENT] = SIDE_STATUS_SWAMP,
    };
    u32 status = gBattleStruct->startingStatus;
    if (status < ARRAY_COUNT(field))
        gFieldStatuses |= field[status];
    else if (status < ARRAY_COUNT(side))
        gSideStatuses[(status - STARTING_STATUS_TAILWIND_PLAYER) % 2] |= side[status];
}

bool32 BXPY_SetupAIData(void)
{
    // Only allocate the simulation state. The overworld still owns the rest of the heap.
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    gAiThinkingStruct = AllocZeroed(sizeof(*gAiThinkingStruct));
    gAiLogicData = AllocZeroed(sizeof(*gAiLogicData));
    gAiBattleData = AllocZeroed(sizeof(*gAiBattleData));
    gAiPartyData = AllocZeroed(sizeof(*gAiPartyData));
    gBattleHistory = AllocZeroed(sizeof(*gBattleHistory));
    if (!gBattleStruct || !gAiThinkingStruct || !gAiLogicData || !gAiBattleData || !gAiPartyData || !gBattleHistory)
        return FALSE;

    gBattlersCount = IsDoubleBattle() ? MAX_BATTLERS_COUNT : 2;
    memset(gBattleMons, 0, sizeof(gBattleMons));
    memset(gProtectStructs, 0, sizeof(gProtectStructs));
    memset(gSpecialStatuses, 0, sizeof(gSpecialStatuses));
    memset(gDisableStructs, 0, sizeof(gDisableStructs));
    memset(gSideStatuses, 0, sizeof(gSideStatuses));
    memset(gSideTimers, 0, sizeof(gSideTimers));
    memset(&gFieldTimers, 0, sizeof(gFieldTimers));
    memset(gLastMoves, 0, sizeof(gLastMoves));
    gFieldStatuses = 0;
    gBattleWeather = 0;
    for (u32 i = 0; i < MAX_BATTLERS_COUNT; ++i)
    {
        gBattlerPositions[i] = i;
        gAiThinkingStruct->aiFlags[i] = IsFrontierTeraBattle() ? AI_FLAG_FRONTIER : AI_FLAG_OMNISCIENT;
        gBattlerPartyIndexes[i] = 0;
    }
    InitBattleStartingStatus();
    ApplyStartingWeather(TRUE);
    ApplyPreviewStartingStatus();
    GrandCasinoApplyStartingRules();
    return TRUE;
}

void BXPY_ClearAIData(void)
{
    gBattlersCount = 0;
    gAbsentBattlerFlags = 0;
    gFieldStatuses = 0;
    gBattleWeather = 0;
    memset(gSideStatuses, 0, sizeof(gSideStatuses));
    memset(gBattleMons, 0, sizeof(gBattleMons));
    memset(gBattlerPartyIndexes, 0, sizeof(gBattlerPartyIndexes));
    TRY_FREE_AND_SET_NULL(gAiThinkingStruct);
    TRY_FREE_AND_SET_NULL(gAiLogicData);
    TRY_FREE_AND_SET_NULL(gAiBattleData);
    TRY_FREE_AND_SET_NULL(gAiPartyData);
    TRY_FREE_AND_SET_NULL(gBattleHistory);
    TRY_FREE_AND_SET_NULL(gBattleStruct);
}

static void LoadCandidate(u32 battler, u32 slot)
{
    gBattlerPartyIndexes[battler] = slot;
    PokemonToBattleMon(&GetBattlerParty(battler)[slot], &gBattleMons[battler]);

    // Each matchup starts with that candidate's public team sheet. The
    // preview history is discarded before the actual picks enter battle.
    if (!IsFrontierTeraBattle() || IsAiBattlerAware(battler))
        return;
    ClearBattlerMoveHistory(battler);
    ClearBattlerAbilityHistory(battler);
    ClearBattlerItemEffectHistory(battler);
    if (BXPY_OPEN_TEAM_SHEET && BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_MOVE)
    {
        for (u32 i = 0; i < MAX_MON_MOVES; i++)
            RecordKnownMove(battler, gBattleMons[battler].moves[i]);
    }
    if (BXPY_OPEN_TEAM_SHEET && BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_ABILITY)
        RecordAbilityBattle(battler, gBattleMons[battler].ability);
    if (BXPY_OPEN_TEAM_SHEET && BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_ITEM == BXPY_ITEM_SHOW_ITEM)
        RecordItemEffectBattle(battler, GetItemHoldEffect(gBattleMons[battler].item));
}

// Simulate entry effects on the two temporary battle mons, never the preview parties.
static void ApplyCandidateEntry(u32 battler, u32 foe)
{
    gBattleWeather = AI_GetSwitchinWeather(gBattleMons[battler]);
    SetBattlerFieldStatusForSwitchin(battler);
    if (gAiLogicData->abilities[battler] == ABILITY_CORROSIVE_ODOR)
    {
        for (u32 i = 0; i < gBattlersCount; i++)
        {
            if ((i == battler || i == foe) && CanBattlerGetOrLoseItem(i, gBattleMons[i].item))
            {
                gBattleMons[i].item = ITEM_NONE;
                gAiLogicData->holdEffects[i] = HOLD_EFFECT_NONE;
            }
        }
    }
    if (gAiLogicData->abilities[battler] == ABILITY_STAMPEDE && gAiLogicData->abilities[foe] != ABILITY_MAGIC_GUARD)
    {
        u32 damage = GetStealthHazardDamage(TYPE_SIDE_HAZARD_SHARP_STEEL, foe);
        gBattleMons[foe].hp -= min(damage, gBattleMons[foe].hp - 1u);
    }
}

void BXPY_ScorePartyMons(enum BattlerId battler, struct BXPYAiPartyData *data)
{
    const u32 field = gFieldStatuses, weather = gBattleWeather;
    const u32 sides[NUM_BATTLE_SIDES] = {gSideStatuses[B_SIDE_PLAYER], gSideStatuses[B_SIDE_OPPONENT]};
    u32 first = battler >= 2 ? PARTY_SIZE / 2 : 0;
    u32 foe = (battler & 1) ^ 1;
    u32 size = BXPY_PartySize((enum BattleTrainer)battler);
    gAbsentBattlerFlags = 0xF & ~((1u << battler) | (1u << foe));
    for (u32 i = 0; i < size; ++i)
    {
        data->scores[i] = 1;
        for (u32 j = 0; j < PARTY_SIZE; ++j)
        {
            if (!BXPY_IsValid(&GetBattlerParty(foe)[j]))
                continue;
            memset(gAiLogicData, 0, sizeof(*gAiLogicData));
            LoadCandidate(battler, first + i);
            LoadCandidate(foe, j);
            gAiLogicData->weatherHasEffect = HasWeatherEffect();
            SetBattlerAiData(battler, gAiLogicData);
            SetBattlerAiData(foe, gAiLogicData);
            bool32 faster = AI_IsFaster(battler, foe, MOVE_NONE, MOVE_NONE, CONSIDER_PRIORITY);
            ApplyCandidateEntry(faster ? battler : foe, faster ? foe : battler);
            ApplyCandidateEntry(faster ? foe : battler, faster ? battler : foe);
            SetBattlerAiData(battler, gAiLogicData);
            SetBattlerAiData(foe, gAiLogicData);
            CalcBattlerAiMovesData(gAiLogicData, battler, foe, gBattleWeather);
            CalcBattlerAiMovesData(gAiLogicData, foe, battler, gBattleWeather);
            if (BXPY_CanCandidateWin1v1(battler, foe))
                data->scores[i] += CAN_1V1_MATCHUP_POINTS;
            if (GetBattleMonTypeMatchup(gBattleMons[foe], gBattleMons[battler]) < UQ_4_12(2.0))
                data->scores[i] += DEFENSIVE_MATCHUP_POINTS;
            if (GetBattleMonTypeMatchup(gBattleMons[battler], gBattleMons[foe]) > UQ_4_12(2.0))
                data->scores[i] += OFFENSIVE_MATCHUP_POINTS;
            if (AI_IsFaster(battler, foe, MOVE_NONE, MOVE_NONE, CONSIDER_PRIORITY))
                data->scores[i] += OUTSPEED_MATCHUP_POINTS;
            gFieldStatuses = field;
            gBattleWeather = weather;
            memcpy(gSideStatuses, sides, sizeof(sides));
            data->checkedMatchups++;
        }
        if (BXPY_AI_DEBUG)
            DebugPrintf("Candidate %d score %d", i, data->scores[i]);
    }
}

void BXPY_GetChosenPartyMons(struct BXPYAiPartyData *bxpyAiPartyData, u32 monArray[], u32 monCount)
{
    // Make a new array that's a copy of bxpyAiPartyData->scores
    u32 scores[PARTY_SIZE];
    memcpy(scores, bxpyAiPartyData->scores, sizeof(bxpyAiPartyData->scores));

    // Create an array of indexes
    u32 monIndexes[PARTY_SIZE];
    for (u32 i = 0; i < PARTY_SIZE; i++)
        monIndexes[i] = i;

    bool32 shouldSwap;
    // Bubble sort indexes based on scores
    for (u32 i = 0; i < PARTY_SIZE - 1; i++)
    {
        for (u32 j = 0; j < PARTY_SIZE - i - 1; j++)
        {
            shouldSwap = 0;
            // Compares values at these indexes, randomly ordering ties
            if (scores[monIndexes[j]] < scores[monIndexes[j + 1]])
            {
                shouldSwap = TRUE;
            }
            else if (scores[monIndexes[j]] == scores[monIndexes[j + 1]])
            {
                shouldSwap = Random() % 2;
            }

            if (shouldSwap)
            {
                // Swap if needed
                u32 temp = monIndexes[j];
                monIndexes[j] = monIndexes[j + 1];
                monIndexes[j + 1] = temp;
            }
        }
    }

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (i >= monCount)
            monIndexes[i] = PARTY_SIZE;
    }

    memcpy(monArray, monIndexes, sizeof(monIndexes));
}

static bool32 BXPY_CanCandidateWin1v1(enum BattlerId battler, enum BattlerId opposingBattler)
{
    u16 move, opposingMove, bestOpposingMove = MOVE_NONE, bestOpposingPriorityMove = MOVE_NONE;
    u32 hitsToKO = gBattleMons[battler].hp;
    u32 hitsToKOOpponent = gBattleMons[opposingBattler].hp;
    u32 minHitsToKO = 0;
    u32 minHitsToKOPriority = 0;
    bool32 canBattlerWin1v1 = FALSE, isBattlerFirst, isBattlerFirstPriority;

    // Get max damage mon could take
    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        opposingMove = gBattleMons[opposingBattler].moves[moveIndex];
        if (opposingMove != MOVE_NONE && !IsBattleMoveStatus(opposingMove) && GetMoveEffect(opposingMove) != EFFECT_FOCUS_PUNCH && gBattleMons[opposingBattler].pp[moveIndex] > 0)
        {
            hitsToKO = GetNoOfHitsToKOBattler(opposingBattler, battler, moveIndex, AI_DEFENDING);
            if (!hitsToKO)
                continue;
            if (!minHitsToKO || hitsToKO < minHitsToKO)
            {
                bestOpposingMove = opposingMove;
                minHitsToKO = hitsToKO;
            }
            if (GetBattleMovePriority(opposingBattler, gAiLogicData->abilities[opposingBattler], opposingMove) > 0 && (!minHitsToKOPriority || hitsToKO < minHitsToKOPriority))
            {
                bestOpposingPriorityMove = opposingMove;
                minHitsToKOPriority = hitsToKO;
            }
        }
    }

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        move = gBattleMons[battler].moves[moveIndex];
        if (move != MOVE_NONE && gBattleMons[battler].pp[moveIndex] > 0)
        {
            // Only check damage if it's a damaging move
            if (!IsBattleMoveStatus(move))
            {
                // Check if can win 1v1
                hitsToKOOpponent = GetNoOfHitsToKOBattler(battler, opposingBattler, moveIndex, AI_ATTACKING);
                if (!canBattlerWin1v1) // Once we can win a 1v1 we don't need to track this, but want to run the rest of the function to keep the runtime the same regardless of when we find the winning move
                {
                    isBattlerFirst = AI_IsFaster(battler, opposingBattler, move, bestOpposingMove, CONSIDER_PRIORITY);
                    isBattlerFirstPriority = AI_IsFaster(battler, opposingBattler, move, bestOpposingPriorityMove, CONSIDER_PRIORITY);
                    canBattlerWin1v1 = CanBattlerWin1v1(minHitsToKO, hitsToKOOpponent, isBattlerFirst) && CanBattlerWin1v1(minHitsToKOPriority, hitsToKOOpponent, isBattlerFirstPriority);
                }
            }
        }
    }

    return canBattlerWin1v1;
}
