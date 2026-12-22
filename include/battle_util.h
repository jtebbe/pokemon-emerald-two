#ifndef GUARD_BATTLE_UTIL_H
#define GUARD_BATTLE_UTIL_H

#include "move.h"
#include "constants/abilities.h"
#include "constants/battle_util.h"
#include "constants/battle_string_ids.h"
#include "constants/hold_effects.h"
#include "constants/battle_stat_change.h"

static inline bool32 HasAbilityChoiceLock(enum Ability ability)
{
    return ability == ABILITY_GORILLA_TACTICS || ability == ABILITY_UNSTOPPABLE_ROLL;
}

struct DamageContext
{
    enum BattlerId battlerAtk:3;
    enum BattlerId battlerDef:3;
    u32 fixedBasePower:8;
    u32 weather:16;
    u32 unused:2;

    enum Move move;
    enum Move chosenMove; // For Trump Card and Me First
    enum Type moveType;

    uq4_12_t typeEffectivenessModifier;
    enum Ability abilities[MAX_BATTLERS_COUNT];
    enum HoldEffect holdEffects[MAX_BATTLERS_COUNT];

    // Flags
    u32 isCrit:1;
    u32 randomFactor:1;
    u32 updateFlags:1;
    u32 isAnticipation:1;
    u32 isSelfInflicted:1;
    u32 aiCalc:1;
    u32 aiCheckBerryModifier:1; // Flags that KOing through a berry should be checked
    u32 airBalloonBlocked:1;
    u32 abilityBlocked:1;
    u32 runScript:1;  // Used during actual combat where scripts have to be run / flags need to be set
    u32 terrain:4;
    u32 useStoredTypeEffectiveness:1;
    u32 hitIndex:3; // Contributor index for Haunting Shrieks; zero is the user.
    u32 deferredTeraShellFactors:3; // Apply defensive ability resistance after Omnipotence's chart floor.
    u32 skipMushroomMadnessPrediction:1;
    u32 gloriousManeCappedTargets:4;
    u32 frostfeltHatredWeakened:1; // AI forecast, applied per hit without changing the real field.
    u32 scorchingBlast:1; // Primary Fire typing, including while checking a second type.
    u32 choosingHiddenPower:1;
    u32 choosingAdaptiveType:1; // Freeze the incoming type while testing defensive typings.
    u32 padding:2;
};

// Helper struct to keep the arg list small and prevent constant recalculations of abilities/hold effects.
struct BattleCalcValues
{
    enum BattlerId battlerAtk:3;
    enum BattlerId battlerDef:3;
    enum Move move:16;
    enum BattleMoveEffects moveEffect:10;
    enum Ability abilities[MAX_BATTLERS_COUNT];
    enum HoldEffect holdEffects[MAX_BATTLERS_COUNT];
    u32 onlyChecking:1;
    u32 isStatusMove:1;
    u32 skipFieldAccuracyAbilities:1; // AI batch has no Darkened Skies or Abyssal Shock holder.
};

enum Type GetHiddenPowerMoveType(struct DamageContext *ctx, bool32 randomTie);
void ResolveHiddenPowerType(struct DamageContext *ctx);
void SetHiddenPowerType(enum BattlerId attacker, enum BattlerId target, bool32 randomTie);
u32 GetEcocollapseTypeMask(enum BattlerId battler);
bool32 CleaningStationCanHelp(enum BattlerId battler);
void ApplyCleaningStation(enum BattlerId battler);
bool32 IsImmediateAbilityCounter(enum BattlerId battler);
void FinishImmediateAbilityCounter(void);
void StartAbilityCalledMove(enum BattlerId battler, enum Ability ability, enum Move move, enum MoveSlot slot);
u32 GetAccumulatedDamage(void);
bool32 TryEndTurnOctocannon(void);
bool32 TryEndTurnGallantGuardian(void);
void StartEndTurnGallantGuardian(enum BattlerId battler, enum Move move, enum MoveSlot slot, enum BattlerId target);
void StartEndTurnOctocannon(enum BattlerId battler, enum Move move, enum MoveSlot slot, enum BattlerId target);
bool32 TryLunarRevival(enum BattlerId battler);
bool32 TryScaredyMawSwitch(void);
u32 CountHighlanderFaintedAllies(enum BattlerId battler);
bool32 IsMovePsysyncAffected(enum BattlerId battler, enum Move move, enum Type type);
u32 GetHauntingShrieksHitCount(enum BattlerId battler);
struct Pokemon *GetHauntingShrieksContributor(enum BattlerId battler, u32 hitIndex);

