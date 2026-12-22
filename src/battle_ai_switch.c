#include "global.h"
#include "battle_i_choose_you.h"
#include "battle.h"
#include "constants/battle_ai.h"
#include "battle_ai_main.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_util.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "data.h"
#include "item.h"
#include "malloc.h"
#include "party_menu.h"
#include "pokemon.h"
#include "random.h"
#include "util.h"
#include "constants/abilities.h"
#include "constants/item_effects.h"
#include "constants/battle_move_effects.h"
#include "constants/items.h"
#include "constants/moves.h"

// this file's functions
struct IncomingHealInfo
{
    u16 healAmount:16;
    u16 wishCounter:8;
    u16 hasHealing:1;
    u16 healBeforeHazards:1;
    u16 healAfterHazards:1;
    u16 healEndOfTurn:1;
    u16 curesStatus:1;
};
static bool32 CanUseSuperEffectiveMoveAgainstOpponents(enum BattlerId battler, enum BattlerId opposingBattler);
static bool32 CanUseSuperEffectiveMoveAgainstOpponent(enum BattlerId battler, enum BattlerId opposingBattler);
static u32 GetSwitchinHazardsDamage(enum BattlerId battler);
static u32 GetSwitchinSingleUseItemHealing(enum BattlerId battler, enum BattlerId opposingBattler, s32 currentHP);
static bool32 AI_CanSwitchinAbilityTrapOpponent(enum Ability ability, enum BattlerId source, enum BattlerId opposingBattler);
static enum Ability GetPartyMonAbilityForSwitchCalc(enum BattlerId battler, enum PartySlot monIndex, struct Pokemon *mon);
static u32 GetSwitchinHitsToKO(s32 damageTaken, enum BattlerId battler, const struct IncomingHealInfo *healInfo, u32 originalHp, enum Move move);
static void GetIncomingHealInfo(enum BattlerId battler, struct IncomingHealInfo *healInfo);
static u32 GetWishHealAmountForBattler(enum BattlerId battler);
static void SetBattlerStatusForSwitchin(enum BattlerId battler);
static void SetBattlerStatStagesForSwitchin(enum BattlerId battler, enum BattlerId opposingBattler, u32 fieldStatus);
static void SetBattlerHPChangeForSwitch(enum BattlerId battler, enum BattlerId opposingBattler);
static void SetBattlerVolatilesForSwitchin(enum BattlerId battler, u32 weather, u32 fieldStatus);
bool32 IsSwitchinTSpikesAffected(enum BattlerId battler);
static bool32 IsOpponentPhysicalAttacker(enum BattlerId battler, enum BattlerId opposingBattler);
static bool32 CanIntimidateLowerOpponentAtk(enum BattlerId battler, enum BattlerId opposingBattler);
static bool32 ShouldSwitchIfIntimidateBenefit(struct SwitchAiContext *switchContext);
static bool32 DoesMostSuitableSwitchinBenefitFromWish(enum BattlerId battler);
static enum PartySlot GetSwitchinCandidate(u32 switchinCategory, struct SwitchAiContext *switchContext);

static __attribute__((noinline)) s32 AI_GetEntryRecoveryAndDamageScore(enum BattlerId battler)
{
    enum Ability ability = gAiLogicData->abilities[battler];
    if (ability == ABILITY_GOLDEN_RAINBOW)
        return GetGoldenRainbowRevivalMask(battler) ? 6 : 0;
    if (ability == ABILITY_PURIFYING_NOMAD)
        return PurifyingNomadCanCureParty(battler) ? 3 : 0;
    if (ability == ABILITY_LON_LON_BRED)
    {
        enum BattlerId target = GetLonLonBredTarget(battler);
        return GetBattlerPartyState(battler)->lonLonBredUses < 2
            && !gBattleMons[target].volatiles.healBlockTimer
            && gBattleMons[target].hp < gBattleMons[target].maxHP ? 3 : 0;
    }
    if (ability != ABILITY_NAUGHTY_OR_NICE)
        return 0;
    s32 score = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
    {
        if (target == battler || !IsBattlerAlive(target))
            continue;
        if (IsBattlerAlly(battler, target))
        {
            if (gBattleMons[target].hp < gBattleMons[target].maxHP && !gBattleMons[target].volatiles.healBlockTimer)
                score++;
        }
        else if (!HasMagicGuardAbility(gAiLogicData->abilities[target]))
            score += gBattleMons[target].hp <= max(1, gBattleMons[target].maxHP / 16) ? 4 : 2;
    }
    return score;
}

static s32 AI_GetCandidateEntryRecoveryAndDamageScore(enum BattlerId battler, enum PartySlot slot)
{
    enum PartySlot original = gBattlerPartyIndexes[battler];
    gBattlerPartyIndexes[battler] = slot;
    s32 score = AI_GetEntryRecoveryAndDamageScore(battler);
    gBattlerPartyIndexes[battler] = original;
    return score;
}

static __attribute__((noinline)) void AI_ApplyLexiconSwitchForm(enum BattlerId battler, const struct Pokemon *mon)
{
    struct Pokemon temporary = *mon;
    enum Species species = SPECIES_UNOWN_LEXICON;
    u32 hp = temporary.hp, maxHP = temporary.maxHP;
    s32 levelUpHP = gBattleScripting.levelUpHP;
    SetMonData(&temporary, MON_DATA_SPECIES, &species);
    CalculateMonStats(&temporary);
    gBattleScripting.levelUpHP = levelUpHP;
    temporary.hp = hp ? max(1, hp * temporary.maxHP / maxHP) : 0;
    PokemonToBattleMon(&temporary, &gBattleMons[battler]);
    CopyMonAbilityAndTypesToBattleMon(battler, &temporary);
}

static enum Ability GetPartyMonAbilityForSwitchCalc(enum BattlerId battler, enum PartySlot monIndex, struct Pokemon *mon)
{
    enum Ability ability = GetMonAbility(mon);

#if TESTING
    if (gTestRunnerEnabled)
    {
        enum BattleTrainer trainer = !IsPartnerMonFromSameTrainer(battler) ? battler : GetBattlerSide(battler);
        enum Ability forcedAbility = TestRunner_Battle_GetForcedAbility(trainer, monIndex);
        if (forcedAbility != ABILITY_NONE)
            ability = forcedAbility;
    }
#endif

    return ability;
}

static s32 GetOpposingEntryEffectScore(enum BattlerId battler, enum PartySlot slot)
{
    enum Ability ability = gAiLogicData->abilities[battler];
    enum BattleSide foeSide = GetBattlerSide(battler) ^ BIT_SIDE;
    if (ability == ABILITY_BLAZING_CALDERA
     && (gBattleStruct->partyState[GetBattlerTrainer(battler)][slot].blazingCalderaUsed
      || (gSideStatuses[foeSide] & SIDE_STATUS_SEA_OF_FIRE)))
        return 0;
    s32 score = 0;
    for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
    {
        if (IsBattlerAlly(battler, foe) || !IsBattlerPresent(foe))
            continue;
        if (ability == ABILITY_THORNS_EMBRACE || ability == ABILITY_OTHERWORDLY)
        {
            if (!gBattleMons[foe].volatiles.infatuation && !HasObliviousAbility(gAiLogicData->abilities[foe])
             && !AI_IsAbilityOnSide(foe, ABILITY_AROMA_VEIL) && gAiLogicData->holdEffects[foe] != HOLD_EFFECT_MENTAL_HERB)
                score += 3;
        }
        else if (ability == ABILITY_LORD_OF_THE_SEA || ability == ABILITY_SAND_TRAP)
            score += !gBattleMons[foe].volatiles.wrapped ? 3 : 0;
        else if (ability == ABILITY_FAN_THE_FLAMES)
            score += CanLowerStat(battler, foe, gAiLogicData, STAT_ACC) ? 3 : 0;
        else if (ability == ABILITY_DIZZYING_DANCE)
            score += AI_CanBeConfused(battler, foe, MOVE_CONFUSE_RAY, gAiLogicData->abilities[foe]) ? 3 : 0;
        else if (ability == ABILITY_WINTERS_CARESS)
        {
            // The candidate is already installed; avoid nested save/restore of AI battler data.
            struct DamageContext ctx = {0};
            ctx.aiCalc = TRUE;
            ctx.battlerAtk = battler;
            ctx.battlerDef = foe;
            ctx.move = ctx.chosenMove = MOVE_BLIZZARD;
            ctx.moveType = TYPE_ICE;
            ctx.weather = AI_GetWeather();
            ctx.terrain = gFieldTimers.terrain;
            ctx.abilities[battler] = ability;
            ctx.abilities[foe] = gAiLogicData->abilities[foe];
            ctx.holdEffects[battler] = gAiLogicData->holdEffects[battler];
            ctx.holdEffects[foe] = gAiLogicData->holdEffects[foe];
            if ((gBattleWeather & B_WEATHER_SNOW) && CalcTypeEffectivenessMultiplier(&ctx) != UQ_4_12(0.0))
                score += GOOD_EFFECT;
        }
        else if (!HasMagicGuardAbility(gAiLogicData->abilities[foe]) && !IS_BATTLER_OF_TYPE(foe, TYPE_FIRE))
            score += 3;
    }
    return score;
}

