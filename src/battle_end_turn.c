#include "global.h"
#include "battle_i_choose_you.h"
#include "battle.h"
#include "battle_hold_effects.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "battle_controllers.h"
#include "battle_ai_record.h"
#include "battle_stat_change.h"
#include "battle_gimmick.h"
#include "battle_scripts.h"
#include "battle_move_resolution.h"
#include "constants/battle.h"
#include "constants/battle_string_ids.h"
#include "constants/abilities.h"
#include "constants/items.h"
#include "constants/moves.h"

static enum BattlerId GetBattlerSideForMessage(enum BattleSide side)
{
    enum BattlerId battler;

    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (GetBattlerSide(battler) == side)
            break;
    }

    return battler;
}

static bool32 HandleEndTurnOrder(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleTurnCounter++;
    gBattleStruct->eventState.endTurn++;

    for (enum BattlerId i = 0; i < gBattlersCount; i++)
        gBattlerByTurnOrder[i] = i;
    SortBattlersBySpeed(gBattlerByTurnOrder, FALSE);

    return effect;
}

static bool32 HandleEndTurnVarious(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.fairyLockTimer > 0 && --gFieldTimers.fairyLockTimer == 0)
        gFieldStatuses &= ~STATUS_FIELD_FAIRY_LOCK;

    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (gBattleMons[i].volatiles.throatChopTimer > 0)
        {
            gBattleMons[i].volatiles.throatChopTimer--;
            if (gBattleMons[i].volatiles.uproarTurns)
                gBattleMons[i].volatiles.uproarTurns = 1; // end the move this turn
        }

        if (gBattleMons[i].volatiles.lockOn > 0 && --gBattleMons[i].volatiles.lockOn == 0)
            gBattleMons[i].volatiles.battlerWithSureHit = 0;

        if (B_CHARGE < GEN_9 && gBattleMons[i].volatiles.chargeTimer > 0)
            gBattleMons[i].volatiles.chargeTimer--;

        if (gBattleMons[i].volatiles.laserFocusTimer > 0)
            gBattleMons[i].volatiles.laserFocusTimer--;

        gBattleStruct->battlerState[i].wasAboveHalfHp = gBattleMons[i].hp > gBattleMons[i].maxHP / 2;
        gBattleStruct->battlerState[i].wasAboveQuarterHp = gBattleMons[i].hp > gBattleMons[i].maxHP / 4;
    }

    if (gBattleStruct->incrementEchoedVoice)
    {
        if (gBattleStruct->echoedVoiceCounter < 4)
            gBattleStruct->echoedVoiceCounter++;
        gBattleStruct->incrementEchoedVoice = FALSE;
    }
    else
    {
        gBattleStruct->echoedVoiceCounter = 0;
    }

    return effect;
}

static bool32 HandleEndTurnWeather(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurn++;
    return EndOrContinueWeather();
}

static bool32 HandleEndTurnWeatherDamage(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    enum Ability ability = cv->abilities[battler];
    enum BattleWeather currBattleWeather = GetBattleWeather(gBattleWeather);

    if (currBattleWeather == BATTLE_WEATHER_NONE)
    {
        // If there is no weather on the field, no need to check other battlers so go to next state
        gBattleStruct->eventState.endTurnBattler = 0;
        gBattleStruct->eventState.endTurn++;
        return effect;
    }

    gBattleStruct->eventState.endTurnBattler++;

    if (!IsBattlerPresent(battler) || !HasWeatherEffect())
        return effect;

    switch (currBattleWeather)
    {
    case BATTLE_WEATHER_FOG:
    case BATTLE_WEATHER_STRONG_WINDS:
        break;
    case BATTLE_WEATHER_RAIN:
    case BATTLE_WEATHER_RAIN_PRIMAL:
    case BATTLE_WEATHER_RAIN_DOWNPOUR:
        if (ability == ABILITY_HYDRATION
         && !IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer
         && IsBattlerWeatherAffected(cv->holdEffects[battler], GetWeather(), B_WEATHER_RAIN))
        {
            gBattlerAttacker = gBattlerAbility = battler;
            gLastUsedAbility = ability;
            SetHealAmount(battler, GetBattlerMaxHP(battler) / 16);
            BattleScriptCall(BattleScript_AbilityHpHeal);
            effect = TRUE;
        }
        else if (ability == ABILITY_DRY_SKIN || ability == ABILITY_RAIN_DISH || ability == ABILITY_AQUA_ARTISTE)
        {
            if (AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
        }
        break;
    case BATTLE_WEATHER_SUN:
    case BATTLE_WEATHER_SUN_PRIMAL:
        if (ability == ABILITY_DRY_SKIN || ability == ABILITY_SOLAR_POWER || ability == ABILITY_PHOTOSYNTHETIC || ability == ABILITY_SOL_STRENGTH)
        {
            if (AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
        }
        break;
    case BATTLE_WEATHER_SANDSTORM:
        if (ability != ABILITY_SAND_VEIL
         && ability != ABILITY_SAND_FORCE
         && ability != ABILITY_SAND_RUSH
         && ability != ABILITY_SONIC_SANDRIDER
         && ability != ABILITY_SANDSTALKER
         && ability != ABILITY_OVERCOAT
         && !IS_BATTLER_ANY_TYPE(battler, TYPE_ROCK, TYPE_GROUND, TYPE_STEEL)
         && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERGROUND
         && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERWATER
         && cv->holdEffects[battler] != HOLD_EFFECT_SAFETY_GOGGLES
         && !IsAbilityAndRecord(battler, ability, ABILITY_MAGIC_GUARD))
        {
            SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 16);
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SANDSTORM;
            BattleScriptCall(BattleScript_DamagingWeather);
            effect = TRUE;
        }
        break;
    case BATTLE_WEATHER_HAIL:
    case BATTLE_WEATHER_SNOW:
        if (ability == ABILITY_ICE_BODY || (ability == ABILITY_FROSTED_FUR && currBattleWeather == BATTLE_WEATHER_SNOW))
        {
            if (AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
        }
        else if (currBattleWeather == BATTLE_WEATHER_HAIL)
        {
            if (!HasSnowCloakAbility(ability)
             && ability != ABILITY_OVERCOAT
             && !IS_BATTLER_OF_TYPE(battler, TYPE_ICE)
             && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERGROUND
             && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERWATER
             && cv->holdEffects[battler] != HOLD_EFFECT_SAFETY_GOGGLES
             && !IsAbilityAndRecord(battler, ability, ABILITY_MAGIC_GUARD))
            {
                SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 16);
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_HAIL;
                BattleScriptCall(BattleScript_DamagingWeather);
                effect = TRUE;
            }
        }
        break;
    case BATTLE_WEATHER_NONE:
    case BATTLE_WEATHER_COUNT:
        break;
    }

    return effect;
}

static bool32 HandleEndTurnSendOutReplacements(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;

    if (gSpecialStatuses[battler].queuedSwitch != NO_QUEUED_SWITCH
     && (gBattleStruct->battlerState[battler].gulpUpActive
      || gSpecialStatuses[battler].queuedSwitch == QUEUED_SWITCH_GULP_UP
      || gSpecialStatuses[GetPartnerBattler(battler)].queuedSwitch == QUEUED_SWITCH_GULP_UP))
        gBattleStruct->eventState.endTurnBattler = 0;
    switch (gSpecialStatuses[battler].queuedSwitch)
    {
    case NO_QUEUED_SWITCH:
        break;
    case QUEUED_SWITCH_GULP_UP:
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_GulpUpForcedReplacement);
        return TRUE;
    case QUEUED_SWITCH_SEND_REPLACEMENT:
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_QueuedSwitch);
        return TRUE;
    case QUEUED_SWITCH_OPEN_PARTY_SCREEN:
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_QueuedSwitchOpenPartyScreen);
        return TRUE;
    default:
        errorf("Invalid value - queuedSwitch");
        break;
    }
    return FALSE;
}