void HandleAction_ThrowBall(void);
enum BattleWeather GetBattleWeather(u32 weather);
bool32 EndOrContinueWeather(void);
enum DamageCategory GetReflectDamageMoveDamageCategory(enum BattlerId battler, enum Move move);
bool32 ShouldTeraShellDistortTypeMatchups(struct DamageContext *ctx);
bool32 IsUnnerveBlocked(enum BattlerId battler, enum Item itemId);
bool32 IsAffectedByFollowMe(enum BattlerId battlerAtk, enum BattleSide defSide, enum Move move);
enum BattlerId GetFollowMeTarget(enum BattlerId battlerAtk, enum BattleSide defSide, enum Move move);
enum BattlerId GetPassiveAbilityRedirector(enum BattlerId battlerAtk, enum BattleSide defSide, enum Move move, const enum Ability *abilities, enum HoldEffect holdEffectAtk);
void HandleAction_UseMove(void);
void RecordBattleKnockout(enum BattlerId battler, bool32 isMoveHpCost);
void HandleAction_Switch(void);
void HandleAction_UseItem(void);
bool32 TryRunFromBattle(enum BattlerId battler);
void HandleAction_Run(void);
void HandleAction_WatchesCarefully(void);
void HandleAction_SafariZoneBallThrow(void);
void HandleAction_ThrowBait(void);
void HandleAction_GoNear(void);
void HandleAction_SafariZoneRun(void);
void HandleAction_WallyBallThrow(void);
void HandleAction_TryFinish(void);
void HandleAction_NothingIsFainted(void);
void HandleAction_ActionFinished(void);
enum BattlerId GetBattlerForBattleScript(u8 caseId);
bool32 IsBattlerMarkedForControllerExec(enum BattlerId battler);
void MarkBattlerForControllerExec(enum BattlerId battler);
void MarkBattlerReceivedLinkData(enum BattlerId battler);
void CancelMultiTurnMoves(enum BattlerId battler);
bool32 IsLastMonToMove(enum BattlerId battler);
void PrepareStringBattleWithWait(enum StringID stringId, enum BattlerId battler);
void PrepareStringBattle(enum StringID stringId, enum BattlerId battler);
void PrepareStringBattleWithWait(enum StringID stringId, enum BattlerId battler);
void ResetSentPokesToOpponentValue(void);
void OpponentSwitchInResetSentPokesToOpponentValue(enum BattlerId battler);
void UpdateSentPokesToOpponentValue(enum BattlerId battler);
void BattleScriptPush(const u8 *bsPtr);
void BattleScriptPushCursor(void);
void BattleScriptCall(const u8 *bsPtr);
void BattleScriptPop(void);
u32 TrySetCantSelectMoveBattleScript(enum BattlerId battler);
u32 CheckMoveLimitations(enum BattlerId battler, u8 unusableMoves, u32 check);
bool32 AreAllMovesUnusable(enum BattlerId battler);
u8 GetImprisonedMovesCount(enum BattlerId battler, enum Move move);
s32 GetDrainedBigRootHp(enum BattlerId battler, s32 hp);
bool32 IsAbilityAndRecord(enum BattlerId battler, enum Ability battlerAbility, enum Ability abilityToCheck);
bool32 HandleFaintedMonActions(void);
bool32 HasNoMonsToSwitch(enum BattlerId battler, enum PartySlot partyIdBattlerOn1, enum PartySlot partyIdBattlerOn2);
enum WeatherFailure TryChangeBattleWeather(enum BattlerId battler, u32 battleWeatherId, enum Ability ability);
bool32 TryChangeBattleTerrain(enum BattlerId battler, enum BattleTerrain terrain);
bool32 IsPowderMoveBlocked(struct DamageContext *ctx);
bool32 CanTargetBlockPranksterMove(struct DamageContext *ctx, s32 movePriority);
bool32 CanPsychicTerrainProtectTarget(struct DamageContext *ctx, s32 movePriority);
bool32 CanMoveBeBlockedByTarget(struct DamageContext *ctx, s32 movePriority);
bool32 CanAbilityAbsorbMove(struct DamageContext *ctx);
u32 GetAquaticFormDamageFactor(struct DamageContext *ctx);
bool32 TryChangeWeatherWithAbility(enum BattlerId battler, u32 battleWeather, enum Ability ability);
enum BattleWeather GetMoveSummonedWeather(enum Ability ability, enum Type moveType);
void ClearBattleWeather(void);
enum MoveEffect GetHighVoltageStatus(enum BattlerId source, enum BattlerId target, enum Ability targetAbility, bool32 choose);
u32 GetEffectiveBattlerStatus(enum BattlerId battler, enum Ability ability);
static inline bool32 HasApexMoveStatus(enum Ability ability)
{
    return ability == ABILITY_ICEBORN || ability == ABILITY_SHOCKBORN || ability == ABILITY_FLAMEBORN
        || ability == ABILITY_BLACKENED_WINGS;
}

enum MoveEffect GetApexMoveStatus(enum Ability ability, enum Type moveType);
bool32 CanFrigidStareFrostbite(enum BattlerId battler, enum BattlerId target, enum Ability targetAbility);
bool32 TryFieldEffects(enum FieldEffectCases caseId);
bool32 TrySlipstream(struct BattleCalcValues *cv);
bool32 TryToxicDustEntry(enum BattlerId battler);
bool32 TrySilkSprayer(enum BattlerId battler);
bool32 TryNectarHoarder(enum BattlerId battler);
bool32 TryGulpUp(enum BattlerId battler);
void ReleaseGulpUp(enum BattlerId battler);
bool32 CanGulpUpPairSwitch(enum BattlerId battler);
bool32 TryGulpUpEndTurn(enum BattlerId battler);
bool32 TryGulpUpForcedExit(enum BattlerId battler);
bool32 TrySnotRocks(enum BattlerId battler);
u32 GetAvailableCoreStatBoostMask(enum BattlerId battler, enum Stat excluded);
bool32 TryShiningSignalOrStimScent(enum BattlerId battler, enum Ability ability);
bool32 TryThornsEmbraceEntry(enum BattlerId battler);
bool32 TryLordOfTheSeaEntry(enum BattlerId battler);
bool32 TryBlazingCalderaEntry(enum BattlerId battler);
void ApplyLordOfTheSeaWhirlpool(enum BattlerId source, enum BattlerId target);
u32 GetHighlyAdaptiveTypeMask(struct DamageContext *ctx);
bool32 CanHighlyAdaptiveChangeType(struct DamageContext *ctx);
bool32 TryPondshakerEntry(enum BattlerId battler);
bool32 IsPondshakerSportActive(enum BattlerId battler);
bool32 IsHpDrainingMove(enum Move move);
bool32 TryFanTheFlamesEntry(enum BattlerId battler);
bool32 TryDizzyingDanceEntry(enum BattlerId battler);
bool32 TrySandTrapEntry(enum BattlerId battler);
bool32 TryPearlPower(enum BattlerId battler, bool32 entry);
void ApplyEntryBinding(enum BattlerId source, enum BattlerId target, enum Move move);
bool32 TryNaughtyOrNiceEntry(enum BattlerId battler);
bool32 TryGracefulGlideEntry(enum BattlerId battler);
bool32 TryUnstoppableRollEntry(enum BattlerId battler);
bool32 TryForestWeirdingEntry(enum BattlerId battler);
bool32 TryCopyrightFraudEntry(enum BattlerId battler);
bool32 TryLonLonBredEntry(enum BattlerId battler);
bool32 TryPurifyingNomadEntry(enum BattlerId battler);
bool32 TryGoldenRainbowEntry(enum BattlerId battler);
bool32 TryThunderRunnerTerrainBoost(enum BattlerId battler);
bool32 TryEruptionHeraldFollowUp(bool32 endTurn);
u32 AbilityBattleEffects(enum AbilityEffect caseID, enum BattlerId battler, enum Ability ability, enum Move move, bool32 shouldAbilityTrigger);
bool32 TryPrimalReversion(enum BattlerId battler);
bool32 IsNeutralizingGasOnField(void);
bool32 IsMoldBreakerTypeAbility(enum BattlerId battler, enum Ability ability, enum Move move);
enum Ability GetBattlerAbilityIgnoreMoldBreaker(enum BattlerId battler);
enum Ability GetBattlerAbilityNoAbilityShield(enum BattlerId battler);
enum Ability GetBattlerAbilityInternal(enum BattlerId battler, bool32 ignoreMoldBreaker, bool32 noAbilityShield);
enum Ability GetBattlerAbility(enum BattlerId battler);
bool32 HasApexAbility(enum BattlerId battler);
enum Ability GetBattlerApexAbility(enum BattlerId battler);
static inline bool32 AbilitySkipsRecharge(enum Ability ability)
{
    return ability == ABILITY_TIME_DOMINUS || ability == ABILITY_ANCIENT_HELIX;
}