static void InitializeSwitchinCandidate(enum BattlerId switchinBattler, enum PartySlot monIndex, struct Pokemon *mon,
    const struct BattlePokemon *originalMons, const struct AiLogicData *originalAiData)
{
    bool32 previousPurifyingNomad = gAiLogicData->abilities[switchinBattler] == ABILITY_PURIFYING_NOMAD && IsBattlerAlive(switchinBattler);
    bool32 previousRush = gAiLogicData->abilities[switchinBattler] == ABILITY_BLAZING_RUSH;
    bool32 previousGrowl = gAiLogicData->abilities[switchinBattler] == ABILITY_GUARDIANS_GROWL;
    bool32 previousIntimidate = HasIntimidateAbility(gAiLogicData->abilities[switchinBattler]);
    bool32 previousStench = gAiLogicData->abilities[switchinBattler] == ABILITY_SICKENING_STENCH;
    bool32 previousIChooseYou = gAiLogicData->abilities[switchinBattler] == ABILITY_I_CHOOSE_YOU;
    bool32 previousMonkeyBusiness = gAiLogicData->abilities[switchinBattler] == ABILITY_MONKEY_BUSINESS;
    bool32 previousTrap = gAiLogicData->abilities[switchinBattler] == ABILITY_SUCCULENT_TRAP;
    bool32 previousEmbrace = gAiLogicData->abilities[switchinBattler] == ABILITY_ABYSSAL_EMBRACE;
    bool32 previousDust = gAiLogicData->abilities[switchinBattler] == ABILITY_TOXIC_DUST;
    bool32 previousMagma = gAiLogicData->abilities[switchinBattler] == ABILITY_MAGMA_18000F;
    bool32 previousEntryCharm = gAiLogicData->abilities[switchinBattler] == ABILITY_OTHERWORDLY;
    bool32 previousFrigidStare = gAiLogicData->abilities[switchinBattler] == ABILITY_FRIGID_STARE;
    enum PartySlot storeCurrBattlerPartyIndex = gBattlerPartyIndexes[switchinBattler]; // Rage Fist fix
    enum BattleSide side = GetBattlerSide(switchinBattler);
    enum Move savedFrostfeltMove = gProtectStructs[switchinBattler].frostfeltHatredMove;
    gProtectStructs[switchinBattler].frostfeltHatredMove = MOVE_NONE;
    bool32 savedMushroomBoost = gProtectStructs[switchinBattler].mushroomMadnessBoosted;
    gProtectStructs[switchinBattler].mushroomMadnessBoosted = FALSE;
    u32 savedEntryFieldStatuses = gFieldStatuses;
    bool32 clearTrapjaw = gBattleStruct->trapjawSources[switchinBattler]
        || gAiLogicData->abilities[switchinBattler] == ABILITY_TRAPJAW;
    u8 savedTrapjawSources[MAX_BATTLERS_COUNT];
    if (clearTrapjaw)
    {
        memcpy(savedTrapjawSources, gBattleStruct->trapjawSources, sizeof(savedTrapjawSources));
        gBattleStruct->trapjawSources[switchinBattler] = 0;
        for (enum BattlerId other = 0; other < gBattlersCount; other++)
            if (gBattleStruct->trapjawSources[other] == switchinBattler + 1)
                gBattleStruct->trapjawSources[other] = 0;
    }
    u16 savedEntryHP[MAX_BATTLERS_COUNT];
    bool32 entryHPChanged = FALSE;
    u32 savedSideStatus = gSideStatuses[side];
    struct SideTimer savedSideTimer = gSideTimers[side];
    PokemonToBattleMon(mon, &gBattleMons[switchinBattler]);
    gBattlerPartyIndexes[switchinBattler] = monIndex;
    CopyMonAbilityAndTypesToBattleMon(switchinBattler, mon);
    if (gBattleMons[switchinBattler].ability == ABILITY_BOULDER_BREAKER && IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
        gBattleMons[switchinBattler].volatiles.boulderBreakerBoosted = TRUE;
    if (GetMonAbility(mon) == ABILITY_LEGACY_LEXICON && GetMonData(mon, MON_DATA_SPECIES) != SPECIES_UNOWN_LEXICON)
        AI_ApplyLexiconSwitchForm(switchinBattler, mon);
    // Setup switchin battler data
    gAiThinkingStruct->saved[switchinBattler].saved = TRUE;
    SetBattlerAiData(switchinBattler, gAiLogicData);
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
    {
        if (other == switchinBattler)
            continue;
        if (previousMonkeyBusiness || gAiLogicData->abilities[switchinBattler] == ABILITY_MONKEY_BUSINESS)
        {
            // Reset each candidate before simulating removal; never mutate the real item history.
            gBattleMons[other].item = originalMons[other].item;
            gBattleMons[other].volatiles.unburdenActive = originalMons[other].volatiles.unburdenActive;
            gAiLogicData->items[other] = originalAiData->items[other];
            gAiLogicData->holdEffects[other] = originalAiData->holdEffects[other];
            if (gAiLogicData->abilities[switchinBattler] == ABILITY_MONKEY_BUSINESS
             && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp
             && CanMonkeyBusinessRemoveItem(switchinBattler, other, gAiLogicData->abilities[other], gAiLogicData->items[other]))
            {
                gBattleMons[other].item = ITEM_NONE;
                gAiLogicData->items[other] = ITEM_NONE;
                gAiLogicData->holdEffects[other] = HOLD_EFFECT_NONE;
                if (gAiLogicData->abilities[other] == ABILITY_UNBURDEN)
                    gBattleMons[other].volatiles.unburdenActive = TRUE;
            }
            gAiLogicData->speedStats[other] = GetBattlerTotalSpeedStat(other, gAiLogicData->abilities[other], gAiLogicData->holdEffects[other]);
        }
        u32 source = originalMons[other].volatiles.spikyGrip;
        gBattleMons[other].volatiles.spikyGrip = source == switchinBattler + 1 ? 0 : source;
        source = originalMons[other].volatiles.scalyScrapper;
        gBattleMons[other].volatiles.scalyScrapper = source == switchinBattler + 1 ? 0 : source;
    }
    bool32 abyssalEmbrace = gAiLogicData->abilities[switchinBattler] == ABILITY_ABYSSAL_EMBRACE;
    if (previousEmbrace || abyssalEmbrace)
    {
        for (enum BattlerId other = 0; other < gBattlersCount; other++)
        {
            if (other == switchinBattler)
                continue;
            u32 source = originalMons[other].volatiles.abyssalEmbrace;
            // The outgoing Pokemon releases its captures before this candidate enters.
            gBattleMons[other].volatiles.abyssalEmbrace = source == switchinBattler + 1 ? 0 : source;
        }
        enum BattlerId target = GetOppositeBattler(switchinBattler);
        if (abyssalEmbrace && IsBattlerPresent(target) && !gBattleMons[target].volatiles.abyssalEmbrace)
            gBattleMons[target].volatiles.abyssalEmbrace = switchinBattler + 1;
    }
    // Opponent entry effects belong to one candidate, not to the whole search.
    bool32 blazingRush = gAiLogicData->abilities[switchinBattler] == ABILITY_BLAZING_RUSH;
    bool32 succulentTrap = gAiLogicData->abilities[switchinBattler] == ABILITY_SUCCULENT_TRAP;
    bool32 sickeningStench = gAiLogicData->abilities[switchinBattler] == ABILITY_SICKENING_STENCH;
    bool32 iChooseYou = gAiLogicData->abilities[switchinBattler] == ABILITY_I_CHOOSE_YOU;
    bool32 intimidate = HasIntimidateAbility(gAiLogicData->abilities[switchinBattler]);
    bool32 blazeHeritage = gAiLogicData->abilities[switchinBattler] == ABILITY_BLAZE_HERITAGE;
    bool32 aquaHeritage = gAiLogicData->abilities[switchinBattler] == ABILITY_AQUA_HERITAGE;
    bool32 honedHunter = gAiLogicData->abilities[switchinBattler] == ABILITY_HONED_HUNTER;
    bool32 toxicDust = gAiLogicData->abilities[switchinBattler] == ABILITY_TOXIC_DUST;
    if (previousDust || toxicDust || previousGrowl || gAiLogicData->abilities[switchinBattler] == ABILITY_GUARDIANS_GROWL || previousStench || sickeningStench
     || previousTrap || succulentTrap || previousRush || blazingRush || previousIChooseYou || iChooseYou
     || previousIntimidate || intimidate || previousFrigidStare || previousMagma || gAiLogicData->abilities[switchinBattler] == ABILITY_MAGMA_18000F)
    {
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        {
            if (foe == switchinBattler)
                continue;
            memcpy(gBattleMons[foe].statStages, originalMons[foe].statStages, sizeof(gBattleMons[foe].statStages));
            if (previousIChooseYou || iChooseYou)
                memcpy(gBattleMons[foe].types, originalMons[foe].types, sizeof(gBattleMons[foe].types));
            if (previousDust || toxicDust || previousTrap || succulentTrap || previousRush || blazingRush || previousFrigidStare || previousMagma || gAiLogicData->abilities[switchinBattler] == ABILITY_MAGMA_18000F)
                gBattleMons[foe].status1 = originalMons[foe].status1;
            gAiLogicData->speedStats[foe] = originalAiData->speedStats[foe];
        }
    }
    if (previousPurifyingNomad && !(gSideStatuses[side] & SIDE_STATUS_TAILWIND))
    {
        gSideStatuses[side] |= SIDE_STATUS_TAILWIND;
        gSideTimers[side].tailwindTimer = 2;
        gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, gAiLogicData->abilities[switchinBattler], gAiLogicData->holdEffects[switchinBattler]);
    }
    u32 switchinWeather = AI_GetSwitchinWeather(switchinBattler);
    u32 switchinTerrain = AI_GetSwitchinTerrain(switchinBattler);
    if ((gAiLogicData->abilities[switchinBattler] == ABILITY_RAINBOW_SKIES
      || gAiLogicData->abilities[switchinBattler] == ABILITY_SERENE_SKIES) && !(gSideStatuses[side] & SIDE_STATUS_RAINBOW))
    {
        gSideStatuses[side] |= SIDE_STATUS_RAINBOW;
        gSideTimers[side].rainbowTimer = gAiLogicData->abilities[switchinBattler] == ABILITY_SERENE_SKIES ? 4 : 0;
    }
    SetBattlerVolatilesForSwitchin(switchinBattler, switchinWeather, switchinTerrain);

    SetBattlerStatusForSwitchin(switchinBattler);
    if ((gAiLogicData->abilities[0] == ABILITY_MAGMA_18000F || gAiLogicData->abilities[1] == ABILITY_MAGMA_18000F
      || gAiLogicData->abilities[2] == ABILITY_MAGMA_18000F || gAiLogicData->abilities[3] == ABILITY_MAGMA_18000F)
     && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        for (enum BattlerId target = 0; target < gBattlersCount; target++)
        {
            if (!IsBattlerAlive(target))
                continue;
            enum HoldEffect holdEffect = gAiLogicData->holdEffects[target];
            if (holdEffect == HOLD_EFFECT_CURE_BRN || holdEffect == HOLD_EFFECT_CURE_STATUS)
                continue;
            for (enum BattlerId source = 0; source < gBattlersCount; source++)
            {
                if (source == target || !IsBattlerAlive(source) || gAiLogicData->abilities[source] != ABILITY_MAGMA_18000F
                 || (source != switchinBattler && target != switchinBattler))
                    continue;
                if (CanBeBurned(source, target, gAiLogicData->abilities[target]))
                    gBattleMons[target].status1 = STATUS1_BURN;
            }
        }
    }
    if (toxicDust && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        enum BattlerId savedAbilityBattler = gBattlerAbility;
        for (enum BattlerId target = 0; target < gBattlersCount; target++)
            if (target != switchinBattler && IsBattlerPresent(target)
             && gAiLogicData->holdEffects[target] != HOLD_EFFECT_CURE_PSN
             && gAiLogicData->holdEffects[target] != HOLD_EFFECT_CURE_STATUS
             && CanSetNonVolatileStatus(switchinBattler, target, ABILITY_TOXIC_DUST, gAiLogicData->abilities[target], MOVE_EFFECT_POISON, CHECK_TRIGGER))
            {
                gBattleMons[target].status1 = STATUS1_POISON;
                gAiLogicData->speedStats[target] = GetBattlerTotalSpeedStat(target, gAiLogicData->abilities[target], gAiLogicData->holdEffects[target]);
            }
        gBattlerAbility = savedAbilityBattler;
    }
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_FRIGID_STARE
     && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        {
            enum HoldEffect holdEffect = gAiLogicData->holdEffects[foe];
            if (holdEffect != HOLD_EFFECT_CURE_FRZ && holdEffect != HOLD_EFFECT_CURE_STATUS
             && CanFrigidStareFrostbite(switchinBattler, foe, gAiLogicData->abilities[foe]))
                gBattleMons[foe].status1 = STATUS1_FROSTBITE;
        }
    }
    bool32 sacrificialCarp = gBattleStruct->battlerState[switchinBattler].storedSacrificialCarp;
    if (sacrificialCarp)
    {
        enum Ability ability = gAiLogicData->abilities[switchinBattler];
        s32 change = HasSimpleAbility(ability) ? 2 : 1;
        if (ability == ABILITY_CONTRARY)
            change = -1;
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            gBattleMons[switchinBattler].statStages[stat] = min(MAX_STAT_STAGE, max(MIN_STAT_STAGE, gBattleMons[switchinBattler].statStages[stat] + change));
    }
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_SPICED_DREAMS
     && CanSpicedDreamsSleep(switchinBattler)
     && gAiLogicData->holdEffects[switchinBattler] != HOLD_EFFECT_CURE_SLP
     && gAiLogicData->holdEffects[switchinBattler] != HOLD_EFFECT_CURE_STATUS)
        gBattleMons[switchinBattler].status1 = STATUS1_SLEEP_TURN(3);
    bool32 moonAttuned = gAiLogicData->abilities[switchinBattler] == ABILITY_MOON_ATTUNED;
    bool32 airPurifier = gAiLogicData->abilities[switchinBattler] == ABILITY_AIR_PURIFIER;
    bool32 cleaningStation = gAiLogicData->abilities[switchinBattler] == ABILITY_CLEANING_STATION;
    // Keep this rare, full-mon snapshot off the nested damage forecast stack.
    struct BattlePokemon *cleaningPartnerBackup = NULL;
    bool32 purifyingNomad = gAiLogicData->abilities[switchinBattler] == ABILITY_PURIFYING_NOMAD;
    bool32 entryRestore = moonAttuned || airPurifier || cleaningStation || purifyingNomad;
    bool32 restoreEntryHP = moonAttuned;
    u32 originalEntryHP = gBattleMons[switchinBattler].hp;
    u32 originalEntryStatus = gBattleMons[switchinBattler].status1;
    enum BattlerId entryPartner = GetPartnerBattler(switchinBattler);
    bool32 restorePartner = FALSE;
    u32 partnerHP = 0, partnerStatus = 0, partnerSpeed = 0;
    s32 restoredEntryHP = 0;
    if (entryRestore)
    {
        restoredEntryHP = (s32)originalEntryHP - (s32)GetSwitchinHazardsDamage(switchinBattler);
        if (restoredEntryHP > 0)
        {
            if (purifyingNomad)
            {
                gBattleMons[switchinBattler].status1 = STATUS1_NONE;
                gBattleMons[switchinBattler].volatiles.nightmare = FALSE;
            }
            bool32 cleanseSelf = airPurifier && (originalEntryStatus & STATUS1_PSN_ANY);
            if (cleanseSelf)
                gBattleMons[switchinBattler].status1 = STATUS1_NONE;
            if (!gBattleMons[switchinBattler].volatiles.healBlockTimer)
            {
                if (cleanseSelf)
                {
                    restoreEntryHP = TRUE;
                    restoredEntryHP = gBattleMons[switchinBattler].maxHP;
                }
                else if (moonAttuned)
                    restoredEntryHP = min(gBattleMons[switchinBattler].maxHP, restoredEntryHP + max(1, gBattleMons[switchinBattler].maxHP / 4));
            }

            restorePartner = IsDoubleBattle() && (purifyingNomad ? IsBattlerAlive(entryPartner) : cleaningStation ? CleaningStationCanHelp(entryPartner)
                : moonAttuned ? IsBattlerAlive(entryPartner) : CanAirPurifierCleanse(entryPartner));
            if (restorePartner)
            {
                partnerHP = gBattleMons[entryPartner].hp;
                partnerStatus = gBattleMons[entryPartner].status1;
                partnerSpeed = gAiLogicData->speedStats[entryPartner];
                if (cleaningStation || purifyingNomad)
                {
                    cleaningPartnerBackup = Alloc(sizeof(*cleaningPartnerBackup));
                    *cleaningPartnerBackup = gBattleMons[entryPartner];
                    if (cleaningStation)
                        ApplyCleaningStation(entryPartner);
                    else
                        gBattleMons[entryPartner].volatiles.nightmare = FALSE;
                }
                gBattleMons[entryPartner].status1 = STATUS1_NONE;
                if (!purifyingNomad && !gBattleMons[entryPartner].volatiles.healBlockTimer)
                    gBattleMons[entryPartner].hp = airPurifier ? gBattleMons[entryPartner].maxHP
                        : min(gBattleMons[entryPartner].maxHP, partnerHP + max(1, gBattleMons[entryPartner].maxHP / (cleaningStation ? 8 : 4)));
                gAiLogicData->speedStats[entryPartner] = GetBattlerTotalSpeedStat(entryPartner, gAiLogicData->abilities[entryPartner], gAiLogicData->holdEffects[entryPartner]);
            }
            if (airPurifier)
            {
                u32 boosts = cleanseSelf + restorePartner;
                for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                    gBattleMons[switchinBattler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[stat] + boosts);
            }
        }
        gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, gAiLogicData->abilities[switchinBattler], gAiLogicData->holdEffects[switchinBattler]);
    }
    // Resolve all of this entry's effects before calculating either foe's moves.
    if (succulentTrap)
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
            if (IsBattlerAlive(foe) && !IsBattlerAlly(switchinBattler, foe))
                SetBattlerStatStagesForSwitchin(switchinBattler, foe, switchinTerrain);

    enum Ability candidateEntryAbility = gAiLogicData->abilities[switchinBattler];
    bool32 copyrightFraud = FALSE;
    if ((candidateEntryAbility == ABILITY_THUNDER_RUNNER || (candidateEntryAbility >= ABILITY_NAUGHTY_OR_NICE && candidateEntryAbility <= ABILITY_LON_LON_BRED))
     && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        if (candidateEntryAbility == ABILITY_THUNDER_RUNNER && switchinTerrain == B_TERRAIN_ELECTRIC)
        {
            gBattleMons[switchinBattler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPEED] + 1);
            gBattleMons[switchinBattler].statStages[STAT_EVASION] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_EVASION] + 1);
            gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, candidateEntryAbility, gAiLogicData->holdEffects[switchinBattler]);
        }
        if (candidateEntryAbility == ABILITY_COPYRIGHT_FRAUD)
            copyrightFraud = ApplyCopyrightFraud(switchinBattler, FALSE);
        if (candidateEntryAbility == ABILITY_UNSTOPPABLE_ROLL)
            gBattleMons[switchinBattler].statStages[STAT_SPEED] = MAX_STAT_STAGE;
        if (candidateEntryAbility == ABILITY_GRACEFUL_GLIDE)
        {
            gSideStatuses[side] |= SIDE_STATUS_TAILWIND;
            if (!gSideTimers[side].tailwindTimer)
                gSideTimers[side].tailwindTimer = 2;
        }
        if (candidateEntryAbility == ABILITY_FOREST_WEIRDING)
            gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        if (candidateEntryAbility == ABILITY_NAUGHTY_OR_NICE || candidateEntryAbility == ABILITY_LON_LON_BRED)
        {
            entryHPChanged = TRUE;
            for (enum BattlerId target = 0; target < gBattlersCount; target++)
            {
                savedEntryHP[target] = gBattleMons[target].hp;
                if (!IsBattlerAlive(target))
                    continue;
                s32 amount = 0;
                if (candidateEntryAbility == ABILITY_NAUGHTY_OR_NICE && target != switchinBattler)
                {
                    u32 hp = gBattleMons[target].maxHP;
                    amount = (max(1, hp / 16) + max(1, hp / 8) + max(1, hp / 4)) / 3;
                    if (!IsBattlerAlly(switchinBattler, target))
                        amount = HasMagicGuardAbility(gAiLogicData->abilities[target]) ? 0 : -amount;
                }
                else if (candidateEntryAbility == ABILITY_LON_LON_BRED && target == GetLonLonBredTarget(switchinBattler)
                      && GetBattlerPartyState(switchinBattler)->lonLonBredUses < 2)
                    amount = max(1, gBattleMons[target].maxHP / 2);
                if (amount > 0 && gBattleMons[target].volatiles.healBlockTimer)
                    amount = 0;
                // Keep the original field occupancy for evaluating both foes.
                gBattleMons[target].hp = min(gBattleMons[target].maxHP, max(1, (s32)gBattleMons[target].hp + amount));
            }
        }
        if (candidateEntryAbility == ABILITY_COPYRIGHT_FRAUD || candidateEntryAbility == ABILITY_UNSTOPPABLE_ROLL || candidateEntryAbility == ABILITY_GRACEFUL_GLIDE)
            gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, candidateEntryAbility, gAiLogicData->holdEffects[switchinBattler]);
    }
    u32 copyrightHP = gBattleMons[switchinBattler].hp;
    bool32 rootbound = gAiLogicData->abilities[switchinBattler] == ABILITY_ROOTBOUND;
    bool32 roadrunnin = gAiLogicData->abilities[switchinBattler] == ABILITY_ROADRUNNIN;
    bool32 chemicalOddity = gAiLogicData->abilities[switchinBattler] == ABILITY_CHEMICAL_ODDITY;
    bool32 shellInversion = gAiLogicData->abilities[switchinBattler] == ABILITY_SHELL_INVERSION;
    if (rootbound)
    {
        // Entry boosts happen once, not once per opposing battler in doubles.
        gBattleMons[switchinBattler].statStages[STAT_DEF] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_DEF] + 1);
        gBattleMons[switchinBattler].statStages[STAT_SPDEF] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPDEF] + 1);
    }
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_TRAINING_PUPIL)
    {
        gBattleMons[switchinBattler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_ATK] + 1);
        gBattleMons[switchinBattler].statStages[STAT_DEF] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_DEF] + 1);
    }
    if (shellInversion)
    {
        gBattleMons[switchinBattler].statStages[STAT_DEF] = max(MIN_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_DEF] - 1);
        gBattleMons[switchinBattler].statStages[STAT_SPDEF] = max(MIN_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPDEF] - 1);
        gBattleMons[switchinBattler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_ATK] + 1);
        gBattleMons[switchinBattler].statStages[STAT_SPATK] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPATK] + 1);
        gBattleMons[switchinBattler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPEED] + 1);
    }
    if (blazingRush && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        // Hazards (including Web) precede the boost. Resolve the whole entry once,
        // so both opponents' move forecasts see the same burns and Speed.
        SetBattlerStatStagesForSwitchin(switchinBattler, GetOppositeBattler(switchinBattler), switchinTerrain);
        gBattleMons[switchinBattler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPEED] + 1);
        gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, gAiLogicData->abilities[switchinBattler], gAiLogicData->holdEffects[switchinBattler]);
        enum BattlerId savedAbilityBattler = gBattlerAbility;
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        {
            enum Ability other = gAiLogicData->abilities[foe];
            enum HoldEffect holdEffect = gAiLogicData->holdEffects[foe];
            if (!IsBattlerAlive(foe) || IsBattlerAlly(switchinBattler, foe)
             || gAiLogicData->speedStats[switchinBattler] <= GetBattlerTotalSpeedStat(foe, other, holdEffect)
             || !CanSetNonVolatileStatus(switchinBattler, foe, ABILITY_BLAZING_RUSH, other, MOVE_EFFECT_BURN, CHECK_TRIGGER)
             || holdEffect == HOLD_EFFECT_CURE_BRN || holdEffect == HOLD_EFFECT_CURE_STATUS)
                continue;
            gBattleMons[foe].status1 = STATUS1_BURN;
            gAiLogicData->speedStats[foe] = GetBattlerTotalSpeedStat(foe, other, holdEffect);
        }
        gBattlerAbility = savedAbilityBattler;
    }
    if (sickeningStench)
    {
        // Resolve Web once and all targets/reflections before either foe's forecast.
        SetBattlerStatStagesForSwitchin(switchinBattler, GetOppositeBattler(switchinBattler), switchinTerrain);
        if (GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
            AI_ApplySickeningStench(switchinBattler);
    }
    if (iChooseYou)
    {
        SetBattlerStatStagesForSwitchin(switchinBattler, GetOppositeBattler(switchinBattler), switchinTerrain);
        if (GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
            AI_ApplyIChooseYouEntry(switchinBattler);
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
            if (IsBattlerAlive(battler))
                gAiLogicData->speedStats[battler] = GetBattlerTotalSpeedStat(battler, gAiLogicData->abilities[battler], gAiLogicData->holdEffects[battler]);
    }
    // Hazards apply before Ilex Whimsy. Simulate its protections for subsequent
    // stat-drop/critical-hit predictions, without leaking them to the real field.
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_ILEX_WHIMSY)
    {
        gSideStatuses[side] |= SIDE_STATUS_MIST | SIDE_STATUS_SAFEGUARD | SIDE_STATUS_LUCKY_CHANT;
        gSideTimers[side].mistTimer = max(gSideTimers[side].mistTimer, 5);
        gSideTimers[side].safeguardTimer = max(gSideTimers[side].safeguardTimer, 5);
        gSideTimers[side].luckyChantTimer = max(gSideTimers[side].luckyChantTimer, 5);
    }
    bool32 entryCharm = gAiLogicData->abilities[switchinBattler] == ABILITY_OTHERWORDLY;
    if (entryCharm || previousEntryCharm)
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        {
            if (IsBattlerAlly(switchinBattler, foe) || !IsBattlerPresent(foe))
                continue;
            gBattleMons[foe].volatiles.infatuation &= ~INFATUATED_WITH(switchinBattler);
            if (entryCharm && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp
             && !gBattleMons[foe].volatiles.infatuation && !HasObliviousAbility(gAiLogicData->abilities[foe])
             && !AI_IsAbilityOnSide(foe, ABILITY_AROMA_VEIL) && gAiLogicData->holdEffects[foe] != HOLD_EFFECT_MENTAL_HERB)
                gBattleMons[foe].volatiles.infatuation = INFATUATED_WITH(switchinBattler);
        }
    // Entry screens are established after hazards and before damage prediction.
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_MIME_BOX
     && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
    {
        u32 turns = gAiLogicData->holdEffects[switchinBattler] == HOLD_EFFECT_LIGHT_CLAY ? 8 : 5;
        if (!(gSideStatuses[side] & SIDE_STATUS_LIGHTSCREEN))
            gSideTimers[side].lightscreenTimer = gSideTimers[side].lightscreenTimerTotal = turns;
        if (!(gSideStatuses[side] & SIDE_STATUS_REFLECT))
            gSideTimers[side].reflectTimer = gSideTimers[side].reflectTimerTotal = turns;
        gSideStatuses[side] |= SIDE_STATUS_LIGHTSCREEN | SIDE_STATUS_REFLECT;
    }
    if (gAiLogicData->abilities[switchinBattler] == ABILITY_AURORAL_HERALD
     && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp
     && CanAuroralHeraldSetVeil(switchinBattler, switchinWeather, gAiLogicData->holdEffects[switchinBattler]))
    {
        u32 turns = gAiLogicData->holdEffects[switchinBattler] == HOLD_EFFECT_LIGHT_CLAY ? 8 : 5;
        gSideStatuses[side] |= SIDE_STATUS_AURORA_VEIL;
        gSideTimers[side].auroraVeilTimer = GetBattleEffectDuration(switchinBattler, turns);
        gSideTimers[side].auroraVeilTimerTotal = gSideTimers[side].auroraVeilTimer;
    }
    gBattlerPartyIndexes[switchinBattler] = monIndex;
    bool32 statBoostCandidate = gAiLogicData->abilities[switchinBattler] == ABILITY_PEARL_POWER
        || gAiLogicData->abilities[switchinBattler] == ABILITY_DIZZYING_DANCE;
    enum BattlerId savedStatBoostCandidate = statBoostCandidate ? AI_SetStatBoostSwitchCandidate(switchinBattler) : MAX_BATTLERS_COUNT;
    gAiLogicData->switchInCalc = TRUE;
    bool32 simulatedEntryStats = FALSE;

    for (enum BattlerId battlerIndex = 0; battlerIndex < gBattlersCount; battlerIndex++)
    {
        // NOTE: at time of writing, no AI switch logic is dependent up battler -> ally and/or ally -> battler damage being updated
        if (switchinBattler == battlerIndex || IsBattlerAlly(switchinBattler, battlerIndex) || !IsBattlerAlive(battlerIndex))
            continue;
        if (rootbound)
            gBattleMons[switchinBattler].volatiles.root = FALSE;
        // Entry boosts and their Sticky Web adjustment apply once per candidate.
        if (!succulentTrap && !blazingRush && !sickeningStench && !iChooseYou
         && (!(shellInversion || roadrunnin || chemicalOddity || blazeHeritage || aquaHeritage || honedHunter) || !simulatedEntryStats))
        {
            SetBattlerStatStagesForSwitchin(switchinBattler, battlerIndex, switchinTerrain);
            if (roadrunnin && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
                gBattleMons[switchinBattler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[STAT_SPEED] + 1);
            // Each stat averages 1.2 stages. Round down for a conservative forecast;
            // never consume battle RNG or predict the actual entry distribution.
            if (chemicalOddity && GetSwitchinHazardsDamage(switchinBattler) < gBattleMons[switchinBattler].hp)
                for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                    gBattleMons[switchinBattler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[switchinBattler].statStages[stat] + 1);
            simulatedEntryStats = TRUE;
        }
        if (shellInversion || roadrunnin || sickeningStench || chemicalOddity || airPurifier || blazeHeritage || sacrificialCarp || statBoostCandidate)
            gAiLogicData->speedStats[switchinBattler] = GetBattlerTotalSpeedStat(switchinBattler, gAiLogicData->abilities[switchinBattler], gAiLogicData->holdEffects[switchinBattler]);
        if (copyrightFraud)
            gBattleMons[switchinBattler].hp = copyrightHP;
        if (restoreEntryHP)
            gBattleMons[switchinBattler].hp = max(0, restoredEntryHP);
        else
            SetBattlerHPChangeForSwitch(switchinBattler, battlerIndex);
        // Ingrain starts after entry hazards, as it does in actual battles.
        if (rootbound)
            gBattleMons[switchinBattler].volatiles.root = TRUE;
        u32 savedFieldStatuses = gFieldStatuses;
        if ((gAiLogicData->abilities[switchinBattler] == ABILITY_UNKNOWN_ORIGIN
          || gAiLogicData->abilities[switchinBattler] == ABILITY_GRAVITATION
          || gAiLogicData->abilities[switchinBattler] == ABILITY_LUNAR_MAGIC
          || gAiLogicData->abilities[switchinBattler] == ABILITY_SOLAR_PULL) && IsBattlerAlive(switchinBattler))
            gFieldStatuses |= STATUS_FIELD_GRAVITY;
        if (gAiLogicData->abilities[switchinBattler] == ABILITY_PONDSHAKER && !gBattleStruct->isSkyBattle && IsBattlerAlive(switchinBattler))
        {
            if (GetConfig(B_SPORT_TURNS) >= GEN_6)
                gFieldStatuses |= STATUS_FIELD_WATERSPORT | STATUS_FIELD_MUDSPORT;
            else
                gBattleMons[switchinBattler].volatiles.waterSport = gBattleMons[switchinBattler].volatiles.mudSport = TRUE;
        }
        CalcBattlerAiMovesData(gAiLogicData, switchinBattler, battlerIndex, switchinWeather, switchinTerrain);
        CalcBattlerAiMovesData(gAiLogicData, battlerIndex, switchinBattler, switchinWeather, switchinTerrain);
        gFieldStatuses = savedFieldStatuses;
    }

    if (restoreEntryHP)
        gBattleMons[switchinBattler].hp = originalEntryHP; // Survival scoring applies hazards and the entry heal once.
    if (airPurifier)
        gBattleMons[switchinBattler].status1 = originalEntryStatus;
    if (restorePartner)
    {
        if (cleaningPartnerBackup != NULL)
        {
            gBattleMons[entryPartner] = *cleaningPartnerBackup;
            Free(cleaningPartnerBackup);
        }
        gBattleMons[entryPartner].hp = partnerHP;
        gBattleMons[entryPartner].status1 = partnerStatus;
        gAiLogicData->speedStats[entryPartner] = partnerSpeed;
    }
    if (copyrightFraud)
        gBattleMons[switchinBattler].hp = copyrightHP;
    if (entryHPChanged)
        for (enum BattlerId target = 0; target < gBattlersCount; target++)
            gBattleMons[target].hp = savedEntryHP[target];
    if (toxicDust)
        for (enum BattlerId target = 0; target < gBattlersCount; target++)
            if (target != switchinBattler)
            {
                gBattleMons[target].status1 = originalMons[target].status1;
                gAiLogicData->speedStats[target] = originalAiData->speedStats[target];
            }
    if (entryCharm || previousEntryCharm)
        for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
            if (!IsBattlerAlly(switchinBattler, foe))
                gBattleMons[foe].volatiles.infatuation = originalMons[foe].volatiles.infatuation;
    gFieldStatuses = savedEntryFieldStatuses;
    if (clearTrapjaw)
        memcpy(gBattleStruct->trapjawSources, savedTrapjawSources, sizeof(savedTrapjawSources));
    if (statBoostCandidate)
        AI_SetStatBoostSwitchCandidate(savedStatBoostCandidate);
    gAiLogicData->switchInCalc = FALSE;
    gProtectStructs[switchinBattler].mushroomMadnessBoosted = savedMushroomBoost;
    gProtectStructs[switchinBattler].frostfeltHatredMove = savedFrostfeltMove;
    gSideStatuses[side] = savedSideStatus;
    gSideTimers[side] = savedSideTimer;
    gBattlerPartyIndexes[switchinBattler] = storeCurrBattlerPartyIndex;
    gAiThinkingStruct->saved[switchinBattler].saved = FALSE;
}

static u32 GetWishHealAmountForBattler(enum BattlerId battler)
{
    u32 wishHeal = 0;

    if (gBattleStruct->wish[battler].counter == 0)
        return wishHeal;

    if (B_WISH_HP_SOURCE >= GEN_5)
    {
        wishHeal = GetMonData(&GetBattlerParty(battler)[gBattleStruct->wish[battler].partyId], MON_DATA_MAX_HP) / 2;
    }
    else
    {
        wishHeal = GetBattlerMaxHP(battler) / 2;
    }

    return gAiLogicData->abilities[battler] == ABILITY_FLORAL_HEALING ? wishHeal * 2 : wishHeal;
}

static void GetIncomingHealInfo(enum BattlerId battler, struct IncomingHealInfo *healInfo)
{
    memset(healInfo, 0, sizeof(*healInfo));

    // Healing Wish / Lunar Dance heal to full and clear status before hazards
    if (gBattleStruct->battlerState[battler].storedHealingWish)
    {
        healInfo->hasHealing = TRUE;
        healInfo->healBeforeHazards = TRUE;
        healInfo->curesStatus = TRUE;
    }
    if (gBattleStruct->battlerState[battler].storedLunarDance)
    {
        healInfo->hasHealing = TRUE;
        healInfo->healBeforeHazards = TRUE;
        healInfo->curesStatus = TRUE;
    }

    // Wish heals at end of turn
    if (gBattleStruct->wish[battler].counter > 0)
    {
        healInfo->hasHealing = TRUE;
        healInfo->healEndOfTurn = TRUE;
        healInfo->wishCounter = gBattleStruct->wish[battler].counter;
        healInfo->healAmount = GetWishHealAmountForBattler(battler);
    }
}

u32 GetSwitchChance(enum ShouldSwitchScenario shouldSwitchScenario)
{
    // Modify these cases if you want unique behaviour based on other data (trainer class, difficulty, etc.)
    switch (shouldSwitchScenario)
    {
    case SHOULD_SWITCH_WONDER_GUARD:
        return SHOULD_SWITCH_WONDER_GUARD_PERCENTAGE;
    case SHOULD_SWITCH_ABSORBS_MOVE:
        return SHOULD_SWITCH_ABSORBS_MOVE_PERCENTAGE;
    case SHOULD_SWITCH_TRAPPER:
        return SHOULD_SWITCH_TRAPPER_PERCENTAGE;
    case SHOULD_SWITCH_FREE_TURN:
        return SHOULD_SWITCH_FREE_TURN_PERCENTAGE;
    case SHOULD_SWITCH_TRUANT:
        return SHOULD_SWITCH_TRUANT_PERCENTAGE;
    case SHOULD_SWITCH_ALL_MOVES_BAD:
        return GetConfig(SHOULD_SWITCH_ALL_MOVES_BAD_PERCENTAGE);
    case SHOULD_SWITCH_PERISH_SONG:
        return SHOULD_SWITCH_PERISH_SONG_PERCENTAGE;
    case SHOULD_SWITCH_YAWN:
        return SHOULD_SWITCH_YAWN_PERCENTAGE;
    case SHOULD_SWITCH_BADLY_POISONED:
        return SHOULD_SWITCH_BADLY_POISONED_PERCENTAGE;
    case SHOULD_SWITCH_BADLY_POISONED_STATS_RAISED:
        return SHOULD_SWITCH_BADLY_POISONED_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_CURSED:
        return SHOULD_SWITCH_CURSED_PERCENTAGE;
    case SHOULD_SWITCH_CURSED_STATS_RAISED:
        return SHOULD_SWITCH_CURSED_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_NIGHTMARE:
        return SHOULD_SWITCH_NIGHTMARE_PERCENTAGE;
    case SHOULD_SWITCH_NIGHTMARE_STATS_RAISED:
        return SHOULD_SWITCH_NIGHTMARE_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_SEEDED:
        return SHOULD_SWITCH_SEEDED_PERCENTAGE;
    case SHOULD_SWITCH_SEEDED_STATS_RAISED:
        return SHOULD_SWITCH_SEEDED_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_INFATUATION:
        return SHOULD_SWITCH_INFATUATION_PERCENTAGE;
    case SHOULD_SWITCH_HASBADODDS:
        return SHOULD_SWITCH_HASBADODDS_PERCENTAGE;
    case SHOULD_SWITCH_NATURAL_CURE_STRONG:
        return SHOULD_SWITCH_NATURAL_CURE_STRONG_PERCENTAGE;
    case SHOULD_SWITCH_NATURAL_CURE_STRONG_STATS_RAISED:
        return SHOULD_SWITCH_NATURAL_CURE_STRONG_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_NATURAL_CURE_WEAK:
        return SHOULD_SWITCH_NATURAL_CURE_WEAK_PERCENTAGE;
    case SHOULD_SWITCH_NATURAL_CURE_WEAK_STATS_RAISED:
        return SHOULD_SWITCH_NATURAL_CURE_WEAK_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_REGENERATOR:
        return SHOULD_SWITCH_REGENERATOR_PERCENTAGE;
    case SHOULD_SWITCH_REGENERATOR_STATS_RAISED:
        return SHOULD_SWITCH_REGENERATOR_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_INTIMIDATE:
        return SHOULD_SWITCH_INTIMIDATE_PERCENTAGE;
    case SHOULD_SWITCH_INTIMIDATE_STATS_RAISED:
        return SHOULD_SWITCH_INTIMIDATE_STATS_RAISED_PERCENTAGE;
    case SHOULD_SWITCH_ENCORE_STATUS:
        return SHOULD_SWITCH_ENCORE_STATUS_PERCENTAGE;
    case SHOULD_SWITCH_ENCORE_DAMAGE:
        return SHOULD_SWITCH_ENCORE_DAMAGE_PERCENTAGE;
    case SHOULD_SWITCH_CHOICE_LOCKED:
        return SHOULD_SWITCH_CHOICE_LOCKED_PERCENTAGE;
    case SHOULD_SWITCH_ATTACKING_STAT_MINUS_TWO:
        return SHOULD_SWITCH_ATTACKING_STAT_MINUS_TWO_PERCENTAGE;
    case SHOULD_SWITCH_ATTACKING_STAT_MINUS_THREE_PLUS:
        return SHOULD_SWITCH_ATTACKING_STAT_MINUS_THREE_PLUS_PERCENTAGE;
    case SHOULD_SWITCH_ALL_SCORES_BAD:
        return SHOULD_SWITCH_ALL_SCORES_BAD_PERCENTAGE;
    case SHOULD_SWITCH_DYN_FUNC:
        return SHOULD_SWITCH_DYN_FUNC_PERCENTAGE;
    case SHOULD_SWITCH_WISH_PASSING:
        return SHOULD_SWITCH_WISH_PASSING_PERCENTAGE;
    case SHOULD_SWITCH_LOSES_1V1:
        return GetConfig(SHOULD_SWITCH_LOSES_1V1_PERCENTAGE);
    default:
        return 100;
    }
}

bool32 IsAceMon(enum BattlerId battler, enum PartySlot monPartyId)
{
    enum BattleTrainer trainer = GetBattlerTrainer(battler);

    if (gAiThinkingStruct->aiFlags[battler] & AI_FLAG_ACE_POKEMON
     && !gProtectStructs[battler].forcedSwitch
     && monPartyId == CalculatePartyCount(trainer)-1)
    {
        return TRUE;
    }
    if (gAiThinkingStruct->aiFlags[battler] & AI_FLAG_DOUBLE_ACE_POKEMON
     && !gProtectStructs[battler].forcedSwitch
     && (monPartyId == CalculatePartyCount(trainer)-1 || monPartyId == CalculatePartyCount(trainer)-2))
    {
        return TRUE;
    }
    return FALSE;
}

static bool32 AreStatsRaised(enum BattlerId battler)
{
    u8 buffedStatsValue = 0;

    for (u32 statIndex = 0; statIndex < NUM_BATTLE_STATS; statIndex++)
    {
        if (gBattleMons[battler].statStages[statIndex] > DEFAULT_STAT_STAGE)
            buffedStatsValue += gBattleMons[battler].statStages[statIndex] - DEFAULT_STAT_STAGE;
    }

    return (buffedStatsValue > STAY_IN_STATS_RAISED);
}

bool32 IsSwitchinTSpikesAffected(enum BattlerId battler)
{
    enum Ability ability = gAiLogicData->abilities[battler];
    enum HoldEffect heldItemEffect = gAiLogicData->holdEffects[battler];
    enum BattlerId opposingBattler = GetOppositeBattler(battler);
    bool32 ignoreItem = ((gFieldStatuses & STATUS_FIELD_MAGIC_ROOM) || ability == ABILITY_KLUTZ);
    if (gBattleMons[battler].status1 & STATUS1_ANY)
        return FALSE;
    if (IS_BATTLER_ANY_TYPE(battler, TYPE_POISON, TYPE_STEEL))
        return FALSE;
    if (ability == ABILITY_IMMUNITY || ability == ABILITY_MOON_ATTUNED || ability == ABILITY_ROCKY_CARAPACE || ability == ABILITY_RAPID_RUNNER
     || AI_IsAbilityOnSide(battler, ABILITY_PASTEL_VEIL))
        return FALSE;
    if ((heldItemEffect == HOLD_EFFECT_HEAVY_DUTY_BOOTS || heldItemEffect == HOLD_EFFECT_CURE_PSN || heldItemEffect == HOLD_EFFECT_CURE_STATUS) && !ignoreItem)
        return FALSE;
    if (!AI_IsBattlerGrounded(battler))
        return FALSE;
    if (IsMistyTerrainAffected(battler, ability, heldItemEffect, AI_GetSwitchinTerrain(battler)))
        return FALSE;
    if (IsLeafGuardProtected(battler, ability))
        return FALSE;
    if (IsShieldsDownProtected(battler, ability))
        return FALSE;
    if (IsFlowerVeilProtected(battler))
        return FALSE;
    if (IsSafeguardProtected(opposingBattler, battler, gAiLogicData->abilities[opposingBattler]))
        return FALSE;
    return TRUE;
}

static inline bool32 SetSwitchinAndSwitch(enum BattlerId battler, enum PartySlot switchinId)
{
    gBattleStruct->AI_monToSwitchIntoId[battler] = switchinId;
    return TRUE;
}

static bool32 AI_DoesChoiceEffectBlockMove(enum BattlerId battler, enum Move move)
{
    // Choice locked into something else
    if (gAiLogicData->lastUsedMove[battler] != MOVE_NONE && gAiLogicData->lastUsedMove[battler] != move
    && (IsHoldEffectChoice(GetBattlerHoldEffect(battler) && IsBattlerItemEnabled(battler))
        || HasAbilityChoiceLock(gAiLogicData->abilities[battler])))
        return TRUE;
    return FALSE;
}

inline bool32 CanBattlerWin1v1(u32 hitsToKOAI, u32 hitsToKOPlayer, bool32 isBattlerFirst)
{
    // Player's best move deals 0 damage
    if (hitsToKOAI == 0 && hitsToKOPlayer > 0)
        return TRUE;

    // AI's best move deals 0 damage
    if (hitsToKOPlayer == 0 && hitsToKOAI > 0)
        return FALSE;

    // Neither mon can damage the other
    if (hitsToKOPlayer == 0 && hitsToKOAI == 0)
        return FALSE;

    // Different KO thresholds depending on who goes first
    if (isBattlerFirst)
    {
        if (hitsToKOAI >= hitsToKOPlayer)
            return TRUE;
    }
    else
    {
        if (hitsToKOAI > hitsToKOPlayer)
            return TRUE;
    }
    return FALSE;
}

static bool32 DoesMostSuitableSwitchinBenefitFromWish(enum BattlerId battler)
{
    struct Pokemon *party = GetBattlerParty(battler);
    u32 wishHealAmount = GetWishHealAmountForBattler(battler);
    u32 currentHp;
    u32 maxHp;
    s32 possibleHeal = wishHealAmount;

    if (gAiLogicData->mostSuitableMonId[battler] == PARTY_SLOT_NONE)
        return FALSE;

    maxHp = GetMonData(&party[gAiLogicData->mostSuitableMonId[battler]], MON_DATA_MAX_HP);
    currentHp = GetMonData(&party[gAiLogicData->mostSuitableMonId[battler]], MON_DATA_HP);

    if (possibleHeal > (s32)(maxHp - currentHp))
        possibleHeal = (s32)(maxHp - currentHp);

    return possibleHeal > (s32)(maxHp / AI_WISH_HEAL_THRESHOLD);
}

// Note that as many return statements as possible are INTENTIONALLY put after all of the loops;
// the function can take a max of about 0.06s to run, and this prevents the player from identifying
// whether the mon will switch or not by seeing how long the delay is before they select a move
static bool32 ShouldSwitchIfHasBadOdds(struct SwitchAiContext *switchContext)
{
    // Only use this if AI_FLAG_SMART_SWITCHING is set for the trainer
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // Double Battles aren't included in AI_FLAG_SMART_MON_CHOICE. Defaults to regular switch in logic
    if (IsDoubleBattle())
        return FALSE;

    // Check if current mon can 1v1 in spite of bad matchup, and don't switch out if it can
    if (switchContext->canBattlerWin1v1)
        return FALSE;

    // If we don't have any other viable options, don't switch out
    if (gAiLogicData->mostSuitableMonId[switchContext->battler] == PARTY_SLOT_NONE)
        return FALSE;

    // Start assessing whether or not mon has bad odds
    // Jump straight to switching out in cases where mon gets OHKO'd
    if ((switchContext->battlerGetsOHKOd && !switchContext->canBattlerWin1v1) && (gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 2 // And the current mon has at least 1/2 their HP, or 1/4 HP and Regenerator
            || (gAiLogicData->abilities[switchContext->battler] == ABILITY_REGENERATOR && gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 4)))
    {
        // 50% chance to stay in regardless
        if (RandomPercentage(RNG_AI_SWITCH_HASBADODDS, (100 - GetSwitchChance(SHOULD_SWITCH_HASBADODDS))) && !gAiLogicData->aiPredictionInProgress)
            return FALSE;

        // Switch mon out
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    // General bad type matchups have more wiggle room
    if (switchContext->typeMatchup > UQ_4_12(2.0)) // If the player has favourable offensive matchup (2.0 is neutral, this must be worse)
    {
        if (!switchContext->hasEffectiveMove // If the AI doesn't have a super effective move
        && (gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 2 // And the current mon has at least 1/2 their HP, or 1/4 HP and Regenerator
            || (gAiLogicData->abilities[switchContext->battler] == ABILITY_REGENERATOR
            && gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 4)))
        {
            // Then check if they have an important status move, which is worth using even in a bad matchup
            if (switchContext->hasImportantStatusMove)
                return FALSE;

            // 50% chance to stay in regardless
            if (RandomPercentage(RNG_AI_SWITCH_HASBADODDS, (100 - GetSwitchChance(SHOULD_SWITCH_HASBADODDS))) && !gAiLogicData->aiPredictionInProgress)
                return FALSE;

            // Switch mon out
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }
    }
    return FALSE;
}

static bool32 ShouldSwitchIfTruant(struct SwitchAiContext *switchContext)
{
    // Switch if mon with truant is bodied by Protect or invulnerability spam
    if (gAiLogicData->abilities[switchContext->battler] == ABILITY_TRUANT
        && IsTruantMonVulnerable(switchContext->battler, switchContext->opposingBattler)
        && gBattleMons[switchContext->battler].volatiles.truantToggle
        && gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 2
        && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE)
    {
        if (RandomPercentage(RNG_AI_SWITCH_TRUANT, GetSwitchChance(SHOULD_SWITCH_TRUANT)))
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }
    return FALSE;
}

static u32 FindMonWithMoveOfEffectiveness(struct SwitchAiContext *switchContext, uq4_12_t effectiveness)
{
    enum Move move;
    u32 superEffectiveIds = 0;

    // Find a Pokémon in the party that has a super effective move.
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        if(!(switchContext->eligiblePartyMons & (1u << monIndex)))
            continue;

        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            move = GetMonData(&switchContext->party[monIndex], MON_DATA_MOVE1 + moveIndex);
            if (move != MOVE_NONE && AI_GetMoveEffectiveness(move, switchContext->battler, switchContext->opposingBattler) >= effectiveness && GetMovePower(move) != 0)
            {
                superEffectiveIds |= (1u << monIndex);
            }
        }
    }

    if (superEffectiveIds != 0)
        return SetSwitchinAndSwitch(switchContext->battler, GetSwitchinCandidate(superEffectiveIds, switchContext));

    return FALSE; // There is not a single Pokémon in the party that has a move with this effectiveness threshold
}