// Note: Technically Future Sight, Doom Desire and Wish need a queue but
// I think we should accept this slight inconsistency so custom moves don't have to touch this code
static bool32 HandleEndTurnFutureSight(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    struct FutureSight *futureSightTarget = &gBattleStruct->futureSight[battler];

    if (futureSightTarget->counter > 0 && --futureSightTarget->counter == 0)
    {
        if (futureSightTarget->move == MOVE_FUTURE_SIGHT)
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_FUTURE_SIGHT;
        else
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_DOOM_DESIRE;

        PREPARE_MOVE_BUFFER(gBattleTextBuff1, futureSightTarget->move);

        bool32 isOnField = FALSE;
        enum BattlerId originalAttacker = futureSightTarget->battlerIndex;
        gBattlerAttacker = originalAttacker; // initialize with original attacker
        gBattlerTarget = battler;
        gCurrentMove = futureSightTarget->move;
        u32 monPartySlot = futureSightTarget->partyIndex;

        for (enum BattlerId fieldAttacker = 0; fieldAttacker < gBattlersCount; fieldAttacker++)
        {
            if (!BattlersShareParty(originalAttacker, fieldAttacker)) continue;

            if (gBattlerPartyIndexes[fieldAttacker] == monPartySlot)
            {
                isOnField = TRUE;
                gBattlerAttacker = fieldAttacker;
                break;
            }
        }

        if (!IsBattlerPresent(gBattlerTarget))
        {
            gBattlerTarget = GetPartnerBattler(gBattlerTarget);
            if (!IsBattlerPresent(gBattlerTarget))
                return effect;
        }

        gBattleStruct->eventState.atkCanceler = CANCELER_NO_TARGET;
        gSpecialStatuses[gBattlerAttacker].greatMindsActive = gBattleStruct->futureSight[battler].greatMinds;
        gSpecialStatuses[gBattlerAttacker].psysyncActive = gBattleStruct->futureSight[battler].psysync;
        SetTargetMoveFailureFlags(gBattlerAttacker, GetMoveTarget(gCurrentMove));

        if (isOnField)
            SetTypeBeforeUsingMove(gCurrentMove, gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker));
        else
            gSpecialStatuses[gBattlerAttacker].attackerInParty = TRUE;

        SetDynamicMoveCategory(gBattlerAttacker, gBattlerTarget, gCurrentMove);

        gBattleScripting.animTurn = 1; // to play correct anim
        BattleScriptCall(BattleScript_MonTookFutureAttack);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnMeteoricWrath(struct BattleCalcValues *cv, enum BattlerId battler)
{
    if (gBattleStruct->meteoricWrathTimer == 0 && gBattleStruct->eventState.endTurnBlock == 0)
    {
        gBattleStruct->eventState.endTurnBattler = gBattlersCount;
        return FALSE;
    }

    if (gBattleStruct->meteoricWrathTimer > 1)
    {
        gBattleStruct->meteoricWrathTimer--;
        gBattleStruct->eventState.endTurnBattler = gBattlersCount;
        return FALSE;
    }

    if (gBattleStruct->eventState.endTurnBlock == 0)
    {
        gBattleStruct->meteoricWrathTimer = 0;
        gBattleStruct->eventState.endTurnBlock = 1;
        BattleScriptCall(BattleScript_MeteoricWrathArrived);
        return TRUE;
    }

    gBattleStruct->eventState.endTurnBattler = gBattlersCount;
    gBattlerAttacker = gBattleStruct->meteoricWrathBattler;
    BattleScriptCall(BattleScript_MeteoricWrathImpact);
    return TRUE;
}

static bool32 HandleEndTurnEcocollapse(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (cv->abilities[battler] != ABILITY_ECOCOLLAPSE || !IsBattlerPresent(battler))
        return FALSE;
    u32 mask = GetEcocollapseTypeMask(battler);
    if (!mask)
        return FALSE;
    enum Type type = RandomBitIndex(RNG_ECOCOLLAPSE_TYPE, mask);
    GetBattlerPartyState(battler)->ecoTypeChosen = TRUE;
    GetBattlerPartyState(battler)->ecoLastType = type;
    gBattleStruct->ecocollapseTargets = 0;
    gBattleStruct->ecocollapseCursor = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
    {
        enum Type types[3];
        if (!IsBattlerPresent(target) || HasMagicGuardAbility(cv->abilities[target]))
            continue;
        GetBattlerTypes(target, FALSE, types);
        for (u32 i = 0; i < ARRAY_COUNT(types); i++)
            if (types[i] == type)
                gBattleStruct->ecocollapseTargets |= 1u << target;
    }
    PREPARE_TYPE_BUFFER(gBattleTextBuff1, type);
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_ECOCOLLAPSE;
    BattleScriptCall(BattleScript_Ecocollapse);
    return TRUE;
}

void StartEndTurnEruptionHerald(enum BattlerId battler)
{
    StartAbilityCalledMove(battler, ABILITY_ERUPTION_HERALD, MOVE_ERUPTION, MOVESLOT_0);
    gSpecialStatuses[battler].postActionAbilityMove = TRUE;
}

static bool32 HandleEndTurnEruptionHerald(struct BattleCalcValues *cv, enum BattlerId battler)
{
    if (TryEruptionHeraldFollowUp(TRUE))
        return TRUE;
    gBattleStruct->eventState.endTurnBattler = gBattlersCount;
    return FALSE;
}

void StartEndTurnOctocannon(enum BattlerId battler, enum Move move, enum MoveSlot slot, enum BattlerId target)
{
    StartAbilityCalledMove(battler, ABILITY_OCTOCANNON, move, slot);
    gSpecialStatuses[battler].postActionAbilityMove = TRUE;
    if (target < gBattlersCount)
        gBattlerTarget = gBattleStruct->moveTarget[battler] = target;
}

void StartEndTurnGallantGuardian(enum BattlerId battler, enum Move move, enum MoveSlot slot, enum BattlerId target)
{
    StartAbilityCalledMove(battler, ABILITY_GALLANT_GUARDIAN, move, slot);
    gSpecialStatuses[battler].postActionAbilityMove = TRUE;
    gBattlerTarget = gBattleStruct->moveTarget[battler] = target;
}

static bool32 HandleEndTurnOctocannon(struct BattleCalcValues *cv, enum BattlerId battler)
{
    if (TryEndTurnOctocannon() || TryEndTurnGallantGuardian())
        return TRUE;
    gBattleStruct->eventState.endTurnBattler = gBattlersCount;
    return FALSE;
}

static bool32 HandleEndTurnEndlessLuau(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo
     || GetBattlerAbility(battler) != ABILITY_ENDLESS_LUAU)
        return FALSE;

    enum MoveSlot slots[MAX_MON_MOVES];
    u32 count = 0;
    for (enum MoveSlot slot = 0; slot < MAX_MON_MOVES; slot++)
        if (IsDanceMove(gBattleMons[battler].moves[slot]))
            slots[count++] = slot;
    if (count == 0)
        return FALSE;

    enum MoveSlot slot = slots[RandomUniform(RNG_ENDLESS_LUAU, 0, count - 1)];
    StartAbilityCalledMove(battler, ABILITY_ENDLESS_LUAU, gBattleMons[battler].moves[slot], slot);
    return TRUE;
}

static bool32 HandleEndTurnAquaArtiste(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo
     || GetBattlerAbility(battler) != ABILITY_AQUA_ARTISTE
     || (gBattleWeather & B_WEATHER_RAIN))
        return FALSE;
    StartAbilityCalledMove(battler, ABILITY_AQUA_ARTISTE, MOVE_RAIN_DANCE, MOVESLOT_0);
    return TRUE;
}

static bool32 HandleEndTurnSiestaStrength(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo
     || GetBattlerAbility(battler) != ABILITY_SIESTA_STRENGTH
     || (gBattleMons[battler].status1 & STATUS1_SLEEP))
        return FALSE;
    StartAbilityCalledMove(battler, ABILITY_SIESTA_STRENGTH, MOVE_REST, MOVESLOT_0);
    return TRUE;
}

static bool32 HandleEndTurnGulpUp(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    return TryGulpUpEndTurn(battler);
}