u32 GetBattleEffectDuration(enum BattlerId battler, u32 normalDuration);
bool32 IsAbilityOnSideWithArr(enum BattlerId effectBattler, enum Ability ability, enum Ability abilities[], enum BattlerId *abilityBattler);
bool32 IsBattlerLoafing(enum BattlerId battler);
bool32 AreEndTurnEventsRunning(void);
void UpdateTruantToggle(enum BattlerId battler);
void OverwriteBattlerAbility(enum BattlerId battler, enum Ability ability);
void UpdateTruantToggleForAbilityChange(enum BattlerId battler, enum Ability oldAbility);
void UpdateTruantTogglesOnNeutralizingGasEnd(void);
void ResetTruantToggleOnAbilitySuppression(enum BattlerId battler);
u32 IsAbilityOnSide(enum BattlerId battler, enum Ability ability);
u32 IsAbilityOnField(enum Ability ability);
u32 IsAbilityPreventingEscape(enum BattlerId battler);
bool32 IsBattlerProtected(struct BattleCalcValues *cv);
bool32 CanApexAbilityBypassProtect(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability ability, enum Move move);
enum ProtectType GetProtectType(enum ProtectMethod method);
bool32 IsRagebaiterActive(void);
bool32 IsTrapjawActive(enum BattlerId battler);
u32 GetTrapjawDamage(enum BattlerId battler);
bool32 CanThornsEmbraceInfatuate(enum BattlerId target);
u32 GetEmblazenedBurnDamage(enum BattlerId battler);
bool32 IsRapidNRashRecoilMove(enum Move move);
bool32 CanBattlerEscape(enum BattlerId battler); // no ability check
u32 GetAbyssalEmbraceDamage(enum BattlerId battler);
u32 GetSpikyGripDamage(enum BattlerId battler);
bool32 IsSpikyGripPreventingMove(enum BattlerId battler, enum Move move, bool32 categoryResolved);
bool32 IsBattlerTaunted(enum BattlerId battler, enum Ability ability);
bool32 IsTauntPreventingMove(enum BattlerId battler, enum Ability ability, enum Move move);
u32 GetBleedDamage(enum BattlerId battler);
bool32 IsHypnotistTarget(enum BattlerId attacker, enum BattlerId target, enum Move move);
void BattleScriptExecute(const u8 *BS_ptr);
void BattleScriptPushCursorAndCallback(const u8 *BS_ptr);
void ClearVariousBattlerFlags(enum BattlerId battler);
void HandleAction_RunBattleScript(void);
u32 SetRandomTarget(enum BattlerId battlerAtk);
u32 GetBattleMoveTarget(enum Move move, enum MoveTarget moveTarget);
enum HoldEffect GetBattlerHoldEffect(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectIgnoreAbility(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectIgnoreNegation(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectInternal(enum BattlerId battler, enum Ability ability);
u32 GetBattlerHoldEffectParam(enum BattlerId battler);
bool32 CanBattlerAvoidContactEffects(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move);
bool32 IsMoveMakingContact(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move);
bool32 IsCanopyAllyType(enum BattlerId battler, enum Type type);
bool32 IsBattlerGrounded(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
u32 GetMoveSlot(enum Move *moves, enum Move move);
u32 CountOtherBattlersKnowingMove(enum BattlerId battler, enum Move move, bool32 aiCalc);
u32 GetBattlerWeight(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
u32 GetCriticalHitOdds(u32 critChance);
u32 GetToxicDustDivisor(void);
s32 ApplyToxicDustDamage(struct DamageContext *ctx, s32 damage);
bool32 DiveBomberAlwaysCrits(struct DamageContext *ctx);
s32 ApplyDiveBomberDamage(struct DamageContext *ctx, s32 damage);
s32 ApplyApexHitDamageModifiers(struct DamageContext *ctx, s32 damage);
bool32 HasTruePolarityPartner(enum BattlerId battler, enum Ability ability);
bool32 HasOpposingNeurotoxic(enum BattlerId battler, const enum Ability abilities[]);
bool32 HasApexRawStatBoost(enum BattlerId battler, enum Ability ability, enum Stat stat);
u32 ApplyApexRawStatModifiers(enum BattlerId battler, enum Ability ability, enum Stat stat, u32 value);
s32 CalcCritChanceStage(struct DamageContext *ctx);
s32 CalcCritChanceStageGen1(struct DamageContext *ctx);
s32 CalculateMoveDamage(struct DamageContext *ctx);
s32 CalculateMoveDamageVars(struct DamageContext *ctx);
s32 DoFixedDamageMoveCalc(struct DamageContext *ctx);
s32 ApplyModifiersAfterDmgRoll(struct DamageContext *ctx, s32 dmg);
uq4_12_t CalcTypeEffectivenessMultiplier(struct DamageContext *ctx);
uq4_12_t CalcPartyMonTypeEffectivenessMultiplier(enum Move move, enum Species speciesDef, enum Ability abilityDef);
uq4_12_t GetTypeModifier(enum Type atkType, enum Type defType);
uq4_12_t GetOverworldTypeEffectiveness(struct Pokemon *mon, enum Type moveType);
void UpdateMoveResultFlags(uq4_12_t modifier, u32 *resultFlags);
u32 GetSnotRocksDamage(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum Hazards hazard);
enum BattlerId GetGemGremlinOnSide(enum BattleSide side);
bool32 TryGemGremlin(enum BattlerId battler);
bool32 TryGemGremlinField(void);
s32 GetStealthHazardDamage(enum TypeSideHazard hazardType, enum BattlerId battler);
u32 GetSerpentsRetortDamage(enum BattlerId battler);
s32 GetStealthHazardDamageByTypesAndHP(enum TypeSideHazard hazardType, enum Type type1, enum Type type2, u32 maxHp);
bool32 CanMegaEvolve(enum BattlerId battler);
void ActivateMegaEvolution(enum BattlerId battler);
bool32 IsBattlerMegaEvolved(enum BattlerId battler);
bool32 IsBattlerPrimalReverted(enum BattlerId battler);
enum Species GetBattleFormChangeTargetSpecies(enum BattlerId battler, enum FormChanges method, enum Ability ability);
bool32 TryRevertPartyMonFormChange(enum PartySlot partyIndex);
bool32 TryBattleFormChange(enum BattlerId battler, enum FormChanges method, enum Ability ability);
bool32 DoBattlersShareType(enum BattlerId battler1, enum BattlerId battler2);
bool32 CanBattlerGetOrLoseItem(enum BattlerId fromBattler, enum BattlerId battler, enum Item itemId);
enum Species GetBattlerVisualSpecies(enum BattlerId battler);
bool32 TryClearIllusion(enum BattlerId battler, enum Ability ability);
enum Species GetIllusionMonSpecies(enum BattlerId battler);
struct Pokemon *GetIllusionMonPtr(enum BattlerId battler);
void ClearIllusionMon(enum BattlerId battler);
enum PartySlot GetIllusionMonPartyId(struct Pokemon *party, struct Pokemon *mon, struct Pokemon *partnerMon, enum BattlerId battler);
void SetIllusionMon(struct Pokemon *mon, enum BattlerId battler);
enum ImmunityHealStatusOutcome TryImmunityAbilityHealStatus(enum BattlerId battler);
bool32 ShouldGetStatBadgeBoost(u16 flagId, enum BattlerId battler);
uq4_12_t GetBadgeBoostModifier(void);
enum DamageCategory GetBattleMoveCategory(enum Move move);
bool32 IsDistortionActive(void);
bool32 IsPureBlissActive(void);
enum BattlerId GetVolcanismBattler(enum BattlerId target);
u32 GetScalyScrapperDamage(enum BattlerId battler);
bool32 CanApplyMeanLook(enum BattlerId battler);
bool32 CanApplyLeechSeed(enum BattlerId battler);
void SetDynamicMoveCategory(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move);
bool32 CanFling(enum BattlerId battlerAtk, enum Ability abilityAtk);
bool32 IsTelekinesisBannedSpecies(enum Species species);
bool32 IsHealBlockPreventingMove(enum BattlerId battler, enum Move move);
bool32 IsGravityPreventingMove(enum Move move);
bool32 IsBelchPreventingMove(enum BattlerId battler, enum Move move);
bool32 HasEnoughHpToEatBerry(enum BattlerId battler, enum Ability ability, u32 hpFraction, enum Item itemId);
bool32 IsPartnerMonFromSameTrainer(enum BattlerId battler);
enum DamageCategory GetCategoryBasedOnStats(enum BattlerId battler);
void SetShellSideArmCategory(void);
bool32 MoveIsAffectedBySheerForce(enum Move move);
u32 GetSporeCloudEffects(enum BattlerId source, enum BattlerId target, enum Ability targetAbility);
bool32 CanHypnoticPatternSleep(enum BattlerId source, enum BattlerId target, enum Ability targetAbility);
bool32 IsLullingMelodiesMove(enum Move move);
bool32 IsConductionZoneMove(enum Move move, enum Type type, enum BattleTerrain terrain);
bool32 CanLullingMelodiesGainPriority(enum BattlerId battler);
bool32 CanAuroralHeraldSetVeil(enum BattlerId battler, u32 weather, enum HoldEffect holdEffect);
u32 GetAuroralHeraldBattler(enum BattlerId battler, const enum Ability abilities[]);
bool32 TryAuroralHeraldFrostbite(struct BattleCalcValues *cv, enum BattlerId target);
bool32 IsNineTailLegendTriggered(enum BattlerId attacker, enum BattlerId holder);
bool32 IsMoveNineTailLegendDisabled(enum BattlerId battler, enum Move move);
u32 GetNineTailLegendCritBoost(enum BattlerId battler, const enum Ability abilities[]);
bool32 IsMoonAttunedMove(enum Move move);
bool32 IsMoonAttunedActive(enum BattlerId battler, const enum Ability abilities[]);
u32 GetMoonAttunedHealing(enum BattlerId user, enum Move move, u32 amount, const enum Ability abilities[]);
bool32 CanMoonAttunedRestore(enum BattlerId battler);
u32 AdvanceBadPoisonDamage(enum BattlerId battler);
bool32 CanAirPurifierCleanse(enum BattlerId battler);
bool32 IsSheerForceAffected(enum Move move, enum Ability ability);
void SetItemsToRestoreAfterBattle(enum BattleTrainer trainer, u32 partySlot);
void TryRestoreHeldItems(void);
void RestoreCaughtWildMonHeldItem(struct Pokemon *mon, enum BattlerId battler);
struct LostItem *GetLostItemState(enum BattleTrainer trainer, u32 slot);
bool32 CanStealItem(enum BattlerId battlerStealing, enum BattlerId battlerItem, enum Item item);
void TrySaveExchangedItem(enum BattlerId battler, enum Item stolenItem);
bool32 IsBattlerAffectedByHazards(enum BattlerId battler, enum HoldEffect holdEffect, bool32 toxicSpikes);
void SortBattlersByRawSpeed(enum BattlerId battlers[]);
void SortBattlersBySpeed(enum BattlerId *battlers, bool32 slowToFast);
bool32 BlocksPrankster(enum Move move, enum BattlerId battlerPrankster, enum BattlerId battlerDef, bool32 checkTarget);
bool32 PickupHasValidTarget(enum BattlerId battler);
bool32 CantPickupItem(u32 battler);
u32 GetWeather(void);
enum Type GetAmpedBloomFollowUpType(enum Type moveType, u32 weather);
enum BattlerId GetDancerAbilitySource(enum BattlerId battler, const enum Ability *abilities);
void QueuePostActionContactMove(enum BattlerId user, enum BattlerId target, enum Ability ability);
u32 GetAttackerWeather(enum HoldEffect holdEffect, enum Ability ability, u32 weather);
u32 GetRiverEsperStatMask(enum Type moveType, u32 weather);
bool32 IsBattlerWeatherAffected(enum HoldEffect holdEffect, u32 weather, u32 weatherFlags);
enum MoveTarget GetBattlerMoveSelectionTargetType(enum BattlerId battler, enum Move move);
enum MoveTarget GetBattlerMoveTargetType(enum BattlerId battler, enum Move move);
enum MoveTarget GetMindlessRampageMoveTarget(enum Move move, enum MoveTarget target);
u32 GetBattlerMoveStrikeCount(enum BattlerId battler, enum Move move);
bool32 IsMoveAfterimageSlashAffected(enum BattlerId battler, enum Ability ability, enum Move move);
bool32 IsMoveGnashingTeethAffected(enum BattlerId battler, enum Move move);
bool32 IsMoveSoundEchoAffected(enum BattlerId battler, enum Move move);
bool32 IsMoveGreatMindsAffected(enum BattlerId battler, enum Move move);
#define GREAT_MINDS_HITS 5
bool32 CanTargetBattler(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move);
void CopyMonLevelAndBaseStatsToBattleMon(enum BattlerId battler, struct Pokemon *mon, bool32 updateSpeedStat);
void CopyMonAbilityAndTypesToBattleMon(enum BattlerId battler, struct Pokemon *mon);
void RecalcBattlerStats(enum BattlerId battler, struct Pokemon *mon);
bool32 IsGen6ExpShareEnabled(void);
bool32 MoveHasAdditionalEffect(enum Move move, enum MoveEffect moveEffect);
bool32 MoveHasAdditionalEffectOnSide(enum Move move, enum MoveEffect moveEffect);
bool32 MoveHasAdditionalEffectWithChance(enum Move move, enum MoveEffect moveEffect, u32 chance);
bool32 MoveHasAdditionalEffectSelf(enum Move move, enum MoveEffect moveEffect);
bool32 IsMoveEffectRemoveSpeciesType(enum Move move, enum MoveEffect moveEffect, enum Type type);
bool32 MoveHasChargeTurnAdditionalEffect(enum Move move);
bool32 CanTargetPartner(enum BattlerId battlerAtk, enum BattlerId battlerDef);
bool32 IsBattlerUnaffectedByMove(enum BattlerId battler);
bool32 IsBattlerMoveResultSet(enum BattlerId battler, enum MoveResultFlags flag);
void AddBattlerMoveResultFlag(enum BattlerId battler, enum MoveResultFlags flag);
bool32 MoodyCantRaiseStat(u32 stat);
enum Item GetInfiniteStashEndTurnBerry(enum BattlerId battler, bool32 chooseRandom);
enum Item GetInfiniteStashResistBerry(enum Type type);
bool32 MoodyCantLowerStat(u32 stat);
bool32 IsPsychicTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsMistyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsGrassyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsElectricTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsAnyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsBattlerTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain terrain, enum BattleTerrain currTerrain);
enum Stat GetHighestStatId(enum BattlerId battler);
enum Stat GetParadoxHighestStatId(enum BattlerId battler);
enum Stat GetParadoxBoostedStatId(enum BattlerId battler);

bool32 CanBeSlept(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef, enum SleepClauseBlock isBlockedBySleepClause);
bool32 CanBePoisoned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef);
bool32 CanBeBurned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability ability);
bool32 CanBeParalyzed(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef);
bool32 CanBeFrozen(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef);
bool32 CanFrigidSpikesFrostbite(enum BattlerId battler, enum Ability ability);
bool32 CanSetNonVolatileStatus(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum MoveEffect secondaryMoveEffect, enum ResultOption option);
bool32 CanBeConfused(enum BattlerId battlerAtk, enum BattlerId effectBattler);
bool32 IsSafeguardProtected(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk);
void TryToRevertMimicryAndFlags(void);
u32 CountBattlerStatIncreases(enum BattlerId battler, bool32 countEvasionAcc);
bool32 BattlerHasCopyableChanges(enum BattlerId battler);
bool32 ChangeTypeBasedOnTerrain(enum BattlerId battler);
u32 GetBattlerGender(enum BattlerId battler);
bool32 AreBattlersOfOppositeGender(enum BattlerId battler1, enum BattlerId battler2);
bool32 AreBattlersOfSameGender(enum BattlerId battler1, enum BattlerId battler2);
u32 CalcSecondaryEffectChance(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move);
bool32 MoveEffectIsGuaranteed(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move);
void GetBattlerTypes(enum BattlerId battler, bool32 ignoreTera, enum Type types[static 3]);
bool32 CanMonParticipateInSkyBattle(struct Pokemon *mon);
void RemoveBattlerType(enum BattlerId battler, enum Type type);
enum Type GetBattleMoveType(enum Move move);
void TryActivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty);
void TryDeactivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty);
bool32 IsSleepClauseActiveForSide(enum BattleSide battlerSide);
bool32 IsSleepClauseEnabled(void);
bool32 PlayerAndPartnerSharePartyMenu(void);
bool32 AreMultiPartiesHalfTeams(void);
bool32 AreMultiPartiesFullTeams(void);
bool32 IsPlayerMultiPartyFullTeam(void);
void ClearDamageCalcResults(void);
u32 DoesDestinyBondFail(enum BattlerId battler);
bool32 IsMoveEffectBlockedByTarget(enum Ability ability);
bool32 SetTargetToNextPursuiter(enum BattlerId battlerDef);
bool32 IsPursuitMove(enum BattlerId battler, enum Move move, enum Ability ability);
bool32 IsPursuitTargetSet(void);
void ClearPursuitValuesIfSet(enum BattlerId battler);
void ClearPursuitValues(void);
bool32 HasWeatherEffect(void);
bool32 HadMoreThanHalfHpNowDoesnt(enum BattlerId battler);
bool32 TrySwitchInEjectPack(enum EjectPackTiming timing);
bool32 EmergencyExitCanBeTriggered(enum BattlerId battler, enum Ability ability);
bool32 TryTriggerSymbiosis(enum BattlerId battler, u32 ally);
bool32 TrySymbiosis(enum BattlerId battler, enum Item itemId, const u8 *nextInstr);
void BestowItem(enum BattlerId battlerAtk, enum BattlerId battlerDef);
ARM_FUNC u32 GetBattlerVolatile(enum BattlerId battler, enum Volatile _volatile);
void SetMonVolatile(enum BattlerId battler, enum Volatile _volatile, u32 newValue);
bool32 ItemHealMonVolatile(enum BattlerId battler, enum Item itemId);
void PushHazardTypeToQueue(enum BattleSide side, enum Hazards hazardType);
void SetSpikesLayer(enum BattleSide side, u32 amount);
void SetToxicSpikesLayer(enum BattleSide side, u32 amount);
bool32 IsHazardOnSide(enum BattleSide side, enum Hazards hazardType);
bool32 AreAnyHazardsOnSide(enum BattleSide side);
bool32 IsHazardOnSideAndClear(enum BattleSide side, enum Hazards hazardType);
void RemoveHazardFromField(enum BattleSide side, enum Hazards hazardType);
enum TwoTurnMoveActivation GetTwoTurnMoveActivation(struct BattleCalcValues *cv, u32 weather);
bool32 CanMoveSkipAccuracyCalc(struct BattleCalcValues *cv, u32 weather, enum ResultOption option);
u32 ApplySwiftSkitterAccuracy(enum BattlerId attacker, enum BattlerId defender, u32 accuracy);
u32 GetTotalAccuracy(struct BattleCalcValues *cv, u32 weather);
u32 GetAbyssalShockBattler(enum BattlerId battler, const enum Ability *abilities);
bool32 DoesOHKOMoveMissTarget(struct BattleCalcValues *cv);
bool32 DoesMoveMissTarget(struct BattleCalcValues *cv);
bool32 IsSemiInvulnerable(enum BattlerId battler, enum SemiInvulnerableExclusion excludeCommander);
bool32 CanBreakThroughSemiInvulnerablity(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move);
bool32 BreaksThroughSemiInvulnerableState(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move, enum SemiInvulnerableState state);
bool32 IsBattlerOnAir(enum BattlerId battler);
bool32 HasPartnerTrainer(enum BattlerId battler);
bool32 IsAffectedByPowderMove(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
enum Move GetNaturePowerMove(void);
void RemoveAbilityFlags(enum BattlerId battler);
void RemoveRuinAbilityFlags(enum BattlerId battler);
void CheckSetUnburden(enum BattlerId battler);
bool32 IsDazzlingAbility(enum BattlerId battler, enum Ability ability);
bool32 CanGloriousManeLimitDamage(struct DamageContext *ctx);
enum Move GetFrostfeltHatredTargetMove(enum BattlerId target);
bool32 CanSpicedDreamsSleep(enum BattlerId battler);
bool32 IsSpicedDreamsBoosted(enum BattlerId battler, bool32 aiCalc);
u32 GetSeaHeraldBattler(enum BattlerId battler, enum Type type, const enum Ability *abilities);
u32 GetVoodooStrengthStats(enum BattlerId battler, enum Ability ability, enum Stat *stats);
bool32 TryVoodooStrength(enum BattlerId battler);
u32 GetFickleForecastsWeathers(u32 weather, enum BattleWeather *choices);
bool32 IsTechnicolorType(enum Type type);
enum Type *GetTechnicolorTypeHistory(enum BattlerId battler);
u32 GetTechnicolorTypePool(enum BattlerId battler, enum Type *types);
bool32 TryTechnicolorTypeChange(enum BattlerId battler);
bool32 IsTechnicolorMove(enum BattlerId battler, enum Move move, enum Ability ability, enum HoldEffect holdEffect);
enum Type GetTechnicolorMoveType(struct DamageContext *ctx);
void ResolveTechnicolorMoveType(struct DamageContext *ctx);
void SetTechnicolorTargetType(enum BattlerId target);
bool32 IsAllowedToUseBag(void);
bool32 IsTunnelTroubleMove(enum Ability ability, enum Move move, enum Type moveType);
bool32 IsAnyTargetTurnDamaged(enum BattlerId battlerAtk, enum SubCheck subCheck);
bool32 IsAnyTargetAffected(void);
bool32 IsMimikyuDisguised(enum BattlerId battler);
bool32 IsDoubleSpreadMove(void);
bool32 IsBattlerInvalidForSpreadMove(enum BattlerId battlerAtk, enum BattlerId battlerDef);
void SetStartingStatus(enum StartingStatus status);
void ResetStartingStatuses(void);
bool32 IsUsableWhileAsleepEffect(enum BattleMoveEffects effect);
bool32 ChangeOrderTargetAfterAttacker(enum BattlerId battlerDef);
void TryUpdateEvolutionTracker(enum EvolutionConditions evolutionCondition, u32 upAmount, enum Move usedMove);
bool32 CanUseMoveConsecutively(enum BattlerId battler);
void TryResetConsecutiveUseCounter(enum BattlerId battler);
void SetOrClearRageVolatile(void);
enum BattlerId GetTargetBySlot(enum BattlerId battlerAtk, u32 slot);
bool32 IsNaturalEnemy(enum Species speciesAttacker, enum Species speciesTarget);
enum Stat GetDownloadStat(enum BattlerId battler);
bool32 BattlerJustSwitchedIn(enum BattlerId battler);
bool32 IsBattlersFirstTurn(enum BattlerId battler);
u32 CountHealthyTrainerMons(enum BattlerId battler);
bool32 IsProtectivePowerOutnumbered(enum BattlerId battler);
enum BattlerId GetCopyrightFraudTarget(enum BattlerId battler);
bool32 ApplyCopyrightFraud(enum BattlerId battler, bool32 recordHistory);
enum BattlerId GetLonLonBredTarget(enum BattlerId battler);
bool32 PurifyingNomadCanCureParty(enum BattlerId battler);
u32 GetGoldenRainbowRevivalMask(enum BattlerId battler);
struct PartyState *GetBattlerPartyState(enum BattlerId battler);
void SetValuesOnFaint(enum BattlerId battler);
bool32 IsVictoryCatch(void);
bool32 IsVictoryCatchGuaranteed(void);
bool32 IsBattlerInvolvedInSkyDrop(enum BattlerId battler);
const u8 *GetRestFailureScript(enum BattlerId battler, enum Ability ability);
bool32 IsAsleepOrComatose(enum BattlerId battler, enum Ability ability);
u32 GetWeatherFromOverworldWeather(u32 owWeather);
enum BattleTerrain GetBattleTerrainFromOverworldWeather(u32 owWeather);
bool32 IsCommanderActive(enum BattlerId battler);
bool32 IsWholeSideAlive(enum BattlerId sideBattler);
bool32 IsBattlerJawLocked(enum BattlerId battler);
bool32 HasAnyBattlerQueuedSwitch(void);

// Damage calc modifiers
uq4_12_t GetBurnOrFrostBiteModifier(struct DamageContext *ctx);
bool32 IsBattlerInTailwind(enum BattlerId battler, enum Ability ability);
bool32 CanMonkeyBusinessRemoveItem(enum BattlerId source, enum BattlerId target, enum Ability targetAbility, enum Item item);
bool32 AbilityGrantsStab(enum Ability ability, enum Type moveType);
bool32 HasSereneSkiesPriority(enum BattlerId battler, enum Ability ability, enum Move move, const enum Ability *abilities);
enum Ability GetFutureSightSourceAbility(enum BattlerId attacker, enum BattlerId target);
uq4_12_t GetSameTypeAttackBonusModifier(struct DamageContext *ctx);
uq4_12_t GetMoveAgainstProtectionModifier(struct DamageContext *ctx);
uq4_12_t GetOtherModifiers(struct DamageContext *ctx);
uq4_12_t GetGravityFallsDamageModifier(u32 height, u32 targetHeight, bool32 gravity);

bool32 IsTypeChartInverted(void);
u32 RollChemicalOddityBoosts(enum BattlerId battler, u8 *boosts);
bool32 CanShellBurstBlockMove(struct DamageContext *ctx);

static inline bool32 HasAdaptabilityAbility(enum Ability ability)
{
    return ability == ABILITY_ADAPTABILITY || ability == ABILITY_DOUBLE_TEAMING;
}

static inline bool32 HasDefiantAbility(enum Ability ability)
{
    return ability == ABILITY_DEFIANT || ability == ABILITY_BLAZE_HERITAGE || ability == ABILITY_MONKEY_BUSINESS;
}

static inline bool32 HasClearBodyAbility(enum Ability ability)
{
    return ability == ABILITY_CLEAR_BODY || ability == ABILITY_AQUA_HERITAGE;
}

enum AbilityCoreTrait
{
    ABILITY_CORE_MAGIC_GUARD = 1 << 0,
    ABILITY_CORE_WONDER_GUARD = 1 << 1,
    ABILITY_CORE_SOUND_ECHO = 1 << 2,
    ABILITY_CORE_CONTACT_IMMUNITY = 1 << 3,
    ABILITY_CORE_SERENE_GRACE = 1 << 4,
    ABILITY_CORE_PRANKSTER = 1 << 5,
};

// Flat flags avoid growing chains of comparisons in repeated AI forecasts.
extern const u8 gAbilityCoreTraits[ABILITIES_COUNT];

static inline bool32 HasWonderGuardAbility(enum Ability ability)
{
    return (gAbilityCoreTraits[ability] & ABILITY_CORE_WONDER_GUARD) != 0;
}

static inline bool32 HasSoundEchoAbility(enum Ability ability)
{
    return (gAbilityCoreTraits[ability] & ABILITY_CORE_SOUND_ECHO) != 0;
}

static inline bool32 HasMagicGuardAbility(enum Ability ability)
{
    return (gAbilityCoreTraits[ability] & ABILITY_CORE_MAGIC_GUARD) != 0;
}

static inline bool32 HasIntimidateAbility(enum Ability ability)
{
    return ability == ABILITY_FEROCIOUS_FANGS || ability == ABILITY_SCAREDY_MAW || ability == ABILITY_INTIMIDATE || ability == ABILITY_FURIOUS_CHARGE || ability == ABILITY_MINDLESS_RAMPAGE
        || ability == ABILITY_AERIAL_TERROR;
}

static inline bool32 HasSereneGraceAbility(enum Ability ability)
{
    return (gAbilityCoreTraits[ability] & ABILITY_CORE_SERENE_GRACE) != 0;
}

static inline bool32 HasStormDrainAbility(enum Ability ability)
{
    return ability == ABILITY_STORM_DRAIN || ability == ABILITY_SEA_GUARDIAN;
}

static inline bool32 HasCriticalHitImmunityAbility(enum Ability ability)
{
    return ability == ABILITY_BATTLE_ARMOR || ability == ABILITY_SHELL_ARMOR
        || ability == ABILITY_BATTLE_KING || ability == ABILITY_SEA_GUARDIAN || ability == ABILITY_HORN_LAUNCH || ability == ABILITY_ANCIENT_WOOL || ability == ABILITY_SILK_SHIELD || ability == ABILITY_PRIMAL_PREDATOR;
}

static inline bool32 HasCompetitiveAbility(enum Ability ability)
{
    return ability == ABILITY_COMPETITIVE || ability == ABILITY_OTHERWORDLY;
}

static inline bool32 HasSuctionCupsAbility(enum Ability ability)
{
    return ability == ABILITY_SUCTION_CUPS || ability == ABILITY_IMMOBILE_FEEDER;
}

static inline bool32 HasInnerFocusAbility(enum Ability ability)
{
    return ability == ABILITY_INNER_FOCUS || ability == ABILITY_DECAPITATOR || ability == ABILITY_SPEEDY_SENTRY || ability == ABILITY_IMMOBILE_FEEDER;
}

static inline bool32 HasMindsEyeAbility(enum Ability ability)
{
    return ability == ABILITY_MINDS_EYE || ability == ABILITY_DARKENED_SKIES;
}

static inline bool32 HasInsomniaAbility(enum Ability ability)
{
    return ability == ABILITY_INSOMNIA || ability == ABILITY_DARKENED_SKIES || ability == ABILITY_HYPERENERGETIC;
}

static inline bool32 IsWebMove(enum Move move)
{
    return move == MOVE_STRING_SHOT || move == MOVE_ELECTROWEB || move == MOVE_SPIDER_WEB
        || move == MOVE_TOXIC_THREAD || move == MOVE_STICKY_WEB || move == MOVE_SILK_TRAP;
}

static inline bool32 IsScorchingBlastFireMove(enum Ability ability, enum Type moveType)
{
    return ability == ABILITY_SCORCHING_BLAST && moveType == TYPE_FIRE;
}

static inline bool32 IsHighVoltageElectricMove(enum Ability ability, enum Type moveType)
{
    return ability == ABILITY_HIGH_VOLTAGE && moveType == TYPE_ELECTRIC;
}

static inline bool32 HasMegaLauncherAbility(enum Ability ability)
{
    return ability == ABILITY_MEGA_LAUNCHER || ability == ABILITY_SCORCHING_BLAST || ability == ABILITY_OCTOCANNON;
}

static inline bool32 HasSnowCloakAbility(enum Ability ability)
{
    return ability == ABILITY_SNOW_CLOAK || ability == ABILITY_SNOW_SIREN;
}

static inline bool32 IsBelowDecapitatorThreshold(u32 hp, u32 maxHP)
{
    return hp * 10 < maxHP;
}

static inline bool32 HasScrappyAbility(enum Ability ability)
{
    return ability == ABILITY_SCRAPPY || ability == ABILITY_DOUBLE_TEAMING || ability == ABILITY_BEAR_NECESSITIES
        || ability == ABILITY_HYPERENERGETIC || ability == ABILITY_BLAZING_TRICKSTER;
}

static inline bool32 HasFlowerVeilAbility(enum Ability ability)
{
    return ability == ABILITY_FLOWER_VEIL || ability == ABILITY_FLORAL_HEALING;
}

static inline bool32 HasUnawareAbility(enum Ability ability)
{
    return ability == ABILITY_UNAWARE || ability == ABILITY_TOTAL_ZEN || ability == ABILITY_MINDLESS_RAMPAGE || ability == ABILITY_NO_THOUGHTS;
}

static inline bool32 HasObliviousAbility(enum Ability ability)
{
    return ability == ABILITY_OBLIVIOUS || ability == ABILITY_TOTAL_ZEN || ability == ABILITY_NO_THOUGHTS;
}

static inline bool32 HasPranksterAbility(enum Ability ability)
{
    return (gAbilityCoreTraits[ability] & ABILITY_CORE_PRANKSTER) != 0;
}

static inline bool32 HasHyperCutterAbility(enum Ability ability)
{
    return ability == ABILITY_HYPER_CUTTER || ability == ABILITY_BIG_MEATY_CLAWS;
}

static inline bool32 HasCanopyAllyType(enum BattlerId battler, enum Ability ability, enum Type type)
{
    return ability == ABILITY_CANOPYS_SHADOW && IsCanopyAllyType(battler, type);
}

static inline bool32 HasLevitateAbility(enum Ability ability)
{
    return ability == ABILITY_LEVITATE || ability == ABILITY_EELEVATE
        || ability == ABILITY_MAGLEV_POLARITY || ability == ABILITY_EVIL_TRICKSTER
        || ability == ABILITY_NOXIOUS_CLOUD || ability == ABILITY_AIR_PURIFIER || ability == ABILITY_LEGACY_LEXICON
        || ability == ABILITY_SONIC_SANDRIDER;
}

static inline bool32 HasUnnerveAbility(enum Ability ability)
{
    return ability == ABILITY_UNNERVE || ability == ABILITY_NOXIOUS_CLOUD
        || ability == ABILITY_AS_ONE_ICE_RIDER || ability == ABILITY_AS_ONE_SHADOW_RIDER
        || ability == ABILITY_AERIAL_TERROR;
}

bool32 TryMasterPuppetryEntry(enum BattlerId battler);
bool32 CanMasterPuppetryRetarget(enum BattlerId holder, enum BattlerId attacker, enum Move move);
bool32 TryTallyMeBananaSwitchOut(enum BattlerId battler);
bool32 CanShiveringMessFrostbite(enum BattlerId source, enum BattlerId target, enum Ability targetAbility);
bool32 IsAbyssalJawsMove(enum BattlerId battler, enum Move move);
void SetTrueAncientCategoryContext(enum BattlerId attacker, enum BattlerId defender, const enum Ability *abilities);
bool32 IsSkyAdjudicatorActive(void);
bool32 IsWeatherTerrainAbility(enum Ability ability);
bool32 TryMatchmakerEntry(enum BattlerId battler);
bool32 TryPermafrostEntry(enum BattlerId battler);
bool32 TryAncientRubbleEntry(enum BattlerId battler);
bool32 TrySkyAdjudicatorEntry(enum BattlerId battler);
bool32 TryCosmicEnigma(enum BattlerId battler);
#endif // GUARD_BATTLE_UTIL_H