static bool32 CanMoveAffectTarget(struct DamageContext *ctx, enum MoveSlot moveIndex)
{
    if (ctx->move != MOVE_NONE
        && gAiLogicData->effectiveness[ctx->battlerAtk][ctx->battlerDef][moveIndex] > UQ_4_12(0.0)
        && !AI_CanMoveBeBlockedByTarget(ctx))
        return TRUE;
    return FALSE;
}

static bool32 IsMoveBad(struct DamageContext *ctx, enum MoveSlot moveIndex)
{
    if (CanMoveAffectTarget(ctx, moveIndex))
        return FALSE;
    if (!ALL_MOVES_BAD_STATUS_MOVES_BAD || GetMovePower(ctx->move) != 0) // If using ALL_MOVES_BAD_STATUS_MOVES_BAD, then need power to be non-zero
        return TRUE;
    return FALSE;
}

static bool32 ShouldSwitchIfAllMovesBad(struct SwitchAiContext *switchContext)
{
    struct DamageContext ctx = {0};
    ctx.battlerAtk = switchContext->battler;
    ctx.battlerDef = switchContext->opposingBattler;
    ctx.aiCalc = TRUE;
    ctx.weather = AI_GetWeather();
    ctx.terrain = gFieldTimers.terrain; // Should check current terrain
    ctx.abilities[ctx.battlerAtk] = gAiLogicData->abilities[ctx.battlerAtk];
    ctx.abilities[ctx.battlerDef] = gAiLogicData->abilities[ctx.battlerDef];
    ctx.holdEffects[ctx.battlerAtk] = gAiLogicData->holdEffects[ctx.battlerAtk];
    ctx.holdEffects[ctx.battlerDef] = gAiLogicData->holdEffects[ctx.battlerDef];

    // Switch if no moves affect opponents
    if (IsDoubleBattle())
    {
        enum BattlerId opposingPartner = GetPartnerBattler(switchContext->opposingBattler);
        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            ctx.move = ctx.chosenMove = gBattleMons[switchContext->battler].moves[moveIndex];
            ctx.moveType = GetBattleMoveType(ctx.move);
            // Check if move is bad in the context of both opposing battlers
            if (!IsMoveBad(&ctx, moveIndex))
            {
                return FALSE;
            }
            else
            {
                // Set partner data in ctx
                ctx.battlerDef = opposingPartner;
                ctx.abilities[ctx.battlerDef] = gAiLogicData->abilities[ctx.battlerDef];
                ctx.holdEffects[ctx.battlerDef] = gAiLogicData->holdEffects[ctx.battlerDef];
                if (!IsMoveBad(&ctx, moveIndex))
                    return FALSE;
                // Restore opposing battler for next move check
                ctx.battlerDef = switchContext->opposingBattler;
            }
        }
    }
    else
    {
        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            ctx.move = ctx.chosenMove = gBattleMons[switchContext->battler].moves[moveIndex];
            ctx.moveType = GetBattleMoveType(ctx.move);
            if (!IsMoveBad(&ctx, moveIndex))
                return FALSE;
        }
    }

    if (RandomPercentage(RNG_AI_SWITCH_ALL_MOVES_BAD, GetSwitchChance(SHOULD_SWITCH_ALL_MOVES_BAD))
        && (gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE || !ALL_MOVES_BAD_NEEDS_GOOD_SWITCHIN))
    {
        if (gAiLogicData->mostSuitableMonId[switchContext->battler] == PARTY_SLOT_NONE) // No good candidate mons, find any one that can deal damage
            return FindMonWithMoveOfEffectiveness(switchContext, UQ_4_12(1.0));
        else // Good candidate mon, send that in
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    return FALSE;
}

static bool32 ShouldSwitchToSpeedySentry(struct SwitchAiContext *ctx)
{
    if (!(gAiThinkingStruct->aiFlags[ctx->battler] & AI_FLAG_SMART_SWITCHING)
     || !IsMoveValid(ctx->incomingMove) || IsBattleMoveStatus(ctx->incomingMove)
     || IsBattlerAlly(ctx->battler, ctx->opposingBattler)
     || (gAiLogicData->abilities[ctx->battler] == ABILITY_SPEEDY_SENTRY && !GetBattlerPartyState(ctx->battler)->speedySentryUsed))
        return FALSE;

    for (enum PartySlot slot = PARTY_SLOT_0; slot < ctx->lastId; slot++)
    {
        if (!(ctx->eligiblePartyMons & (1u << slot))
         || ctx->party[slot].box.data.heldItem != ITEM_APEX_METEORITE
         || gBattleStruct->partyState[GetBattlerTrainer(ctx->battler)][slot].speedySentryUsed
         || GetPartyMonAbilityForSwitchCalc(ctx->battler, slot, &ctx->party[slot]) != ABILITY_SPEEDY_SENTRY)
            continue;

        struct BattlePokemon savedMon = gBattleMons[ctx->battler];
        enum Ability savedAbility = gAiLogicData->abilities[ctx->battler];
        enum HoldEffect savedHoldEffect = gAiLogicData->holdEffects[ctx->battler];
        enum Item savedItem = gAiLogicData->items[ctx->battler];
        PokemonToBattleMon(&ctx->party[slot], &gBattleMons[ctx->battler]);
        CopyMonAbilityAndTypesToBattleMon(ctx->battler, &ctx->party[slot]);
        gAiLogicData->abilities[ctx->battler] = ABILITY_SPEEDY_SENTRY;
        gAiLogicData->items[ctx->battler] = gBattleMons[ctx->battler].item;
        gAiLogicData->holdEffects[ctx->battler] = GetItemHoldEffect(gBattleMons[ctx->battler].item);
        struct DamageContext damage = {0};
        damage.aiCalc = TRUE;
        damage.battlerAtk = ctx->opposingBattler;
        damage.battlerDef = ctx->battler;
        damage.move = damage.chosenMove = ctx->incomingMove;
        damage.moveType = GetDynamicMoveType(GetBattlerMon(ctx->opposingBattler), ctx->incomingMove,
            ctx->opposingBattler, gAiLogicData->abilities[ctx->opposingBattler], gAiLogicData->holdEffects[ctx->opposingBattler], MON_IN_BATTLE);
        damage.weather = AI_GetWeather();
        damage.terrain = gFieldTimers.terrain;
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        {
            damage.abilities[battler] = gAiLogicData->abilities[battler];
            damage.holdEffects[battler] = gAiLogicData->holdEffects[battler];
        }
        bool32 canIntercept = !AI_CanMoveBeBlockedByTarget(&damage)
            && CalcTypeEffectivenessMultiplier(&damage) > UQ_4_12(1.0)
            && GetSwitchinHazardsDamage(ctx->battler) < gBattleMons[ctx->battler].hp;
        gBattleMons[ctx->battler] = savedMon;
        gAiLogicData->abilities[ctx->battler] = savedAbility;
        gAiLogicData->holdEffects[ctx->battler] = savedHoldEffect;
        gAiLogicData->items[ctx->battler] = savedItem;
        if (canIntercept)
            return SetSwitchinAndSwitch(ctx->battler, slot);
    }
    return FALSE;
}

static bool32 ShouldSwitchIfWonderGuard(struct SwitchAiContext *switchContext)
{
    if (IsDoubleBattle())
        return FALSE;

    if (!HasWonderGuardAbility(gAiLogicData->abilities[switchContext->opposingBattler]))
        return FALSE;

    // Check if Pokémon has a super effective move.
    if (CanUseSuperEffectiveMoveAgainstOpponent(switchContext->battler, switchContext->opposingBattler))
        return FALSE;

    if (RandomPercentage(RNG_AI_SWITCH_WONDER_GUARD, GetSwitchChance(SHOULD_SWITCH_WONDER_GUARD)))
    {
        if (gAiLogicData->mostSuitableMonId[switchContext->battler] == PARTY_SLOT_NONE) // No good candidate mons, find any one that can deal damage
            return FindMonWithMoveOfEffectiveness(switchContext, UQ_4_12(2.0));
        else // Good candidate mon, send that in
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    return FALSE;
}

static bool32 FindMonThatAbsorbsOpponentsMove(struct SwitchAiContext *switchContext)
{
    u8 numAbsorbingAbilities = 0;
    enum Ability absorbingTypeAbilities[13]; // Max needed for type + move property absorbers
    enum Ability partyMonAbility;

    enum Type incomingType  = GetDynamicMoveType(
                                    GetBattlerMon(switchContext->opposingBattler),
                                    switchContext->incomingMove,
                                    switchContext->opposingBattler,
                                    gAiLogicData->abilities[switchContext->opposingBattler],
                                    gAiLogicData->holdEffects[switchContext->opposingBattler],
                                    MON_IN_BATTLE
                                );

    if (incomingType == TYPE_NONE)
        incomingType = GetMoveType(switchContext->incomingMove);

    if (IsHighVoltageElectricMove(gAiLogicData->abilities[switchContext->opposingBattler], incomingType))
        return FALSE;

    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;
    if (gBattleStruct->prevTurnSpecies[switchContext->battler] != gBattleMons[switchContext->battler].species && !(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_PREDICT_MOVE)) // AI mon has changed, player's behaviour no longer reliable; override this if using AI_FLAG_PREDICT_MOVE
        return FALSE;
    if (CanUseSuperEffectiveMoveAgainstOpponents(switchContext->battler, switchContext->opposingBattler) && (RandomPercentage(RNG_AI_SWITCH_ABSORBING_STAY_IN, STAY_IN_ABSORBING_PERCENTAGE) || gAiLogicData->aiPredictionInProgress))
        return FALSE;
    if (AreStatsRaised(switchContext->battler))
        return FALSE;
    bool32 ignoresAbilities = IsMoldBreakerTypeAbility(switchContext->opposingBattler, gAiLogicData->abilities[switchContext->opposingBattler], switchContext->incomingMove);
    if (switchContext->canBattlerWin1v1)
        return FALSE;

    // Create an array of possible absorb abilities so the AI considers all of them
    if (incomingType == TYPE_FIRE)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_FLASH_FIRE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_CLAWS_ABLAZE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_WELL_BAKED_BODY;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_STEAM_ENGINE;
    }
    if (incomingType == TYPE_WATER)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_WATER_ABSORB;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_MUD_WALLOWING;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_HYPERBUOYANT;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_ACTUALLY_A_TREE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_DRY_SKIN;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_INNER_FURNACE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_WATER_COMPACTION;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_STEAM_ENGINE;
        if (GetConfig(B_REDIRECT_ABILITY_IMMUNITY) >= GEN_5)
            absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_STORM_DRAIN;
    }
    if (incomingType == TYPE_ELECTRIC)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_VOLT_ABSORB;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_MOTOR_DRIVE;
        if (GetConfig(B_REDIRECT_ABILITY_IMMUNITY) >= GEN_5)
            absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_LIGHTNING_ROD;
    }
    if ((incomingType == TYPE_POISON || incomingType == TYPE_BUG)
     && GetMoveTarget(switchContext->incomingMove) != TARGET_OPPONENTS_FIELD
     && GetMoveTarget(switchContext->incomingMove) != TARGET_USER)
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_STICKY_SPRAY;
    if (incomingType == TYPE_PSYCHIC)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_NO_THOUGHTS;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_TOTAL_ZEN;
    }
    if (incomingType == TYPE_FAIRY)
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_UMBRAL_THIRST;
    if (incomingType == TYPE_GRASS)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_SAP_SIPPER;
    }
    if (incomingType == TYPE_GROUND)
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_EARTH_EATER;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_MUD_WALLOWING;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_EARTHEN_MOTHER;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_LEVITATE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_EVIL_TRICKSTER;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_EELEVATE;
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_MAGLEV_POLARITY;
    }
    if (IsSoundMove(switchContext->incomingMove))
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_SOUNDPROOF;
    }
    if (IsBallisticMove(switchContext->incomingMove))
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_BULLETPROOF;
    }
    if (IsWindMove(switchContext->incomingMove))
    {
        absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_WIND_RIDER;
    }
    if (IsPowderMove(switchContext->incomingMove))
    {
        if (GetConfig(B_POWDER_OVERCOAT) >= GEN_6)
            absorbingTypeAbilities[numAbsorbingAbilities++] = ABILITY_OVERCOAT;
    }
    if (numAbsorbingAbilities == 0)
    {
        return FALSE;
    }

    // Check current mon for all absorbing abilities
    for (u32 absorbingAbilityIndex = 0; absorbingAbilityIndex < numAbsorbingAbilities; absorbingAbilityIndex++)
    {
        enum Ability absorbingAbility = absorbingTypeAbilities[absorbingAbilityIndex];
        enum Ability currentAbility = gAiLogicData->abilities[switchContext->battler];
        if (currentAbility == absorbingAbility || (absorbingAbility == ABILITY_STORM_DRAIN && HasStormDrainAbility(currentAbility)))
            return FALSE;
    }

    // Check party for mon with ability that absorbs move
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        if (!(switchContext->eligiblePartyMons & (1u << monIndex)))
            continue;

        partyMonAbility = GetPartyMonAbilityForSwitchCalc(switchContext->battler, monIndex, &switchContext->party[monIndex]);

        for (u32 absorbingAbilityIndex = 0; absorbingAbilityIndex < numAbsorbingAbilities; absorbingAbilityIndex++)
        {
            enum Ability absorbingAbility = absorbingTypeAbilities[absorbingAbilityIndex];
            // Found a mon
            if ((!ignoresAbilities || !gAbilitiesInfo[partyMonAbility].breakable)
             && (absorbingAbility == partyMonAbility || (absorbingAbility == ABILITY_STORM_DRAIN && HasStormDrainAbility(partyMonAbility)))
             && RandomPercentage(RNG_AI_SWITCH_ABSORBING, GetSwitchChance(SHOULD_SWITCH_ABSORBS_MOVE)))
                return SetSwitchinAndSwitch(switchContext->battler, monIndex);
        }
    }
    return FALSE;
}