static bool32 HandleEndTurnApexAbilities(struct BattleCalcValues *cv, enum BattlerId battler)
{
    if (IsBattlerPresent(battler))
    {
        enum Ability ability = cv->abilities[battler];
        enum PokeBall ball = GetBattlerIChooseYouBall(battler, ability);
        if (ability == ABILITY_GENTLE_SOUL || ball == BALL_HEAL)
        {
            u32 divisor = ability == ABILITY_GENTLE_SOUL ? 16 : 4;
            const u8 *script = ability == ABILITY_GENTLE_SOUL ? BattleScript_GentleSoulHeal : BattleScript_IChooseYouHeal;
            while (gBattleStruct->eventState.endTurnBlock < (IsDoubleBattle() ? 2 : 1))
            {
                enum BattlerId target = gBattleStruct->eventState.endTurnBlock++ == 0 ? battler : GetPartnerBattler(battler);
                if (!IsBattlerPresent(target) || IsBattlerAtMaxHp(target) || gBattleMons[target].volatiles.healBlockTimer)
                    continue;

                SetHealAmount(target, GetBattlerMaxHP(target) / divisor);
                gEffectBattler = target;
                gBattlerAbility = battler;
                gLastUsedAbility = ability;
                BattleScriptCall(script);
                return TRUE;
            }
        }
        else if (ball == BALL_TIMER && gBattleMons[battler].volatiles.timerBallTurns
              && --gBattleMons[battler].volatiles.timerBallTurns == 0)
        {
            gBattleStruct->eventState.endTurnBattler++;
            StartAbilityCalledMove(battler, ABILITY_I_CHOOSE_YOU, MOVE_EXPLOSION, MOVESLOT_0);
            return TRUE;
        }
    }
    gBattleStruct->eventState.endTurnBlock = 0;
    gBattleStruct->eventState.endTurnBattler++;
    return FALSE;
}