// Ideally this is replaced with predicted moves being factored into switchin 1v1 calcs instead, and this can be seen as a "free" switch there; future work :)
static bool32 ShouldSwitchIfOpponentChargingOrInvulnerable(struct SwitchAiContext *switchContext)
{
    enum BattleMoveEffects effect = GetMoveEffect(switchContext->incomingMove);

    if (IsDoubleBattle() || !(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // Two-turn attacks that charge without entering semi-invulnerable state (e.g. Solar Beam).
    // First turn of Fly/Dive/Bounce/Sky Drop: move is selected this turn but user is not yet semi-invulnerable.
    // Opponent is already semi-invulnerable.
    if (!(IsTwoTurnNotSemiInvulnerableMove(switchContext->opposingBattler, switchContext->incomingMove)
        || ((effect == EFFECT_SEMI_INVULNERABLE || effect == EFFECT_SKY_DROP) && !IsSemiInvulnerable(switchContext->opposingBattler, CHECK_ALL))
        || IsSemiInvulnerable(switchContext->opposingBattler, CHECK_ALL)))
    {
        return FALSE;
    }

    if (switchContext->canBattlerWin1v1)
        return FALSE;

    if (gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE && RandomPercentage(RNG_AI_SWITCH_FREE_TURN, GetSwitchChance(SHOULD_SWITCH_FREE_TURN)))
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

    return FALSE;
}

static bool32 ShouldSwitchIfTrapperInParty(struct SwitchAiContext *switchContext)
{
    enum Ability partyMonAbility;

    // Only use this if AI_FLAG_SMART_SWITCHING is set for the trainer
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // Check if opposing battler is already trapped
    if (IsBattlerTrapped(switchContext->battler, switchContext->opposingBattler))
        return FALSE;

    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        if (!(switchContext->eligiblePartyMons & (1u << monIndex)))
            continue;

        partyMonAbility = GetPartyMonAbilityForSwitchCalc(switchContext->battler, monIndex, &switchContext->party[monIndex]);

        if (AI_CanSwitchinAbilityTrapOpponent(partyMonAbility, switchContext->battler, switchContext->opposingBattler)
         || (partyMonAbility == ABILITY_TRACE
          && !gAbilitiesInfo[gAiLogicData->abilities[switchContext->opposingBattler]].cantBeTraced
          && AI_CanSwitchinAbilityTrapOpponent(gAiLogicData->abilities[switchContext->opposingBattler], switchContext->battler, switchContext->opposingBattler)))
        {
            // If mon in slot i is the most suitable switchin candidate, then it's a trapper than wins 1v1
            if (monIndex == gAiLogicData->mostSuitableMonId[switchContext->battler] && RandomPercentage(RNG_AI_SWITCH_TRAPPER, GetSwitchChance(SHOULD_SWITCH_TRAPPER)))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }
    }
    return FALSE;
}

static bool32 ShouldSwitchIfBadlyStatused(struct SwitchAiContext *switchContext)
{
    bool32 switchMon = FALSE;
    enum Ability monAbility = gAiLogicData->abilities[switchContext->battler];
    enum HoldEffect holdEffect = gAiLogicData->holdEffects[switchContext->battler];

    //Perish Song
    if (gBattleMons[switchContext->battler].volatiles.perishSong
        && gBattleMons[switchContext->battler].volatiles.perishSongTimer == 0
        && monAbility != ABILITY_SOUNDPROOF
        && RandomPercentage(RNG_AI_SWITCH_PERISH_SONG, GetSwitchChance(SHOULD_SWITCH_PERISH_SONG)))
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

    if (gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING)
    {
        //Yawn
        if (gBattleMons[switchContext->battler].volatiles.yawn
            && CanBeSlept(switchContext->battler, switchContext->battler, monAbility, BLOCKED_BY_SLEEP_CLAUSE)
            && gBattleMons[switchContext->battler].hp > gBattleMons[switchContext->battler].maxHP / 3
            && RandomPercentage(RNG_AI_SWITCH_YAWN, GetSwitchChance(SHOULD_SWITCH_YAWN)))
        {
            switchMon = TRUE;

            // If we don't have a good switchin, not worth switching
            if (gAiLogicData->mostSuitableMonId[switchContext->battler] == PARTY_SLOT_NONE)
                switchMon = FALSE;

            // Check if Active Pokemon can KO opponent instead of switching
            // Will still fall asleep, but take out opposing Pokemon first
            if (AiExpectsToFaintPlayer(switchContext->battler))
                switchMon = FALSE;

            // Checks to see if active Pokemon can do something against sleep
            if ((monAbility == ABILITY_NATURAL_CURE
                || monAbility == ABILITY_SHED_SKIN
                || monAbility == ABILITY_EARLY_BIRD
                || monAbility == ABILITY_SPICED_DREAMS)
                || holdEffect == (HOLD_EFFECT_CURE_SLP | HOLD_EFFECT_CURE_STATUS)
                || HasMoveWithEffect(switchContext->battler, EFFECT_SLEEP_TALK)
                || (HasMoveWithEffect(switchContext->battler, EFFECT_SNORE) && gAiLogicData->effectiveness[switchContext->battler][switchContext->opposingBattler][GetBattlerMoveIndexWithEffect(switchContext->battler, EFFECT_SNORE)] >= UQ_4_12(1.0))
                || (IsBattlerGrounded(switchContext->battler, monAbility, gAiLogicData->holdEffects[switchContext->battler])
                    && (HasMove(switchContext->battler, MOVE_MISTY_TERRAIN) || HasMove(switchContext->battler, MOVE_ELECTRIC_TERRAIN)))
                )
                switchMon = FALSE;

            // Check if Active Pokemon evasion boosted and might be able to dodge until awake
            if (gBattleMons[switchContext->battler].statStages[STAT_EVASION] > (DEFAULT_STAT_STAGE + 3)
                && !HasUnawareAbility(gAiLogicData->abilities[switchContext->opposingBattler])
                && gAiLogicData->abilities[switchContext->opposingBattler] != ABILITY_KEEN_EYE
                && !HasMindsEyeAbility(gAiLogicData->abilities[switchContext->opposingBattler])
                && (GetConfig(B_ILLUMINATE_EFFECT) >= GEN_9 && gAiLogicData->abilities[switchContext->opposingBattler] != ABILITY_ILLUMINATE)
                && !gBattleMons[switchContext->battler].volatiles.foresight
                && !gBattleMons[switchContext->battler].volatiles.miracleEye)
                switchMon = FALSE;

            if (switchMon)
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }

        // Secondary Damage
        if (!HasMagicGuardAbility(monAbility)
            && !AiExpectsToFaintPlayer(switchContext->battler)
            && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE)
        {
            //Toxic
            if (((gBattleMons[switchContext->battler].status1 & STATUS1_TOXIC_COUNTER) >= STATUS1_TOXIC_TURN(2))
                && gBattleMons[switchContext->battler].hp >= (gBattleMons[switchContext->battler].maxHP / 3)
                && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
                && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_BADLY_POISONED, GetSwitchChance(SHOULD_SWITCH_BADLY_POISONED_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_BADLY_POISONED, GetSwitchChance(SHOULD_SWITCH_BADLY_POISONED))))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

            //Cursed
            if (gBattleMons[switchContext->battler].volatiles.cursed
                && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_CURSED, GetSwitchChance(SHOULD_SWITCH_CURSED_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_CURSED, GetSwitchChance(SHOULD_SWITCH_CURSED))))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

            //Nightmare
            if (gBattleMons[switchContext->battler].volatiles.nightmare
                && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_NIGHTMARE, GetSwitchChance(SHOULD_SWITCH_NIGHTMARE_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_NIGHTMARE, GetSwitchChance(SHOULD_SWITCH_NIGHTMARE))))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

            //Leech Seed
            if (gBattleMons[switchContext->battler].volatiles.leechSeed
                && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_SEEDED, GetSwitchChance(SHOULD_SWITCH_SEEDED_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_SEEDED, GetSwitchChance(SHOULD_SWITCH_SEEDED))))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }

        // Infatuation
        if (gBattleMons[switchContext->battler].volatiles.infatuation
            && !AiExpectsToFaintPlayer(switchContext->battler)
            && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
            && RandomPercentage(RNG_AI_SWITCH_INFATUATION, GetSwitchChance(SHOULD_SWITCH_INFATUATION)))
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    return FALSE;
}

static bool32 CanPalafinZeroSafelyUseHitEscape(enum BattlerId battlerAtk, enum Move move)
{
    u32 moveIndex;
    bool32 hasValidTarget = FALSE;
    bool32 isFasterThanAll = TRUE;
    bool32 absorberOnField = FALSE;
    enum Type moveType;

    if (gBattleMons[battlerAtk].species != SPECIES_PALAFIN_ZERO
     || gAiLogicData->abilities[battlerAtk] != ABILITY_ZERO_TO_HERO)
        return FALSE;

    if (GetMoveEffect(move) != EFFECT_HIT_ESCAPE)
        return FALSE;

    moveIndex = GetMoveIndex(battlerAtk, move);
    if (moveIndex >= MAX_MON_MOVES)
        return FALSE;

    moveType = GetBattleMoveType(move);
    if ((moveType == TYPE_WATER && (AI_GetWeather() & B_WEATHER_SUN_PRIMAL))
     || (moveType == TYPE_FIRE && (AI_GetWeather() & B_WEATHER_RAIN_PRIMAL)))
        return FALSE;

    struct DamageContext ctx = {0};
    ctx.aiCalc = TRUE;
    ctx.battlerAtk = battlerAtk;
    ctx.move = ctx.chosenMove = move;
    ctx.moveType = moveType;
    ctx.weather = GetWeather();
    ctx.terrain = gFieldTimers.terrain; // Curr terrain check
    ctx.holdEffects[ctx.battlerAtk] = gAiLogicData->holdEffects[battlerAtk];
    ctx.abilities[ctx.battlerAtk] = gAiLogicData->abilities[battlerAtk];

    for (enum BattlerId battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
    {
        if (!IsBattlerAlive(battlerDef) || IsBattlerAlly(battlerDef, battlerAtk))
            continue;

        enum Ability abilityDef = AI_GetMoldBreakerSanitizedAbility(
            battlerAtk,
            gAiLogicData->abilities[battlerAtk],
            gAiLogicData->abilities[battlerDef],
            gAiLogicData->holdEffects[battlerDef],
            move
        );

        ctx.battlerDef = battlerDef;
        ctx.holdEffects[ctx.battlerDef] = gAiLogicData->holdEffects[battlerDef];
        ctx.abilities[ctx.battlerDef] = abilityDef;

        if (AI_CanMoveBeBlockedByTarget(&ctx))
        {
            if ((moveType == TYPE_WATER && HasStormDrainAbility(abilityDef))
             || (moveType == TYPE_ELECTRIC && abilityDef == ABILITY_LIGHTNING_ROD))
                absorberOnField = TRUE;
            gAiLogicData->effectiveness[battlerAtk][battlerDef][moveIndex] = UQ_4_12(0.0);
            continue;
        }

        if (gAiLogicData->effectiveness[battlerAtk][battlerDef][moveIndex] > UQ_4_12(0.0))
        {
            enum Move predictedMove = GetPredictedMove(battlerAtk, battlerDef, gAiLogicData);

            hasValidTarget = TRUE;
            if (!AI_IsFaster(battlerAtk, battlerDef, move, predictedMove, CONSIDER_PRIORITY))
                isFasterThanAll = FALSE;
        }
    }

    if (absorberOnField || !hasValidTarget)
        return FALSE; // Can't meaningfully use a hit escape move

    return isFasterThanAll;
}

static bool32 IsOpponentPhysicalAttacker(enum BattlerId battler, enum BattlerId opposingBattler)
{
    if (!IsBattlerAlive(opposingBattler))
        return FALSE;

    if (GetBestDmgFromBattler(opposingBattler, battler, AI_DEFENDING) > 0 && HasPhysicalBestMove(opposingBattler, battler, AI_DEFENDING))
        return TRUE;

    enum Move incomingMove = GetIncomingMove(battler, opposingBattler, gAiLogicData);
    return IsMoveValid(incomingMove)
        && GetBattleMoveCategory(incomingMove) == DAMAGE_CATEGORY_PHYSICAL;
}

static bool32 CanIntimidateLowerOpponentAtk(enum BattlerId battler, enum BattlerId opposingBattler)
{
    enum Ability abilityDef = gAiLogicData->abilities[opposingBattler];

    // If Attack is already at -2 or lower, repeated Intimidate cycles aren't worth it.
    if (gBattleMons[opposingBattler].statStages[STAT_ATK] <= DEFAULT_STAT_STAGE - 2)
        return FALSE;

    if (gBattleMons[opposingBattler].volatiles.substitute)
        return FALSE;

    if (gAiLogicData->holdEffects[opposingBattler] == HOLD_EFFECT_CLEAR_AMULET)
        return FALSE;

    if (gSideStatuses[GetBattlerSide(opposingBattler)] & SIDE_STATUS_MIST)
        return FALSE;

    if (IS_BATTLER_OF_TYPE(opposingBattler, TYPE_GRASS) && AI_IsAbilityOnSide(opposingBattler, ABILITY_FLOWER_VEIL))
        return FALSE;

    switch (abilityDef)
    {
    case ABILITY_GLORIOUS_MANE:
        if (IsBattlerAtMaxHp(opposingBattler))
            return FALSE;
        break;
    case ABILITY_PIERCING_BEAK:
    case ABILITY_HYPER_CUTTER:
    case ABILITY_BIG_MEATY_CLAWS:
    case ABILITY_CLEAR_BODY:
    case ABILITY_AQUA_HERITAGE:
    case ABILITY_FURIOUS_CHARGE:
    case ABILITY_FULL_METAL_BODY:
    case ABILITY_WHITE_SMOKE:
        return FALSE;
    default:
        break;
    }

    if (GetConfig(B_UPDATED_INTIMIDATE) >= GEN_8)
    {
        switch (abilityDef)
        {
        case ABILITY_TRUE_POWER:
        case ABILITY_INNER_FOCUS:
        case ABILITY_DECAPITATOR:
        case ABILITY_SPEEDY_SENTRY:
        case ABILITY_HYPERENERGETIC:
        case ABILITY_SCRAPPY:
        case ABILITY_BLAZING_TRICKSTER:
        case ABILITY_DOUBLE_TEAMING:
        case ABILITY_OWN_TEMPO:
        case ABILITY_TOTAL_ZEN:
        case ABILITY_OBLIVIOUS:
        case ABILITY_NO_THOUGHTS:
            return FALSE;
        default:
            break;
        }
    }

    return TRUE;
}

static bool32 ShouldSwitchIfIntimidateBenefit(struct SwitchAiContext *switchContext)
{
    // Keep Intimidate cycling behavior restricted to smart-switching AI
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    enum BattlerId opposingPartner = GetPartnerBattler(switchContext->opposingBattler);
    bool32 hasValidTarget = FALSE;

    if (IsBattlerAlive(switchContext->opposingBattler))
    {
        enum Ability abilityDef = gAiLogicData->abilities[switchContext->opposingBattler];
        bool32 canLowerAtk = CanIntimidateLowerOpponentAtk(switchContext->battler, switchContext->opposingBattler);

        if (canLowerAtk && (DoesIntimidateRaiseStats(abilityDef) || abilityDef == ABILITY_MIRROR_ARMOR))
            return FALSE;
        if (canLowerAtk && IsOpponentPhysicalAttacker(switchContext->battler, switchContext->opposingBattler))
            hasValidTarget = TRUE;
    }

    if (IsDoubleBattle() && IsBattlerAlive(opposingPartner))
    {
        enum Ability abilityDef = gAiLogicData->abilities[opposingPartner];
        bool32 canLowerAtk = CanIntimidateLowerOpponentAtk(switchContext->battler, opposingPartner);

        if (canLowerAtk && (DoesIntimidateRaiseStats(abilityDef) || abilityDef == ABILITY_MIRROR_ARMOR))
            return FALSE;
        if (canLowerAtk && IsOpponentPhysicalAttacker(switchContext->battler, opposingPartner))
            hasValidTarget = TRUE;
    }

    return hasValidTarget;
}

static bool32 ShouldSwitchIfGuardiansGrowlBenefit(struct SwitchAiContext *ctx)
{
    if (!(gAiThinkingStruct->aiFlags[ctx->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;
    bool32 benefit = FALSE;
    for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
    {
        if (IsBattlerAlly(ctx->battler, foe) || !IsBattlerAlive(foe))
            continue;
        bool32 atk = AI_CanGuardiansGrowlLowerStat(ctx->battler, foe, STAT_ATK);
        bool32 spa = AI_CanGuardiansGrowlLowerStat(ctx->battler, foe, STAT_SPATK);
        enum Ability ability = gAiLogicData->abilities[foe];
        if ((atk || spa) && (DoesIntimidateRaiseStats(ability) || ability == ABILITY_MIRROR_ARMOR))
            return FALSE;
        if (ability == ABILITY_GUARD_DOG)
            return FALSE;
        if (atk && gBattleMons[foe].statStages[STAT_ATK] > DEFAULT_STAT_STAGE - 2 && IsOpponentPhysicalAttacker(ctx->battler, foe))
            benefit = TRUE;
        if (spa && gBattleMons[foe].statStages[STAT_SPATK] > DEFAULT_STAT_STAGE - 2 && HasMoveWithCategory(foe, DAMAGE_CATEGORY_SPECIAL))
            benefit = TRUE;
    }
    return benefit;
}

static bool32 ShouldSwitchIfAbilityBenefit(struct SwitchAiContext *switchContext)
{
    enum BattlerId battler = switchContext->battler;
    enum Ability ability = gAiLogicData->abilities[battler];
    if (GetBattlerIChooseYouBall(battler, ability) == BALL_CHERISH)
    {
        if (gAiLogicData->mostSuitableMonId[battler] != PARTY_SLOT_NONE
         && (gBattleMons[battler].hp <= GetBattlerMaxHP(battler) / 2 || gBattleMons[battler].status1)
         && RandomPercentage(RNG_AI_SWITCH_REGENERATOR, GetSwitchChance(switchContext->hasStatRaised
             ? SHOULD_SWITCH_REGENERATOR_STATS_RAISED : SHOULD_SWITCH_REGENERATOR)))
            return SetSwitchinAndSwitch(battler, PARTY_SLOT_NONE);
        return FALSE;
    }
    //Check if ability is blocked
    if (gBattleMons[switchContext->battler].volatiles.gastroAcid
        || IsNeutralizingGasOnField())
        return FALSE;

    switch (gAiLogicData->abilities[switchContext->battler])
    {
    case ABILITY_NATURAL_CURE:
        //Attempt to cure bad ailment
        if (gBattleMons[switchContext->battler].status1 & (STATUS1_SLEEP | STATUS1_FREEZE | STATUS1_TOXIC_POISON)
            && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
            && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_NATURAL_CURE, GetSwitchChance(SHOULD_SWITCH_NATURAL_CURE_STRONG_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_NATURAL_CURE, GetSwitchChance(SHOULD_SWITCH_NATURAL_CURE_STRONG))))
            break;
        //Attempt to cure lesser ailment
        if ((gBattleMons[switchContext->battler].status1 & STATUS1_ANY)
            && (gBattleMons[switchContext->battler].hp >= gBattleMons[switchContext->battler].maxHP / 2)
            && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
            && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_NATURAL_CURE, GetSwitchChance(SHOULD_SWITCH_NATURAL_CURE_WEAK_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_NATURAL_CURE, GetSwitchChance(SHOULD_SWITCH_NATURAL_CURE_WEAK))))
            break;

        return FALSE;

    case ABILITY_REGENERATOR:
        //Don't switch if ailment
        if (gBattleMons[switchContext->battler].status1 & STATUS1_ANY)
            return FALSE;
        if ((gBattleMons[switchContext->battler].hp <= ((gBattleMons[switchContext->battler].maxHP * 2) / 3))
             && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
             && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_REGENERATOR, GetSwitchChance(SHOULD_SWITCH_REGENERATOR_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_REGENERATOR, GetSwitchChance(SHOULD_SWITCH_REGENERATOR))))
            break;

        return FALSE;

    case ABILITY_GUARDIANS_GROWL:
    case ABILITY_FEROCIOUS_FANGS:
    case ABILITY_SCAREDY_MAW:
    case ABILITY_INTIMIDATE:
    case ABILITY_AERIAL_TERROR:
    case ABILITY_FURIOUS_CHARGE:
    case ABILITY_MINDLESS_RAMPAGE:
        // TODO: In ShouldSwitch cleanup, gate Intimidate cycling behind "stay in instead if the current mon wins the 1v1" to avoid duplicating Bad Odds logic here.
        if ((gAiLogicData->abilities[switchContext->battler] == ABILITY_GUARDIANS_GROWL ? ShouldSwitchIfGuardiansGrowlBenefit(switchContext) : ShouldSwitchIfIntimidateBenefit(switchContext))
            && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE
            && (switchContext->hasStatRaised ? RandomPercentage(RNG_AI_SWITCH_INTIMIDATE, GetSwitchChance(SHOULD_SWITCH_INTIMIDATE_STATS_RAISED)) : RandomPercentage(RNG_AI_SWITCH_INTIMIDATE, GetSwitchChance(SHOULD_SWITCH_INTIMIDATE))))
            break;

        return FALSE;

    case ABILITY_ZERO_TO_HERO:
    {
        u32 moveIndex;

        // Hero Form has already activated Zero to Hero.
        if (gBattleMons[switchContext->battler].species != SPECIES_PALAFIN_ZERO)
            return FALSE;

        moveIndex = GetBattlerMoveIndexWithEffect(switchContext->battler, EFFECT_HIT_ESCAPE);

        // Prefer a safe hit escape move over switching directly.
        if (moveIndex < MAX_MON_MOVES && CanPalafinZeroSafelyUseHitEscape(switchContext->battler, gBattleMons[switchContext->battler].moves[moveIndex]))
            return FALSE;

        // No safe pivot is available, so switch directly to transform.
        break;
    }

    default:
        return FALSE;
    }

    return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
}

// Consider switching to pass Wish to a teammate that benefits from the heal
static bool32 ShouldSwitchIfWishPassing(struct SwitchAiContext *switchContext)
{
    // Only use with smart switching flag
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // Only singles for now (consistent with ShouldSwitchIfHasBadOdds)
    if (IsDoubleBattle())
        return FALSE;

    // Check if Wish is active for this battler's position
    if (gBattleStruct->wish[switchContext->battler].counter == 0)
        return FALSE;

    if (switchContext->incomingMove != MOVE_NONE && GetMoveEffect(switchContext->incomingMove) == EFFECT_HEAL_BLOCK)
        return FALSE;

    // Current mon has good or neutral matchup - no need to switch for Wish
    if (switchContext->typeMatchup <= UQ_4_12(2.0))
        return FALSE;

    // Current mon wins 1v1 - no need to switch for Wish
    if (switchContext->canBattlerWin1v1)
        return FALSE;

    if (!DoesMostSuitableSwitchinBenefitFromWish(switchContext->battler))
        return FALSE;

    if (RandomPercentage(RNG_AI_SWITCH_WISH_PASSING, GetSwitchChance(SHOULD_SWITCH_WISH_PASSING)))
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

    return FALSE;
}

static bool32 CanUseSuperEffectiveMoveAgainstOpponent(enum BattlerId battler, enum BattlerId opposingBattler)
{
    enum Move move;

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        move = gBattleMons[battler].moves[moveIndex];
        if (move == MOVE_NONE || AI_DoesChoiceEffectBlockMove(battler, move))
            continue;

        if (gAiLogicData->effectiveness[battler][opposingBattler][moveIndex] >= UQ_4_12(2.0))
            return TRUE;
    }
    return FALSE;
}

static bool32 CanUseSuperEffectiveMoveAgainstOpponents(enum BattlerId battler, enum BattlerId opposingBattler)
{
    if (CanUseSuperEffectiveMoveAgainstOpponent(battler, opposingBattler))
        return TRUE;

    if (IsDoubleBattle() && CanUseSuperEffectiveMoveAgainstOpponent(battler, GetPartnerBattler(opposingBattler)))
        return TRUE;

    return FALSE;
}

static bool32 CanMonSurviveHazardSwitchin(struct SwitchAiContext *switchContext)
{
    u32 hazardDamage = 0, battlerHp = gBattleMons[switchContext->battler].hp;
    enum Ability ability = gAiLogicData->abilities[switchContext->battler];
    enum Move aiMove;

    if (ability == ABILITY_REGENERATOR)
        battlerHp = (battlerHp * 133) / 100; // Account for Regenerator healing

    hazardDamage = GetSwitchinHazardsDamage(switchContext->battler);

    // Battler will faint to hazards, check to see if another mon can clear them
    if (hazardDamage > battlerHp)
    {
        for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
        {
            if (!(switchContext->eligiblePartyMons & (1u << monIndex)))
                continue;

            for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
            {
                aiMove = GetMonData(&switchContext->party[monIndex], MON_DATA_MOVE1 + moveIndex);
                if (IsHazardClearingMove(aiMove)) // Have a mon that can clear the hazards, so switching out is okay
                    return TRUE;
            }
        }
        // Faints to hazards and party can't clear them, don't switch out
        return FALSE;
    }
    return TRUE;
}

static bool32 ShouldSwitchIfEncored(struct SwitchAiContext *switchContext)
{
    enum Move encoredMove = gBattleMons[switchContext->battler].volatiles.encoredMove;

    // Only use this if AI_FLAG_SMART_SWITCHING is set for the trainer
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // If not Encore'd don't switch
    if (encoredMove == MOVE_NONE)
        return FALSE;

    // Switch out if status move
    if (GetMoveCategory(encoredMove) == DAMAGE_CATEGORY_STATUS && RandomPercentage(RNG_AI_SWITCH_ENCORE, GetSwitchChance(SHOULD_SWITCH_ENCORE_STATUS)))
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

    // Stay in if effective move
    else if (gAiLogicData->effectiveness[switchContext->battler][switchContext->opposingBattler][GetMoveIndex(switchContext->battler, encoredMove)] >= UQ_4_12(2.0))
        return FALSE;

    // Switch out 50% of the time otherwise
    else if ((RandomPercentage(RNG_AI_SWITCH_ENCORE, GetSwitchChance(SHOULD_SWITCH_ENCORE_DAMAGE)) || gAiLogicData->aiPredictionInProgress) && gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE)
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);

    return FALSE;
}