static bool32 HandleEndTurnWish(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleStruct->wish[battler].counter > 0
     && --gBattleStruct->wish[battler].counter == 0
     && IsBattlerPresent(battler))
    {
        s32 wishHeal = 0;
        gBattlerTarget = battler;
        PREPARE_MON_NICK_WITH_PREFIX_BUFFER(gBattleTextBuff1, battler, gBattleStruct->wish[battler].partyId)
        if (GetConfig(B_WISH_HP_SOURCE) >= GEN_5)
            wishHeal = GetMonData(&GetBattlerParty(battler)[gBattleStruct->wish[battler].partyId], MON_DATA_MAX_HP) / 2;
        else
            wishHeal = GetBattlerMaxHP(battler) / 2;

        if (gBattleStruct->wish[battler].granted)
            wishHeal = wishHeal * 3 / 2;

        SetHealAmount(battler, wishHeal);

        if (gBattleMons[battler].volatiles.healBlockTimer)
            BattleScriptCall(BattleScript_WishButHealBlocked);
        else if (gBattleMons[battler].hp == gBattleMons[battler].maxHP)
            BattleScriptCall(BattleScript_WishButFullHp);
        else
            BattleScriptCall(BattleScript_WishComesTrue);

        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnFirstEventBlock(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;
    enum BattleSide side;

    if (gSpecialStatuses[battler].queuedSwitch != NO_QUEUED_SWITCH)
    {
        // Grassy Terrain still heals when Emergency Exit/Wimp Out activate
        if (gBattleStruct->eventState.endTurnBlock <= FIRST_EVENT_BLOCK_GRASSY_TERRAIN_HEAL)
        {
            gBattleStruct->eventState.endTurnBlock = FIRST_EVENT_BLOCK_GRASSY_TERRAIN_HEAL;
        }
        else
        {
            gBattleStruct->eventState.endTurnBlock = 0;
            gBattleStruct->eventState.endTurnBattler++;
            return effect;
        }
    }
    else if (!IsBattlerAlive(battler))
    {
        gBattleStruct->eventState.endTurnBlock = 0;
        gBattleStruct->eventState.endTurnBattler++;
        return effect;
    }

    switch (gBattleStruct->eventState.endTurnBlock)
    {
    case FIRST_EVENT_BLOCK_SEA_OF_FIRE_DAMAGE:
        side = GetBattlerSide(battler);
        if ((gSideStatuses[side] & SIDE_STATUS_SEA_OF_FIRE)
         && !IS_BATTLER_OF_TYPE(battler, TYPE_FIRE)
         && !IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        {
            gBattlerAttacker = battler;
            SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 8);
            BtlController_EmitStatusAnimation(battler, B_COMM_TO_CONTROLLER, FALSE, STATUS1_BURN);
            MarkBattlerForControllerExec(battler);
            BattleScriptCall(BattleScript_HurtByTheSeaOfFire);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case FIRST_EVENT_BLOCK_THRASH:
        if (B_RAMPAGE_CONFUSION < GEN_5
         && gBattleMons[battler].volatiles.rampageTurns
         && gBattleMons[battler].volatiles.semiInvulnerable != STATE_SKY_DROP_TARGET)
        {
            gBattleMons[battler].volatiles.rampageTurns--;
            if (gBattleMons[battler].volatiles.unableToUseMove)
            {
                CancelMultiTurnMoves(battler);
            }
            else if (!gBattleMons[battler].volatiles.rampageTurns && gBattleMons[battler].volatiles.multipleTurns)
            {
                gBattleMons[battler].volatiles.multipleTurns = FALSE;
                if (!gBattleMons[battler].volatiles.confusionTimer)
                {
                    SetMoveEffectHelper(battler, battler, MOVE_EFFECT_CONFUSION, gBattlescriptCurrInstr, EFFECT_PRIMARY);
                    if (gBattleMons[battler].volatiles.confusionTimer)
                        BattleScriptCall(BattleScript_ThrashConfuses);
                    effect = TRUE;
                }
            }
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case FIRST_EVENT_BLOCK_GRASSY_TERRAIN_HEAL:
        if (gFieldTimers.terrain == B_TERRAIN_GRASSY
         && !IsBattlerAtMaxHp(battler)
         && !gBattleMons[battler].volatiles.healBlockTimer
         && !IsSemiInvulnerable(battler, CHECK_ALL)
         && IsBattlerGrounded(battler, cv->abilities[battler], cv->holdEffects[battler]))
        {
            SetHealAmount(battler, GetBattlerMaxHP(battler) / 16);
            BattleScriptCall(BattleScript_GrassyTerrainHeals);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case FIRST_EVENT_BLOCK_ABILITIES:
    {
        enum Ability ability = cv->abilities[battler];
        switch (ability)
        {
        case ABILITY_HEALER:
        case ABILITY_HYDRATION:
        case ABILITY_TIDAL_RULER:
        case ABILITY_SHED_SKIN:
            if (AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
            break;
        default:
            break;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    }
    case FIRST_EVENT_BLOCK_HEAL_ITEMS:
        if (ItemBattleEffects(battler, 0, cv->holdEffects[battler], IsLeftoversActivation))
            effect = TRUE;
        gBattleStruct->eventState.endTurnBlock = 0;
        gBattleStruct->eventState.endTurnBattler++;
        break;
    }

    return effect;
}

static bool32 HandleEndTurnAquaRing(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.aquaRing
     && !gBattleMons[battler].volatiles.healBlockTimer
     && !IsBattlerAtMaxHp(battler)
     && IsBattlerPresent(battler))
    {
        SetHealAmount(battler, GetDrainedBigRootHp(battler, GetBattlerMaxHP(battler) / 16));
        BattleScriptCall(BattleScript_AquaRingHeal);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnIngrain(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.root
     && !gBattleMons[battler].volatiles.healBlockTimer
     && !IsBattlerAtMaxHp(battler)
     && IsBattlerPresent(battler))
    {
        SetHealAmount(battler, GetDrainedBigRootHp(battler, GetBattlerMaxHP(battler) / 16));
        BattleScriptCall(BattleScript_IngrainTurnHeal);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnLeechSeed(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;
    enum BattlerId drainedBattler = battler;
    enum BattlerId receiverBattler = gBattleMons[drainedBattler].volatiles.leechSeed;

    gBattleStruct->eventState.endTurnBattler++;

    if (receiverBattler == 0)
        return effect;

    receiverBattler = receiverBattler - 1;

    if (IsBattlerPresent(drainedBattler)
     && IsBattlerPresent(receiverBattler)
     && !IsAbilityAndRecord(drainedBattler, cv->abilities[drainedBattler], ABILITY_MAGIC_GUARD))
    {
        gBattlerAttacker = receiverBattler;
        gBattlerAbility = gBattleScripting.battler = drainedBattler;
        gBattleScripting.animArg1 = receiverBattler;
        gBattleScripting.animArg2 = drainedBattler;

        s32 drainAmount = GetBattlerMaxHP(drainedBattler) / 8;
        s32 healAmount = GetDrainedBigRootHp(receiverBattler, drainAmount);

        if (cv->abilities[drainedBattler] == ABILITY_LIQUID_OOZE)
        {
            SetPassiveDamageAmount(drainedBattler, drainAmount);
            SetPassiveDamageAmount(receiverBattler, GetBattlerMaxHP(receiverBattler) / 3);
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_LEECH_SEED_OOZE;
            BattleScriptCall(BattleScript_LeechSeedTurnDrainLiquidOoze);
        }
        else if (gBattleMons[receiverBattler].volatiles.healBlockTimer)
        {
            BattleScriptCall(BattleScript_LeechSeedTurnDrainHealBlock);
        }
        else
        {
            SetPassiveDamageAmount(drainedBattler, drainAmount);
            SetHealAmount(receiverBattler, healAmount);
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_LEECH_SEED_DRAIN;
            BattleScriptCall(BattleScript_LeechSeedTurnDrainRecovery);
        }
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnPoison(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    enum Ability ability = cv->abilities[battler];
    bool32 isToxicPoison = gBattleMons[battler].status1 & STATUS1_TOXIC_POISON;

    gBattleStruct->eventState.endTurnBattler++;

    if (IsBattlerPresent(battler) && (gBattleMons[battler].status1 & STATUS1_POISON || isToxicPoison))
    {
        u32 damage = isToxicPoison ? AdvanceBadPoisonDamage(battler) : GetBattlerMaxHP(battler) / 8;
        if (!isToxicPoison && HasOpposingNeurotoxic(battler, cv->abilities))
            damage = max(1, damage) * 2;
        if (IsAbilityAndRecord(battler, ability, ABILITY_MAGIC_GUARD))
            return FALSE;

        if (ability == ABILITY_POISON_HEAL)
        {
            if (!IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
            {
                SetHealAmount(battler, GetBattlerMaxHP(battler) / 8);
                BattleScriptCall(BattleScript_PoisonHealActivates);
                effect = TRUE;
            }
        }
        else
        {
            SetPassiveDamageAmount(battler, damage);
            BattleScriptCall(BattleScript_PoisonTurnDmg);
            effect = TRUE;
        }
    }

    return effect;
}

static bool32 HandleEndTurnBurn(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    enum Ability ability = cv->abilities[battler];

    gBattleStruct->eventState.endTurnBattler++;

    if ((gBattleMons[battler].status1 & STATUS1_BURN) && IsBattlerPresent(battler))
    {
        enum BattlerId source = GetVolcanismBattler(battler);
        if (source != MAX_BATTLERS_COUNT)
        {
            gBattleMons[battler].status1 &= ~STATUS1_BURN_ANY;
            BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0,
                sizeof(gBattleMons[battler].status1), &gBattleMons[battler].status1);
            MarkBattlerForControllerExec(battler);
            SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 3);
            gBattlerAbility = source;
            BattleScriptCall(BattleScript_VolcanismErupts);
            return TRUE;
        }
    }

    if (gBattleMons[battler].status1 & STATUS1_BURN && cv->abilities[battler] != ABILITY_INNER_FURNACE
     && IsBattlerPresent(battler)
     && !IsAbilityAndRecord(battler, ability, ABILITY_MAGIC_GUARD))
    {
        bool32 escalating = gBattleMons[battler].status1 & STATUS1_EMBLAZENED_BURN;
        s32 burnDamage = escalating ? GetEmblazenedBurnDamage(battler)
            : GetBattlerMaxHP(battler) / ((GetConfig(B_BURN_DAMAGE) >= GEN_7 || GetConfig(B_BURN_DAMAGE) == GEN_1) ? 16 : 8);
        if (escalating && gBattleMons[battler].volatiles.emblazenedStage < 15)
            gBattleMons[battler].volatiles.emblazenedStage++;
        if (ability == ABILITY_HEATPROOF)
        {
            if (burnDamage > (burnDamage / 2) + 1) // Record ability if the burn takes less damage than it normally would.
                RecordAbilityBattle(battler, ABILITY_HEATPROOF);
            burnDamage /= 2;
        }
        SetPassiveDamageAmount(battler, burnDamage);
        BattleScriptCall(BattleScript_BurnTurnDmg);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnFrostbite(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].status1 & STATUS1_FROSTBITE
     && IsBattlerPresent(battler)
     && !IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
    {
        SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / ((GetConfig(B_BURN_DAMAGE) >= GEN_7 || GetConfig(B_BURN_DAMAGE) == GEN_1) ? 16 : 8));
        BattleScriptCall(BattleScript_FrostbiteTurnDmg);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnNightmare(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.nightmare
     && IsBattlerPresent(battler)
     && !IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
    {
        if (IsAsleepOrComatose(battler, cv->abilities[battler]))
        {
            SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 4);
            BattleScriptCall(BattleScript_NightmareTurnDmg);
            effect = TRUE;
        }
        else
        {
            gBattleMons[battler].volatiles.nightmare = FALSE;
        }
    }

    return effect;
}

static bool32 HandleEndTurnCurse(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.cursed
     && IsBattlerPresent(battler)
     && !IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
    {
        SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 4);
        BattleScriptCall(BattleScript_CurseTurnDmg);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnAbyssalEmbrace(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!gBattleMons[battler].volatiles.abyssalEmbrace || !IsBattlerPresent(battler))
        return FALSE;
    u32 damage = GetAbyssalEmbraceDamage(battler);
    if (!damage || IsAbilityAndRecord(battler, GetBattlerAbility(battler), ABILITY_MAGIC_GUARD))
        return FALSE;
    SetPassiveDamageAmount(battler, damage);
    BattleScriptCall(BattleScript_AbyssalEmbraceTurnDmg);
    return TRUE;
}

static bool32 HandleEndTurnSpikyGrip(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler))
        return FALSE;

    u32 damage = GetSpikyGripDamage(battler);
    if (!damage || IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        return FALSE;

    SetPassiveDamageAmount(battler, damage);
    BattleScriptCall(BattleScript_SpikyGripTurnDmg);
    return TRUE;
}

static bool32 HandleEndTurnTrapjaw(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler))
        return FALSE;
    u32 damage = GetTrapjawDamage(battler);
    if (!damage || IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        return FALSE;
    SetPassiveDamageAmount(battler, damage);
    BattleScriptCall(BattleScript_TrapjawTurnDmg);
    return TRUE;
}

static bool32 HandleEndTurnScalyScrapper(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler))
        return FALSE;

    u32 damage = GetScalyScrapperDamage(battler);
    if (!damage || IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        return FALSE;

    SetPassiveDamageAmount(battler, damage);
    BattleScriptCall(BattleScript_ScalyScrapperTurnDmg);
    return TRUE;
}

static bool32 HandleEndTurnBarbedStrikes(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    u32 stacks = gBattleMons[battler].volatiles.barbStacks;
    if (!stacks || !IsBattlerPresent(battler) || IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        return FALSE;
    SetPassiveDamageAmount(battler, max(1, GetBattlerMaxHP(battler) / 16) * stacks);
    BattleScriptCall(BattleScript_BarbedStrikesDamage);
    return TRUE;
}

static bool32 HandleEndTurnBleed(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    if (!IsBattlerPresent(battler) || !gBattleMons[battler].volatiles.bleedTurns)
        return FALSE;

    u32 damage = GetBleedDamage(battler);
    gBattleMons[battler].volatiles.bleedTurns--;
    if (IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
        return FALSE;

    SetPassiveDamageAmount(battler, damage);
    BattleScriptCall(BattleScript_BleedTurnDmg);
    return TRUE;
}

static bool32 HandleEndTurnWrap(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.wrapped
     && IsBattlerPresent(battler))
    {
        if (gBattleMons[battler].volatiles.wrapTurns != 0)
        {
            gBattleMons[battler].volatiles.wrapTurns--;
            if (IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
                return effect;

            gBattleScripting.animArg1 = gBattleMons[battler].volatiles.wrappedMove;
            gBattleScripting.animArg2 = gBattleMons[battler].volatiles.wrappedMove >> 8;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, gBattleMons[battler].volatiles.wrappedMove);
            BattleScriptCall(BattleScript_WrapTurnDmg);
            s32 bindDamage = 0;
            if (gBattleMons[battler].volatiles.wrappedBindingBand)
                bindDamage = GetBattlerMaxHP(battler) / (GetConfig(B_BINDING_DAMAGE) >= GEN_6 ? 6 : 8);
            else
                bindDamage = GetBattlerMaxHP(battler) / (GetConfig(B_BINDING_DAMAGE) >= GEN_6 ? 8 : 16);
            SetPassiveDamageAmount(battler, bindDamage);
        }
        else  // broke free
        {
            gBattleMons[battler].volatiles.wrapped = FALSE;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, gBattleMons[battler].volatiles.wrappedMove);
            BattleScriptCall(BattleScript_WrapEnds);
        }
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnSaltCure(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.saltCure
     && IsBattlerPresent(battler)
     && !IsAbilityAndRecord(battler, cv->abilities[battler], ABILITY_MAGIC_GUARD))
    {
        s32 saltCureDamage = 0;
        if (IS_BATTLER_ANY_TYPE(battler, TYPE_STEEL, TYPE_WATER))
            saltCureDamage = GetBattlerMaxHP(battler) / (GetConfig(B_SALT_CURE_DAMAGE) >= GEN_CHAMPIONS ? 8 : 4);
        else
            saltCureDamage = GetBattlerMaxHP(battler) / (GetConfig(B_SALT_CURE_DAMAGE) >= GEN_CHAMPIONS ? 16 : 8);
        SetPassiveDamageAmount(battler, saltCureDamage);
        PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_SALT_CURE);
        BattleScriptCall(BattleScript_SaltCureExtraDamage);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnOctolock(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.octolock && IsBattlerAlive(battler))
    {
        gBattlerTarget = battler;
        gBattlerAttacker = gBattleMons[battler].volatiles.battlerPreventingEscape;
        SetStatChange(battler, STAT_DEF, -1);
        SetStatChange(battler, STAT_SPDEF, -1);
        BattleScriptCall(BattleScript_EndTurnStatChange);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnSyrupBomb(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.syrupBomb
     && IsBattlerPresent(battler))
    {
        if (gBattleMons[battler].volatiles.syrupBombTimer > 0 && --gBattleMons[battler].volatiles.syrupBombTimer == 0)
            gBattleMons[battler].volatiles.syrupBomb = FALSE;
        PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_SYRUP_BOMB);
        gBattlerTarget = battler;
        gBattlerAttacker = gBattleMons[battler].volatiles.stickySyrupedBy;
        SetStatChange(battler, STAT_SPEED, -1);
        BattleScriptCall(BattleScript_SyrupBombEndTurn);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnTaunt(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.tauntTimer && --gBattleMons[battler].volatiles.tauntTimer == 0)
    {
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_BufferEndTurn);
        PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_TAUNT);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnTorment(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.tormentTimer > 0 && --gBattleMons[battler].volatiles.tormentTimer == 0)
    {
        gBattleMons[battler].volatiles.torment = FALSE;
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_TormentEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnEncore(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.encoreTimer != 0)
    {
        if (gBattleMons[battler].moves[gBattleMons[battler].volatiles.encoredMovePos] != gBattleMons[battler].volatiles.encoredMove)  // Pokémon does not have the encored move anymore
        {
            gBattleMons[battler].volatiles.encoredMove = 0;
            gBattleMons[battler].volatiles.encoreTimer = 0;
        }
        else if (--gBattleMons[battler].volatiles.encoreTimer == 0
         || gBattleMons[battler].pp[gBattleMons[battler].volatiles.encoredMovePos] == 0)
        {
            gBattleMons[battler].volatiles.encoredMove = 0;
            gBattleMons[battler].volatiles.encoreTimer = 0;
            gBattleScripting.battler = battler;
            BattleScriptCall(BattleScript_EncoredNoMore);
            effect = TRUE;
        }
    }

    return effect;
}

static bool32 HandleEndTurnDisable(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    u32 moveIndex = 0;
    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.disabledMove != MOVE_NONE)
    {
        for (moveIndex = 0; moveIndex < MAX_MON_MOVES; moveIndex++)
        {
            if (gBattleMons[battler].volatiles.disabledMove == gBattleMons[battler].moves[moveIndex])
                break;
        }
        if (GetConfig(B_DISABLE_TURNS) >= GEN_3 && gBattleMons[battler].volatiles.disableTimer != 0)
            gBattleMons[battler].volatiles.disableTimer--;
        if (moveIndex == MAX_MON_MOVES)  // Pokémon does not have the disabled move anymore
        {
            gBattleMons[battler].volatiles.disabledMove = 0;
            gBattleMons[battler].volatiles.disableTimer = 0;
        }
        else if (gBattleMons[battler].volatiles.disableTimer == 0)  // disable ends
        {
            gBattleMons[battler].volatiles.disabledMove = 0;
            gBattleScripting.battler = battler;
            BattleScriptCall(BattleScript_DisabledNoMore);
            effect = TRUE;
        }
    }

    return effect;
}

static bool32 HandleEndTurnMagnetRise(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.magnetRiseTimer > 0 && --gBattleMons[battler].volatiles.magnetRiseTimer == 0)
    {
        BattleScriptCall(BattleScript_BufferEndTurn);
        PREPARE_STRING_BUFFER(gBattleTextBuff1, STRINGID_ELECTROMAGNETISM);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnTelekinesis(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.telekinesisTimer > 0 && --gBattleMons[battler].volatiles.telekinesisTimer == 0)
    {
        gBattleMons[battler].volatiles.telekinesis = FALSE;
        BattleScriptCall(BattleScript_TelekinesisEndTurn);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnHealBlock(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.healBlockTimer > 0 && --gBattleMons[battler].volatiles.healBlockTimer == 0)
    {
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_HealBlockEndTurn);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnEmbargo(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.embargoTimer > 0 && --gBattleMons[battler].volatiles.embargoTimer == 0)
    {
        BattleScriptCall(BattleScript_EmbargoEndTurn);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnYawn(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    enum Ability ability = cv->abilities[battler];

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.yawn > 0)
    {
        gBattleMons[battler].volatiles.yawn--;
        if (!gBattleMons[battler].volatiles.yawn
         && !(gBattleMons[battler].status1 & STATUS1_ANY)
         && ability != ABILITY_VITAL_SPIRIT && ability != ABILITY_BEAR_NECESSITIES
         && !HasInsomniaAbility(ability)
         && !UproarWakeUpCheck(battler)
         && !IsLeafGuardProtected(battler, ability))
        {
            gEffectBattler = gBattlerTarget = battler;
            enum HoldEffect holdEffect = cv->holdEffects[battler];
            if (IsElectricTerrainAffected(battler, ability, holdEffect, gFieldTimers.terrain))
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_TERRAINPREVENTS_ELECTRIC;
                BattleScriptCall(BattleScript_TerrainPrevents);
            }
            else if (IsMistyTerrainAffected(battler, ability, holdEffect, gFieldTimers.terrain))
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_TERRAINPREVENTS_MISTY;
                BattleScriptCall(BattleScript_TerrainPrevents);
            }
            else if (IsSleepClauseActiveForSide(GetBattlerSide(battler)))
            {
                BattleScriptCall(BattleScript_SleepClausePrevents);
            }
            else if ((gBattleScripting.battler = IsAbilityOnSide(battler, ABILITY_SWEET_VEIL)))
            {
                gBattleScripting.battler--;
                gLastUsedAbility = ABILITY_SWEET_VEIL;
                gBattlerAbility = gBattleScripting.battler;
                RecordAbilityBattle(gBattleScripting.battler, ABILITY_SWEET_VEIL);
                BattleScriptCall(BattleScript_AbilityProtectedTarget);
            }
            else
            {
                if (GetConfig(B_SLEEP_TURNS) >= GEN_CHAMPIONS)
                {
                    if (Random() % 3 == 0)
                        gBattleMons[battler].status1 |= STATUS1_SLEEP_TURN(2);
                    else
                        gBattleMons[battler].status1 |= STATUS1_SLEEP_TURN(3);
                }
                else if (GetConfig(B_SLEEP_TURNS) >= GEN_5)
                    gBattleMons[battler].status1 |= (RandomUniform(RNG_SLEEP_TURNS, 2, 4));
                else if (GetConfig(B_SLEEP_TURNS) >= GEN_3)
                    gBattleMons[battler].status1 |= (RandomUniform(RNG_SLEEP_TURNS, 2, 5));
                else
                    gBattleMons[battler].status1 |= (RandomUniform(RNG_SLEEP_TURNS, 2, 8));

                CancelMultiTurnMoves(battler);
                TryActivateSleepClause(battler, gBattlerPartyIndexes[battler]);
                BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0, 4, &gBattleMons[battler].status1);
                MarkBattlerForControllerExec(battler);
                BattleScriptCall(BattleScript_YawnMakesAsleep);
            }
            effect = TRUE;
        }
    }

    return effect;
}

static bool32 HandleEndTurnPerishSong(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.perishSong
     && IsBattlerPresent(battler))
    {
        PREPARE_BYTE_NUMBER_BUFFER(gBattleTextBuff1, 1, gBattleMons[battler].volatiles.perishSongTimer);
        if (gBattleMons[battler].volatiles.perishSongTimer == 0)
        {
            gBattleMons[battler].volatiles.perishSong = FALSE;
            SetPassiveDamageAmount(battler, gBattleMons[battler].hp);
            BattleScriptCall(BattleScript_PerishSongTakesLife);
        }
        else
        {
            gBattleMons[battler].volatiles.perishSongTimer--;
            BattleScriptCall(BattleScript_PerishSongCountGoesDown);
        }
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnRoost(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (gBattleMons[battler].volatiles.roostActive)
        gBattleMons[battler].volatiles.roostActive = FALSE;

    return effect;
}

static bool32 HandleEndTurnSecondEventBlock(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    enum BattleSide side = gBattleStruct->eventState.battlerSide;

    switch (gBattleStruct->eventState.endTurnBlock)
    {
    case SECOND_EVENT_BLOCK_REFLECT:
        if (gSideTimers[side].reflectTimer > 0 && --gSideTimers[side].reflectTimer == 0)
        {
            gBattleScripting.battler = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_REFLECT;
            BattleScriptCall(BattleScript_SideStatusWoreOff);
            gBattleCommunication[MULTISTRING_CHOOSER] = side;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_REFLECT);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_LIGHT_SCREEN:
        if (gSideTimers[side].lightscreenTimer > 0 && --gSideTimers[side].lightscreenTimer == 0)
        {
            gBattleScripting.battler = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_LIGHTSCREEN;
            BattleScriptCall(BattleScript_SideStatusWoreOff);
            gBattleCommunication[MULTISTRING_CHOOSER] = side;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_LIGHT_SCREEN);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_SAFEGUARD:
        if (gSideTimers[side].safeguardTimer > 0 && --gSideTimers[side].safeguardTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_SAFEGUARD;
            BattleScriptCall(BattleScript_SafeguardEnds);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_MIST:
        if (gSideTimers[side].mistTimer > 0 && --gSideTimers[side].mistTimer == 0)
        {
            gBattleScripting.battler = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_MIST;
            BattleScriptCall(BattleScript_SideStatusWoreOff);
            gBattleCommunication[MULTISTRING_CHOOSER] = side;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_MIST);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_TAILWIND:
        if (gSideTimers[side].tailwindTimer > 0 && --gSideTimers[side].tailwindTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_TAILWIND;
            BattleScriptCall(BattleScript_TailwindEnds);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_LUCKY_CHANT:
        if (gSideTimers[side].luckyChantTimer > 0 && --gSideTimers[side].luckyChantTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_LUCKY_CHANT;
            BattleScriptCall(BattleScript_LuckyChantEnds);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_RAINBOW:
        if (gSideTimers[side].rainbowTimer > 0 && --gSideTimers[side].rainbowTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_RAINBOW;
            BattleScriptCall(BattleScript_TheRainbowDisappeared);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
            break;
    case SECOND_EVENT_BLOCK_SEA_OF_FIRE:
        if (gSideTimers[side].seaOfFireTimer > 0 && --gSideTimers[side].seaOfFireTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_SEA_OF_FIRE;
            BattleScriptCall(BattleScript_TheSeaOfFireDisappeared);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_SWAMP:
        gBattlerAttacker = GetBattlerSideForMessage(side);
        if (gSideTimers[side].swampTimer > 0 && --gSideTimers[side].swampTimer == 0)
        {
            gBattlerAttacker = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_SWAMP;
            BattleScriptCall(BattleScript_TheSwampDisappeared);
            effect = TRUE;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case SECOND_EVENT_BLOCK_AURORA_VEIL:
        if (gSideTimers[side].auroraVeilTimer > 0 && --gSideTimers[side].auroraVeilTimer == 0)
        {
            gBattleScripting.battler = GetBattlerSideForMessage(side);
            gSideStatuses[side] &= ~SIDE_STATUS_AURORA_VEIL;
            BattleScriptCall(BattleScript_SideStatusWoreOff);
            gBattleCommunication[MULTISTRING_CHOOSER] = side;
            PREPARE_MOVE_BUFFER(gBattleTextBuff1, MOVE_AURORA_VEIL);
            effect = TRUE;
        }
        gBattleStruct->eventState.battlerSide++;
        gBattleStruct->eventState.endTurnBlock = 0;
        break;
    }

    return effect;
}

static bool32 HandleEndTurnTrickRoom(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.trickRoomTimer > 0 && --gFieldTimers.trickRoomTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        BattleScriptCall(BattleScript_TrickRoomEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnGravity(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.gravityTimer > 0 && --gFieldTimers.gravityTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_GRAVITY;
        BattleScriptCall(BattleScript_GravityEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnWaterSport(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.waterSportTimer > 0 && --gFieldTimers.waterSportTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_WATERSPORT;
        BattleScriptCall(BattleScript_WaterSportEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnMudSport(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.mudSportTimer > 0 && --gFieldTimers.mudSportTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_MUDSPORT;
        BattleScriptCall(BattleScript_MudSportEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnWonderRoom(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.wonderRoomTimer > 0 && --gFieldTimers.wonderRoomTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_WONDER_ROOM;
        BattleScriptCall(BattleScript_WonderRoomEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnMagicRoom(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.magicRoomTimer > 0 && --gFieldTimers.magicRoomTimer == 0)
    {
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        BattleScriptCall(BattleScript_MagicRoomEnds);
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnTerrain(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurn++;

    if (gFieldTimers.terrainTimer > 0 && --gFieldTimers.terrainTimer == 0)
    {
        TryToRevertMimicryAndFlags();
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleTerrainInfo[gFieldTimers.terrain].endMessage;
        gBattleScripting.battler = gBattlerAttacker;
        BattleScriptCall(BattleScript_TerrainEnds);
        gFieldTimers.terrain = B_TERRAIN_NONE;
        return TRUE;
    }

    return FALSE;
}

static bool32 HandleEndTurnThirdEventBlock(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    if (!IsBattlerPresent(battler))
    {
        gBattleStruct->eventState.endTurnBattler++;
        return effect;
    }

    switch (gBattleStruct->eventState.endTurnBlock)
    {
    case THIRD_EVENT_BLOCK_UPROAR:
        if (gBattleMons[battler].volatiles.uproarTurns)
        {
            for (gEffectBattler = 0; gEffectBattler < gBattlersCount; gEffectBattler++)
            {
                if (GetConfig(B_UPROAR) >= GEN_5) // This effect is only present in pre-Gen 5 Uproar
                    break;

                bool32 hasSoundproof = GetConfig(B_UPROAR_IGNORE_SOUNDPROOF) < GEN_5 && cv->abilities[gEffectBattler] == ABILITY_SOUNDPROOF;

                if ((gBattleMons[gEffectBattler].status1 & STATUS1_SLEEP)
                 && !hasSoundproof)
                {
                    gBattleMons[gEffectBattler].status1 &= ~STATUS1_SLEEP;
                    gBattleMons[gEffectBattler].volatiles.nightmare = FALSE;
                    gBattleCommunication[MULTISTRING_CHOOSER] = 1;
                    BattleScriptCall(BattleScript_MonWokeUpInUproar);
                    BtlController_EmitSetMonData(gEffectBattler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0, 4, &gBattleMons[gBattlerAttacker].status1);
                    MarkBattlerForControllerExec(gEffectBattler);
                    effect = TRUE;
                    break;
                }
            }
            if (effect == FALSE)
            {
                gBattlerAttacker = battler;
                gBattleMons[battler].volatiles.uproarTurns--; // uproar timer goes down
                if (gBattleMons[battler].volatiles.unableToUseMove)
                {
                    CancelMultiTurnMoves(battler);
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_UPROAR_ENDS;
                }
                else if (gBattleMons[battler].volatiles.uproarTurns)
                {
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_UPROAR_CONTINUES;
                    gBattleMons[battler].volatiles.multipleTurns = TRUE;
                }
                else
                {
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_UPROAR_ENDS;
                    CancelMultiTurnMoves(battler);
                }
                BattleScriptCall(BattleScript_PrintUproarOverTurns);
                effect = TRUE;
            }
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    case THIRD_EVENT_BLOCK_ABILITIES:
    {
        enum Ability ability = cv->abilities[battler];
        switch (ability)
        {
        case ABILITY_TRUANT:
            if (GetConfig(B_TRUANT) <= GEN_4
             && AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
            break;
        case ABILITY_CUD_CHEW:
        case ABILITY_SLOW_START:
        case ABILITY_BAD_DREAMS:
        case ABILITY_BALL_FETCH:
        case ABILITY_VOODOO_STRENGTH:
        case ABILITY_FICKLE_FORECASTS:
        case ABILITY_TECHNICOLOR:
        case ABILITY_INFINITE_STASH:
        case ABILITY_HARVEST:
        case ABILITY_NECTAR_HOARDER:
        case ABILITY_MATCHMAKER:
        case ABILITY_VOID_HORROR:
        case ABILITY_COSMIC_ENIGMA:
        case ABILITY_TALLY_ME_BANANA:
        case ABILITY_PONDSHAKER:
        case ABILITY_DREAMS_OF_BEAUTY:
        case ABILITY_PEARL_POWER:
        case ABILITY_SANDSTALKER:
        case ABILITY_SHINING_SIGNAL:
        case ABILITY_STIM_SCENT:
        case ABILITY_MOODY:
        case ABILITY_PICKUP:
        case ABILITY_HYPERENERGETIC:
        case ABILITY_SPEED_BOOST:
        case ABILITY_DROPS_OF_GOD:
        case ABILITY_BLAZING_GLORY:
        case ABILITY_HANGER_ATTACK:
            if (AbilityBattleEffects(ABILITYEFFECT_ENDTURN, battler, ability, MOVE_NONE, TRUE))
                effect = TRUE;
            break;
        default:
            break;
        }
        gBattleStruct->eventState.endTurnBlock++;
        break;
    }
    case THIRD_EVENT_BLOCK_ITEMS:
        if (ItemBattleEffects(battler, 0, cv->holdEffects[battler], IsOrbsWhiteHerbActivation))
            effect = TRUE;
        gBattleStruct->eventState.endTurnBlock = 0;
        gBattleStruct->eventState.endTurnBattler++;
        break;
    }

    return effect;
}

static bool32 HandleEndTurnOpportunist(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    if (IsBattlerPresent(battler) && AbilityBattleEffects(ABILITYEFFECT_OPPORTUNIST, battler, cv->abilities[battler], MOVE_NONE, TRUE))
        effect = TRUE;

    gBattleStruct->eventState.endTurnBattler++;
    return effect;
}

static bool32 HandleEndTurnMirrorHerb(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    if (IsBattlerPresent(battler) && ItemBattleEffects(battler, 0, cv->holdEffects[battler], IsMirrorHerbActivation))
        effect = TRUE;

    gBattleStruct->eventState.endTurnBattler++;
    return effect;
}

static bool32 HandleEndTurnFormChange(struct BattleCalcValues *cv, enum BattlerId battler)
{
    bool32 effect = FALSE;

    gBattleStruct->eventState.endTurnBattler++;

    if (!IsBattlerAlive(battler))
        return FALSE;

    enum Ability ability = cv->abilities[battler];

    if (TryBattleFormChange(battler, FORM_CHANGE_BATTLE_TURN_END, ability)
        || TryBattleFormChange(battler, FORM_CHANGE_BATTLE_HP_PERCENT_TURN_END, ability))
    {
        gBattleScripting.battler = battler;
        gBattleScripting.abilityPopupOverwrite = ability; // To prevent the new form's ability from pop up
        switch (ability)
        {
        case ABILITY_POWER_CONSTRUCT:
            BattleScriptCall(BattleScript_PowerConstruct);
            break;
        case ABILITY_HUNGER_SWITCH:
            BattleScriptCall(BattleScript_BattlerFormChangeNoPopup);
            break;
        case ABILITY_ZEN_MODE:
            if (gBattleMons[battler].species == SPECIES_DARMANITAN_ZEN
            || gBattleMons[battler].species == SPECIES_DARMANITAN_GALAR_ZEN)
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_ZEN_MODE_TRIGGERED;
            else
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_ZEN_MODE_ENDED;
            BattleScriptCall(BattleScript_ZenMode);
            break;
        default:
            BattleScriptCall(BattleScript_BattlerFormChange); // Generic animation
            break;
        }
        effect = TRUE;
    }

    return effect;
}

static bool32 HandleEndTurnEjectPack(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurn++;
    return TrySwitchInEjectPack(END_TURN);
}

static bool32 TryEndTurnTrainerSlide(enum BattlerId battler)
{
    return ((ShouldDoTrainerSlide(battler, TRAINER_SLIDE_SELF_LAST_LOW_HP) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_OPPONENT_LAST_LOW_HP) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_SELF_LAST_HALF_HP) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_OPPONENT_LAST_HALF_HP) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_DEFENDER_TAKES_FIRST_CRITICAL_HIT) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_ATTACKER_LANDS_FIRST_CRITICAL_HIT) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_DEFENDER_TAKES_FIRST_SUPER_EFFECTIVE_HIT) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_ATTACKER_LANDS_FIRST_SUPER_EFFECTIVE_HIT) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_DEFENDER_TAKES_FIRST_STAB_MOVE) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_ATTACKER_LANDS_FIRST_STAB_MOVE) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_ATTACKER_LANDS_FIRST_INEFFECTIVE) != TRAINER_SLIDE_TARGET_NONE)
         || (ShouldDoTrainerSlide(battler, TRAINER_SLIDE_DEFENDER_TAKES_FIRST_INEFFECTIVE) != TRAINER_SLIDE_TARGET_NONE));
}

static bool32 HandleEndTurnTrainerASlides(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;
    bool32 slide = TryEndTurnTrainerSlide(B_BATTLER_1);
    if (slide == TRUE)
        BattleScriptCall(BattleScript_TrainerASlideMsgRet);
    return slide;
}

static bool32 HandleEndTurnTrainerBSlides(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;

    if (!IsDoubleBattle())
        return FALSE;

    bool32 slide = TryEndTurnTrainerSlide(B_BATTLER_3);

    if (slide == TRUE)
    {
        if ((TRAINER_BATTLE_PARAM.opponentB == TRAINER_BATTLE_PARAM.opponentA)
        || (TRAINER_BATTLE_PARAM.opponentB == TRAINER_NONE)
        || (TRAINER_BATTLE_PARAM.opponentB == 0xFFFF))
            BattleScriptCall(BattleScript_TrainerASlideMsgRet);
        else
            BattleScriptCall(BattleScript_TrainerBSlideMsgRet);
    }

    return slide;
}

static bool32 HandleEndTurnTrainerPartnerSlides(struct BattleCalcValues *cv, enum BattlerId battler)
{
    gBattleStruct->eventState.endTurnBattler++;

    if (!IsDoubleBattle())
        return FALSE;

    bool32 slide = TryEndTurnTrainerSlide(B_BATTLER_2);

    if (slide == TRUE)
        BattleScriptCall(BattleScript_TrainerPartnerSlideMsgRet);

    return slide;
}

/*
 * Various end turn effects that happen after all battlers moved.
 * Each Case will apply the effects for each battler. Moving to the next case when all battlers are done.
 * If an effect is going to be applied on a better, the bool effect will be set to TRUE and a script set.
 * The script is set with `BattleScriptCall` and should have the ending `return`
   Example:
        BattleScriptCall(BattleScript_X);

        (in battle_scripts_1.s)
        BattleScript_X:
            some commands
            return
 */



static bool32 HandleEndTurnFaintedMonActions(struct BattleCalcValues *cv, enum BattlerId battler)
{
    if (HandleFaintedMonActions())
        return TRUE;
    gBattleStruct->eventState.endTurn++;
    return FALSE;
}

static bool32 (*const sEndTurnEffectHandlers[])(struct BattleCalcValues *cv, enum BattlerId battler) =
{
    [ENDTURN_ORDER] = HandleEndTurnOrder,
    [ENDTURN_VARIOUS] = HandleEndTurnVarious,
    [ENDTURN_WEATHER] = HandleEndTurnWeather,
    [ENDTURN_WEATHER_DAMAGE] = HandleEndTurnWeatherDamage,
    [ENDTURN_SEND_OUT_REPLACEMENTS_1] = HandleEndTurnSendOutReplacements,
    [ENDTURN_FUTURE_SIGHT] = HandleEndTurnFutureSight,
    [ENDTURN_METEORIC_WRATH] = HandleEndTurnMeteoricWrath,
    [ENDTURN_OCTOCANNON] = HandleEndTurnOctocannon,
    [ENDTURN_WISH] = HandleEndTurnWish,
    [ENDTURN_FIRST_EVENT_BLOCK] = HandleEndTurnFirstEventBlock,
    [ENDTURN_SEND_OUT_REPLACEMENTS_2] = HandleEndTurnSendOutReplacements,
    [ENDTURN_AQUA_RING] = HandleEndTurnAquaRing,
    [ENDTURN_INGRAIN] = HandleEndTurnIngrain,
    [ENDTURN_LEECH_SEED] = HandleEndTurnLeechSeed,
    [ENDTURN_POISON] = HandleEndTurnPoison,
    [ENDTURN_BURN] = HandleEndTurnBurn,
    [ENDTURN_FROSTBITE] = HandleEndTurnFrostbite,
    [ENDTURN_NIGHTMARE] = HandleEndTurnNightmare,
    [ENDTURN_CURSE] = HandleEndTurnCurse,
    [ENDTURN_WRAP] = HandleEndTurnWrap,
    [ENDTURN_ABYSSAL_EMBRACE] = HandleEndTurnAbyssalEmbrace,
    [ENDTURN_SPIKY_GRIP] = HandleEndTurnSpikyGrip,
    [ENDTURN_TRAPJAW] = HandleEndTurnTrapjaw,
    [ENDTURN_SCALY_SCRAPPER] = HandleEndTurnScalyScrapper,
    [ENDTURN_SALT_CURE] = HandleEndTurnSaltCure,
    [ENDTURN_BARBED_STRIKES] = HandleEndTurnBarbedStrikes,
    [ENDTURN_BLEED] = HandleEndTurnBleed,
    [ENDTURN_OCTOLOCK] = HandleEndTurnOctolock,
    [ENDTURN_SYRUP_BOMB] = HandleEndTurnSyrupBomb,
    [ENDTURN_TAUNT] = HandleEndTurnTaunt,
    [ENDTURN_TORMENT] = HandleEndTurnTorment,
    [ENDTURN_ENCORE] = HandleEndTurnEncore,
    [ENDTURN_DISABLE] = HandleEndTurnDisable,
    [ENDTURN_MAGNET_RISE] = HandleEndTurnMagnetRise,
    [ENDTURN_TELEKINESIS] = HandleEndTurnTelekinesis,
    [ENDTURN_HEAL_BLOCK] = HandleEndTurnHealBlock,
    [ENDTURN_EMBARGO] = HandleEndTurnEmbargo,
    [ENDTURN_YAWN] = HandleEndTurnYawn,
    [ENDTURN_PERISH_SONG] = HandleEndTurnPerishSong,
    [ENDTURN_ROOST] = HandleEndTurnRoost,
    [ENDTURN_SEND_OUT_REPLACEMENTS_3] = HandleEndTurnSendOutReplacements,
    [ENDTURN_SECOND_EVENT_BLOCK] = HandleEndTurnSecondEventBlock,
    [ENDTURN_TRICK_ROOM] = HandleEndTurnTrickRoom,
    [ENDTURN_GRAVITY] = HandleEndTurnGravity,
    [ENDTURN_WATER_SPORT] = HandleEndTurnWaterSport,
    [ENDTURN_MUD_SPORT] = HandleEndTurnMudSport,
    [ENDTURN_WONDER_ROOM] = HandleEndTurnWonderRoom,
    [ENDTURN_MAGIC_ROOM] = HandleEndTurnMagicRoom,
    [ENDTURN_TERRAIN] = HandleEndTurnTerrain,
    [ENDTURN_THIRD_EVENT_BLOCK] = HandleEndTurnThirdEventBlock,
    [ENDTURN_OPPORTUNIST] = HandleEndTurnOpportunist,
    [ENDTURN_MIRROR_HERB] = HandleEndTurnMirrorHerb,
    [ENDTURN_SEND_OUT_REPLACEMENTS_4] = HandleEndTurnSendOutReplacements,
    [ENDTURN_FORM_CHANGE] = HandleEndTurnFormChange,
    [ENDTURN_EJECT_PACK] = HandleEndTurnEjectPack,
    [ENDTURN_SEND_OUT_REPLACEMENTS_5] = HandleEndTurnSendOutReplacements,
    [ENDTURN_ERUPTION_HERALD] = HandleEndTurnEruptionHerald,
    [ENDTURN_ENDLESS_LUAU] = HandleEndTurnEndlessLuau,
    [ENDTURN_SIESTA_STRENGTH] = HandleEndTurnSiestaStrength,
    [ENDTURN_AQUA_ARTISTE] = HandleEndTurnAquaArtiste,
    [ENDTURN_GULP_UP] = HandleEndTurnGulpUp,
    [ENDTURN_APEX_ABILITIES] = HandleEndTurnApexAbilities,
    [ENDTURN_ECOCOLLAPSE] = HandleEndTurnEcocollapse,
    [ENDTURN_FAINTED_MON_ACTIONS] = HandleEndTurnFaintedMonActions,
    [ENDTURN_TRAINER_A_SLIDES] = HandleEndTurnTrainerASlides,
    [ENDTURN_TRAINER_B_SLIDES] = HandleEndTurnTrainerBSlides,
    [ENDTURN_TRAINER_PARTNER_SLIDES] = HandleEndTurnTrainerPartnerSlides,
};

static bool32 HandleEndTurnEmergencyExit(enum BattlerId battler, enum Ability ability)
{
    bool32 effect = FALSE;

    if (EmergencyExitCanBeTriggered(battler, ability))
    {
        gBattleScripting.battler = gBattlerAbility = battler;
        gLastUsedAbility = ability;
        gSpecialStatuses[battler].queuedSwitch = QUEUED_SWITCH_OPEN_PARTY_SCREEN;
        BattleScriptCall(BattleScript_EmergencyExit);
        effect = TRUE;
    }

    return effect;
}

bool32 DoEndTurnEffects(void)
{
    enum BattlerId battler = MAX_BATTLERS_COUNT;

    if (gBattleOutcome != 0 && gBattleStruct->eventState.endTurn < ENDTURN_TRAINER_A_SLIDES) // Skip most stuff if battle's outcome is determined
        gBattleStruct->eventState.endTurn = ENDTURN_TRAINER_A_SLIDES;

    struct BattleCalcValues cv = {0};
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        cv.abilities[battler] = GetBattlerAbility(battler);
        cv.holdEffects[battler] = GetBattlerHoldEffect(battler);
    }

    for (;;)
    {
        // Activate any battler's Emergency Exit if possible (otherwise reset wasAboveHalfHp bit)
        if (gBattleStruct->eventState.endTurn > ENDTURN_VARIOUS)
        {
            for (u32 i = 0; i < gBattlersCount; i++)
            {
                battler = gBattlerByTurnOrder[i];

                if (!IsBattlerPresent(battler))
                    continue;

                bool32 effect = HandleEndTurnEmergencyExit(battler, cv.abilities[battler]);

                gBattleStruct->battlerState[battler].wasAboveHalfHp = gBattleMons[battler].hp > gBattleMons[battler].maxHP / 2;
                gBattleStruct->battlerState[battler].wasAboveQuarterHp = gBattleMons[battler].hp > gBattleMons[battler].maxHP / 4;

                if (effect)
                    return TRUE;
            }
        }
        // If either turnEffectsBattlerId or turnSideTracker are at max count, reset values and go to the next state
        if (gBattleStruct->eventState.endTurnBattler == gBattlersCount || gBattleStruct->eventState.battlerSide == NUM_BATTLE_SIDES)
        {
            gBattleStruct->eventState.endTurnBattler = 0;
            gBattleStruct->eventState.battlerSide = 0;
            gBattleStruct->eventState.endTurnBlock = 0;
            gBattleStruct->eventState.endTurn++;
        }

        // Jump out if possible after endTurnEventsCounter was increased in the above code block
        if (gBattleStruct->eventState.endTurn == ENDTURN_COUNT)
            return FALSE;

        battler = gBattlerAttacker = gBattlerByTurnOrder[gBattleStruct->eventState.endTurnBattler];

        if (sEndTurnEffectHandlers[gBattleStruct->eventState.endTurn](&cv, battler))
            return TRUE;
    }
}