static bool32 ShouldSwitchIfBadChoiceLock(struct SwitchAiContext *switchContext)
{
    enum Move choicedMove = gBattleStruct->choicedMove[switchContext->battler];

    struct DamageContext ctx = {0};
    ctx.battlerAtk = switchContext->battler;
    ctx.battlerDef = switchContext->opposingBattler;
    ctx.move = ctx.chosenMove = choicedMove;
    ctx.moveType = GetBattleMoveType(choicedMove);
    ctx.abilities[ctx.battlerAtk] = gAiLogicData->abilities[ctx.battlerAtk];
    ctx.abilities[ctx.battlerDef] = gAiLogicData->abilities[ctx.battlerDef];
    ctx.holdEffects[ctx.battlerAtk] = gAiLogicData->holdEffects[ctx.battlerAtk];
    ctx.holdEffects[ctx.battlerDef] = gAiLogicData->holdEffects[ctx.battlerDef];

    // Not locked in to anything yet, or not choiced
    if (choicedMove == MOVE_NONE)
        return FALSE;

    u32 moveIndex = GetMoveIndex(switchContext->battler, choicedMove);

    if (IsDoubleBattle())
    {
        enum BattlerId opposingPartner = GetPartnerBattler(switchContext->opposingBattler);
        if (IsHoldEffectChoice(ctx.holdEffects[ctx.battlerAtk]) && IsBattlerItemEnabled(switchContext->battler))
        {
            if (GetMoveCategory(choicedMove) == DAMAGE_CATEGORY_STATUS || !CanMoveAffectTarget(&ctx, moveIndex))
            {
                // Set partner data in ctx
                ctx.battlerDef = opposingPartner;
                ctx.abilities[ctx.battlerDef] = gAiLogicData->abilities[ctx.battlerDef];
                ctx.holdEffects[ctx.battlerDef] = gAiLogicData->holdEffects[ctx.battlerDef];
                if (!CanMoveAffectTarget(&ctx, moveIndex) && RandomPercentage(RNG_AI_SWITCH_CHOICE_LOCKED, GetSwitchChance(SHOULD_SWITCH_CHOICE_LOCKED)))
                    return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
            }
        }
    }
    else if (IsHoldEffectChoice(ctx.holdEffects[ctx.battlerAtk]) && IsBattlerItemEnabled(switchContext->battler))
    {
        if ((GetMoveCategory(choicedMove) == DAMAGE_CATEGORY_STATUS || !CanMoveAffectTarget(&ctx, moveIndex)) && RandomPercentage(RNG_AI_SWITCH_CHOICE_LOCKED, GetSwitchChance(SHOULD_SWITCH_CHOICE_LOCKED)))
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    return FALSE;
}

// AI should switch if it's become setup fodder and has something better to switch to
static bool32 ShouldSwitchIfAttackingStatsLowered(struct SwitchAiContext *switchContext)
{
    s8 attackingStage = gBattleMons[switchContext->battler].statStages[STAT_ATK];
    s8 spAttackingStage = gBattleMons[switchContext->battler].statStages[STAT_SPATK];

    // Only use this if AI_FLAG_SMART_SWITCHING is set for the trainer
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    // Physical attacker
    if (gBattleMons[switchContext->battler].attack > gBattleMons[switchContext->battler].spAttack)
    {
        // Don't switch if attack isn't below -1
        if (attackingStage > DEFAULT_STAT_STAGE - 2)
            return FALSE;
        // 50% chance if attack at -2 and have a good candidate mon
        else if (attackingStage == DEFAULT_STAT_STAGE - 2)
        {
            if (gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE && (RandomPercentage(RNG_AI_SWITCH_STATS_LOWERED, GetSwitchChance(SHOULD_SWITCH_ATTACKING_STAT_MINUS_TWO)) || gAiLogicData->aiPredictionInProgress))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }
        // If at -3 or worse, switch out regardless
        else if ((attackingStage < DEFAULT_STAT_STAGE - 2) && RandomPercentage(RNG_AI_SWITCH_STATS_LOWERED, GetSwitchChance(SHOULD_SWITCH_ATTACKING_STAT_MINUS_THREE_PLUS)))
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }

    // Special attacker
    else
    {
        // Don't switch if attack isn't below -1
        if (spAttackingStage > DEFAULT_STAT_STAGE - 2)
            return FALSE;
        // 50% chance if attack at -2 and have a good candidate mon
        else if (spAttackingStage == DEFAULT_STAT_STAGE - 2)
        {
            if (gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE && (RandomPercentage(RNG_AI_SWITCH_STATS_LOWERED, GetSwitchChance(SHOULD_SWITCH_ATTACKING_STAT_MINUS_TWO)) || gAiLogicData->aiPredictionInProgress))
                return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
        }
        // If at -3 or worse, switch out regardless
        else if ((spAttackingStage < DEFAULT_STAT_STAGE - 2) && RandomPercentage(RNG_AI_SWITCH_STATS_LOWERED, GetSwitchChance(SHOULD_SWITCH_ATTACKING_STAT_MINUS_THREE_PLUS)))
            return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }
    return FALSE;
}

bool32 ShouldSwitchIfLoses1v1(struct SwitchAiContext *switchContext)
{
    if (IsDoubleBattle())
        return FALSE;
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;
    if (gAiLogicData->mostSuitableMonId[switchContext->battler] == PARTY_SLOT_NONE)
        return FALSE;
    if (!switchContext->canBattlerWin1v1 && RandomPercentage(RNG_AI_SWITCH_LOSES_1V1, GetSwitchChance(SHOULD_SWITCH_LOSES_1V1)))
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    return FALSE;
}

bool32 ShouldSwitchDynFuncExample(struct SwitchAiContext *switchContext)
{
    // Chance to switch if trainer class is Guitarist, perhaps thematic for Jugglers
    if (GetTrainerClassFromId(TRAINER_BATTLE_PARAM.opponentA) == TRAINER_CLASS_GUITARIST
        && RandomPercentage(RNG_AI_SWITCH_DYN_FUNC, GetSwitchChance(SHOULD_SWITCH_DYN_FUNC)))
    {
        return SetSwitchinAndSwitch(switchContext->battler, PARTY_SLOT_NONE);
    }
    return FALSE;
}

void GetBestMonDynFuncExample(struct SwitchAiContext *switchContext)
{
    // If the AI has a Zigzagoon, it should send it out
    enum Species species = gBattleMons[switchContext->battler].species;
    if (species == SPECIES_ZIGZAGOON)
    {
        switchContext->dynamicSingleId = switchContext->partyMonIndex; // Tracks most recent candidate Zigzagoon
        switchContext->dynamicMultipleIds |= (1u << switchContext->partyMonIndex); // Tracks all candidate Zigzagoons
    }
}

static bool32 CanBattlerConsiderSwitch(enum BattlerId battler)
{
    if ((gBattleMons[battler].volatiles.abyssalEmbrace || gBattleMons[battler].volatiles.spikyGrip
      || gBattleMons[battler].volatiles.scalyScrapper) && !AI_CanBattlerEscape(battler))
        return FALSE;
    if (gBattleMons[battler].volatiles.wrapped)
        return FALSE;
    if (gBattleMons[battler].volatiles.escapePrevention)
        return FALSE;
    if (gBattleMons[battler].volatiles.root)
        return FALSE;
    if (IsAbilityPreventingEscape(battler))
        return FALSE;
    if (gBattleStruct->battlerState[battler].commanderSpecies)
        return FALSE;
    return TRUE;
}

void GetShouldSwitchMoveData(struct SwitchAiContext *switchContext)
{
    //Variable initialization
    enum Move *playerMoves = GetMovesArray(switchContext->opposingBattler);
    enum Move aiMove, playerMove, bestPlayerPriorityMove = MOVE_NONE, bestPlayerMove = MOVE_NONE, expectedMove = MOVE_NONE;
    enum BattleMoveEffects aiMoveEffect;
    u32 hitsToKOAI = 0, hitsToKOPlayer = 0, minHitsToKOAI = gBattleMons[switchContext->battler].hp, minHitsToKOAIPriority = gBattleMons[switchContext->battler].hp;
    bool32 isBattlerFirst, isBattlerFirstPriority;

    // Get max damage mon could take
    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        playerMove = SMART_SWITCHING_OMNISCIENT ? gBattleMons[switchContext->opposingBattler].moves[moveIndex] : playerMoves[moveIndex];
        if (playerMove != MOVE_NONE && !IsBattleMoveStatus(playerMove) && GetMoveEffect(playerMove) != EFFECT_FOCUS_PUNCH && gBattleMons[switchContext->opposingBattler].pp[moveIndex] > 0)
        {
            hitsToKOAI = GetNoOfHitsToKOBattler(switchContext->opposingBattler, switchContext->battler, moveIndex, AI_DEFENDING, CONSIDER_ENDURE);
            if (hitsToKOAI < minHitsToKOAI && !AI_DoesChoiceEffectBlockMove(switchContext->opposingBattler, playerMove))
            {
                bestPlayerMove = playerMove;
                minHitsToKOAI = hitsToKOAI;
            }
            if (AI_GetMovePriorityWithAbilities(switchContext->opposingBattler, gAiLogicData->abilities[switchContext->opposingBattler], playerMove, switchContext->battler, gAiLogicData->abilities) > 0 && hitsToKOAI < minHitsToKOAIPriority && !AI_DoesChoiceEffectBlockMove(switchContext->opposingBattler, playerMove))
            {
                bestPlayerPriorityMove = playerMove;
                minHitsToKOAIPriority = hitsToKOAI;
            }
        }
    }

    switchContext->battlerGetsOHKOd = minHitsToKOAI == 1 ? TRUE : FALSE;
    expectedMove = gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_PREDICT_MOVE ? GetIncomingMove(switchContext->battler, switchContext->opposingBattler, gAiLogicData) : bestPlayerMove;

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        aiMove = gBattleMons[switchContext->battler].moves[moveIndex];
        aiMoveEffect = GetMoveEffect(aiMove);
        if (aiMove != MOVE_NONE && gBattleMons[switchContext->battler].pp[moveIndex] > 0)
        {
            enum MoveEffect nonVolatileStatus = GetMoveNonVolatileStatus(aiMove);
            // Check if mon has an "important" status move
            if (aiMoveEffect == EFFECT_REFLECT || aiMoveEffect == EFFECT_LIGHT_SCREEN
            || aiMoveEffect == EFFECT_SPIKES || aiMoveEffect == EFFECT_TOXIC_SPIKES || aiMoveEffect == EFFECT_STEALTH_ROCK || aiMoveEffect == EFFECT_STICKY_WEB || aiMoveEffect == EFFECT_LEECH_SEED
            || IsExplosionMove(aiMove)
            || nonVolatileStatus == MOVE_EFFECT_SLEEP
            || nonVolatileStatus == MOVE_EFFECT_TOXIC
            || nonVolatileStatus == MOVE_EFFECT_PARALYSIS
            || nonVolatileStatus == MOVE_EFFECT_BURN
            || aiMoveEffect == EFFECT_YAWN
            || aiMoveEffect == EFFECT_TRICK || aiMoveEffect == EFFECT_TRICK_ROOM || aiMoveEffect== EFFECT_WONDER_ROOM || aiMoveEffect ==  EFFECT_PSYCHO_SHIFT || aiMoveEffect == EFFECT_FIRST_TURN_ONLY)
            {
                switchContext->hasImportantStatusMove = TRUE;
            }

            // Only check damage if it's a damaging move
            if (!IsBattleMoveStatus(aiMove) && !AI_DoesChoiceEffectBlockMove(switchContext->battler, aiMove))
            {
                // Check if mon has a super effective move
                if (gAiLogicData->effectiveness[switchContext->battler][switchContext->opposingBattler][moveIndex] >= UQ_4_12(2.0))
                    switchContext->hasEffectiveMove = TRUE;

                // Check if can win 1v1
                hitsToKOPlayer = GetNoOfHitsToKOBattler(switchContext->battler, switchContext->opposingBattler, moveIndex, AI_SWITCHIN_ATTACKING, CONSIDER_ENDURE);
                if (!switchContext->canBattlerWin1v1 ) // Once we can win a 1v1 we don't need to track this, but want to run the rest of the function to keep the runtime the same regardless of when we find the winning move
                {
                    isBattlerFirst = AI_IsFaster(switchContext->battler, switchContext->opposingBattler, aiMove, expectedMove, CONSIDER_PRIORITY);
                    isBattlerFirstPriority = AI_IsFaster(switchContext->battler, switchContext->opposingBattler, aiMove, bestPlayerPriorityMove, CONSIDER_PRIORITY);
                    switchContext->canBattlerWin1v1 = CanBattlerWin1v1(minHitsToKOAI, hitsToKOPlayer, isBattlerFirst) && CanBattlerWin1v1(minHitsToKOAIPriority, hitsToKOPlayer, isBattlerFirstPriority);
                }
            }
        }
    }
}

void GetShouldSwitchPartyMonEligibility(struct SwitchAiContext *switchContext)
{
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        if (!IsMonValidAndAliveForBattle(&switchContext->party[monIndex]))
            continue;
        if (IsPartyMonOnFieldOrChosenToSwitch(switchContext->battler, monIndex, switchContext->battlerIn1, switchContext->battlerIn2))
            continue;
        if (IsPartyMonPlannedToBeSwitchedInByPartner(monIndex, switchContext->battler))
            continue;
        if (IsAceMon(switchContext->battler, monIndex))
            continue;
        switchContext->eligiblePartyMons |= (1u << monIndex);
    }
}

bool32 ShouldSwitch(enum BattlerId battler)
{
    struct SwitchAiContext switchContext = {0};
    switchContext.battler = battler;
    switchContext.opposingBattler = GetOppositeBattler(switchContext.battler);
    switchContext.party = GetBattlerParty(switchContext.battler);
    switchContext.lastId = GetAILastPartyIndex(switchContext.battler);
    switchContext.incomingMove = GetIncomingMove(switchContext.battler, switchContext.opposingBattler, gAiLogicData);
    switchContext.hasStatRaised = AnyUsefulStatIsRaised(switchContext.battler);
    switchContext.typeMatchup = GetBattlerTypeMatchup(switchContext.opposingBattler, switchContext.battler);
    switchContext.switchType = SWITCH_MID_BATTLE_OPTIONAL;
    GetActiveBattlerIds(switchContext.battler, &switchContext.battlerIn1, &switchContext.battlerIn2);
    GetShouldSwitchMoveData(&switchContext);
    GetShouldSwitchPartyMonEligibility(&switchContext);

    if (!CanBattlerConsiderSwitch(switchContext.battler))
        return FALSE;

    // Sequence Switching AI never switches mid-battle
    if (gAiThinkingStruct->aiFlags[switchContext.battler] & AI_FLAG_SEQUENCE_SWITCHING)
        return FALSE;

    if (switchContext.eligiblePartyMons == 0)
        return FALSE;

    // custom switching logic
    // NOTE: needs to always end with `return SetSwitchinAndSwitch` or `return FALSE`
    if (gDynamicAiSwitchFunc != NULL && gDynamicAiSwitchFunc(&switchContext)) // Create custom AI functions for specific battles via "setdynamicswitchaifunc" cmd
        return TRUE;

    // NOTE: The sequence of the below functions matter! Do not change unless you have carefully considered the outcome.
    // Since the order is sequential, and some of these functions prompt switch to specific party members.

    // FindMon functions can prompt a switch to specific party members that override GetMostSuitableMonToSwitchInto
    // The rest can prompt a switch to party member returned by GetMostSuitableMonToSwitchInto
    if (ShouldSwitchToSpeedySentry(&switchContext))
        return TRUE;
    if (ShouldSwitchIfWonderGuard(&switchContext))
        return TRUE;
    if ((gAiThinkingStruct->aiFlags[switchContext.battler] & AI_FLAG_SMART_SWITCHING) && (CanMonSurviveHazardSwitchin(&switchContext) == FALSE))
        return FALSE;
    if (ShouldSwitchIfTrapperInParty(&switchContext))
        return TRUE;
    if (FindMonThatAbsorbsOpponentsMove(&switchContext))
        return TRUE;
    if (ShouldSwitchIfOpponentChargingOrInvulnerable(&switchContext))
        return TRUE;
    if (ShouldSwitchIfTruant(&switchContext))
        return TRUE;
    if (ShouldSwitchIfAllMovesBad(&switchContext))
        return TRUE;
    if (ShouldSwitchIfBadlyStatused(&switchContext))
        return TRUE;
    if (ShouldSwitchIfAbilityBenefit(&switchContext))
        return TRUE;
    if (ShouldSwitchIfWishPassing(&switchContext))
        return TRUE;
    if (ShouldSwitchIfHasBadOdds(&switchContext))
        return TRUE;
    if (ShouldSwitchIfEncored(&switchContext))
        return TRUE;
    if (ShouldSwitchIfBadChoiceLock(&switchContext))
        return TRUE;
    if (ShouldSwitchIfAttackingStatsLowered(&switchContext))
        return TRUE;
    if (ShouldSwitchIfLoses1v1(&switchContext))
        return TRUE;
    return FALSE;
}

bool32 ShouldSwitchIfAllScoresBad(struct SwitchAiContext *switchContext)
{
    u32 score;
    if (!(gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_SMART_SWITCHING))
        return FALSE;

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        if (IsDoubleBattle())
        {
            u32 score1 = gAiBattleData->finalScore[switchContext->battler][switchContext->opposingBattler][moveIndex];
            u32 score2 = gAiBattleData->finalScore[switchContext->battler][GetPartnerBattler(switchContext->opposingBattler)][moveIndex];
            if (score1 > AI_BAD_SCORE_THRESHOLD || score2 > AI_BAD_SCORE_THRESHOLD)
                return FALSE;
        }
        else
        {
            score = gAiBattleData->finalScore[switchContext->battler][switchContext->opposingBattler][moveIndex];
            if (score > AI_BAD_SCORE_THRESHOLD)
                return FALSE;
        }
    }
    if (RandomPercentage(RNG_AI_SWITCH_ALL_SCORES_BAD, GetSwitchChance(SHOULD_SWITCH_ALL_SCORES_BAD))
        && (gAiLogicData->mostSuitableMonId[switchContext->battler] != PARTY_SLOT_NONE || !ALL_SCORES_BAD_NEEDS_GOOD_SWITCHIN))
        return TRUE;
    return FALSE;
}

bool32 ShouldStayInToUseMove(struct SwitchAiContext *switchContext)
{
    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        enum Move move = gBattleMons[switchContext->battler].moves[moveIndex];
        enum BattleMoveEffects effect = GetMoveEffect(move);

        if (effect != EFFECT_REVIVAL_BLESSING && !AI_IsSwitchOutMove(switchContext->battler, move))
            continue;

        // An unsafe hit escape move must not override Palafin-Zero's hard-switch decision.
        if (effect == EFFECT_HIT_ESCAPE
         && gBattleMons[switchContext->battler].species == SPECIES_PALAFIN_ZERO
         && gAiLogicData->abilities[switchContext->battler] == ABILITY_ZERO_TO_HERO
         && !CanPalafinZeroSafelyUseHitEscape(switchContext->battler, move))
            continue;

        if (gAiBattleData->finalScore[switchContext->battler][switchContext->opposingBattler][moveIndex] > AI_GOOD_SCORE_THRESHOLD
         || (IsDoubleBattle() && gAiBattleData->finalScore[switchContext->battler][GetPartnerBattler(switchContext->opposingBattler)][moveIndex] > AI_GOOD_SCORE_THRESHOLD))
            return TRUE;
    }

    return FALSE;
}

void ModifySwitchAfterMoveScoring(enum BattlerId battler)
{
    struct SwitchAiContext switchContext = {0};
    switchContext.battler = battler;
    switchContext.opposingBattler = GetOppositeBattler(switchContext.battler);
    switchContext.party = GetBattlerParty(switchContext.battler);
    switchContext.lastId = GetAILastPartyIndex(switchContext.battler);
    GetActiveBattlerIds(switchContext.battler, &switchContext.battlerIn1, &switchContext.battlerIn2);
    GetShouldSwitchPartyMonEligibility(&switchContext);

    if (!CanBattlerConsiderSwitch(battler))
        return;

    // Sequence Switching AI never switches mid-battle
    if (gAiThinkingStruct->aiFlags[battler] & AI_FLAG_SEQUENCE_SWITCHING)
        return;

    if (switchContext.eligiblePartyMons == 0)
        return;

    if (ShouldSwitchIfAllScoresBad(&switchContext))
        gAiLogicData->shouldSwitch |= (1u << battler);
    else if (ShouldStayInToUseMove(&switchContext))
        gAiLogicData->shouldSwitch &= ~(1u << battler);
}

bool32 IsSwitchinValid(enum BattlerId battler)
{
    // Edge case: See if partner already chose to switch into the same mon
    if (IsDoubleBattle())
    {
        enum BattlerId partner = GetPartnerBattler(battler);
        if (gBattleStruct->AI_monToSwitchIntoId[battler] == PARTY_SLOT_NONE) // Generic switch
        {
            if ((gAiLogicData->shouldSwitch & (1u << partner))
             && gAiLogicData->monToSwitchInId[partner] == gAiLogicData->mostSuitableMonId[battler]
             && BattlersShareParty(battler, partner))
            {
                return FALSE;
            }
        }
        else // Override switch
        {
            if ((gAiLogicData->shouldSwitch & (1u << partner))
             && gAiLogicData->monToSwitchInId[partner] == gAiLogicData->mostSuitableMonId[battler]
             && BattlersShareParty(battler, partner))
            {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static u32 GetSwitchinSingleUseItemHealing(enum BattlerId battler, enum BattlerId opposingBattler, s32 currentHP)
{
    enum Item aiItem = gAiLogicData->items[battler];
    u32 maxHP = gBattleMons[battler].maxHP;
    s32 itemHeal = 0;

    // Check if we're at a single use healing item threshold
    if (currentHP <= 0
     || gAiLogicData->abilities[battler] == ABILITY_KLUTZ
     || (HasUnnerveAbility(gAiLogicData->abilities[opposingBattler]) && GetItemPocket(aiItem) == POCKET_BERRIES))
        return itemHeal;

    switch (GetItemHoldEffect(aiItem))
    {
    case HOLD_EFFECT_RESTORE_HP:
        if (currentHP < maxHP / 2)
            itemHeal = GetItemHoldEffectParam(aiItem);
        break;
    case HOLD_EFFECT_RESTORE_PCT_HP:
        if (currentHP < maxHP / 2)
        {
            itemHeal = maxHP / GetItemHoldEffectParam(aiItem);
            if (itemHeal == 0)
                itemHeal = 1;
        }
        break;
    case HOLD_EFFECT_CONFUSE_FLAVOR:
        if (currentHP < maxHP / CONFUSE_BERRY_HP_FRACTION)
        {
            itemHeal = maxHP / GetItemHoldEffectParam(aiItem);
            if (itemHeal == 0)
                itemHeal = 1;
        }
        break;
    default:
        break;
    }

    return gAiLogicData->abilities[battler] == ABILITY_FLORAL_HEALING ? itemHeal * 2 : itemHeal;
}

// Gets hazard damage
static u32 GetSwitchinHazardsDamage(enum BattlerId battler)
{
    if (gAiLogicData->abilities[battler] == ABILITY_ROCKY_CARAPACE || gAiLogicData->abilities[battler] == ABILITY_RAPID_RUNNER
     || !AreAnyHazardsOnSide(GetBattlerSide(battler)))
        return 0;
    u8 tSpikesLayers;
    enum HoldEffect heldItemEffect = gAiLogicData->holdEffects[battler];
    u32 maxHP = gBattleMons[battler].maxHP;
    enum Ability ability = gAiLogicData->abilities[battler];
    u32 status = gBattleMons[battler].status1;
    u32 spikesDamage = 0, tSpikesDamage = 0, hazardDamage = 0;
    enum BattleSide side = GetBattlerSide(battler);
    bool32 bootsActive = heldItemEffect == HOLD_EFFECT_HEAVY_DUTY_BOOTS
        && !(gFieldStatuses & STATUS_FIELD_MAGIC_ROOM) && ability != ABILITY_KLUTZ;

    // Check ways mon might avoid all hazards
    if (!HasMagicGuardAbility(ability) && !bootsActive)
    {
        // Stealth Rock
        if (ability != ABILITY_BOULDER_BREAKER && ability != ABILITY_GEM_GREMLIN && IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
            hazardDamage += GetStealthHazardDamage(TYPE_SIDE_HAZARD_POINTED_STONES, battler);
        // Spikes
        if (IsHazardOnSide(side, HAZARDS_SPIKES) && AI_IsBattlerGrounded(battler))
        {
            spikesDamage = maxHP / ((5 - gSideTimers[GetBattlerSide(battler)].spikesAmount) * 2);
            if (spikesDamage == 0)
                spikesDamage = 1;
            hazardDamage += spikesDamage;
        }

        if (IsHazardOnSide(side, HAZARDS_TOXIC_SPIKES) && (!IS_BATTLER_ANY_TYPE(battler, TYPE_POISON, TYPE_STEEL)
            && ability != ABILITY_IMMUNITY && ability != ABILITY_POISON_HEAL && !HasComatoseAbility(battler, ability) && ability != ABILITY_MOON_ATTUNED
            && status == 0
            && !(gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_SAFEGUARD)
            && !IsAbilityOnSide(battler, ABILITY_PASTEL_VEIL)
            && !IsMistyTerrainAffected(battler, ability, gAiLogicData->holdEffects[battler], AI_GetSwitchinTerrain(battler))
            && !IsAbilityStatusProtected(battler, ability)
            && heldItemEffect != HOLD_EFFECT_CURE_PSN && heldItemEffect != HOLD_EFFECT_CURE_STATUS
            && AI_IsBattlerGrounded(battler)))
        {
            tSpikesLayers = gSideTimers[GetBattlerSide(battler)].toxicSpikesAmount;
            if (tSpikesLayers == 1)
            {
                tSpikesDamage = maxHP / 8;
                if (tSpikesDamage == 0)
                    tSpikesDamage = 1;
            }
            else if (tSpikesLayers >= 2)
            {
                tSpikesDamage = maxHP / 16;
                if (tSpikesDamage == 0)
                    tSpikesDamage = 1;
            }
            hazardDamage += tSpikesDamage;
        }
    }
    if (!HasMagicGuardAbility(ability) && !bootsActive
     && IsHazardOnSide(side, HAZARDS_FRIGID_SPIKES) && AI_IsBattlerGrounded(battler))
        hazardDamage += max(1, maxHP * gSideTimers[side].frigidSpikesAmount / 16);
    return hazardDamage;
}

// Gets damage / healing from weather
static s32 GetSwitchinWeatherImpact(enum BattlerId battler)
{
    s32 weatherImpact = 0, maxHP = gBattleMons[battler].maxHP;
    enum Ability ability = gAiLogicData->abilities[battler];
    enum HoldEffect holdEffect = gAiLogicData->holdEffects[battler];
    u32 weather = AI_GetSwitchinWeather(battler);

    // Damage
    if (holdEffect != HOLD_EFFECT_SAFETY_GOGGLES && !HasMagicGuardAbility(ability) && ability != ABILITY_OVERCOAT)
    {
        if ((weather  & B_WEATHER_HAIL)
         && !IS_BATTLER_OF_TYPE(battler, TYPE_ICE)
         && !HasSnowCloakAbility(ability) && ability != ABILITY_ICE_BODY)
        {
            weatherImpact = maxHP / 16;
            if (weatherImpact == 0)
                weatherImpact = 1;
        }
        else if ((weather  & B_WEATHER_SANDSTORM)
            && !IS_BATTLER_ANY_TYPE(battler, TYPE_ROCK, TYPE_GROUND, TYPE_STEEL)
            && ability != ABILITY_SAND_VEIL && ability != ABILITY_SAND_RUSH && ability != ABILITY_SAND_FORCE
            && ability != ABILITY_SONIC_SANDRIDER && ability != ABILITY_SANDSTALKER)
        {
            weatherImpact = maxHP / 16;
            if (weatherImpact == 0)
                weatherImpact = 1;
        }
    }
    if ((weather  & B_WEATHER_SUN) && holdEffect != HOLD_EFFECT_UTILITY_UMBRELLA
     && (ability == ABILITY_SOLAR_POWER || ability == ABILITY_DRY_SKIN))
    {
        weatherImpact = maxHP / 8;
        if (weatherImpact == 0)
            weatherImpact = 1;
    }

    // Healing
    if (weather  & B_WEATHER_RAIN && holdEffect != HOLD_EFFECT_UTILITY_UMBRELLA)
    {
        if (ability == ABILITY_DRY_SKIN)
        {
            weatherImpact = -(maxHP / 8);
            if (weatherImpact == 0)
                weatherImpact = -1;
        }
        else if (ability == ABILITY_RAIN_DISH || ability == ABILITY_HYDRATION)
        {
            weatherImpact = -(maxHP / (ability == ABILITY_RAIN_DISH ? 8 : 16));
            if (weatherImpact == 0)
                weatherImpact = -1;
        }
    }
    if ((weather & B_WEATHER_SANDSTORM) && ability == ABILITY_SANDSTALKER && !gBattleMons[battler].volatiles.healBlockTimer)
        weatherImpact = -max(1, maxHP / 8);
    if (((weather & B_WEATHER_ICY_ANY) && ability == ABILITY_ICE_BODY)
     || ((weather & B_WEATHER_SNOW) && ability == ABILITY_FROSTED_FUR))
    {
        weatherImpact = -(maxHP / (ability == ABILITY_ICE_BODY ? 8 : 16));
        if (weatherImpact == 0)
            weatherImpact = -1;
    }
    if ((weather & B_WEATHER_SUN) && (ability == ABILITY_PHOTOSYNTHETIC || ability == ABILITY_SOL_STRENGTH) && holdEffect != HOLD_EFFECT_UTILITY_UMBRELLA)
        weatherImpact = -(maxHP / 8);

    return weatherImpact;
}

// Gets one turn of recurring healing
static u32 GetSwitchinRecurringHealing(enum BattlerId battler)
{
    u32 recurringHealing = 0, maxHP = gBattleMons[battler].maxHP;
    enum Ability ability = gAiLogicData->abilities[battler];
    enum HoldEffect holdEffect = gAiLogicData->holdEffects[battler];

    // Items
    if (ability != ABILITY_KLUTZ)
    {
        if (holdEffect == HOLD_EFFECT_BLACK_SLUDGE && IS_BATTLER_OF_TYPE(battler, TYPE_POISON))
        {
            recurringHealing = maxHP / 16;
            if (recurringHealing == 0)
                recurringHealing = 1;
        }
        else if (holdEffect == HOLD_EFFECT_LEFTOVERS)
        {
            recurringHealing = maxHP / 16;
            if (recurringHealing == 0)
                recurringHealing = 1;
        }
    } // Intentionally omitting Shell Bell for its inconsistency

    // Abilities
    if (ability == ABILITY_PONDSHAKER && !gBattleStruct->isSkyBattle && !gBattleMons[battler].volatiles.healBlockTimer)
        recurringHealing += max(1, maxHP / 4);
    if (ability == ABILITY_POISON_HEAL && (gBattleMons[battler].status1 & STATUS1_POISON))
    {
        u32 healing = maxHP / 8;
        if (healing == 0)
            healing = 1;
        recurringHealing += healing;
    }
    if (ability == ABILITY_DROPS_OF_GOD && !gBattleMons[battler].volatiles.healBlockTimer
     && (AI_GetSwitchinWeather(battler) & B_WEATHER_RAIN) && holdEffect != HOLD_EFFECT_UTILITY_UMBRELLA)
        recurringHealing += max(1, maxHP / 8);
    if (!gBattleMons[battler].volatiles.healBlockTimer)
    {
        if (ability == ABILITY_AQUA_ARTISTE && (AI_GetSwitchinWeather(battler) & B_WEATHER_RAIN) && holdEffect != HOLD_EFFECT_UTILITY_UMBRELLA)
            recurringHealing += max(1, maxHP / 16);
        if (ability == ABILITY_NECTAR_HOARDER)
            recurringHealing += max(1, maxHP / 8);
        if (ability == ABILITY_HANGER_ATTACK || ability == ABILITY_GENTLE_SOUL)
            recurringHealing += max(1, maxHP / 16);
        if (GetBattlerIChooseYouBall(battler, ability) == BALL_HEAL)
            recurringHealing += max(1, maxHP / 4);
        enum BattlerId partner = GetPartnerBattler(battler);
        if (IsDoubleBattle() && IsBattlerAlive(partner))
        {
            enum Ability partnerAbility = gAiLogicData->abilities[partner];
            if (partnerAbility == ABILITY_GENTLE_SOUL && IsBattlerPresent(partner))
                recurringHealing += max(1, maxHP / 16);
            else if (GetBattlerIChooseYouBall(partner, partnerAbility) == BALL_HEAL)
                recurringHealing += max(1, maxHP / 4);
        }
    }
    if (ability == ABILITY_FLORAL_HEALING)
        recurringHealing *= 2;
    return recurringHealing;
}

// Gets one turn of recurring damage
static u32 GetSwitchinRecurringDamage(enum BattlerId battler)
{
    u32 passiveDamage = 0, maxHP = gBattleMons[battler].maxHP;
    enum Ability ability = gAiLogicData->abilities[battler];
    enum HoldEffect holdEffect = gAiLogicData->holdEffects[battler];

    // Items
    if (!HasMagicGuardAbility(ability) && ability != ABILITY_KLUTZ)
    {
        if (holdEffect == HOLD_EFFECT_BLACK_SLUDGE && !IS_BATTLER_OF_TYPE(battler, TYPE_POISON))
        {
            passiveDamage = maxHP / 8;
            if (passiveDamage == 0)
                passiveDamage = 1;
        }
        else if (holdEffect == HOLD_EFFECT_LIFE_ORB && ability != ABILITY_SHEER_FORCE && ability != ABILITY_BATTLE_KING)
        {
            passiveDamage = maxHP / 10;
            if (passiveDamage == 0)
                passiveDamage = 1;
        }
        else if (holdEffect == HOLD_EFFECT_STICKY_BARB)
        {
            passiveDamage = maxHP / 8;
            if (passiveDamage == 0)
                passiveDamage = 1;
        }
    }
    if (ability == ABILITY_BLAZING_GLORY)
        passiveDamage += max(1, maxHP / 6);
    if (ability == ABILITY_DROPS_OF_GOD
     && (!(AI_GetSwitchinWeather(battler) & B_WEATHER_RAIN) || holdEffect == HOLD_EFFECT_UTILITY_UMBRELLA))
        passiveDamage += max(1, maxHP / 8);

    return passiveDamage;
}

// Gets one turn of status damage
static u32 GetSwitchinStatusDamage(enum BattlerId battler)
{
    u8 tSpikesLayers = gSideTimers[GetBattlerSide(battler)].toxicSpikesAmount;
    u32 status = gBattleMons[battler].status1;
    enum Ability ability = gAiLogicData->abilities[battler];
    u32 maxHP = gBattleMons[battler].maxHP;
    u32 statusDamage = 0;

    if (ability == ABILITY_AIR_PURIFIER && (status & STATUS1_PSN_ANY))
        return 0;

    // Status condition damage
    if ((status != 0) && !HasMagicGuardAbility(ability))
    {
        if ((status & STATUS1_BURN) && GetVolcanismBattler(battler) != MAX_BATTLERS_COUNT)
        {
            statusDamage = max(1, maxHP / 3);
        }
        else if ((status & STATUS1_BURN) && ability != ABILITY_INNER_FURNACE)
        {
            if (status & STATUS1_EMBLAZENED_BURN)
                statusDamage = GetEmblazenedBurnDamage(battler);
            else if (GetConfig(B_BURN_DAMAGE) >= GEN_7 || GetConfig(B_BURN_DAMAGE) == GEN_1)
                statusDamage = maxHP / 16;
            else
                statusDamage = maxHP / 8;
            if (ability == ABILITY_HEATPROOF)
                statusDamage = statusDamage / 2;
            if (statusDamage == 0)
                statusDamage = 1;
        }
        else if (status & STATUS1_FROSTBITE)
        {
            if (GetConfig(B_BURN_DAMAGE) >= GEN_7 || GetConfig(B_BURN_DAMAGE) == GEN_1)
                statusDamage = maxHP / 16;
            else
                statusDamage = maxHP / 8;
            if (statusDamage == 0)
                statusDamage = 1;
        }
        else if ((status & STATUS1_POISON) && ability != ABILITY_POISON_HEAL)
        {
            statusDamage = maxHP / 8;
            if (statusDamage == 0)
                statusDamage = 1;
        }
        else if ((status & STATUS1_TOXIC_POISON) && ability != ABILITY_POISON_HEAL)
        {
            if ((status & STATUS1_TOXIC_COUNTER) != STATUS1_TOXIC_TURN(15)) // not 16 turns
                gBattleMons[battler].status1 += STATUS1_TOXIC_TURN(1);
            statusDamage = maxHP / 16;
            if (statusDamage == 0)
                statusDamage = 1;
            statusDamage *= (gBattleMons[battler].status1 & STATUS1_TOXIC_COUNTER) >> 8;
        }
    }

    // Apply hypothetical poisoning from Toxic Spikes, which means the first turn of damage already added in GetSwitchinHazardsDamage
    // Do this last to skip one iteration of Poison / Toxic damage, and start counting Toxic damage one turn later.
    if (tSpikesLayers != 0 && IsSwitchinTSpikesAffected(battler))
    {
        if (tSpikesLayers == 1)
        {
            gBattleMons[battler].status1 = STATUS1_POISON; // Assign "hypothetical" status to the switchin candidate so we can get the damage it would take from TSpikes
        }
        if (tSpikesLayers == 2)
        {
            gBattleMons[battler].status1 = STATUS1_TOXIC_POISON; // Assign "hypothetical" status to the switchin candidate so we can get the damage it would take from TSpikes
            gBattleMons[battler].status1 += STATUS1_TOXIC_TURN(1);
        }
    }
    return statusDamage;
}

// Gets number of hits to KO factoring in hazards, healing held items, status, weather, and incoming heals
static u32 GetSwitchinHitsToKO(s32 damageTaken, enum BattlerId battler, const struct IncomingHealInfo *healInfo, u32 originalHp, enum Move move)
{
    u32 hazardDamage = GetSwitchinHazardsDamage(battler);
    bool32 lunarRevival = gAiLogicData->abilities[battler] == ABILITY_LUNAR_REVIVAL && !GetBattlerPartyState(battler)->lunarRevivalUsed;
    u32 hazardCheckHp = healInfo->healBeforeHazards ? gBattleMons[battler].maxHP : gBattleMons[battler].hp;
    u32 startingHP;
    if (lunarRevival && hazardDamage >= hazardCheckHp)
    {
        originalHp = hazardCheckHp = max(1, gBattleMons[battler].maxHP / 4);
        hazardDamage = 0;
        lunarRevival = FALSE;
    }

    if (healInfo->healAfterHazards)
    {
        // Heal happens after entry damage
        if (hazardDamage >= originalHp)
            return 1;
        startingHP = gBattleMons[battler].maxHP;
    }
    else
    {
        if (hazardDamage >= hazardCheckHp)
            return 1;
        startingHP = hazardCheckHp - hazardDamage;
    }

    if (gAiLogicData->abilities[battler] == ABILITY_LON_LON_BRED
     && GetBattlerPartyState(battler)->lonLonBredUses < 2 && GetLonLonBredTarget(battler) == battler
     && !gBattleMons[battler].volatiles.healBlockTimer)
        startingHP = min(gBattleMons[battler].maxHP, startingHP + max(1, gBattleMons[battler].maxHP / 2));
    if (gAiLogicData->abilities[battler] == ABILITY_MOON_ATTUNED && !gBattleMons[battler].volatiles.healBlockTimer)
        startingHP = min(gBattleMons[battler].maxHP, startingHP + max(1, gBattleMons[battler].maxHP / 4));
    if (gAiLogicData->abilities[battler] == ABILITY_AIR_PURIFIER && (gBattleMons[battler].status1 & STATUS1_PSN_ANY)
     && !gBattleMons[battler].volatiles.healBlockTimer)
        startingHP = gBattleMons[battler].maxHP;

    s32 weatherImpact = GetSwitchinWeatherImpact(battler); // Signed to handle both damage and healing in the same value
    u32 recurringDamage = GetSwitchinRecurringDamage(battler);
    u32 recurringHealing = GetSwitchinRecurringHealing(battler);
    u32 statusDamage = GetSwitchinStatusDamage(battler);
    bool32 burnErupts = (gBattleMons[battler].status1 & STATUS1_BURN)
        && GetVolcanismBattler(battler) != MAX_BATTLERS_COUNT;
    u32 hitsToKO = 0;
    u16 maxHP = gBattleMons[battler].maxHP;
    enum Item item = gAiLogicData->items[battler];
    enum HoldEffect heldItemEffect = GetItemHoldEffect(item);
    u8 weatherDuration = gBattleStruct->weatherDuration;
    enum BattlerId opposingBattler = GetOppositeBattler(battler);
    enum Ability opposingAbility = gAiLogicData->abilities[opposingBattler], ability = gAiLogicData->abilities[battler];
    bool32 usedSingleUseHealingItem = FALSE, opponentCanBreakMold = IsMoldBreakerTypeAbility(opposingBattler, opposingAbility, MOVE_NONE);
    bool32 shellBurstIntact = ability == ABILITY_SHELL_BURST && move != MOVE_NONE && IsBattleMovePhysical(move)
        && !IsHighVoltageElectricMove(opposingAbility, GetMoveType(move))
        && !IsSubstituteProtected(opposingBattler, battler, opposingAbility, move);
    s32 currentHP = startingHP, singleUseItemHeal = 0;
    bool32 applyWishNow = healInfo->healEndOfTurn && healInfo->wishCounter == 1;

    // No damage being dealt
    if ((damageTaken + statusDamage + recurringDamage <= recurringHealing) || damageTaken + statusDamage + recurringDamage == 0)
        return hitsToKO;

    // Mon fainted to hazards
    if (startingHP == 0)
        return 1;

    // Find hits to KO
    while (currentHP > 0)
    {
        // Remove weather damage when it would run out
        if (weatherImpact != 0 && weatherDuration == 0)
            weatherImpact = 0;

        // Take attack damage for the turn
        if (!shellBurstIntact || hitsToKO != 0)
            currentHP = currentHP - damageTaken;

        // One shot prevention effects
        if (damageTaken >= maxHP && startingHP == maxHP && (heldItemEffect == HOLD_EFFECT_FOCUS_SASH || (!opponentCanBreakMold && GetConfig(B_STURDY) >= GEN_5 && ability == ABILITY_STURDY)) && hitsToKO < 1)
            currentHP = 1;

        if (currentHP <= 0 && lunarRevival)
        {
            currentHP = max(1, maxHP / 4);
            lunarRevival = FALSE;
        }

        // If mon is still alive, apply weather impact first, as it might KO the mon before it can heal with its item (order is weather -> item -> status)
        if (currentHP > 0)
            currentHP = currentHP - weatherImpact;

        // Check if we're at a single use healing item threshold
        if (usedSingleUseHealingItem == FALSE)
        {
            singleUseItemHeal = GetSwitchinSingleUseItemHealing(battler, opposingBattler, currentHP);
            // If we used one, apply it without overcapping our maxHP
            if (singleUseItemHeal > 0)
            {
                if ((currentHP + singleUseItemHeal) > maxHP)
                    currentHP = maxHP;
                else
                    currentHP = currentHP + singleUseItemHeal;
                usedSingleUseHealingItem = TRUE;
            }
        }

        // Healing from items occurs before status so we can do the rest in one line
        if (currentHP > 0)
        {
            currentHP = currentHP + recurringHealing - recurringDamage - statusDamage;
            if ((gBattleMons[battler].status1 & STATUS1_EMBLAZENED_BURN) && statusDamage > 0)
                statusDamage = min((u32)INT32_MAX / 2, statusDamage) * 2;
        }

        // Wish healing happens at the end of the turn when it is due this turn.
        if (applyWishNow && currentHP > 0)
        {
            currentHP += healInfo->healAmount;
            if (currentHP > maxHP)
                currentHP = maxHP;
            applyWishNow = FALSE;
        }

        if (burnErupts)
        {
            statusDamage = 0;
            burnErupts = FALSE;
            if (currentHP > 0 && damageTaken + recurringDamage <= recurringHealing && weatherImpact <= 0)
                return 0;
        }

        if (currentHP <= 0 && lunarRevival)
        {
            currentHP = max(1, maxHP / 4);
            lunarRevival = FALSE;
        }

        // Recalculate toxic damage if needed
        if (gBattleMons[battler].status1 & STATUS1_TOXIC_POISON)
            statusDamage = GetSwitchinStatusDamage(battler);

        // Reduce weather duration
        if (weatherDuration != 0)
            weatherDuration--;

        hitsToKO++;
    }

    // Disguise will always add an extra hit to KO
    if (!opponentCanBreakMold && IsMimikyuDisguised(battler))
        hitsToKO++;

    return hitsToKO;
}

uq4_12_t GetTypeMatchupAgainstTypes(enum BattlerId opposingBattler, enum Type defType1, enum Type defType2)
{
    // Check type matchup
    uq4_12_t typeEffectiveness1 = UQ_4_12(1.0), typeEffectiveness2 = UQ_4_12(1.0);
    enum Type atkType1 = gBattleMons[opposingBattler].types[0], atkType2 = gBattleMons[opposingBattler].types[1];

    // Add each independent defensive type matchup together
    typeEffectiveness1 = uq4_12_multiply(typeEffectiveness1, (GetTypeModifier(atkType1, defType1)));
    if (defType2 != defType1)
        typeEffectiveness1 = uq4_12_multiply(typeEffectiveness1, (GetTypeModifier(atkType1, defType2)));
    if (typeEffectiveness1 == 0) // Immunity
        typeEffectiveness1 = UQ_4_12(0.1);

    if (atkType2 != atkType1)
    {
        typeEffectiveness2 = uq4_12_multiply(typeEffectiveness2, (GetTypeModifier(atkType2, defType1)));
        if (defType2 != defType1)
            typeEffectiveness2 = uq4_12_multiply(typeEffectiveness2, (GetTypeModifier(atkType2, defType2)));
        if (typeEffectiveness2 == 0) // Immunity
            typeEffectiveness2 = UQ_4_12(0.1);
    }
    else
    {
        typeEffectiveness2 = typeEffectiveness1;
    }

    return typeEffectiveness1 + typeEffectiveness2;
}

uq4_12_t GetBattlerTypeMatchup(enum BattlerId opposingBattler, enum BattlerId battler)
{
    return GetTypeMatchupAgainstTypes(opposingBattler, gBattleMons[battler].types[0], gBattleMons[battler].types[1]);
}

static enum PartySlot GetSwitchinCandidate(u32 switchinCategory, struct SwitchAiContext *switchContext)
{
    if (switchinCategory == 0)
        return PARTY_SLOT_NONE;

    // Randomize between eligible mons
    if (gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_RANDOMIZE_SWITCHIN)
    {
        // This split is necessary because the test system can't handle multiple calls with the same random tag in the same turn
        if (switchContext->switchType == SWITCH_AFTER_KO)
            return (enum PartySlot)RandomBitIndex(RNG_AI_RANDOM_SWITCHIN_POST_KO, switchinCategory); // Can't pass this anything with no set bits
        else
            return (enum PartySlot)RandomBitIndex(RNG_AI_RANDOM_SWITCHIN_MID_BATTLE, switchinCategory); // Can't pass this anything with no set bits
    }

    // Pick last eligible mon in party order
    for (s32 monIndex = (switchContext->lastId-1); monIndex >= 0; monIndex--)
    {
        if (switchinCategory & (1 << monIndex))
            return (enum PartySlot)monIndex;
    }

    return PARTY_SLOT_NONE;
}

static enum PartySlot GetValidSwitchinCandidate(u32 validMonIds, struct SwitchAiContext *switchContext)
{
    if (validMonIds == 0)
        return PARTY_SLOT_NONE;

    // Randomize between valid mons
    if ((gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_RANDOMIZE_SWITCHIN) && RANDOMIZE_SWITCHIN_ANY_VALID)
    {
        // This split is necessary because the test system can't handle multiple calls with the same random tag in the same turn
        if (switchContext->switchType == SWITCH_AFTER_KO)
            return (enum PartySlot)RandomBitIndex(RNG_AI_RANDOM_VALID_SWITCHIN_POST_KO, validMonIds); // Can't pass this anything with no set bits
        else
            return (enum PartySlot)RandomBitIndex(RNG_AI_RANDOM_VALID_SWITCHIN_MID_BATTLE, validMonIds); // Can't pass this anything with no set bits
    }

    // Pick last valid mon in party order
    for (s32 monIndex = (switchContext->lastId-1); monIndex > 0; monIndex--)
    {
        if (validMonIds & (1 << monIndex))
            return (enum PartySlot)monIndex;
    }

    return PARTY_SLOT_NONE;
}

static s32 GetMaxDamagePlayerCouldDealToSwitchin(enum BattlerId battler, enum BattlerId opposingBattler, enum Move *bestPlayerMove)
{
    enum Move playerMove;
    enum Move *playerMoves = GetMovesArray(opposingBattler);
    s32 damageTaken = 0, maxDamageTaken = 0;

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        playerMove = SMART_SWITCHING_OMNISCIENT ? gBattleMons[opposingBattler].moves[moveIndex] : playerMoves[moveIndex];
        if (playerMove != MOVE_NONE && !IsBattleMoveStatus(playerMove) && GetMoveEffect(playerMove) != EFFECT_FOCUS_PUNCH && gBattleMons[opposingBattler].pp[moveIndex] > 0)
        {
            damageTaken = AI_GetDamage(opposingBattler, battler, moveIndex, AI_SWITCHIN_DEFENDING, gAiLogicData);
            if (playerMove == gBattleStruct->choicedMove[opposingBattler]) // If player is choiced, only care about the choice locked move
            {
                *bestPlayerMove = playerMove;
                return damageTaken;
            }
            if (damageTaken > maxDamageTaken)
            {
                maxDamageTaken = damageTaken;
                *bestPlayerMove = playerMove;
            }
        }
    }
    return maxDamageTaken;
}

static s32 GetMaxPriorityDamagePlayerCouldDealToSwitchin(enum BattlerId battler, enum BattlerId opposingBattler, enum Move *bestPlayerPriorityMove)
{
    enum Move lockedMove = gBattleStruct->choicedMove[opposingBattler];
    const enum Ability *abilities = gAiLogicData->abilities;
    enum Ability ability = abilities[opposingBattler];
    if (lockedMove != MOVE_NONE && AI_GetMovePriorityWithAbilities(opposingBattler, ability, lockedMove, battler, abilities) < 1)
        return 0;

    enum Move *playerMoves = GetMovesArray(opposingBattler);
    s32 damageTaken = 0, maxDamageTaken = 0;

    for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
    {
        enum Move playerMove = SMART_SWITCHING_OMNISCIENT ? gBattleMons[opposingBattler].moves[moveIndex] : playerMoves[moveIndex];
        if (playerMove != MOVE_NONE && !IsBattleMoveStatus(playerMove) && GetMoveEffect(playerMove) != EFFECT_FOCUS_PUNCH
         && gBattleMons[opposingBattler].pp[moveIndex] > 0
         && AI_GetMovePriorityWithAbilities(opposingBattler, ability, playerMove, battler, abilities) > 0)
        {
            damageTaken = AI_GetDamage(opposingBattler, battler, moveIndex, AI_SWITCHIN_DEFENDING, gAiLogicData);
            if (playerMove == lockedMove)
            {
                *bestPlayerPriorityMove = playerMove;
                return damageTaken;
            }
            if (damageTaken > maxDamageTaken)
            {
                maxDamageTaken = damageTaken;
                *bestPlayerPriorityMove = playerMove;
            }
        }
    }
    return maxDamageTaken;
}

static bool32 AI_CanSwitchinAbilityTrapOpponent(enum Ability ability, enum BattlerId source, enum BattlerId opposingBattler)
{
    if (AI_CanBattlerEscape(opposingBattler))
        return FALSE;
    if (IsTrainerBattle() && CountUsablePartyMons(opposingBattler) == 0)
        return FALSE;
    else if (ability == ABILITY_SHADOW_TAG)
    {
        if (B_SHADOW_TAG_ESCAPE >= GEN_4 && gAiLogicData->abilities[opposingBattler] == ABILITY_SHADOW_TAG)
            return FALSE;
        else
            return TRUE;
    }
    else if (ability == ABILITY_ABYSSAL_EMBRACE && opposingBattler == GetOppositeBattler(source))
        return TRUE;
    else if (ability == ABILITY_ARENA_TRAP && IsBattlerGrounded(opposingBattler, gAiLogicData->abilities[opposingBattler], gAiLogicData->holdEffects[opposingBattler]))
        return TRUE;
    else if (ability == ABILITY_MAGNET_PULL && IS_BATTLER_OF_TYPE(opposingBattler, TYPE_STEEL))
        return TRUE;
    else
        return FALSE;
}

static inline bool32 IsFreeSwitch(enum SwitchType switchType, enum BattlerId battlerSwitchingOut, enum BattlerId opposingBattler)
{
    bool32 movedSecond = GetBattlerTurnOrderNum(battlerSwitchingOut) > GetBattlerTurnOrderNum(opposingBattler) ? TRUE : FALSE;

    // Switch out effects
    if (!IsDoubleBattle()) // Not handling doubles' additional complexity
    {
        if (AI_IsSwitchOutMove(battlerSwitchingOut, gCurrentMove) && movedSecond)
            return TRUE;
        if (gAiLogicData->ejectButtonSwitch)
            return TRUE;
        if (gAiLogicData->ejectPackSwitch)
        {
            enum Ability opposingAbility = gAiLogicData->abilities[opposingBattler];
            // If faster, not a free switch; likely lowered own stats
            if (!movedSecond && !HasIntimidateAbility(opposingAbility) && opposingAbility != ABILITY_SUPERSWEET_SYRUP) // Intimidate triggers switches before turn starts
                return FALSE;
            // Otherwise, free switch
            return TRUE;
        }
    }

    // Post KO check has to be last because the GetMostSuitableMonToSwitchInto call in OpponentHandleChoosePokemon assumes a KO rather than a forced switch choice
    if (switchType == SWITCH_AFTER_KO)
        return TRUE;
    else
        return FALSE;
}

static inline bool32 CanSwitchinWin1v1(u32 hitsToKOAI, u32 hitsToKOPlayer, bool32 isSwitchinFirst, bool32 isFreeSwitch)
{
    // Player's best move deals 0 damage
    if (hitsToKOAI == 0 && hitsToKOPlayer > 0)
        return TRUE;

    // AI's best move deals 0 damage
    if (hitsToKOPlayer == 0 && hitsToKOAI > 0)
        return FALSE;

    // Neither mon can damage the other
    if (hitsToKOPlayer == 0 && hitsToKOAI == 0)
        return FALSE;

    // Free switch, need to outspeed or take 1 extra hit
    if (isFreeSwitch)
    {
        if (hitsToKOAI > hitsToKOPlayer || (hitsToKOAI == hitsToKOPlayer && isSwitchinFirst))
            return TRUE;
    }
    // Mid battle switch, need to take 1 or 2 extra hits depending on speed
    if (hitsToKOAI > hitsToKOPlayer + 1 || (hitsToKOAI == hitsToKOPlayer + 1 && isSwitchinFirst))
        return TRUE;
    return FALSE;
}

// This function splits switching behaviour depending on whether the switch is free.
// Everything runs in the same loop to minimize computation time. This makes it harder to read, but hopefully the comments can guide you!
static enum PartySlot GetBestMonIntegrated(struct SwitchAiContext *switchContext)
{
    struct IncomingHealInfo healInfoData;
    const struct IncomingHealInfo *healInfo = &healInfoData;
    u32 revengeKillerIds = 0, slowRevengeKillerIds = 0, fastThreatenIds = 0, slowThreatenIds = 0, damageMonIds = 0, generic1v1MonIds = 0;
    u32 batonPassIds = 0, typeMatchupIds = 0, typeMatchupEffectiveIds = 0, defensiveMonIds = 0, trapperIds = 0, healingCandidateIds = 0;
    enum PartySlot bestDefensiveMonId = PARTY_SLOT_NONE, bestTypeMatchupId = PARTY_SLOT_NONE, bestTypeMatchupEffectiveId = PARTY_SLOT_NONE, bestDamageMonId = PARTY_SLOT_NONE, bestHealGainId = PARTY_SLOT_NONE;
    enum PartySlot aceMonId = PARTY_SLOT_NONE;
    enum PartySlot bestLuauId = PARTY_SLOT_NONE;
    s32 bestLuauScore = 0;
    enum PartySlot bestEntryStatusId = PARTY_SLOT_NONE;
    s32 bestEntryStatusScore = 0;
    u32 aceMonCount = 0;
    s32 playerMonHP = gBattleMons[switchContext->opposingBattler].hp, maxDamageDealt = AI_SWITCHIN_DAMAGE_THRESHOLD, damageDealt = 0, bestHealGain = 0;
    enum Move aiMove, bestPlayerMove = MOVE_NONE, bestPlayerPriorityMove = MOVE_NONE;
    u32 hitsToKOAI, hitsToKOPlayer, hitsToKOAIPriority, maxHitsToKO = AI_DEFENSIVE_KO_THRESHOLD;
    uq4_12_t bestResist = AI_TYPE_MATCHUP_THRESHOLD, bestResistEffective = AI_TYPE_MATCHUP_THRESHOLD, typeMatchup; // 2.0 is the default "Neutral" matchup from GetBattlerTypeMatchup
    bool32 isFreeSwitch = IsFreeSwitch(switchContext->switchType, switchContext->battlerIn1, switchContext->opposingBattler), isSwitchinFirst, isSwitchinFirstPriority, canSwitchinWin1v1;
    u32 validMonIds = 0;

    GetIncomingHealInfo(switchContext->battler, &healInfoData);

    // Save existing battler data
    struct AiLogicData *savedAiLogicData = AllocSaveAiLogicData();
    struct BattlePokemon *savedBattleMons = AllocSaveBattleMons();
    u32 savedNotOnField = gBattleStruct->battlerState[switchContext->battler].notOnField;

    gBattleStruct->battlerState[switchContext->battler].notOnField = FALSE;
    // Iterate through mons
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        // Check mon validity
        if (!IsMonValidAndAliveForBattle(&switchContext->party[monIndex]))
            continue;
        // Check if mon is already in play or being sent in
        if (IsPartyMonOnFieldOrChosenToSwitch(switchContext->battler, monIndex, switchContext->battlerIn1, switchContext->battlerIn2))
            continue;
        // Check if partner wants to use this mon already
        if (IsPartyMonPlannedToBeSwitchedInByPartner(monIndex, switchContext->battler))
            continue;
        // Save Ace Pokemon for last
        if (IsAceMon(switchContext->battler, monIndex))
        {
            aceMonId = monIndex;
            aceMonCount++;
            continue;
        }

        validMonIds |= (1u << monIndex);
        switchContext->partyMonIndex = monIndex;
        InitializeSwitchinCandidate(switchContext->battler, monIndex, &switchContext->party[monIndex], savedBattleMons, savedAiLogicData);

        s32 entryStatusScore = 0;
        if (gAiLogicData->abilities[switchContext->battler] == ABILITY_SPORE_CLOUD)
            entryStatusScore = AI_GetSporeCloudEntryScore(switchContext->battler);
        else if (gAiLogicData->abilities[switchContext->battler] == ABILITY_HYPNOTIC_PATTERN)
            entryStatusScore = AI_GetHypnoticPatternEntryScore(switchContext->battler);
        else if (gAiLogicData->abilities[switchContext->battler] == ABILITY_VOODOO_STRENGTH)
            entryStatusScore = AI_GetVoodooStrengthEntryScore(switchContext->battler);
        else if (gAiLogicData->abilities[switchContext->battler] == ABILITY_NOBLESSE_OBLIGE)
            entryStatusScore = AI_GetNoblesseObligeEntryScore(switchContext->battler);
        else if (gAiLogicData->abilities[switchContext->battler] == ABILITY_NAUGHTY_OR_NICE
              || gAiLogicData->abilities[switchContext->battler] == ABILITY_LON_LON_BRED
              || gAiLogicData->abilities[switchContext->battler] == ABILITY_PURIFYING_NOMAD
              || gAiLogicData->abilities[switchContext->battler] == ABILITY_GOLDEN_RAINBOW)
            entryStatusScore = AI_GetCandidateEntryRecoveryAndDamageScore(switchContext->battler, monIndex);
        if ((gAiLogicData->abilities[switchContext->battler] == ABILITY_THORNS_EMBRACE || gAiLogicData->abilities[switchContext->battler] == ABILITY_OTHERWORDLY)
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_LORD_OF_THE_SEA
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_BLAZING_CALDERA
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_SAND_TRAP
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_FAN_THE_FLAMES
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_DIZZYING_DANCE
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_WINTERS_CARESS)
            entryStatusScore = GetOpposingEntryEffectScore(switchContext->battler, monIndex);
        s32 luauScore = gAiLogicData->abilities[switchContext->battler] == ABILITY_ENDLESS_LUAU ? AI_GetEndlessLuauScore(switchContext->battler) : 0;

        u32 originalHp = gBattleMons[switchContext->battler].hp;

        if (healInfo->healBeforeHazards)
        {
            gBattleMons[switchContext->battler].hp = gBattleMons[switchContext->battler].maxHP;
            if (healInfo->curesStatus)
                gBattleMons[switchContext->battler].status1 = 0;
        }

        // While not really invalid per se, not really wise to switch into this mon
        if (gAiLogicData->abilities[switchContext->battler] == ABILITY_TRUANT && IsTruantMonVulnerable(switchContext->battler, switchContext->opposingBattler))
            continue;

        // Get max number of hits for player to KO AI mon and type matchup for defensive switching
        s32 playerDamage = GetMaxDamagePlayerCouldDealToSwitchin(switchContext->battler, switchContext->opposingBattler, &bestPlayerMove);
        s32 playerPriorityDamage = GetMaxPriorityDamagePlayerCouldDealToSwitchin(switchContext->battler, switchContext->opposingBattler, &bestPlayerPriorityMove);
        hitsToKOAI = GetSwitchinHitsToKO(playerDamage, switchContext->battler, healInfo, originalHp, bestPlayerMove);
        hitsToKOAIPriority = bestPlayerPriorityMove == bestPlayerMove && playerPriorityDamage == playerDamage
            ? hitsToKOAI : GetSwitchinHitsToKO(playerPriorityDamage, switchContext->battler, healInfo, originalHp, bestPlayerPriorityMove);
        typeMatchup = GetBattlerTypeMatchup(switchContext->opposingBattler, switchContext->battler);
        canSwitchinWin1v1 = FALSE;
        bool32 anyMoveCanWin1v1 = FALSE;

        // Check through current mon's moves
        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            // Check that move has PP remaining before running calcs
            if (gBattleMons[switchContext->battler].pp[moveIndex] < 1)
                continue;
            aiMove = gBattleMons[switchContext->battler].moves[moveIndex];
            switchContext->aiMove = aiMove;
            damageDealt = AI_GetDamage(switchContext->battler, switchContext->opposingBattler, moveIndex, AI_SWITCHIN_ATTACKING, gAiLogicData);
            hitsToKOPlayer = GetNoOfHitsToKOBattler(switchContext->battler, switchContext->opposingBattler, moveIndex, AI_SWITCHIN_ATTACKING, CONSIDER_ENDURE);

            // Offensive switchin decisions are based on which whether switchin moves first and whether it can win a 1v1
            isSwitchinFirst = AI_IsFaster(switchContext->battler, switchContext->opposingBattler, aiMove, bestPlayerMove, CONSIDER_PRIORITY);
            canSwitchinWin1v1 = CanSwitchinWin1v1(hitsToKOAI, hitsToKOPlayer, isSwitchinFirst, isFreeSwitch);
            if (canSwitchinWin1v1 && hitsToKOAIPriority != 0)
            {
                isSwitchinFirstPriority = bestPlayerPriorityMove == bestPlayerMove ? isSwitchinFirst
                    : AI_IsFaster(switchContext->battler, switchContext->opposingBattler, aiMove, bestPlayerPriorityMove, CONSIDER_PRIORITY);
                canSwitchinWin1v1 = CanSwitchinWin1v1(hitsToKOAIPriority, hitsToKOPlayer, isSwitchinFirstPriority, isFreeSwitch);
            }
            anyMoveCanWin1v1 |= canSwitchinWin1v1;
            switchContext->canBattlerWin1v1 = canSwitchinWin1v1;

            // Dynamic mon choice function
            if (gDynamicAiMonChoiceFunc != NULL)
            {
                gDynamicAiMonChoiceFunc(switchContext);
            }

            // Keep harmful entry effects out of preferred categories. The mon
            // remains a valid fallback if there is no better required switch.
            if (entryStatusScore < 0 || luauScore < 0)
                continue;

            // Check for Baton Pass; hitsToKO requirements mean mon can boost and BP without dying whether it's slower or not
            if (GetMoveEffect(aiMove) == EFFECT_BATON_PASS)
            {
                if ((isSwitchinFirst && hitsToKOAI > 1) || hitsToKOAI > 2) // Need to take an extra hit if slower
                    batonPassIds |= (1u << monIndex);
            }

            // Check that good type matchups get at least two turns and set best type matchup mon
            if (typeMatchup < AI_TYPE_MATCHUP_THRESHOLD)
            {
                if (canSwitchinWin1v1)
                {
                    typeMatchupIds |= (1u << monIndex);
                    if (typeMatchup < bestResist)
                    {
                        bestResist = typeMatchup;
                        bestTypeMatchupId = monIndex;
                    }
                }
            }

            // Track max hits to KO and set defensive mon
            if (hitsToKOAI > AI_DEFENSIVE_KO_THRESHOLD)
            {
                if (canSwitchinWin1v1 || gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_STALL)
                {
                    defensiveMonIds |= (1u << monIndex);
                    if (hitsToKOAI > maxHitsToKO)
                    {
                        maxHitsToKO = hitsToKOAI;
                        bestDefensiveMonId = monIndex;
                    }
                }
            }

            if (canSwitchinWin1v1)
                generic1v1MonIds |= (1u << monIndex);

            // Check for mon with resistance and super effective move for best type matchup mon with effective move
            if (aiMove != MOVE_NONE && !IsBattleMoveStatus(aiMove))
            {
                if (typeMatchup < AI_TYPE_MATCHUP_THRESHOLD)
                {
                    if (gAiLogicData->effectiveness[switchContext->battler][switchContext->opposingBattler][moveIndex] >= UQ_4_12(2.0))
                    {
                        if (canSwitchinWin1v1)
                        {
                            typeMatchupEffectiveIds |= (1u << monIndex);
                            if (typeMatchup < bestResistEffective)
                            {
                                bestResistEffective = typeMatchup;
                                bestTypeMatchupEffectiveId = monIndex;
                            }
                        }
                    }
                }

                // If a self destruction move doesn't OHKO, don't factor it into revenge killing
                if (IsExplosionMove(aiMove) && damageDealt < playerMonHP)
                    continue;

                // Check that mon isn't one shot and set best damage mon
                if (damageDealt > AI_SWITCHIN_DAMAGE_THRESHOLD)
                {
                    if ((isFreeSwitch && hitsToKOAI > 1) || hitsToKOAI > 2) // This is a "default", we have uniquely low standards
                    {
                        damageMonIds |= (1u << monIndex);
                        if (damageDealt > maxDamageDealt)
                        {
                            maxDamageDealt = damageDealt;
                            bestDamageMonId = monIndex;
                        }
                    }
                }

                // Check if current mon can revenge kill in some capacity
                // If AI mon can one shot
                if (damageDealt >= playerMonHP)
                {
                    if (canSwitchinWin1v1)
                    {
                        if (isSwitchinFirst)
                            revengeKillerIds |= (1u << monIndex);
                        else
                            slowRevengeKillerIds |= (1u << monIndex);
                    }
                }

                // If AI mon can two shot
                if (damageDealt >= (playerMonHP / 2 + playerMonHP % 2)) // Modulo to handle odd numbers in non-decimal division
                {
                    if (canSwitchinWin1v1)
                    {
                        if (isSwitchinFirst)
                            fastThreatenIds |= (1u << monIndex);
                        else
                            slowThreatenIds |= (1u << monIndex);
                    }
                }

                // If mon can trap
                if ((AI_CanSwitchinAbilityTrapOpponent(gAiLogicData->abilities[switchContext->battler], switchContext->battler, switchContext->opposingBattler)
                    || (gAiLogicData->abilities[switchContext->battler] == ABILITY_TRACE
                     && !gAbilitiesInfo[gAiLogicData->abilities[switchContext->opposingBattler]].cantBeTraced
                     && AI_CanSwitchinAbilityTrapOpponent(gAiLogicData->abilities[switchContext->opposingBattler], switchContext->battler, switchContext->opposingBattler)))
                    && canSwitchinWin1v1)
                    trapperIds |= (1u << monIndex);
            }
        }

        if (anyMoveCanWin1v1 && gAiLogicData->abilities[switchContext->battler] == ABILITY_ENDLESS_LUAU
         && gBattleMons[switchContext->battler].hp > 0)
        {
            if (luauScore > bestLuauScore)
            {
                bestLuauScore = luauScore;
                bestLuauId = monIndex;
            }
        }

        if (entryStatusScore < 0 || luauScore < 0)
            continue;

        if (anyMoveCanWin1v1 && (gAiLogicData->abilities[switchContext->battler] == ABILITY_SPORE_CLOUD
         || gAiLogicData->abilities[switchContext->battler] == ABILITY_HYPNOTIC_PATTERN)
         && gBattleMons[switchContext->battler].hp > 0)
        {
            if (entryStatusScore > bestEntryStatusScore)
            {
                bestEntryStatusScore = entryStatusScore;
                bestEntryStatusId = monIndex;
            }
        }

        // Check for healing candidate - mon that benefits significantly from incoming heal
        if (healInfo->hasHealing)
        {
            u32 maxHP = gBattleMons[switchContext->battler].maxHP;
            s32 healGain = (s32)maxHP - (s32)originalHp;

            // For Wish, heal gain is the wish amount (capped at what can actually be gained)
            if (healInfo->healEndOfTurn && !healInfo->healBeforeHazards && !healInfo->healAfterHazards)
            {
                healGain = healInfo->healAmount;
                if (healGain > (s32)(maxHP - originalHp))
                    healGain = (s32)(maxHP - originalHp);
            }

            // Require significant heal gain (at least 25% of max HP), must win 1v1 with at least one move, and pick the best
            if (anyMoveCanWin1v1 && healGain > (s32)(maxHP / AI_WISH_HEAL_THRESHOLD))
            {
                healingCandidateIds |= (1u << monIndex);
                if (healGain > bestHealGain)
                {
                    bestHealGain = healGain;
                    bestHealGainId = monIndex;
                }
            }
        }
    }

    // Restore battler data
    gBattleStruct->battlerState[switchContext->battler].notOnField = savedNotOnField;
    FreeRestoreAiLogicData(savedAiLogicData);
    FreeRestoreBattleMons(savedBattleMons);

    // GetSwitchinCandidate returns either the *last* switchContext->party mon that met a threshold (without AI_FLAG_RANDOMIZE_SWITCHIN), or a random one that met a threshold
    // If we aren't using AI_FLAG_RANDOMIZE_SWITCHIN there are cases where we don't want the *last* mon, we want the *best* mon
    // Last revenge killer is fine, but if we're picking based on type matchup, we want the best one; so we track that and return accordingly
    bool32 getRandom = (gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_RANDOMIZE_SWITCHIN) ? TRUE : FALSE;

    // Different switching priorities depending on switching mid battle vs switching after a KO or slow switch
    if (isFreeSwitch)
    {
        // Return Dynamic > Trapper > Revenge Killer > Type Matchup > Healing Candidate > Baton Pass > Best Damage
        if (switchContext->dynamicMultipleIds != 0) return getRandom ? GetSwitchinCandidate(switchContext->dynamicMultipleIds, switchContext) : switchContext->dynamicSingleId;
        else if (trapperIds != 0)               return GetSwitchinCandidate(trapperIds, switchContext);
        else if (revengeKillerIds != 0)         return GetSwitchinCandidate(revengeKillerIds, switchContext);
        else if (slowRevengeKillerIds != 0)     return GetSwitchinCandidate(slowRevengeKillerIds, switchContext);
        else if (fastThreatenIds != 0)          return GetSwitchinCandidate(fastThreatenIds, switchContext);
        else if (slowThreatenIds != 0)          return GetSwitchinCandidate(slowThreatenIds, switchContext);
        else if (bestEntryStatusId != PARTY_SLOT_NONE) return bestEntryStatusId;
        else if (bestLuauId != PARTY_SLOT_NONE) return bestLuauId;
        else if (typeMatchupEffectiveIds != 0)  return getRandom ? GetSwitchinCandidate(typeMatchupEffectiveIds, switchContext) : bestTypeMatchupEffectiveId;
        else if (typeMatchupIds != 0)           return getRandom ? GetSwitchinCandidate(typeMatchupIds, switchContext) : bestTypeMatchupId;
        else if (healingCandidateIds != 0)      return getRandom ? GetSwitchinCandidate(healingCandidateIds, switchContext) : bestHealGainId;
        else if (batonPassIds != 0)             return GetSwitchinCandidate(batonPassIds, switchContext);
        else if (generic1v1MonIds != 0)         return GetSwitchinCandidate(generic1v1MonIds, switchContext);
        else if (damageMonIds != 0)             return getRandom ? GetSwitchinCandidate(damageMonIds, switchContext) : bestDamageMonId;
    }
    else
    {
        // Return Dynamic > Trapper > Type Matchup > Best Defensive > Healing Candidate > Baton Pass
        if (switchContext->dynamicMultipleIds != 0) return getRandom ? GetSwitchinCandidate(switchContext->dynamicMultipleIds, switchContext) : switchContext->dynamicSingleId;
        else if (trapperIds != 0)               return GetSwitchinCandidate(trapperIds, switchContext);
        else if (bestEntryStatusId != PARTY_SLOT_NONE) return bestEntryStatusId;
        else if (bestLuauId != PARTY_SLOT_NONE) return bestLuauId;
        else if (typeMatchupEffectiveIds != 0)  return getRandom ? GetSwitchinCandidate(typeMatchupEffectiveIds, switchContext) : bestTypeMatchupEffectiveId;
        else if (typeMatchupIds != 0)           return getRandom ? GetSwitchinCandidate(typeMatchupIds, switchContext) : bestTypeMatchupId;
        else if (defensiveMonIds != 0)          return getRandom ? GetSwitchinCandidate(defensiveMonIds, switchContext) : bestDefensiveMonId;
        else if (healingCandidateIds != 0)      return getRandom ? GetSwitchinCandidate(healingCandidateIds, switchContext) : bestHealGainId;
        else if (batonPassIds != 0)             return GetSwitchinCandidate(batonPassIds, switchContext);
        else if (generic1v1MonIds != 0)         return GetSwitchinCandidate(generic1v1MonIds, switchContext);
    }

    // Not required to switch here and no good candidates, bail
    if (switchContext->switchType == SWITCH_MID_BATTLE_OPTIONAL)
        return PARTY_SLOT_NONE;

    // Fallback
    if (validMonIds != 0)
        return GetValidSwitchinCandidate(validMonIds, switchContext);

    // If ace mon is the last available Pokemon and U-Turn/Volt Switch or Eject Pack/Button was used - switch to the mon.
    if (aceMonId != PARTY_SLOT_NONE && CountUsablePartyMons(switchContext->battler) <= aceMonCount)
        return aceMonId;

    return PARTY_SLOT_NONE;
}

static enum PartySlot GetBestMonVanilla(struct SwitchAiContext *switchContext)
{
    s32 aceMonCount = 0;
    u32 validMonIds = 0, batonPassIds = 0, typeMatchupIds = 0;
    enum PartySlot bestDamageId = PARTY_SLOT_NONE, aceMonId = PARTY_SLOT_NONE;
    u32 bestResist = UQ_4_12(2.0), typeMatchup, bestDamage = 0;

    // Save existing battler data
    struct AiLogicData *savedAiLogicData = AllocSaveAiLogicData();
    struct BattlePokemon *savedBattleMons = AllocSaveBattleMons();
    u32 savedNotOnField = gBattleStruct->battlerState[switchContext->battler].notOnField;

    gBattleStruct->battlerState[switchContext->battler].notOnField = FALSE;

    // Iterate through mons
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        // Check mon validity
        if (!IsMonValidAndAliveForBattle(&switchContext->party[monIndex]))
            continue;
        // Check if mon is already in play or being sent in
        if (IsPartyMonOnFieldOrChosenToSwitch(switchContext->battler, monIndex, switchContext->battlerIn1, switchContext->battlerIn2))
            continue;
        // Check if partner wants to use this mon already
        if (IsPartyMonPlannedToBeSwitchedInByPartner(monIndex, switchContext->battler))
            continue;
        // Save Ace Pokemon for last
        if (IsAceMon(switchContext->battler, monIndex))
        {
            aceMonId = monIndex;
            aceMonCount++;
            continue;
        }
        validMonIds |= (1u << monIndex);
        switchContext->partyMonIndex = monIndex;
        InitializeSwitchinCandidate(switchContext->battler, monIndex, &switchContext->party[monIndex], savedBattleMons, savedAiLogicData);

        // While not really invalid per se, not really wise to switch into this mon
        if (gAiLogicData->abilities[switchContext->battler] == ABILITY_TRUANT && IsTruantMonVulnerable(switchContext->battler, switchContext->opposingBattler))
            continue;

        typeMatchup = GetBattlerTypeMatchup(switchContext->opposingBattler, switchContext->battler);

        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            // Check that move has PP remaining before running calcs
            if (gBattleMons[switchContext->battler].pp[moveIndex] < 1)
                continue;

            enum Move aiMove = gBattleMons[switchContext->battler].moves[moveIndex];
            switchContext->aiMove = aiMove;

            // Dynamic mon choice function
            if (gDynamicAiMonChoiceFunc != NULL)
            {
                gDynamicAiMonChoiceFunc(switchContext);
            }

            // Baton Pass
            if (GetMoveEffect(aiMove) == EFFECT_BATON_PASS)
            {
                batonPassIds |= (1u << monIndex);
            }

            // Type Matchup
            if (typeMatchup < bestResist && gAiLogicData->effectiveness[switchContext->battler][switchContext->opposingBattler][moveIndex] >= UQ_4_12(2.0))
            {
                bestResist = typeMatchup;
                typeMatchupIds |= (1u << monIndex);
            }

            // Best damage
            if (aiMove != MOVE_NONE && !IsBattleMoveStatus(aiMove))
            {
                u32 aiDmg = AI_GetDamage(switchContext->battler, switchContext->opposingBattler, moveIndex, AI_SWITCHIN_ATTACKING, gAiLogicData);
                if (aiDmg > bestDamage)
                {
                    bestDamage = aiDmg;
                    bestDamageId = monIndex;
                }
            }
        }
    }

    // Restore battler data
    gBattleStruct->battlerState[switchContext->battler].notOnField = savedNotOnField;
    FreeRestoreAiLogicData(savedAiLogicData);
    FreeRestoreBattleMons(savedBattleMons);
    SetBattlerAiData(switchContext->battler, gAiLogicData);

    bool32 getRandom = (gAiThinkingStruct->aiFlags[switchContext->battler] & AI_FLAG_RANDOMIZE_SWITCHIN) ? TRUE : FALSE;

    // Dynamic > Baton Pass > Type Matchup > Best Damage
    if (switchContext->dynamicMultipleIds != 0) return getRandom ? GetSwitchinCandidate(switchContext->dynamicMultipleIds, switchContext) : switchContext->dynamicSingleId;
    else if (batonPassIds != 0)                 return GetSwitchinCandidate(batonPassIds, switchContext);
    else if (typeMatchupIds != 0)               return GetSwitchinCandidate(typeMatchupIds, switchContext);
    else if (bestDamageId != PARTY_SLOT_NONE)   return bestDamageId;

    // Not required to switch here and no good candidates, bail
    if (switchContext->switchType == SWITCH_MID_BATTLE_OPTIONAL)
        return PARTY_SLOT_NONE;

    // Fallback
    if (validMonIds != 0)
        return GetValidSwitchinCandidate(validMonIds, switchContext);

    if (aceMonId != PARTY_SLOT_NONE && CountUsablePartyMons(switchContext->battler) <= aceMonCount)
        return aceMonId;

    return PARTY_SLOT_NONE;
}

static enum PartySlot GetNextMonInParty(struct SwitchAiContext *switchContext)
{
    // Iterate through mons
    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < switchContext->lastId; monIndex++)
    {
        // Check mon validity
        if (!IsMonValidAndAliveForBattle(&switchContext->party[monIndex]))
        {
            continue;
        }
        // Check if mon is already in play or being sent in
        if (IsPartyMonOnFieldOrChosenToSwitch(switchContext->battler, monIndex, switchContext->battlerIn1, switchContext->battlerIn2))
        {
            continue;
        }
        // Check if partner wants to use this mon already
        if (IsPartyMonPlannedToBeSwitchedInByPartner(monIndex, switchContext->battler))
        {
            continue;
        }
        return monIndex;
    }
    return PARTY_SLOT_NONE;
}

enum PartySlot GetMostSuitableMonToSwitchInto(enum BattlerId battler, enum SwitchType switchType)
{
    enum BattlerId opposingBattler = 0;
    enum PartySlot bestMonId = PARTY_SLOT_NONE;
    enum BattlerId battlerIn1 = 0, battlerIn2 = 0;
    s32 lastId = GetAILastPartyIndex(battler); // + 1
    struct Pokemon *party;

    if (gBattleStruct->monToSwitchIntoId[battler] != PARTY_SLOT_NONE)
        return gBattleStruct->monToSwitchIntoId[battler];

    opposingBattler = GetActiveBattlerIds(battler, &battlerIn1, &battlerIn2);
    party = GetBattlerParty(battler);

    struct SwitchAiContext switchContext = {0};
    switchContext.battler = battler;
    switchContext.opposingBattler = opposingBattler;
    switchContext.party = party;
    switchContext.lastId = lastId;
    switchContext.battlerIn1 = battlerIn1;
    switchContext.battlerIn2 = battlerIn2;
    switchContext.switchType = switchType;
    switchContext.dynamicSingleId = PARTY_SLOT_NONE;
    switchContext.dynamicMultipleIds = 0;

    if (gAiThinkingStruct->aiFlags[battler] & AI_FLAG_SEQUENCE_SWITCHING)
    {
        bestMonId = GetNextMonInParty(&switchContext);
        return bestMonId;
    }

    // Only use better mon selection if AI_FLAG_SMART_MON_CHOICES is set for the trainer.
    if (gAiThinkingStruct->aiFlags[battler] & AI_FLAG_SMART_MON_CHOICES && !IsDoubleBattle()) // Double Battles aren't included in AI_FLAG_SMART_MON_CHOICE. Defaults to regular switch in logic
    {
        bestMonId = GetBestMonIntegrated(&switchContext);
        return bestMonId;
    }

    // This all handled by the GetBestMonIntegrated function if the AI_FLAG_SMART_MON_CHOICES flag is set
    else
    {
        bestMonId = GetBestMonVanilla(&switchContext);
        return bestMonId;
    }
}

enum PartySlot AI_SelectRevivalBlessingMon(enum BattlerId battler)
{
    s32 lastId = GetAILastPartyIndex(battler); // + 1
    enum BattlerId opposingBattler = 0;
    struct Pokemon *party = GetBattlerParty(battler);
    enum PartySlot bestMonId = PARTY_SLOT_NONE;
    s32 bestScore = -1;

    if (IsDoubleBattle())
    {
        opposingBattler = GetOppositeBattler(battler);
        if (gAbsentBattlerFlags & (1u << opposingBattler))
            opposingBattler ^= BIT_FLANK;
    }
    else
    {
        opposingBattler = GetOppositeBattler(battler);
    }

    // Save existing battler data
    struct AiLogicData *savedAiLogicData = AllocSaveAiLogicData();
    struct BattlePokemon *savedBattleMons = AllocSaveBattleMons();
    u32 savedNotOnField = gBattleStruct->battlerState[battler].notOnField;

    gBattleStruct->battlerState[battler].notOnField = FALSE;

    for (enum PartySlot monIndex = PARTY_SLOT_0; monIndex < lastId; monIndex++)
    {
        if (GetMonData(&party[monIndex], MON_DATA_HP) != 0)
            continue; // Only consider fainted mons

        bool32 isAceMon = IsAceMon(battler, monIndex);

        InitializeSwitchinCandidate(battler, monIndex, &party[monIndex], savedBattleMons, savedAiLogicData);
        gBattleMons[battler].hp = gBattleMons[battler].maxHP / 2; // Revival Blessing restores half HP
        gBattleMons[battler].status1 = 0;

        // Avoid reviving something that will immediately faint to hazards
        if (GetSwitchinHazardsDamage(battler) >= gBattleMons[battler].hp)
            continue;

        s32 bestDamage = 0;
        for (u32 moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            enum Move aiMove = gBattleMons[battler].moves[moveIndex];
            if (aiMove == MOVE_NONE || gBattleMons[battler].pp[moveIndex] == 0)
                continue;

            s32 damage = AI_GetDamage(battler, opposingBattler, moveIndex, AI_SWITCHIN_ATTACKING, gAiLogicData);
            if (damage > bestDamage)
                bestDamage = damage;
        }

        uq4_12_t typeMatchup = GetBattlerTypeMatchup(opposingBattler, battler);
        s32 score = bestDamage + gBattleMons[battler].maxHP;

        // Reviving the ace is usually high value. give it a small bonus but still let matchup/coverage decide
        if (isAceMon)
            score += gBattleMons[battler].maxHP / 3;

        // Prefer mons that don't face a terrible defensive matchup on entry
        if (typeMatchup < UQ_4_12(1.0))
            score += gBattleMons[battler].maxHP / 4;
        else if (typeMatchup > UQ_4_12(4.0))
            score -= gBattleMons[battler].maxHP / 4;

        if (score > bestScore)
        {
            bestScore = score;
            bestMonId = monIndex;
        }
    }

    // Restore battler data
    gBattleStruct->battlerState[battler].notOnField = savedNotOnField;
    FreeRestoreAiLogicData(savedAiLogicData);
    FreeRestoreBattleMons(savedBattleMons);
    SetBattlerAiData(battler, gAiLogicData);

    if (bestMonId == PARTY_SLOT_NONE)
        bestMonId = GetFirstFaintedPartyIndex(battler);

    return bestMonId;
}

static void SetBattlerStatusForSwitchin(enum BattlerId battler)
{
    if (gAiLogicData->abilities[battler] == ABILITY_ROCKY_CARAPACE || gAiLogicData->abilities[battler] == ABILITY_RAPID_RUNNER)
        return;
    if (gAiLogicData->abilities[battler] == ABILITY_MOON_ATTUNED)
    {
        // The entry cure also removes status inflicted by entry hazards.
        gBattleMons[battler].status1 = STATUS1_NONE;
        return;
    }
    enum BattleSide side = GetBattlerSide(battler);
    for (u32 i = 0; i < gBattleStruct->numHazards[side]; i++)
    {
        enum Hazards hazard = gBattleStruct->hazardsQueue[side][i];
        if (hazard == HAZARDS_FRIGID_SPIKES
         && gAiLogicData->holdEffects[battler] != HOLD_EFFECT_HEAVY_DUTY_BOOTS
         && gAiLogicData->holdEffects[battler] != HOLD_EFFECT_CURE_FRZ
         && gAiLogicData->holdEffects[battler] != HOLD_EFFECT_CURE_STATUS
         && AI_IsBattlerGrounded(battler)
         && CanFrigidSpikesFrostbite(battler, gAiLogicData->abilities[battler]))
        {
            gBattleMons[battler].status1 = STATUS1_FROSTBITE;
            return;
        }
        if (hazard == HAZARDS_TOXIC_SPIKES && IsSwitchinTSpikesAffected(battler))
        {
            if (gSideTimers[side].toxicSpikesAmount == 1)
                gBattleMons[battler].status1 = STATUS1_POISON;
            else
                gBattleMons[battler].status1 = STATUS1_TOXIC_POISON | STATUS1_TOXIC_TURN(1);
            return;
        }
    }
}

static void SetBattlerStatStagesForSwitchin(enum BattlerId battler, enum BattlerId opposingBattler, u32 fieldStatus)
{
    enum Ability aiAbility = gAiLogicData->abilities[battler];
    enum HoldEffect aiHoldEffect = gAiLogicData->holdEffects[battler];
    enum Item aiItem = gAiLogicData->items[battler];
    bool32 isStickyWebsAffected = (IsHazardOnSide(GetBattlerSide(battler), HAZARDS_STICKY_WEB)
                                && aiAbility != ABILITY_ROCKY_CARAPACE
                                && aiAbility != ABILITY_RAPID_RUNNER
                                && !HasClearBodyAbility(aiAbility) && aiAbility != ABILITY_WHITE_SMOKE && aiAbility != ABILITY_FULL_METAL_BODY
                                && aiHoldEffect != HOLD_EFFECT_CLEAR_AMULET
                                && IsBattlerAffectedByHazards(battler, aiHoldEffect, FALSE)
                                && IsBattlerGrounded(battler, aiAbility, aiHoldEffect));

    bool32 opponentStatDrop = FALSE;

    // Ability stat changes
    if (aiAbility == ABILITY_PEOPLES_CHAMP)
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            gBattleMons[battler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[stat] + 1);
    switch(aiAbility)
    {
    case ABILITY_INTREPID_SWORD:
        gBattleMons[battler].statStages[STAT_ATK] += 1;
        break;
    case ABILITY_HONED_HUNTER:
        if (GetSwitchinHazardsDamage(battler) < gBattleMons[battler].hp)
        {
            gBattleMons[battler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_ATK] + 1);
            gBattleMons[battler].statStages[STAT_ACC] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_ACC] + 1);
        }
        break;
    case ABILITY_GEM_GREMLIN:
        if (IsHazardOnSide(GetBattlerSide(battler), HAZARDS_STEALTH_ROCK))
            for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
                gBattleMons[battler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[stat] + 1);
        break;
    case ABILITY_PROTECTIVE_POWER:
        if (CountHealthyTrainerMons(battler) == 1)
            gBattleMons[battler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_SPEED] + 1);
        break;
    case ABILITY_GULP_UP:
        if (IsDoubleBattle() && IsBattlerPresent(GetPartnerBattler(battler))
         && !IsCommanderActive(GetPartnerBattler(battler))
         && GetSwitchinHazardsDamage(battler) < gBattleMons[battler].hp)
        {
            gBattleMons[battler].statStages[STAT_DEF] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_DEF] + 2);
            gBattleMons[battler].statStages[STAT_SPDEF] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_SPDEF] + 2);
        }
        break;
    case ABILITY_UMBRAL_WITCH:
        gBattleMons[battler].statStages[STAT_SPATK] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_SPATK] + 2);
        break;
    case ABILITY_FURCHARGED:
        gBattleMons[battler].statStages[STAT_SPDEF] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_SPDEF] + 1);
        break;
    case ABILITY_DAUNTLESS_SHIELD:
        gBattleMons[battler].statStages[STAT_DEF] += 1;
        break;
    case ABILITY_DOWNLOAD:
        gBattleMons[battler].statStages[GetDownloadStat(battler)] += 1;
        break;
    case ABILITY_GUARDIANS_GROWL:
    {
        enum Ability other = gAiLogicData->abilities[opposingBattler];
        bool32 changed = FALSE, affected = FALSE;
        if (IsBattlerAlly(battler, opposingBattler))
            break;
        if (other == ABILITY_GUARD_DOG && !gBattleMons[opposingBattler].volatiles.substitute
         && !(gSideStatuses[GetBattlerSide(opposingBattler)] & SIDE_STATUS_MIST))
        {
            if (gBattleMons[opposingBattler].statStages[STAT_ATK] > MIN_STAT_STAGE)
                gBattleMons[opposingBattler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_ATK] + 1);
            break;
        }
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPATK; stat++)
        {
            if ((stat != STAT_ATK && stat != STAT_SPATK) || !AI_CanGuardiansGrowlLowerStat(battler, opposingBattler, stat))
                continue;
            if (other == ABILITY_MIRROR_ARMOR)
            {
                gBattleMons[battler].statStages[stat] = max(MIN_STAT_STAGE, gBattleMons[battler].statStages[stat] - 1);
                continue;
            }
            affected = TRUE;
            if (other == ABILITY_CONTRARY)
                gBattleMons[opposingBattler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[stat] + 1);
            else
            {
                gBattleMons[opposingBattler].statStages[stat] = max(MIN_STAT_STAGE, gBattleMons[opposingBattler].statStages[stat] - (HasSimpleAbility(other) ? 2 : 1));
                changed = opponentStatDrop = TRUE;
                if (HasDefiantAbility(other))
                    gBattleMons[opposingBattler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_ATK] + 2);
                if (HasCompetitiveAbility(other))
                    gBattleMons[opposingBattler].statStages[STAT_SPATK] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_SPATK] + 2);
            }
        }
        if (changed && other == ABILITY_RATTLED && GetConfig(B_UPDATED_INTIMIDATE) >= GEN_8)
            gBattleMons[opposingBattler].statStages[STAT_SPEED] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_SPEED] + 1);
        if (affected && gAiLogicData->holdEffects[opposingBattler] == HOLD_EFFECT_ADRENALINE_ORB)
            gBattleMons[opposingBattler].statStages[STAT_SPEED] = other == ABILITY_CONTRARY
                ? max(MIN_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_SPEED] - 1)
                : min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_SPEED] + (HasSimpleAbility(other) ? 2 : 1));
        if (changed || affected)
            gAiLogicData->speedStats[opposingBattler] = GetBattlerTotalSpeedStat(opposingBattler, other, gAiLogicData->holdEffects[opposingBattler]);
        break;
    }
    case ABILITY_FEROCIOUS_FANGS:
    case ABILITY_SCAREDY_MAW:
    case ABILITY_INTIMIDATE:
    case ABILITY_AERIAL_TERROR:
    case ABILITY_FURIOUS_CHARGE:
    case ABILITY_MINDLESS_RAMPAGE:
        if (gAiLogicData->abilities[opposingBattler] != ABILITY_FURIOUS_CHARGE
         && (gAiLogicData->abilities[opposingBattler] != ABILITY_TRUE_POWER || GetConfig(B_UPDATED_INTIMIDATE) < GEN_8)
         && CanLowerStat(battler, opposingBattler, gAiLogicData, STAT_ATK))
        {
            if (gAiLogicData->abilities[opposingBattler] == ABILITY_CONTRARY)
            {
                gBattleMons[opposingBattler].statStages[STAT_ATK] += 1;
            }
            else
            {
                opponentStatDrop = TRUE;
                gBattleMons[opposingBattler].statStages[STAT_ATK] -= 1;
                if (HasDefiantAbility(gAiLogicData->abilities[opposingBattler]))
                    gBattleMons[opposingBattler].statStages[STAT_ATK] += 2;
                if (HasCompetitiveAbility(gAiLogicData->abilities[opposingBattler]))
                    gBattleMons[opposingBattler].statStages[STAT_SPATK] += 2;
            }
        }
        break;
    case ABILITY_SUCCULENT_TRAP:
    {
        if (IsBattlerAlly(battler, opposingBattler))
            break;
        enum Ability other = gAiLogicData->abilities[opposingBattler];
        bool32 alreadyNegative = gBattleMons[opposingBattler].statStages[STAT_EVASION] < DEFAULT_STAT_STAGE;
        bool32 loweredEvasion = FALSE;
        if (AI_CanSucculentTrapLowerEvasion(battler, opposingBattler))
        {
            if (other == ABILITY_MIRROR_ARMOR)
            {
                // The reflected drop has the original holder as its new target.
                if (AI_CanSucculentTrapLowerEvasion(opposingBattler, battler))
                    gBattleMons[battler].statStages[STAT_EVASION] = max(MIN_STAT_STAGE, gBattleMons[battler].statStages[STAT_EVASION] - 1);
            }
            else if (other == ABILITY_CONTRARY)
                gBattleMons[opposingBattler].statStages[STAT_EVASION]++;
            else
            {
                s32 stages = HasSimpleAbility(other) ? 2 : 1;
                loweredEvasion = TRUE;
                gBattleMons[opposingBattler].statStages[STAT_EVASION] = max(MIN_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_EVASION] - stages);
                if (HasDefiantAbility(other))
                    gBattleMons[opposingBattler].statStages[STAT_ATK] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_ATK] + 2);
                if (HasCompetitiveAbility(other))
                    gBattleMons[opposingBattler].statStages[STAT_SPATK] = min(MAX_STAT_STAGE, gBattleMons[opposingBattler].statStages[STAT_SPATK] + 2);
            }
        }
        if (loweredEvasion && gAiLogicData->holdEffects[opposingBattler] == HOLD_EFFECT_WHITE_HERB)
        {
            for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
                if (gBattleMons[opposingBattler].statStages[stat] < DEFAULT_STAT_STAGE)
                    gBattleMons[opposingBattler].statStages[stat] = DEFAULT_STAT_STAGE;
            gAiLogicData->speedStats[opposingBattler] = GetBattlerTotalSpeedStat(opposingBattler, other, gAiLogicData->holdEffects[opposingBattler]);
        }
        enum BattlerId savedAbilityBattler = gBattlerAbility;
        if (alreadyNegative && CanSetNonVolatileStatus(battler, opposingBattler, ABILITY_SUCCULENT_TRAP, other, MOVE_EFFECT_POISON, CHECK_TRIGGER)
         && gAiLogicData->holdEffects[opposingBattler] != HOLD_EFFECT_CURE_PSN
         && gAiLogicData->holdEffects[opposingBattler] != HOLD_EFFECT_CURE_STATUS)
        {
            gBattleMons[opposingBattler].status1 = STATUS1_POISON;
            gAiLogicData->speedStats[opposingBattler] = GetBattlerTotalSpeedStat(opposingBattler, other, gAiLogicData->holdEffects[opposingBattler]);
        }
        gBattlerAbility = savedAbilityBattler;
        break;
    }
    case ABILITY_SUPERSWEET_SYRUP:
        if (CanLowerStat(battler, opposingBattler, gAiLogicData, STAT_EVASION))
        {
            if (gAiLogicData->abilities[opposingBattler] == ABILITY_CONTRARY)
            {
                gBattleMons[opposingBattler].statStages[STAT_EVASION] += 1;
            }
            else
            {
                opponentStatDrop = TRUE;
                gBattleMons[opposingBattler].statStages[STAT_EVASION] -= 1;
                if (HasDefiantAbility(gAiLogicData->abilities[opposingBattler]))
                    gBattleMons[opposingBattler].statStages[STAT_ATK] += 2;
                if (HasCompetitiveAbility(gAiLogicData->abilities[opposingBattler]))
                    gBattleMons[opposingBattler].statStages[STAT_SPATK] += 2;
            }
        }
        break;
    case ABILITY_WINDBORNE:
        if ((gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND)
         && GetSwitchinHazardsDamage(battler) < gBattleMons[battler].hp)
            gBattleMons[battler].statStages[STAT_EVASION] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[STAT_EVASION] + 1);
        break;
    case ABILITY_WIND_RIDER:
        if (gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND)
            gBattleMons[battler].statStages[STAT_ATK] += 1;
        break;
    case ABILITY_BLAZE_HERITAGE:
        gBattleMons[battler].statStages[STAT_ATK]++;
        gBattleMons[battler].statStages[STAT_SPEED]++;
        [[fallthrough]];
    case ABILITY_DEFIANT:
        if (isStickyWebsAffected)
            gBattleMons[battler].statStages[STAT_ATK] += 2;
        break;
    case ABILITY_AQUA_HERITAGE:
        gBattleMons[battler].statStages[STAT_DEF]++;
        gBattleMons[battler].statStages[STAT_SPDEF]++;
        break;
    case ABILITY_OTHERWORDLY:
    case ABILITY_COMPETITIVE:
        if (isStickyWebsAffected)
            gBattleMons[battler].statStages[STAT_SPATK] += 2;
        break;
    case ABILITY_CONTRARY:
        if (isStickyWebsAffected)
            gBattleMons[battler].statStages[STAT_SPEED] += 1;
    default:
        break;
    }

    // Item stat changes
    switch(aiHoldEffect)
    {
    case HOLD_EFFECT_TERRAIN_SEED:
    {
        struct TerrainInfo battleTerrain = gBattleTerrainInfo[gFieldTimers.terrain];
        if (gFieldTimers.terrain != B_TERRAIN_NONE && GetItemHoldEffectParam(aiItem) == battleTerrain.seedHoldEffect)
            gBattleMons[battler].statStages[battleTerrain.seedStat] += 1;
        break;
    }
    case HOLD_EFFECT_ATTACK_UP:
        if (HasEnoughHpToEatBerry(battler, aiAbility, GetItemHoldEffectParam(aiItem), aiItem))
            gBattleMons[battler].statStages[STAT_ATK] += 1;
        break;
    case HOLD_EFFECT_DEFENSE_UP:
        if (HasEnoughHpToEatBerry(battler, aiAbility, GetItemHoldEffectParam(aiItem), aiItem))
            gBattleMons[battler].statStages[STAT_DEF] += 1;
        break;
    case HOLD_EFFECT_SPEED_UP:
        if (HasEnoughHpToEatBerry(battler, aiAbility, GetItemHoldEffectParam(aiItem), aiItem))
            gBattleMons[battler].statStages[STAT_SPEED] += 1;
        break;
    case HOLD_EFFECT_SP_ATTACK_UP:
        if (HasEnoughHpToEatBerry(battler, aiAbility, GetItemHoldEffectParam(aiItem), aiItem))
            gBattleMons[battler].statStages[STAT_SPATK] += 1;
        break;
    case HOLD_EFFECT_SP_DEFENSE_UP:
        if (HasEnoughHpToEatBerry(battler, aiAbility, GetItemHoldEffectParam(aiItem), aiItem))
            gBattleMons[battler].statStages[STAT_SPDEF] += 1;
        break;
    case HOLD_EFFECT_ROOM_SERVICE:
        if (gFieldStatuses & STATUS_FIELD_TRICK_ROOM)
            gBattleMons[battler].statStages[STAT_SPEED] -= 1;
        break;
    case HOLD_EFFECT_MIRROR_HERB:
        if (opponentStatDrop && HasDefiantAbility(gAiLogicData->abilities[opposingBattler]))
            gBattleMons[battler].statStages[STAT_ATK] += 2;
        if (opponentStatDrop && HasCompetitiveAbility(gAiLogicData->abilities[opposingBattler]))
            gBattleMons[battler].statStages[STAT_SPATK] += 2;
        break;
    default:
        break;
    }

    // Hazard stat changes
    if (isStickyWebsAffected && aiHoldEffect != HOLD_EFFECT_WHITE_HERB)
    {
        s32 change = aiAbility == ABILITY_CONTRARY ? 1 : HasSimpleAbility(aiAbility) ? -2 : -1;
        gBattleMons[battler].statStages[STAT_SPEED] = max(MIN_STAT_STAGE,
            gBattleMons[battler].statStages[STAT_SPEED] + (aiAbility == ABILITY_CONTRARY ? 0 : change));
        if (IsHazardOnSide(GetBattlerSide(battler), HAZARDS_MALIGNED_WEB)
         && !HasClearBodyAbility(aiAbility) && aiAbility != ABILITY_WHITE_SMOKE && aiAbility != ABILITY_FULL_METAL_BODY
         && aiHoldEffect != HOLD_EFFECT_CLEAR_AMULET)
        {
            gBattleMons[battler].statStages[STAT_DEF] = min(MAX_STAT_STAGE, max(MIN_STAT_STAGE, gBattleMons[battler].statStages[STAT_DEF] + change));
            gBattleMons[battler].statStages[STAT_SPDEF] = min(MAX_STAT_STAGE, max(MIN_STAT_STAGE, gBattleMons[battler].statStages[STAT_SPDEF] + change));
        }
    }
}

static void SetBattlerHPChangeForSwitch(enum BattlerId battler, enum BattlerId opposingBattler)
{
    s32 maxHP = gBattleMons[battler].maxHP;
    s32 currentHP = gBattleMons[battler].hp - GetSwitchinHazardsDamage(battler);
    s32 itemHeal = GetSwitchinSingleUseItemHealing(battler, opposingBattler, currentHP);

    if (itemHeal > 0)
    {
        if ((currentHP + itemHeal) > maxHP)
            currentHP = maxHP;
        else
            currentHP = currentHP + itemHeal;
    }
    gBattleMons[battler].hp = max(0, currentHP);
}

// Set potential field effect from ability for switch in
static void SetBattlerVolatilesForSwitchin(enum BattlerId battler, u32 weather, u32 fieldStatus)
{
    switch (gAiLogicData->abilities[battler])
    {
    case ABILITY_VESSEL_OF_RUIN:
        gBattleMons[battler].volatiles.vesselOfRuin = TRUE;
        break;
    case ABILITY_SWORD_OF_RUIN:
        gBattleMons[battler].volatiles.swordOfRuin = TRUE;
        break;
    case ABILITY_TABLETS_OF_RUIN:
        gBattleMons[battler].volatiles.tabletsOfRuin = TRUE;
        break;
    case ABILITY_BEADS_OF_RUIN:
        gBattleMons[battler].volatiles.beadsOfRuin = TRUE;
        break;
    case ABILITY_QUARK_DRIVE:
        if (gFieldTimers.terrain == B_TERRAIN_ELECTRIC || gAiLogicData->holdEffects[battler] == HOLD_EFFECT_BOOSTER_ENERGY)
            gBattleMons[battler].volatiles.boosterEnergyActivated = TRUE;
        break;
    case ABILITY_PROTOSYNTHESIS:
        if ((weather & B_WEATHER_SUN) || gAiLogicData->holdEffects[battler] == HOLD_EFFECT_BOOSTER_ENERGY)
            gBattleMons[battler].volatiles.boosterEnergyActivated = TRUE;
        break;
    case ABILITY_WIND_POWER:
        if (gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND)
            gBattleMons[battler].volatiles.chargeTimer = 2;
        break;
    case ABILITY_SUPREME_OVERLORD:
        gBattleMons[battler].volatiles.supremeOverlordCounter = min(5, gBattleStruct->faintCounter[GetBattlerTrainer(battler)]);
        break;
    default:
        break;
    }
}
