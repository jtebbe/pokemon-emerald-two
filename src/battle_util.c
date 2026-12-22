#include "global.h"
#include "battle_i_choose_you.h"
#include "assertf.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_scripts.h"
#include "battle_environment.h"
#include "battle_main.h"
#include "battle_util.h"
#include "battle_end_turn.h"
#include "battle_util2.h"
#include "battle_multivolve.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "battle_setup.h"
#include "battle_gimmick.h"
#include "battle_script_commands.h"
#include "battle_hold_effects.h"
#include "battle_main.h"
#include "battle_stat_change.h"
#include "config_changes.h"
#include "constants/battle.h"
#include "move.h"
#include "party_menu.h"
#include "pokemon.h"
#include "international_string_util.h"
#include "item.h"
#include "util.h"
#include "battle_scripts.h"
#include "random.h"
#include "text.h"
#include "safari_zone.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "test_runner.h"
#include "trig.h"
#include "trainer_slide.h"
#include "window.h"
#include "battle_message.h"
#include "battle_ai_record.h"
#include "battle_ai_util.h"
#include "event_data.h"
#include "link.h"
#include "malloc.h"
#include "berry.h"
#include "pokedex.h"
#include "mail.h"
#include "field_weather.h"
#include "constants/abilities.h"
#include "constants/battle_anim.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_script_commands.h"
#include "constants/battle_string_ids.h"
#include "constants/items.h"
#include "constants/item_effects.h"
#include "constants/moves.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/trainers.h"
#include "constants/weather.h"
#include "constants/pokemon.h"
#include "test/battle.h"

static bool32 TryRemoveScreens(enum BattlerId battler);
static bool32 IsUnnerveAbilityOnOpposingSide(enum BattlerId battler);
static u32 GetFlingPowerFromItemId(enum Item itemId);
static bool32 IsNonVolatileStatusBlocked(enum BattlerId battlerDef, enum Ability abilityDef, bool32 abilityAffected, const u8 *battleScript, enum ResultOption option);
static bool32 CanSleepDueToSleepClause(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum ResultOption option);
static bool32 IsOpposingSideEmpty(enum BattlerId battler);
static void ResetParadoxWeatherStat(enum BattlerId battler);
static void ResetParadoxTerrainStat(enum BattlerId battler);
static bool32 CanBattlerFormChange(enum BattlerId battler, enum FormChanges method);
const u8 *AbsorbedByDrainHpAbility(enum BattlerId battlerDef);
const u8 *AbsorbedByStatIncreaseAbility(struct DamageContext *ctx, enum Stat statId, u32 statAmount);
const u8 *AbsorbedByFlashFire(struct DamageContext *ctx);
static bool32 IsCriticalHit(struct DamageContext *ctx);
static bool32 IsAbilityOnFieldWithArr(enum Ability ability, enum Ability abilities[], enum BattlerId *battler);

ARM_FUNC NOINLINE static uq4_12_t PercentToUQ4_12(u32 percent);
ARM_FUNC NOINLINE static uq4_12_t PercentToUQ4_12_Floored(u32 percent);

extern const u8 *const gBattlescriptsForRunningByItem[];
extern const u8 *const gBattlescriptsForUsingItem[];
extern const u8 *const gBattlescriptsForSafariActions[];

enum BattlerId GetBattlerAtPosition(enum BattlerPosition position)
{
    enum BattlerId battler;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (GetBattlerPosition(battler) == position)
            break;
    }
    return battler;
}

enum BattlerPosition GetPartnerPosition(enum BattlerPosition position)
{
    return (position ^ BIT_FLANK);
}

enum BattlerPosition GetOppositePosition(enum BattlerPosition position)
{
    return (position ^ BIT_SIDE);
}

enum BattlerId GetPartnerBattler(enum BattlerId battler)
{
    return GetBattlerAtPosition(GetPartnerPosition(GetBattlerPosition(battler)));
}

enum BattlerId GetOppositeBattler(enum BattlerId battler)
{
    return GetBattlerAtPosition(GetOppositePosition(GetBattlerPosition(battler)));
}

// Left and right are determined by how they're referred to in tests and everywhere else.
// Left is battlers 0 and 1, right 2 and 3; if you assume the battler referencing them is south, left is to the northeast and right to the northwest.
enum BattlerId GetBattlerLeftFoe(enum BattlerId battler)
{
    return GetBattlerAtPosition(GetOppositePosition((enum BattlerPosition)GetBattlerSide(battler)));
}

enum BattlerId GetBattlerRightFoe(enum BattlerId battler)
{
    return GetPartnerBattler(GetBattlerLeftFoe(battler));
}

enum BattlerId GetDefaultSelectionTarget(enum BattlerId battler, enum MoveTarget moveTarget)
{
    switch (moveTarget)
    {
    case TARGET_USER:
    case TARGET_USER_OR_ALLY:
    case TARGET_USER_AND_ALLY:
        return battler;
    case TARGET_ALLY:
        return GetPartnerBattler(battler);
    default:
        return GetBattlerLeftFoe(battler);
    }
}

const u8 gAbilityCoreTraits[ABILITIES_COUNT] =
{
    [ABILITY_MAGIC_GUARD] = ABILITY_CORE_MAGIC_GUARD,
    [ABILITY_FORTIFICATION] = ABILITY_CORE_MAGIC_GUARD,
    [ABILITY_WONDER_GUARD] = ABILITY_CORE_WONDER_GUARD,
    [ABILITY_SACRED_GUARD] = ABILITY_CORE_MAGIC_GUARD | ABILITY_CORE_WONDER_GUARD,
    [ABILITY_ECHOING_VOICE] = ABILITY_CORE_SOUND_ECHO,
    [ABILITY_REVERBERATION] = ABILITY_CORE_SOUND_ECHO,
    [ABILITY_HYPERSONIC_WINGS] = ABILITY_CORE_CONTACT_IMMUNITY,
    [ABILITY_SERENE_GRACE] = ABILITY_CORE_SERENE_GRACE,
    [ABILITY_GENTLE_SOUL] = ABILITY_CORE_SERENE_GRACE,
    [ABILITY_LUCKY_LIL_EGG] = ABILITY_CORE_SERENE_GRACE,
    [ABILITY_LAP_OF_LUXURY] = ABILITY_CORE_SERENE_GRACE,
    [ABILITY_PRANKSTER] = ABILITY_CORE_PRANKSTER,
    [ABILITY_EVIL_TRICKSTER] = ABILITY_CORE_PRANKSTER,
    [ABILITY_GEM_GREMLIN] = ABILITY_CORE_PRANKSTER,
};

static const u8 sGoNearCounterToCatchFactor[] = {4, 3, 2, 1};
static const u8 sGoNearCounterToEscapeFactor[] = {4, 4, 4, 4};

const struct BattleWeatherInfo gBattleWeatherInfo[BATTLE_WEATHER_COUNT] = {
    [BATTLE_WEATHER_RAIN] =
    {
        .flag = B_WEATHER_RAIN_NORMAL,
        .rock = HOLD_EFFECT_DAMP_ROCK,
        .abilityStartMessage = B_MSG_STARTED_DRIZZLE,
        .moveStartMessage = B_MSG_STARTED_RAIN,
        .endMessage = B_MSG_WEATHER_END_RAIN,
        .continuesMessage = B_MSG_WEATHER_TURN_RAIN,
        .animation = B_ANIM_RAIN_CONTINUES,
        .type = BATTLE_WEATHER_RAIN,
    },

    [BATTLE_WEATHER_RAIN_PRIMAL] =
    {
        .flag = B_WEATHER_RAIN_PRIMAL,
        .rock = HOLD_EFFECT_DAMP_ROCK,
        .abilityStartMessage = B_MSG_STARTED_PRIMORDIAL_SEA,
        .moveStartMessage = B_MSG_STARTED_RAIN, // Placeholder
        .endMessage = B_MSG_WEATHER_END_RAIN,
        .continuesMessage = B_MSG_WEATHER_TURN_RAIN,
        .animation = B_ANIM_RAIN_CONTINUES,
        .type = BATTLE_WEATHER_RAIN,
    },

    [BATTLE_WEATHER_RAIN_DOWNPOUR] =
    {
        .flag = B_WEATHER_RAIN_NORMAL,
        .rock = HOLD_EFFECT_DAMP_ROCK,
        .abilityStartMessage = B_MSG_STARTED_DRIZZLE,
        .moveStartMessage = B_MSG_STARTED_RAIN,
        .endMessage = B_MSG_WEATHER_END_RAIN,
        .continuesMessage = B_MSG_WEATHER_TURN_DOWNPOUR,
        .animation = B_ANIM_RAIN_CONTINUES,
        .type = BATTLE_WEATHER_RAIN,
    },

    [BATTLE_WEATHER_SUN] =
    {
        .flag = B_WEATHER_SUN_NORMAL,
        .rock = HOLD_EFFECT_HEAT_ROCK,
        .abilityStartMessage = B_MSG_STARTED_DROUGHT,
        .moveStartMessage = B_MSG_STARTED_SUNLIGHT,
        .endMessage = B_MSG_WEATHER_END_SUN,
        .continuesMessage = B_MSG_WEATHER_TURN_SUN,
        .animation = B_ANIM_SUN_CONTINUES,
        .type = BATTLE_WEATHER_SUN,
    },

    [BATTLE_WEATHER_SUN_PRIMAL] =
    {
        .flag = B_WEATHER_SUN_PRIMAL,
        .rock = HOLD_EFFECT_HEAT_ROCK,
        .abilityStartMessage = B_MSG_STARTED_DESOLATE_LAND,
        .moveStartMessage = B_MSG_STARTED_SUNLIGHT, // Placeholder
        .endMessage = B_MSG_WEATHER_END_SUN,
        .continuesMessage = B_MSG_WEATHER_TURN_SUN,
        .animation = B_ANIM_SUN_CONTINUES,
        .type = BATTLE_WEATHER_SUN,
    },

    [BATTLE_WEATHER_SANDSTORM] =
    {
        .flag = B_WEATHER_SANDSTORM,
        .rock = HOLD_EFFECT_SMOOTH_ROCK,
        .abilityStartMessage = B_MSG_STARTED_SAND_STREAM,
        .moveStartMessage = B_MSG_STARTED_SANDSTORM,
        .endMessage = B_MSG_WEATHER_END_SANDSTORM,
        .continuesMessage = B_MSG_WEATHER_TURN_SANDSTORM,
        .animation = B_ANIM_SANDSTORM_CONTINUES,
        .type = BATTLE_WEATHER_SANDSTORM,
    },

    [BATTLE_WEATHER_HAIL] =
    {
        .flag = B_WEATHER_HAIL,
        .rock = HOLD_EFFECT_ICY_ROCK,
        .abilityStartMessage = B_MSG_STARTED_HAIL_WARNING,
        .moveStartMessage = B_MSG_STARTED_HAIL,
        .endMessage = B_MSG_WEATHER_END_HAIL,
        .continuesMessage = B_MSG_WEATHER_TURN_HAIL,
        .animation = B_ANIM_HAIL_CONTINUES,
        .type = BATTLE_WEATHER_SNOW,
    },

    [BATTLE_WEATHER_SNOW] =
    {
        .flag = B_WEATHER_SNOW,
        .rock = HOLD_EFFECT_ICY_ROCK,
        .abilityStartMessage = B_MSG_STARTED_SNOW_WARNING,
        .moveStartMessage = B_MSG_STARTED_SNOW,
        .endMessage = B_MSG_WEATHER_END_SNOW,
        .continuesMessage = B_MSG_WEATHER_TURN_SNOW,
        .animation = B_ANIM_SNOW_CONTINUES,
        .type = BATTLE_WEATHER_SNOW,
    },

    [BATTLE_WEATHER_FOG] =
    {
        .flag = B_WEATHER_FOG,
        .rock = HOLD_EFFECT_NONE,
        .abilityStartMessage = B_MSG_STARTED_DRIZZLE, // Placeholder
        .moveStartMessage = B_MSG_STARTED_FOG, // Placeholder
        .endMessage = B_MSG_WEATHER_END_FOG,
        .continuesMessage = B_MSG_WEATHER_TURN_FOG,
        .animation = B_ANIM_FOG_CONTINUES,
        .type = BATTLE_WEATHER_FOG,
    },

    [BATTLE_WEATHER_STRONG_WINDS] =
    {
        .flag = B_WEATHER_STRONG_WINDS,
        .rock = HOLD_EFFECT_NONE,
        .abilityStartMessage = B_MSG_STARTED_STRONG_WINDS,
        .moveStartMessage = B_MSG_STARTED_RAIN, // Placeholder
        .endMessage = B_MSG_WEATHER_END_STRONG_WINDS,
        .continuesMessage = B_MSG_WEATHER_TURN_STRONG_WINDS,
        .animation = B_ANIM_STRONG_WINDS,
        .type = BATTLE_WEATHER_STRONG_WINDS,
    },
};

enum BattleWeather GetBattleWeather(u32 weather)
{
    u32 currBattleWeather = BATTLE_WEATHER_NONE;

    for (u32 i = 0; i < ARRAY_COUNT(gBattleWeatherInfo); i++)
    {
        if (weather & gBattleWeatherInfo[i].flag)
        {
            currBattleWeather = i;
            break;
        }
    }

    return currBattleWeather;
}

const struct TerrainInfo gBattleTerrainInfo[B_TERRAIN_COUNT] = {
    [B_TERRAIN_GRASSY] = {
        .type = TYPE_GRASS,
        .secretPowerAnimation = gBattleAnimMove_NeedleArm,
        .secretPowerEffect = MOVE_EFFECT_SLEEP,
        .naturePowerMove = MOVE_ENERGY_BALL,
        .battleBackground = BG_GRASSY_TERRAIN,
        .seedStat = STAT_DEF,
        .seedHoldEffect = HOLD_EFFECT_PARAM_GRASSY_TERRAIN,
        .startMessage = B_MSG_TERRAIN_SET_GRASSY,
        .endMessage = B_MSG_TERRAIN_END_GRASSY,
    },

    [B_TERRAIN_MISTY] = {
        .type = TYPE_FAIRY,
        .secretPowerAnimation = gBattleAnimMove_FairyWind,
        .secretPowerEffect = SECRET_POWER_SP_ATK_MINUS_1,
        .naturePowerMove = MOVE_MOONBLAST,
        .battleBackground = BG_MISTY_TERRAIN,
        .seedStat = STAT_SPDEF,
        .seedHoldEffect = HOLD_EFFECT_PARAM_MISTY_TERRAIN,
        .startMessage = B_MSG_TERRAIN_SET_MISTY,
        .endMessage = B_MSG_TERRAIN_END_MISTY,
    },

    [B_TERRAIN_ELECTRIC] = {
        .type = TYPE_ELECTRIC,
        .secretPowerAnimation = gBattleAnimMove_ThunderShock,
        .secretPowerEffect = MOVE_EFFECT_PARALYSIS,
        .naturePowerMove = MOVE_THUNDERBOLT,
        .battleBackground = BG_ELECTRIC_TERRAIN,
        .seedStat = STAT_DEF,
        .seedHoldEffect = HOLD_EFFECT_PARAM_ELECTRIC_TERRAIN,
        .startMessage = B_MSG_TERRAIN_SET_ELECTRIC,
        .endMessage = B_MSG_TERRAIN_END_ELECTRIC,
    },

    [B_TERRAIN_PSYCHIC] = {
        .type = TYPE_PSYCHIC,
        .secretPowerAnimation = gBattleAnimMove_Confusion,
        .secretPowerEffect = SECRET_POWER_SPD_MINUS_1,
        .naturePowerMove = MOVE_PSYCHIC,
        .battleBackground = BG_PSYCHIC_TERRAIN,
        .seedStat = STAT_SPDEF,
        .seedHoldEffect = HOLD_EFFECT_PARAM_PSYCHIC_TERRAIN,
        .startMessage = B_MSG_TERRAIN_SET_PSYCHIC,
        .endMessage = B_MSG_TERRAIN_END_PSYCHIC,
    },
};

void ClearBattleWeather(void)
{
    gBattleStruct->persistentPrimalWeather = FALSE;
    gBattleWeather = B_WEATHER_NONE;
    gBattleStruct->weatherDuration = 0;
    gBattleStruct->weatherDurationTotal = 0;
    gBattleStruct->overworldWeatherPresent = FALSE;
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        gBattleMons[battler].volatiles.weatherAbilityDone = FALSE;
        ResetParadoxWeatherStat(battler);
    }
}

bool32 EndOrContinueWeather(void)
{
    enum BattleWeather currBattleWeather = GetBattleWeather(gBattleWeather);

    if (currBattleWeather == BATTLE_WEATHER_NONE)
        return FALSE;

    if (gBattleStruct->weatherDuration > 0 && --gBattleStruct->weatherDuration == 0)
    {
        ClearBattleWeather();
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleWeatherInfo[currBattleWeather].endMessage;
        BattleScriptCall(BattleScript_WeatherFaded);
        return TRUE;
    }
    else
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleWeatherInfo[currBattleWeather].continuesMessage;
        gBattleScripting.animArg1 = gBattleWeatherInfo[currBattleWeather].animation;
        BattleScriptCall(BattleScript_WeatherContinues);
        return TRUE;
    }

    return FALSE;
}

struct Pokemon *GetHauntingShrieksContributor(enum BattlerId battler, u32 hitIndex)
{
    struct Pokemon *party = GetBattlerParty(battler);

    if (hitIndex == 0)
        return NULL;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&party[i], MON_DATA_SPECIES) != SPECIES_NONE
         && !GetMonData(&party[i], MON_DATA_IS_EGG)
         && GetMonData(&party[i], MON_DATA_HP) == 0
         && --hitIndex == 0)
            return &party[i];
    }
    return NULL;
}

u32 GetHauntingShrieksHitCount(enum BattlerId battler)
{
    u32 count = 1;
    while (count < PARTY_SIZE && GetHauntingShrieksContributor(battler, count) != NULL)
        count++;
    return count;
}

// Gen5+
static u32 CalcBeatUpPower(void)
{
    enum Species species = gBattleStruct->beatUpSpecies[gBattleStruct->beatUpSlot++];
    // FIXME: Why call CalcBeatUpPower when 'beatUpSlot' is OOB?
    if (species == 0xFFFF)
        return 0;
    return (GetSpeciesBaseAttack(species) / 10) + 5;
}

// Gen 3/4
static s32 CalcBeatUpDamage(struct DamageContext *ctx)
{
    u32 partyIndex = gBattleStruct->beatUpSpecies[gBattleStruct->beatUpSlot++];
    struct Pokemon *party = GetBattlerParty(ctx->battlerAtk);
    enum Species species = GetMonData(&party[partyIndex], MON_DATA_SPECIES);
    u32 levelFactor = GetMonData(&party[partyIndex], MON_DATA_LEVEL) * 2 / 5 + 2;
    s32 dmg = GetSpeciesBaseAttack(species);

    dmg *= GetMovePower(ctx->move);
    dmg *= levelFactor;
    dmg /= GetSpeciesBaseDefense(gBattleMons[ctx->battlerDef].species);
    dmg = (dmg / 50) + 2;

    if (gProtectStructs[ctx->battlerAtk].helpingHand)
        dmg = dmg * 15 / 10;
    if (ctx->isCrit)
        dmg *= 2;

    return dmg;
}

enum DamageCategory GetReflectDamageMoveDamageCategory(enum BattlerId battler, enum Move move)
{
    u32 damageCategories = GetMoveReflectDamage_DamageCategories(move);

    if (damageCategories == 1u << DAMAGE_CATEGORY_PHYSICAL) // Counter
        return DAMAGE_CATEGORY_PHYSICAL;
    if (damageCategories == 1u << DAMAGE_CATEGORY_SPECIAL) // Mirror Coat
        return DAMAGE_CATEGORY_SPECIAL;

    // Metal Burst / Comeuppance
    if (gProtectStructs[battler].lastHitBySpecialMove)
        return DAMAGE_CATEGORY_SPECIAL;
    else
        return DAMAGE_CATEGORY_PHYSICAL;
}

bool32 ShouldTeraShellDistortTypeMatchups(struct DamageContext *ctx)
{
    if (ctx->abilities[ctx->battlerDef] == ABILITY_TERA_SHELL
     && gBattleMons[ctx->battlerDef].species == SPECIES_TERAPAGOS_TERASTAL
     && gBattleMons[ctx->battlerDef].hp == gBattleMons[ctx->battlerDef].maxHP
     && !IsBattleMoveStatus(ctx->move))
        return TRUE;

    return FALSE;
}

bool32 IsUnnerveBlocked(enum BattlerId battler, enum Item itemId)
{
    if (GetItemPocket(itemId) != POCKET_BERRIES)
        return FALSE;

    if (gBattleScripting.overrideBerryRequirements > 0) // Berries that aren't eaten naturally ignore unnerve
        return FALSE;

    if (IsUnnerveAbilityOnOpposingSide(battler))
        return TRUE;

    return FALSE;
}

static bool32 IsUnnerveAbilityOnOpposingSide(enum BattlerId battler)
{
    for (enum BattlerId battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
    {
        if (battler == battlerDef || IsBattlerAlly(battler, battlerDef))
            continue;

        if (HasUnnerveAbility(GetBattlerAbility(battlerDef)))
            return TRUE;
    }

    return FALSE;
}

// Functions
void RecordBattleKnockout(enum BattlerId battler, bool32 isMoveHpCost)
{
    // Sacrificial moves and fixed HP costs can display the target's damage first.
    // For the result, the move user's HP cost is paid before the move's damage.
    gBattleStruct->knockoutOrder[battler] = isMoveHpCost
        ? gBattleStruct->moveHpCostOrder
        : ++gBattleStruct->knockoutSequence;
}

void HandleAction_UseMove(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    if (!IsBattlerAlive(gBattlerAttacker)
     || gBattleStruct->battlerState[gBattlerAttacker].commandingDondozo)
    {
        gCurrentActionFuncId = B_ACTION_FINISHED;
        return;
    }

    // Reserve a knockout order before any damage from the move is applied.
    gBattleStruct->moveHpCostOrder = ++gBattleStruct->knockoutSequence;
    gBattleStruct->abyssalJawsReleasedMoves[gBattlerAttacker] = MOVE_NONE;
    gCurrMovePos = gChosenMovePos = gBattleStruct->chosenMovePositions[gBattlerAttacker];

    // choose move
    if (gProtectStructs[gBattlerAttacker].noValidMoves)
    {
        gProtectStructs[gBattlerAttacker].noValidMoves = FALSE;
        gCurrentMove = gChosenMove = MOVE_STRUGGLE;
        gBattleStruct->moveTarget[gBattlerAttacker] = GetBattleMoveTarget(MOVE_STRUGGLE, TARGET_NONE);
    }
    else if (gBattleMons[gBattlerAttacker].volatiles.multipleTurns || gBattleMons[gBattlerAttacker].volatiles.rechargeTimer > 0)
    {
        gCurrentMove = gChosenMove = gLockedMoves[gBattlerAttacker];
    }
    // encore forces you to use the same move
    else if (gBattleMons[gBattlerAttacker].volatiles.encoredMove != MOVE_NONE && gBattleMons[gBattlerAttacker].volatiles.encoredMove == gBattleMons[gBattlerAttacker].moves[gBattleMons[gBattlerAttacker].volatiles.encoredMovePos])
    {
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].volatiles.encoredMove;
        gCurrMovePos = gChosenMovePos = gBattleMons[gBattlerAttacker].volatiles.encoredMovePos;
        if (GetConfig(B_ENCORE_TARGET) < GEN_5)
            gBattleStruct->moveTarget[gBattlerAttacker] = GetBattleMoveTarget(gCurrentMove, TARGET_NONE);
    }
    // check if the encored move wasn't overwritten
    else if (gBattleMons[gBattlerAttacker].volatiles.encoredMove != MOVE_NONE && gBattleMons[gBattlerAttacker].volatiles.encoredMove != gBattleMons[gBattlerAttacker].moves[gBattleMons[gBattlerAttacker].volatiles.encoredMovePos])
    {
        gCurrMovePos = gChosenMovePos = gBattleMons[gBattlerAttacker].volatiles.encoredMovePos;
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
        gBattleMons[gBattlerAttacker].volatiles.encoredMove = MOVE_NONE;
        gBattleMons[gBattlerAttacker].volatiles.encoredMovePos = MOVESLOT_0;
        gBattleMons[gBattlerAttacker].volatiles.encoreTimer = 0;
        gBattleStruct->moveTarget[gBattlerAttacker] = GetBattleMoveTarget(gCurrentMove, TARGET_NONE);
    }
    else if (gBattleMons[gBattlerAttacker].moves[gCurrMovePos] != GetBattlerChosenMove(gBattlerAttacker))
    {
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
        gBattleStruct->moveTarget[gBattlerAttacker] = GetBattleMoveTarget(gCurrentMove, TARGET_NONE);
    }
    else
    {
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
    }

    if (IsBattlerAlive(gBattlerAttacker))
    {
        if (IsOnPlayerSide(gBattlerAttacker))
            gBattleResults.lastUsedMovePlayer = gCurrentMove;
        else
            gBattleResults.lastUsedMoveOpponent = gCurrentMove;
    }

    SetTypeBeforeUsingMove(gChosenMove, gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker));
    gBattleStruct->eventState.atkCanceler = 0;
    ClearDamageCalcResults();
    ClearBothStatChangeQueues();
    gMultiHitCounter = 0;
    gBattlerTarget = gBattleStruct->moveTarget[gBattlerAttacker];
    gBattlescriptCurrInstr = BattleScript_MoveResolution;

    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        gBattleStruct->battlerState[battler].wasAboveHalfHp = gBattleMons[battler].hp > gBattleMons[battler].maxHP / 2;
        gBattleStruct->battlerState[battler].wasAboveQuarterHp = gBattleMons[battler].hp > gBattleMons[battler].maxHP / 4;
        gBattleMons[battler].volatiles.activateDancer = FALSE;
    }

    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

void HandleAction_Switch(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];

    enum BattlerId partnerAtk = GetPartnerBattler(gBattlerAttacker);
    // if switching to a mon that is already on field, cancel switch
    if (!(gAbsentBattlerFlags & (1u << partnerAtk))
     && IsBattlerAlive(partnerAtk)
     && gBattlerPartyIndexes[partnerAtk] == gBattleStruct->monToSwitchIntoId[gBattlerAttacker]
     && BattlersShareParty(gBattlerAttacker, partnerAtk))
    {
        gCurrentActionFuncId = B_ACTION_FINISHED;
        return;
    }

    gBattleStruct->actionSwitchInMask |= 1u << gBattlerAttacker;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gActionSelectionCursor[gBattlerAttacker] = 0;
    gMoveSelectionCursor[gBattlerAttacker] = 0;

    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, gBattlerAttacker, gBattleStruct->battlerPartyIndexes[gBattlerAttacker]);

    gBattleScripting.battler = gBattlerAttacker;
    gBattlescriptCurrInstr = BattleScript_ActionSwitch;
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;

    if (gBattleResults.playerSwitchesCounter < 255)
        gBattleResults.playerSwitchesCounter++;

    TryBattleFormChange(gBattlerAttacker, FORM_CHANGE_BATTLE_SWITCH_OUT, GetBattlerAbility(gBattlerAttacker));
}

void HandleAction_UseItem(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    ClearVariousBattlerFlags(gBattlerAttacker);

    gLastUsedItem = gBattleResources->bufferB[gBattlerAttacker][1] | (gBattleResources->bufferB[gBattlerAttacker][2] << 8);

    gBattlescriptCurrInstr = gBattlescriptsForUsingItem[GetItemBattleUsage(gLastUsedItem) - 1];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

bool32 TryRunFromBattle(enum BattlerId battler)
{
    bool32 effect = FALSE;
    u8 holdEffect;
    u8 speedVar;

    // If this flag is set, running will never be successful under any circumstances.
    if (FlagGet(WE_FLAG_NO_RUNNING))
        return effect;

    holdEffect = GetItemHoldEffect(gBattleMons[battler].item);

    gPotentialItemEffectBattler = battler;

    if (holdEffect == HOLD_EFFECT_CAN_ALWAYS_RUN)
    {
        gLastUsedItem = gBattleMons[battler].item;
        gProtectStructs[battler].fleeType = FLEE_ITEM;
        effect = TRUE;
    }
    else if (GetConfig(B_GHOSTS_ESCAPE) >= GEN_6 && IS_BATTLER_OF_TYPE(battler, TYPE_GHOST))
    {
        effect = TRUE;
    }
    else if (GetBattlerAbility(battler) == ABILITY_RUN_AWAY)
    {
        {
            gLastUsedAbility = ABILITY_RUN_AWAY;
            gProtectStructs[battler].fleeType = FLEE_ABILITY;
            effect = TRUE;
        }
    }
    else if (IsGhostBattleWithoutScope())
    {
        if (GetBattlerSide(battler) == B_SIDE_PLAYER)
            effect = TRUE;
    }
    else {
        if (CanPlayerForfeitNormalTrainerBattle())
        {
            effect = TRUE;
        }
        else
        {
            enum BattlerId runningFromBattler = GetOppositeBattler(battler);
            if (!IsBattlerAlive(runningFromBattler))
                runningFromBattler |= BIT_FLANK;

            {
                if (gBattleMons[battler].speed < gBattleMons[runningFromBattler].speed)
                {
                    speedVar = (gBattleMons[battler].speed * 128) / (gBattleMons[runningFromBattler].speed) + (gBattleStruct->runTries * 30);
                    if (speedVar > (Random() & 0xFF))
                        effect = TRUE;
                }
                else // same speed or faster
                {
                    effect = TRUE;
                }
            }

            gBattleStruct->runTries++;
        }
    }

    if (effect)
    {
        gCurrentTurnActionNumber = gBattlersCount;
        gBattleOutcome = B_OUTCOME_RAN;
    }

    return effect;
}

void HandleAction_Run(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        gCurrentTurnActionNumber = gBattlersCount;

        for (enum BattlerId i = 0; i < gBattlersCount; i++)
        {
            if (IsOnPlayerSide(i))
            {
                if (gChosenActionByBattler[i] == B_ACTION_RUN)
                    gBattleOutcome |= B_OUTCOME_LOST;
            }
            else
            {
                if (gChosenActionByBattler[i] == B_ACTION_RUN)
                    gBattleOutcome |= B_OUTCOME_WON;
            }
        }

        gBattleOutcome |= B_OUTCOME_LINK_BATTLE_RAN;
    }
    else
    {
        if (IsOnPlayerSide(gBattlerAttacker))
        {
            if (!TryRunFromBattle(gBattlerAttacker)) // failed to run away
            {
                ClearVariousBattlerFlags(gBattlerAttacker);
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CANT_ESCAPE_2;
                gBattlescriptCurrInstr = BattleScript_PrintFailedToRunString;
                gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
            }
        }
        else
        {
            if (GetBattlerHoldEffect(gBattlerAttacker) != HOLD_EFFECT_CAN_ALWAYS_RUN
             && GetBattlerAbility(gBattlerAttacker) != ABILITY_RUN_AWAY
             && !CanBattlerEscape(gBattlerAttacker))
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_ATTACKER_CANT_ESCAPE;
                gBattlescriptCurrInstr = BattleScript_PrintFailedToRunString;
                gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
            }
            else
            {
                gCurrentTurnActionNumber = gBattlersCount;
                gBattleOutcome = B_OUTCOME_MON_FLED;
            }
        }
    }
}

#define safariRockThrowCounter safariGoNearCounter

void HandleAction_WatchesCarefully(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    if (IS_FRLG)
    {
        if (gBattleStruct->safariRockThrowCounter != 0)
        {
            gBattleStruct->safariRockThrowCounter--;
            if (gBattleStruct->safariRockThrowCounter == 0)
            {
                gBattleStruct->safariCatchFactor = gSpeciesInfo[GetMonData(gParties[B_TRAINER_OPPONENT_A], MON_DATA_SPECIES)].catchRate * 100 / 1275;
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
            }
            else
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_ANGRY;
            }
        }
        else
        {
            if (gBattleStruct->safariBaitThrowCounter != 0)
            {
                --gBattleStruct->safariBaitThrowCounter;
                if (gBattleStruct->safariBaitThrowCounter == 0)
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
                else
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_EATING;
            }
            else
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
            }
        }
        gBattlescriptCurrInstr = gBattlescriptsForSafariActions[0];
    }
    else
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
        gBattlescriptCurrInstr = gBattlescriptsForSafariActions[0];
    }
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

void HandleAction_SafariZoneBallThrow(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gNumSafariBalls--;
    gLastUsedItem = ITEM_SAFARI_BALL;
    gBattlescriptCurrInstr = BattleScript_SafariBallThrow;
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

void HandleAction_ThrowBall(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gLastUsedItem = gBallToDisplay;
    if (!GetItemImportance(gLastUsedItem))
        RemoveBagItem(gLastUsedItem, 1);
    gBattlescriptCurrInstr = BattleScript_BallThrow;
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

void HandleAction_ThrowBait(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;

    {
        // throw bait
        gBattleStruct->safariBaitThrowCounter += Random() % 5 + 2;
        if (gBattleStruct->safariBaitThrowCounter > 6)
            gBattleStruct->safariBaitThrowCounter = 6;

        gBattleStruct->safariRockThrowCounter = 0;
        gBattleStruct->safariCatchFactor >>= 1;

        if (gBattleStruct->safariCatchFactor <= 2)
            gBattleStruct->safariCatchFactor = 3;

        gBattlescriptCurrInstr = gBattlescriptsForSafariActions[5];
    }

    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

void HandleAction_GoNear(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;

    if (IS_FRLG)
    {
        // throw rock
        gBattleStruct->safariRockThrowCounter += Random() % 5 + 2;
        if (gBattleStruct->safariRockThrowCounter > 6)
            gBattleStruct->safariRockThrowCounter = 6;

        gBattleStruct->safariBaitThrowCounter = 0;
        gBattleStruct->safariCatchFactor <<= 1;

        if (gBattleStruct->safariCatchFactor > 20)
            gBattleStruct->safariCatchFactor = 20;

        gBattlescriptCurrInstr = gBattlescriptsForSafariActions[4];
    }
    else
    {
        // go near
        gBattleStruct->safariCatchFactor += sGoNearCounterToCatchFactor[gBattleStruct->safariGoNearCounter];
        if (gBattleStruct->safariCatchFactor > 20)
            gBattleStruct->safariCatchFactor = 20;

        gBattleStruct->safariEscapeFactor += sGoNearCounterToEscapeFactor[gBattleStruct->safariGoNearCounter];
        if (gBattleStruct->safariEscapeFactor > 20)
            gBattleStruct->safariEscapeFactor = 20;

        if (gBattleStruct->safariGoNearCounter < 3)
        {
            gBattleStruct->safariGoNearCounter++;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CREPT_CLOSER;
        }
        else
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CANT_GET_CLOSER;
        }
        gBattlescriptCurrInstr = gBattlescriptsForSafariActions[1];
    }

    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

#undef safariRockThrowCounter

void HandleAction_SafariZoneRun(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    PlaySE(SE_FLEE);
    gCurrentTurnActionNumber = gBattlersCount;
    gBattleOutcome = B_OUTCOME_RAN;
}

void HandleAction_WallyBallThrow(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;

    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, gBattlerAttacker, gBattlerPartyIndexes[gBattlerAttacker])

    gBattlescriptCurrInstr = gBattlescriptsForSafariActions[3];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
    gActionsByTurnOrder[1] = B_ACTION_FINISHED;
}

static void FinishAbilityCalledMove(void)
{
    FinishImmediateAbilityCounter();
    gBattleMainFunc = gBattleStruct->endTurnAbilityMoveCallback;
    gBattlescriptCurrInstr = gBattleStruct->endTurnAbilityMoveScript;
    gCurrentActionFuncId = gBattleStruct->endTurnAbilityMoveSavedAction;
    gCurrentMove = gBattleStruct->endTurnAbilityMoveSavedMove;
    gChosenMove = gBattleStruct->endTurnAbilityMoveSavedChosenMove;
    gCurrMovePos = gBattleStruct->endTurnAbilityMoveSavedMovePos;
    gBattleResources->battleScriptsStack->size = gBattleStruct->endTurnAbilityMoveSavedScriptStack;
    gBattleStruct->endTurnAbilityMoveActive = FALSE;
    ClearDamageCalcResults();
    gBattleScripting.moveendState = 0;
}

void StartAbilityCalledMove(enum BattlerId battler, enum Ability ability, enum Move move, enum MoveSlot slot)
{
    gBattleStruct->endTurnAbilityMoveCallback = gBattleMainFunc;
    gBattleStruct->endTurnAbilityMoveScript = gBattlescriptCurrInstr;
    gBattleStruct->endTurnAbilityMoveSavedAction = gCurrentActionFuncId;
    gBattleStruct->endTurnAbilityMoveSavedMove = gCurrentMove;
    gBattleStruct->endTurnAbilityMoveSavedChosenMove = gChosenMove;
    gBattleStruct->endTurnAbilityMoveSavedMovePos = gCurrMovePos;
    gBattleStruct->endTurnAbilityMoveSavedScriptStack = gBattleResources->battleScriptsStack->size;
    gBattleStruct->endTurnAbilityMoveBattler = battler;
    gBattleStruct->endTurnAbilityMoveActive = TRUE;

    // Each automatic move starts its own finite Dancer chain.
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
        gSpecialStatuses[other] = (struct SpecialStatus) {
            .eruptionHeraldFollowUp = gSpecialStatuses[other].eruptionHeraldFollowUp,
            .eruptionHeraldPartySlot = gSpecialStatuses[other].eruptionHeraldPartySlot,
        };
    for (u32 i = 0; i < gBattlersCount; i++)
        gBattleMons[i].volatiles.activateDancer = FALSE;
    gCurrMovePos = slot;
    gBattlerAttacker = gBattlerAbility = gBattleScripting.battler = battler;
    gCurrentMove = gCalledMove = move;
    gChosenMove = (ability == ABILITY_ENDLESS_LUAU || ability == ABILITY_AQUA_ARTISTE || ability == ABILITY_SIESTA_STRENGTH) ? GetBattlerChosenMove(battler) : move;
    gBattlerTarget = GetBattleMoveTarget(gCalledMove, TARGET_NONE);
    gLastUsedAbility = ability;
    RecordAbilityBattle(battler, ability);
    gBattleMainFunc = FinishAbilityCalledMove;
    BattleScriptExecute(BattleScript_AbilityCalledMove);
}

static void RunPostActionAbilityMove(enum BattlerId battler, enum Move move, enum MoveSlot slot, enum BattlerId target, enum Ability ability)
{
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
    {
        // Keep flags and queued follow-ups that belong to the enclosing action.
        gSpecialStatuses[other] = (struct SpecialStatus) {
            .afterYou = gSpecialStatuses[other].afterYou,
            .faintedHasReplacement = gSpecialStatuses[other].faintedHasReplacement,
            .eruptionHeraldFollowUp = gSpecialStatuses[other].eruptionHeraldFollowUp,
            .eruptionHeraldPartySlot = gSpecialStatuses[other].eruptionHeraldPartySlot,
            .ampedBloomFollowUpType = gSpecialStatuses[other].ampedBloomFollowUpType,
            .ampedBloomPartySlot = gSpecialStatuses[other].ampedBloomPartySlot,
        };
        gBattleStruct->battlerState[other].wasAboveHalfHp = gBattleMons[other].hp > gBattleMons[other].maxHP / 2;
        gBattleStruct->battlerState[other].wasAboveQuarterHp = gBattleMons[other].hp > gBattleMons[other].maxHP / 4;
        gBattleMons[other].volatiles.activateDancer = FALSE;
    }

    gCurrMovePos = slot;
    gBattlerAttacker = gBattlerAbility = gBattleScripting.battler = battler;
    gCurrentMove = gCalledMove = move;
    gSpecialStatuses[battler].postActionAbilityMove = TRUE;
    gSpecialStatuses[battler].backUpTarget = gBattleStruct->moveTarget[battler] + 1;
    if (target >= gBattlersCount)
        target = GetBattleMoveTarget(gCalledMove, TARGET_NONE);
    gBattlerTarget = gBattleStruct->moveTarget[battler] = target;
    gMultiHitCounter = 0;
    gBattleResources->battleScriptsStack->size = 0;
    gLastUsedAbility = ability;
    RecordAbilityBattle(battler, ability);
    gBattlescriptCurrInstr = BattleScript_AbilityCalledMove;
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

bool32 IsImmediateAbilityCounter(enum BattlerId battler)
{
    return gBattleStruct->abilityCounter.active && gBattleStruct->abilityCounter.battler == battler;
}

static void BeginImmediateAbilityCounter(enum BattlerId battler)
{
    gBattleStruct->abilityCounter.active = TRUE;
    gBattleStruct->abilityCounter.battler = battler;
    gBattleStruct->abilityCounter.partySlot = gBattlerPartyIndexes[battler];
    gBattleStruct->abilityCounter.chargeTurn = gBattleMons[battler].volatiles.chargeTurn;
    gBattleStruct->abilityCounter.multipleTurns = gBattleMons[battler].volatiles.multipleTurns;
    gBattleStruct->abilityCounter.rechargeTimer = gBattleMons[battler].volatiles.rechargeTimer;
    gBattleStruct->abilityCounter.semiInvulnerable = gBattleMons[battler].volatiles.semiInvulnerable;
    gBattleStruct->abilityCounter.lockedMove = gLockedMoves[battler];
    // A counter is an immediate shot, independent of the scheduled use's charge state.
    gBattleMons[battler].volatiles.chargeTurn = FALSE;
    gBattleMons[battler].volatiles.multipleTurns = FALSE;
    gBattleMons[battler].volatiles.rechargeTimer = 0;
    gBattleMons[battler].volatiles.semiInvulnerable = STATE_NONE;
}

void FinishImmediateAbilityCounter(void)
{
    if (!gBattleStruct->abilityCounter.active)
        return;
    enum BattlerId battler = gBattleStruct->abilityCounter.battler;
    if (IsBattlerPresent(battler) && gBattlerPartyIndexes[battler] == gBattleStruct->abilityCounter.partySlot)
    {
        gBattleMons[battler].volatiles.chargeTurn = gBattleStruct->abilityCounter.chargeTurn;
        gBattleMons[battler].volatiles.multipleTurns = gBattleStruct->abilityCounter.multipleTurns;
        gBattleMons[battler].volatiles.rechargeTimer = gBattleStruct->abilityCounter.rechargeTimer;
        gBattleMons[battler].volatiles.semiInvulnerable = gBattleStruct->abilityCounter.semiInvulnerable;
        gLockedMoves[battler] = gBattleStruct->abilityCounter.lockedMove;
    }
    gBattleStruct->abilityCounter.active = FALSE;
}

bool32 TryEruptionHeraldFollowUp(bool32 endTurn)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        struct SpecialStatus *status = &gSpecialStatuses[battler];
        if (!status->eruptionHeraldFollowUp)
            continue;
        status->eruptionHeraldFollowUp = FALSE;
        if (!IsBattlerPresent(battler) || gBattlerPartyIndexes[battler] != status->eruptionHeraldPartySlot
         || GetBattlerAbility(battler) != ABILITY_ERUPTION_HERALD
         || (!IsBattlerPresent(GetBattlerLeftFoe(battler))
          && !(IsDoubleBattle() && IsBattlerPresent(GetBattlerRightFoe(battler)))))
            continue;
        if (endTurn)
            StartEndTurnEruptionHerald(battler);
        else
            RunPostActionAbilityMove(battler, MOVE_ERUPTION, MOVESLOT_0, MAX_BATTLERS_COUNT, ABILITY_ERUPTION_HERALD);
        return TRUE;
    }
    return FALSE;
}

static bool32 TryAmpedBloomFollowUp(void)
{
    if (gCurrentTurnActionNumber >= gBattlersCount)
        return FALSE;

    enum BattlerId battler = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    struct SpecialStatus *status = &gSpecialStatuses[battler];
    enum Type type = status->ampedBloomFollowUpType;
    status->ampedBloomFollowUpType = TYPE_NONE;
    if (type == TYPE_NONE
     || !IsBattlerAlive(battler)
     || gBattlerPartyIndexes[battler] != status->ampedBloomPartySlot
     || GetBattlerAbility(battler) != ABILITY_AMPED_BLOOM)
        return FALSE;

    enum BattlerId leftFoe = GetBattlerLeftFoe(battler);
    if (!IsBattlerAlive(leftFoe) && !(IsDoubleBattle() && IsBattlerAlive(GetPartnerBattler(leftFoe))))
        return FALSE;

    enum MoveSlot choices[MAX_MON_MOVES];
    u32 count = 0;
    for (enum MoveSlot slot = 0; slot < MAX_MON_MOVES; slot++)
    {
        enum Move move = gBattleMons[battler].moves[slot];
        if (move != MOVE_NONE && GetMoveType(move) == type)
            choices[count++] = slot;
    }
    if (count == 0)
        return FALSE;

    enum MoveSlot slot = choices[count == 1 ? 0 : RandomUniform(RNG_AMPED_BLOOM_MOVE, 0, count - 1)];
    RunPostActionAbilityMove(battler, gBattleMons[battler].moves[slot], slot, MAX_BATTLERS_COUNT, ABILITY_AMPED_BLOOM);
    return TRUE;
}

void QueuePostActionContactMove(enum BattlerId user, enum BattlerId target, enum Ability ability)
{
    if ((gCurrentTurnActionNumber >= gBattlersCount && ability != ABILITY_OCTOCANNON && ability != ABILITY_GALLANT_GUARDIAN) || target == user
     || !IsBattlerPresent(user) || (ability != ABILITY_OCTOCANNON && !IsBattlerPresent(target))
     || (ability == ABILITY_GALLANT_GUARDIAN && gSpecialStatuses[target].attackerInParty))
        return;

    enum Move move = GetBattlerChosenMove(user);
    if (ability == ABILITY_OCTOCANNON && (gChosenActionByBattler[user] != B_ACTION_USE_MOVE
     || GetBattlerChosenMove(user) == MOVE_STRUGGLE || !IsMegaLauncherMove(move)))
        return;
    struct PostActionContactMove *pending = &gBattleStruct->postActionContactMoves[user][target];
    // A multi-hit move or a chain of automatic moves can report the same pair again.
    if (!pending->queued)
    {
        pending->userSlot = gBattlerPartyIndexes[user];
        pending->targetSlot = gBattlerPartyIndexes[target];
        pending->ability = ability;
        pending->move = move;
        pending->moveSlot = gBattleStruct->chosenMovePositions[user];
        pending->queued = pending->pending = TRUE;
    }
}

static bool32 TryQueuedOctocannon(bool32 endTurn)
{
    for (u32 order = 0; order < gBattlersCount; order++)
    {
        enum BattlerId battler = gBattlersBySpeed[order];
        for (enum BattlerId attacker = 0; attacker < gBattlersCount; attacker++)
        {
            struct PostActionContactMove *counter = &gBattleStruct->postActionContactMoves[battler][attacker];
            if (!counter->pending || counter->ability != ABILITY_OCTOCANNON)
                continue;
            counter->pending = counter->queued = FALSE;
            if (!IsBattlerPresent(battler) || gBattlerPartyIndexes[battler] != counter->userSlot
             || GetBattlerAbility(battler) != ABILITY_OCTOCANNON || !IsMegaLauncherMove(counter->move))
                continue;
            // The trigger never redirects the queued move toward the attacker.
            enum BattlerId target = gBattleStruct->moveTarget[battler];
            if (!IsBattlerPresent(target))
                target = MAX_BATTLERS_COUNT;
            BeginImmediateAbilityCounter(battler);
            if (endTurn)
                StartEndTurnOctocannon(battler, counter->move, counter->moveSlot, target);
            else
            {
                RunPostActionAbilityMove(battler, counter->move, counter->moveSlot, target, ABILITY_OCTOCANNON);
                gChosenMove = counter->move;
            }
            return TRUE;
        }
    }
    return FALSE;
}

bool32 TryEndTurnOctocannon(void)
{
    FinishImmediateAbilityCounter();
    return TryQueuedOctocannon(TRUE);
}

static bool32 TryPostActionContactMove(bool32 endTurn)
{
    for (u32 order = 0; order < gBattlersCount; order++)
    {
        enum BattlerId battler = gBattlersBySpeed[order];
        for (enum BattlerId target = 0; target < gBattlersCount; target++)
        {
            struct PostActionContactMove *counter = &gBattleStruct->postActionContactMoves[battler][target];
            if (!counter->pending || counter->ability == ABILITY_OCTOCANNON
             || (endTurn && counter->ability != ABILITY_GALLANT_GUARDIAN))
                continue;

            counter->pending = FALSE;
            if (!IsBattlerPresent(battler) || !IsBattlerPresent(target)
             || gBattlerPartyIndexes[battler] != counter->userSlot
             || gBattlerPartyIndexes[target] != counter->targetSlot
             || GetBattlerAbility(battler) != counter->ability)
                continue;

            if (counter->ability == ABILITY_TONGUE_LASH)
            {
                if (gBattleMons[battler].volatiles.flinched)
                    continue;
                RunPostActionAbilityMove(battler, MOVE_LICK, MOVESLOT_0, target, ABILITY_TONGUE_LASH);
                return TRUE;
            }

            enum MoveSlot choices[MAX_MON_MOVES];
            u32 count = 0;
            for (enum MoveSlot slot = 0; slot < MAX_MON_MOVES; slot++)
            {
                enum Move move = gBattleMons[battler].moves[slot];
                if (move == MOVE_NONE || (counter->ability == ABILITY_GALLANT_GUARDIAN
                    ? (!IsSlicingMove(move) || IsBattleMoveStatus(move))
                    : !IsMoveMakingContact(battler, target, ABILITY_BALANCE_MASTER, GetBattlerHoldEffect(battler), move)))
                    continue;
                enum MoveTarget moveTarget = GetBattlerMoveTargetType(battler, move);
                if (moveTarget == TARGET_USER || moveTarget == TARGET_USER_OR_ALLY
                 || moveTarget == TARGET_USER_AND_ALLY || moveTarget == TARGET_ALLY
                 || moveTarget == TARGET_FIELD || moveTarget == TARGET_OPPONENTS_FIELD)
                    continue;
                choices[count++] = slot;
            }
            if (count != 0)
            {
                enum Ability ability = counter->ability;
                enum MoveSlot slot = choices[count == 1 ? 0 : RandomUniform(ability == ABILITY_GALLANT_GUARDIAN ? RNG_GALLANT_GUARDIAN_MOVE : RNG_BALANCE_MASTER_MOVE, 0, count - 1)];
                enum Move move = gBattleMons[battler].moves[slot];
                if (ability == ABILITY_GALLANT_GUARDIAN)
                {
                    counter->queued = FALSE;
                    BeginImmediateAbilityCounter(battler);
                }
                if (endTurn)
                    StartEndTurnGallantGuardian(battler, move, slot, target);
                else
                    RunPostActionAbilityMove(battler, move, slot, target, ability);
                return TRUE;
            }
        }
    }
    return FALSE;
}

bool32 TryEndTurnGallantGuardian(void)
{
    return TryPostActionContactMove(TRUE);
}

void HandleAction_TryFinish(void)
{
    FinishImmediateAbilityCounter();
    if (TryQueuedOctocannon(FALSE) || TryPostActionContactMove(FALSE) || TryEruptionHeraldFollowUp(FALSE) || TryAmpedBloomFollowUp())
        return;

    if (!HandleFaintedMonActions())
    {
        gBattleStruct->eventState.faintedAction = 0;
        gCurrentActionFuncId = B_ACTION_FINISHED;
    }
}

void HandleAction_NothingIsFainted(void)
{
    gCurrentTurnActionNumber++;
    gCurrentActionFuncId = gActionsByTurnOrder[gCurrentTurnActionNumber];
}

void HandleAction_ActionFinished(void)
{
    u32 i, j;
    bool32 afterYouActive = gSpecialStatuses[gBattlerByTurnOrder[gCurrentTurnActionNumber + 1]].afterYou;
    gBattleStruct->monToSwitchIntoId[gBattlerByTurnOrder[gCurrentTurnActionNumber]] = gSelectedMonPartyId = PARTY_SLOT_NONE;
    gCurrentTurnActionNumber++;
    gCurrentActionFuncId = gActionsByTurnOrder[gCurrentTurnActionNumber];
    memset(&gSpecialStatuses, 0, sizeof(gSpecialStatuses));
    memset(gBattleStruct->postActionContactMoves, 0, sizeof(gBattleStruct->postActionContactMoves));

    gCurrentMove = MOVE_NONE;
    ClearDamageCalcResults(); // Relies on gCurrentMove
    gBattleScripting.animTurn = 0;
    gBattleScripting.animTargetsHit = 0;
    gBattleStruct->dynamicMoveType = 0;
    gBattleStruct->bouncedMoveIsUsed = FALSE;
    gBattleStruct->snatchedMoveIsUsed = FALSE;
    gBattleScripting.moveendState = 0;
    gBattleCommunication[3] = 0;
    gBattleCommunication[4] = 0;
    gBattleResources->battleScriptsStack->size = 0;

    if (GetConfig(B_RECALC_TURN_AFTER_ACTIONS) >= GEN_8
     && !afterYouActive
     && gBattleStruct->pledgeState != PLEDGE_COMBO_WAITING
     && !IsPursuitTargetSet())
    {
        // i starts at `gCurrentTurnActionNumber` because we don't want to recalculate turn order for mon that have already
        // taken action. It's been previously increased, which we want in order to not recalculate the turn of the mon that just finished its action

        struct BattleCalcValues calcValues = {0};
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        {
            calcValues.abilities[battler] = GetBattlerAbility(battler);
            calcValues.holdEffects[battler] = GetBattlerHoldEffect(battler);
        }
        for (i = gCurrentTurnActionNumber; i < gBattlersCount - 1; i++)
        {
            for (j = i + 1; j < gBattlersCount; j++)
            {
                calcValues.battlerAtk = gBattlerByTurnOrder[i];
                calcValues.battlerDef = gBattlerByTurnOrder[j];

                if (gProtectStructs[calcValues.battlerAtk].quash || gProtectStructs[calcValues.battlerDef].quash
                    || gProtectStructs[calcValues.battlerAtk].shellTrap || gProtectStructs[calcValues.battlerDef].shellTrap)
                    continue;

                // We recalculate order only for action of the same priority. If any action other than switch/move has been taken, they should
                // have been executed before. The only recalculation needed is for moves/switch. Mega evolution is handled in src/battle_main.c/TryChangeOrder
                if ((gActionsByTurnOrder[i] == B_ACTION_USE_MOVE && gActionsByTurnOrder[j] == B_ACTION_USE_MOVE))
                {
                    if (GetWhichBattlerFaster(&calcValues, FALSE) == -1)
                        SwapTurnOrder(i, j);
                }
                else if ((gActionsByTurnOrder[i] == B_ACTION_SWITCH && gActionsByTurnOrder[j] == B_ACTION_SWITCH))
                {
                    if (GetWhichBattlerFaster(&calcValues, TRUE) == -1) // If the actions chosen are switching, we recalc order but ignoring the moves
                        SwapTurnOrder(i, j);
                }
            }
        }
    }
}

// code

ARM_FUNC NOINLINE static uq4_12_t PercentToUQ4_12(u32 percent)
{
    return (4096 * percent + 50) / 100;
}

ARM_FUNC NOINLINE static uq4_12_t PercentToUQ4_12_Floored(u32 percent)
{
    return (4096 * percent) / 100;
}

static inline uq4_12_t PercentToUQ4_12AddOne(u32 percent)
{
    return uq4_12_add(UQ_4_12(1.0), PercentToUQ4_12(percent));
}

enum BattlerId GetBattlerForBattleScript(u8 caseId)
{
    enum BattlerId ret = 0;
    switch (caseId)
    {
    case BS_TARGET:
        ret = gBattlerTarget;
        break;
    case BS_ATTACKER:
        ret = gBattlerAttacker;
        break;
    case BS_ATTACKER_PARTNER:
        ret = GetPartnerBattler(gBattlerAttacker);
        break;
    case BS_EFFECT_BATTLER:
        ret = gEffectBattler;
        break;
    case BS_BATTLER_0:
        ret = 0;
        break;
    case BS_SCRIPTING:
        ret = gBattleScripting.battler;
        break;
    case BS_FAINTED:
        ret = gBattlerFainted;
        break;
    case BS_FAINTED_MULTIPLE_1:
        ret = gBattlerFainted;
        break;
    case BS_FAINTED_MULTIPLE_2:
        ret = GetPartnerBattler(gBattlerFainted);
        break;
    case BS_ATTACKER_WITH_PARTNER:
    case BS_ATTACKER_SIDE:
    case BS_TARGET_SIDE:
    case BS_PLAYER1:
        ret = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        break;
    case BS_OPPONENT1:
        ret = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        break;
    case BS_PLAYER2:
        ret = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
        break;
    case BS_OPPONENT2:
        ret = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
        break;
    case BS_ABILITY_BATTLER:
        ret = gBattlerAbility;
        break;
    }
    return ret;
}

static void UNUSED MarkAllBattlersForControllerExec(void)
{
    enum BattlerId i;

    if (HasAnyBattleFlags(BATTLE_TYPE_LINK))
    {
        for (i = 0; i < gBattlersCount; i++)
            MarkBattleControllerMessageOutboundOverLink(i);
    }
    else
    {
        for (i = 0; i < gBattlersCount; i++)
            MarkBattleControllerActiveOnLocal(i);
    }
}

bool32 IsBattlerMarkedForControllerExec(enum BattlerId battler)
{
    if (HasAnyBattleFlags(BATTLE_TYPE_LINK))
        return IsBattleControllerMessageSynchronizedOverLink(battler);
    else
        return IsBattleControllerActiveOnLocal(battler);
}

void MarkBattlerForControllerExec(enum BattlerId battler)
{
    if (HasAnyBattleFlags(BATTLE_TYPE_LINK))
        MarkBattleControllerMessageOutboundOverLink(battler);
    else
        MarkBattleControllerActiveOnLocal(battler);
}

void MarkBattlerReceivedLinkData(enum BattlerId battler)
{
    s32 i;

    for (i = 0; i < GetLinkPlayerCount(); i++)
        MarkBattleControllerActiveForPlayer(battler, i);

    MarkBattleControllerMessageSynchronizedOverLink(battler);
}

void CancelMultiTurnMoves(enum BattlerId battler)
{
    gBattleStruct->abyssalJawsMoves[battler] = MOVE_NONE;
    gBattleStruct->abyssalJawsReleasedMoves[battler] = MOVE_NONE;
    gBattleMons[battler].volatiles.uproarTurns = 0;
    gBattleMons[battler].volatiles.bideTurns = 0;
    gBattleMons[battler].volatiles.rolloutTimer = 0;
    gBattleMons[battler].volatiles.furyCutterCounter = 0;
    gBattleMons[battler].volatiles.chargeTurn = FALSE;

    if (B_RAMPAGE_CONFUSION < GEN_5
     || gBattleMons[battler].volatiles.rampageTurns != 1) // Will be confused at the end of the turn
    {
        gLockedMoves[battler] = MOVE_NONE;
        gBattleMons[battler].volatiles.multipleTurns = 0;
        gBattleMons[battler].volatiles.rampageTurns = 0;
    }

    // Clear battler's semi-invulnerable bits if they are not held by Sky Drop.
    if (gBattleMons[battler].volatiles.semiInvulnerable != STATE_SKY_DROP_TARGET)
        gBattleMons[battler].volatiles.semiInvulnerable = STATE_NONE;

}

// Returns TRUE if no other battler after this one in turn order will use a move
bool32 IsLastMonToMove(enum BattlerId battler)
{
    u32 i;
    u32 battlerTurnOrderNum = GetBattlerTurnOrderNum(battler);

    if (battlerTurnOrderNum >= gBattlersCount - 1)
        return TRUE;

    for (i = battlerTurnOrderNum + 1; i < gBattlersCount; i++)
    {
        enum BattlerId otherBattler = gBattlerByTurnOrder[i];
        if (!IsBattlerAlive(otherBattler))
            continue;
        if (gActionsByTurnOrder[i] == B_ACTION_USE_MOVE)
            return FALSE;
    }
    return TRUE;
}

static u32 GetAiTurnOrder(u8 *aiTurnOrder, enum BattlerId battler)
{
    for (u32 i = 0; i < gBattlersCount; i++)
    {
        if (aiTurnOrder[i] == battler)
            return i;
    }
    return 0;
}

static bool32 Ai_AttackerMovesAfterTarget(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    u8 aiTurnOrder[4] = {0};
    AI_SetBattlerTurnOrder(aiTurnOrder);

    return GetAiTurnOrder(aiTurnOrder, battlerAtk) > GetAiTurnOrder(aiTurnOrder, battlerDef);
}

static bool32 Ai_AttackerMovesLast(enum BattlerId battlerAtk)
{
    u8 aiTurnOrder[4] = {0};
    AI_SetBattlerTurnOrder(aiTurnOrder);
    u32 numAliveBattlers = 0;
    u32 battlerTurnOrder = GetAiTurnOrder(aiTurnOrder, battlerAtk);

    for (enum BattlerId battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        if (IsBattlerAlive(battler))
            numAliveBattlers++;
    }

    if (battlerTurnOrder >= numAliveBattlers - 1)
        return TRUE;

    return FALSE;
}

void PrepareStringBattleWithWait(enum StringID stringId, enum BattlerId battler)
{
    PrepareStringBattle(stringId, battler);
    gBattleCommunication[MSG_DISPLAY] = MSG_DISPLAY_WAIT;
}

void PrepareStringBattle(enum StringID stringId, enum BattlerId battler)
{
    switch (stringId)
    {
    case STRINGID_ITDOESNTAFFECT:
    case STRINGID_PKMNUNAFFECTED:
        TryInitializeTrainerSlideFirstIneffectiveMove(gBattlerTarget, gBattlerAttacker);
        break;
    default:
        break;
    }

    BtlController_EmitPrintString(battler, B_COMM_TO_CONTROLLER, stringId);
    MarkBattlerForControllerExec(battler);
}

void ResetSentPokesToOpponentValue(void)
{
    s32 i;
    u32 bits = 0;

    gSentPokesToOpponent[0] = 0;
    gSentPokesToOpponent[1] = 0;

    for (i = 0; i < gBattlersCount; i += 2)
        bits |= 1u << gBattlerPartyIndexes[i];

    for (i = 1; i < gBattlersCount; i += 2)
        gSentPokesToOpponent[(i & BIT_FLANK) >> 1] = bits;
}

void OpponentSwitchInResetSentPokesToOpponentValue(enum BattlerId battler)
{
    s32 i = 0;
    u32 bits = 0;

    if (!IsOnPlayerSide(battler))
    {
        u8 flank = ((battler & BIT_FLANK) >> 1);
        gSentPokesToOpponent[flank] = 0;

        for (i = 0; i < gBattlersCount; i += 2)
        {
            if (!(gAbsentBattlerFlags & (1u << i)))
                bits |= 1u << gBattlerPartyIndexes[i];
        }
        gSentPokesToOpponent[flank] = bits;
    }
}

void UpdateSentPokesToOpponentValue(enum BattlerId battler)
{
    if (!IsOnPlayerSide(battler))
    {
        OpponentSwitchInResetSentPokesToOpponentValue(battler);
    }
    else
    {
        s32 i;
        for (i = 1; i < gBattlersCount; i++)
            gSentPokesToOpponent[(i & BIT_FLANK) >> 1] |= 1u << gBattlerPartyIndexes[battler];
    }
}

void BattleScriptPush(const u8 *bsPtr)
{
    assertf(gBattleResources->battleScriptsStack->size < ARRAY_COUNT(gBattleResources->battleScriptsStack->ptr), "attempted to push a battle script, but battleScriptsStack is full!")
    {
        return;
    }
    gBattleResources->battleScriptsStack->ptr[gBattleResources->battleScriptsStack->size++] = bsPtr;
}

void BattleScriptPushCursor(void)
{
    assertf(gBattleResources->battleScriptsStack->size < ARRAY_COUNT(gBattleResources->battleScriptsStack->ptr), "attempted to push cursor, but battleScriptsStack is full!")
    {
        return;
    }
    gBattleResources->battleScriptsStack->ptr[gBattleResources->battleScriptsStack->size++] = gBattlescriptCurrInstr;
}

void BattleScriptCall(const u8 *bsPtr)
{
    BattleScriptPushCursor();
    gBattlescriptCurrInstr = bsPtr;
}

void BattleScriptPop(void)
{
    if (gBattleResources->battleScriptsStack->size != 0)
        gBattlescriptCurrInstr = gBattleResources->battleScriptsStack->ptr[--gBattleResources->battleScriptsStack->size];
}

void BattleScriptExecute(const u8 *BS_ptr)
{
    gBattlescriptCurrInstr = BS_ptr;
    gBattleResources->battleCallbackStack->function[gBattleResources->battleCallbackStack->size++] = gBattleMainFunc;
    gBattleMainFunc = RunBattleScriptCommands_PopCallbacksStack;
    gCurrentActionFuncId = 0;
}

void BattleScriptPushCursorAndCallback(const u8 *BS_ptr)
{
    BattleScriptCall(BS_ptr);
    gBattleResources->battleCallbackStack->function[gBattleResources->battleCallbackStack->size++] = gBattleMainFunc;
    gBattleMainFunc = RunBattleScriptCommands;
}

bool32 IsGravityPreventingMove(enum Move move)
{
    if (!(gFieldStatuses & STATUS_FIELD_GRAVITY))
        return FALSE;

    return IsMoveGravityBanned(move);
}

bool32 IsHealBlockPreventingMove(enum BattlerId battler, enum Move move)
{
    if (!gBattleMons[battler].volatiles.healBlockTimer)
        return FALSE;

    return IsHealingMove(move);
}

bool32 IsBelchPreventingMove(enum BattlerId battler, enum Move move)
{
    if (GetMoveEffect(move) != EFFECT_BELCH)
        return FALSE;

    return (!GetBattlerPartyState(battler)->belchActive && GetConfig(B_BELCH_SELECTABLE) < GEN_CHAMPIONS);
}

static bool32 SetCantSelectScript(enum BattlerId battler, enum Move move, const u8 *script)
{
    gCurrentMove = move;
    gSelectionBattleScripts[battler] = script;
    return TRUE;
}

u32 TrySetCantSelectMoveBattleScript(enum BattlerId battler)
{
    u32 limitations = 0;
    u8 moveId = gBattleResources->bufferB[battler][2] & ~RET_GIMMICK;
    enum Move move = gBattleMons[battler].moves[moveId];
    enum HoldEffect holdEffect = GetBattlerHoldEffect(battler);
    u16 *choicedMove = &gBattleStruct->choicedMove[battler];
    enum BattleMoveEffects moveEffect = GetMoveEffect(move);

    if (GetConfig(B_ENCORE_TARGET) >= GEN_5 && gBattleMons[battler].volatiles.encoredMove != move && gBattleMons[battler].volatiles.encoredMove != MOVE_NONE)
    {
        gBattleScripting.battler = battler;
        limitations = SetCantSelectScript(battler, gBattleMons[battler].volatiles.encoredMove, BattleScript_EncoredMove);
    }

    if (move != MOVE_NONE && (gBattleMons[battler].volatiles.disabledMove == move
     || (gBattleStruct->hasNineTailLegendSeals && IsMoveNineTailLegendDisabled(battler, move))))
    {
        gBattleScripting.battler = battler;
        if (SetCantSelectScript(battler, move, BattleScript_SelectingDisabledMove))
            limitations++;
    }

    if (move == gLastMoves[battler] && move != MOVE_STRUGGLE && (gBattleMons[battler].volatiles.torment == TRUE))
    {
        CancelMultiTurnMoves(battler);
        {
            gSelectionBattleScripts[battler] = BattleScript_SelectingTormentedMove;
            limitations++;
        }
    }

    if (IsTauntPreventingMove(battler, GetBattlerAbility(battler), move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveTaunt))
            limitations++;
    }

    if (IsSpikyGripPreventingMove(battler, move, FALSE))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveSpikyGrip))
            limitations++;
    }

    if (gBattleMons[battler].volatiles.throatChopTimer > 0 && IsSoundMove(move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveThroatChop))
            limitations++;
    }

    if (GetImprisonedMovesCount(battler, move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingImprisonedMove))
            limitations++;
    }

    if (IsGravityPreventingMove(move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveGravity))
            limitations++;
    }

    if (IsHealBlockPreventingMove(battler, move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveHealBlock))
            limitations++;
    }

    if (IsBelchPreventingMove(battler, move))
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedBelch))
            limitations++;
    }

    if (moveEffect == EFFECT_STUFF_CHEEKS && GetItemPocket(gBattleMons[battler].item) != POCKET_BERRIES && GetConfig(B_STUFF_CHEEKS_SELECTABLE) < GEN_CHAMPIONS)
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedStuffCheeks))
            limitations++;
    }

    if (MoveCantBeUsedTwice(move) && move == gLastResultingMoves[battler])
    {
        PREPARE_MOVE_BUFFER(gBattleTextBuff1, move);
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedCurrentMove))
            limitations++;
    }

    if (moveEffect == EFFECT_FIRST_TURN_ONLY
     && !IsBattlersFirstTurn(battler)
     && GetConfig(B_FIRST_TURN_MOVE) >= GEN_CHAMPIONS)
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingCantUseMove))
            limitations++;
    }

    if (moveEffect == EFFECT_SPIT_UP
     && gBattleMons[battler].volatiles.stockpileCounter == 0
     && GetConfig(B_SPIT_UP_SELECTABLE) >= GEN_CHAMPIONS)
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingCantUseMove))
            limitations++;
    }

    if (moveEffect == EFFECT_FAIL_IF_NOT_ARG_TYPE && !IS_BATTLER_OF_TYPE(battler, GetMoveArgType(move)) && GetConfig(B_MOVES_THAT_REMOVE_TYPE) >= GEN_CHAMPIONS)
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingCantUseMove))
            limitations++;
    }

    if (moveEffect == EFFECT_LAST_RESORT && !CanUseLastResort(battler) && GetConfig(B_LAST_RESORT_SELECTABLE) >= GEN_CHAMPIONS)
    {
        if (SetCantSelectScript(battler, move, BattleScript_SelectingCantUseMove))
            limitations++;
    }

    gPotentialItemEffectBattler = battler;
    if (IsHoldEffectChoice(holdEffect) && IsMoveValid(*choicedMove) && *choicedMove != move)
    {
        move = *choicedMove;
        gLastUsedItem = gBattleMons[battler].item;
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveChoiceItem))
            limitations++;
    }
    else if (holdEffect == HOLD_EFFECT_ASSAULT_VEST && IsBattleMoveStatus(move) && moveEffect != EFFECT_ME_FIRST)
    {
        gLastUsedItem = gBattleMons[battler].item;
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveAssaultVest))
            limitations++;
    }
    if (HasAbilityChoiceLock(GetBattlerAbility(battler)) && IsMoveValid(*choicedMove) && *choicedMove != move)
    {
        move = *choicedMove;
        gLastUsedItem = gBattleMons[battler].item;
        if (SetCantSelectScript(battler, move, BattleScript_SelectingNotAllowedMoveGorillaTactics))
            limitations++;
    }

    if (gBattleMons[battler].pp[moveId] == 0)
    {
        {
            gSelectionBattleScripts[battler] = BattleScript_SelectingMoveWithNoPP;
            limitations++;
        }
    }

    if (moveEffect == EFFECT_PLACEHOLDER)
    {
        {
            gSelectionBattleScripts[battler] = BattleScript_SelectingNotAllowedPlaceholder;
            limitations++;
        }
    }

    return limitations;
}

u32 CheckMoveLimitations(enum BattlerId battler, u8 unusableMoves, u32 check)
{
    enum Move move;
    enum BattleMoveEffects moveEffect;
    enum HoldEffect holdEffect = GetBattlerHoldEffect(battler);
    enum Ability ability = GetBattlerAbility(battler);
    u16 *choicedMove = &gBattleStruct->choicedMove[battler];

    gPotentialItemEffectBattler = battler;

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        move = gBattleMons[battler].moves[i];
        moveEffect = GetMoveEffect(move);

        // No move
        if (check & MOVE_LIMITATION_ZEROMOVE && move == MOVE_NONE)
            unusableMoves |= 1u << i;
        // No PP
        else if (check & MOVE_LIMITATION_PP && gBattleMons[battler].pp[i] == 0)
            unusableMoves |= 1u << i;
        // Placeholder
        else if (check & MOVE_LIMITATION_PLACEHOLDER && moveEffect == EFFECT_PLACEHOLDER)
            unusableMoves |= 1u << i;
        // Disable
        else if (check & MOVE_LIMITATION_DISABLED && (move == gBattleMons[battler].volatiles.disabledMove
              || (gBattleStruct->hasNineTailLegendSeals && IsMoveNineTailLegendDisabled(battler, move))))
            unusableMoves |= 1u << i;
        // Torment
        else if (check & MOVE_LIMITATION_TORMENTED && move == gLastMoves[battler] && gBattleMons[battler].volatiles.torment == TRUE)
            unusableMoves |= 1u << i;
        // Taunt
        else if (check & MOVE_LIMITATION_TAUNT && IsTauntPreventingMove(battler, ability, move))
            unusableMoves |= 1u << i;
        else if (check & MOVE_LIMITATION_SPIKY_GRIP && IsSpikyGripPreventingMove(battler, move, FALSE))
            unusableMoves |= 1u << i;
        // Imprison
        else if (check & MOVE_LIMITATION_IMPRISON && GetImprisonedMovesCount(battler, move))
            unusableMoves |= 1u << i;
        // Encore
        else if (check & MOVE_LIMITATION_ENCORE && gBattleMons[battler].volatiles.encoreTimer && gBattleMons[battler].volatiles.encoredMove != move)
            unusableMoves |= 1u << i;
        // Choice Items
        else if (check & MOVE_LIMITATION_CHOICE_ITEM && IsHoldEffectChoice(holdEffect) && IsMoveValid(*choicedMove) && *choicedMove != move)
            unusableMoves |= 1u << i;
        // Assault Vest
        else if (check & MOVE_LIMITATION_ASSAULT_VEST && holdEffect == HOLD_EFFECT_ASSAULT_VEST && IsBattleMoveStatus(move) && moveEffect != EFFECT_ME_FIRST)
            unusableMoves |= 1u << i;
        // Gravity
        else if (check & MOVE_LIMITATION_GRAVITY && IsGravityPreventingMove(move))
            unusableMoves |= 1u << i;
        // Heal Block
        else if (check & MOVE_LIMITATION_HEAL_BLOCK && IsHealBlockPreventingMove(battler, move))
            unusableMoves |= 1u << i;
        // Belch
        else if (check & MOVE_LIMITATION_BELCH && IsBelchPreventingMove(battler, move))
            unusableMoves |= 1u << i;
        // Throat Chop
        else if (check & MOVE_LIMITATION_THROAT_CHOP && gBattleMons[battler].volatiles.throatChopTimer > 0 && IsSoundMove(move))
            unusableMoves |= 1u << i;
        // Stuff Cheeks
        else if (check & MOVE_LIMITATION_STUFF_CHEEKS && moveEffect == EFFECT_STUFF_CHEEKS && GetItemPocket(gBattleMons[battler].item) != POCKET_BERRIES && GetConfig(B_STUFF_CHEEKS_SELECTABLE) < GEN_CHAMPIONS)
            unusableMoves |= 1u << i;
        // Gorilla Tactics
        else if (check & MOVE_LIMITATION_CHOICE_ITEM && HasAbilityChoiceLock(ability) && IsMoveValid(*choicedMove) && *choicedMove != move)
            unusableMoves |= 1u << i;
        // Can't Use Twice flag
        else if (check & MOVE_LIMITATION_CANT_USE_TWICE && MoveCantBeUsedTwice(move) && move == gLastResultingMoves[battler])
            unusableMoves |= 1u << i;
        else if (check & MOVE_LIMITATION_UNUSABLE)
        {
            switch (moveEffect)
            {
                // Fake Out, First Impression
                case EFFECT_FIRST_TURN_ONLY:
                    if (!IsBattlersFirstTurn(battler) && GetConfig(B_FIRST_TURN_MOVE) >= GEN_CHAMPIONS)
                        unusableMoves |= 1u << i;
                    break;
                // Spit Up
                case EFFECT_SPIT_UP:
                    if (gBattleMons[battler].volatiles.stockpileCounter == 0 && GetConfig(B_SPIT_UP_SELECTABLE) >= GEN_CHAMPIONS)
                        unusableMoves |= 1u << i;
                    break;
                // Burn Up, Double Shock
                case EFFECT_FAIL_IF_NOT_ARG_TYPE:
                    if (!IS_BATTLER_OF_TYPE(battler, GetMoveArgType(move)) && GetConfig(B_MOVES_THAT_REMOVE_TYPE) >= GEN_CHAMPIONS)
                        unusableMoves |= 1u << i;
                    break;
                // Last Resort
                case EFFECT_LAST_RESORT:
                    if (!CanUseLastResort(battler) && GetConfig(B_LAST_RESORT_SELECTABLE) >= GEN_CHAMPIONS)
                        unusableMoves |= 1u << i;
                    break;
                default:
                    break;
            }
        }
    }
    return unusableMoves;
}

bool32 AreAllMovesUnusable(enum BattlerId battler)
{
    u32 unusable = CheckMoveLimitations(battler, 0, MOVE_LIMITATIONS_ALL);
    u32 allMovesMask = ((1 << MAX_MON_MOVES) - 1);

    if (unusable == allMovesMask) // All moves are unusable.
    {
        gProtectStructs[battler].noValidMoves = TRUE;
        gSelectionBattleScripts[battler] = BattleScript_NoMovesLeft;
    }
    else
    {
        gProtectStructs[battler].noValidMoves = FALSE;
    }

    return (unusable == allMovesMask);
}

u8 GetImprisonedMovesCount(enum BattlerId battler, enum Move move)
{
    s32 i;
    u8 imprisonedMoves = 0;
    u32 battlerSide = GetBattlerSide(battler);

    for (i = 0; i < gBattlersCount; i++)
    {
        if (battlerSide != GetBattlerSide(i) && gBattleMons[i].volatiles.imprison)
        {
            s32 j;
            for (j = 0; j < MAX_MON_MOVES; j++)
            {
                if (move == gBattleMons[i].moves[j])
                    break;
            }
            if (j < MAX_MON_MOVES)
                imprisonedMoves++;
        }
    }

    return imprisonedMoves;
}


// gBattlerAttacker is the battler that's trying to raise their stats and due to limitations of RandomUniformExcept, cannot be an argument
bool32 MoodyCantRaiseStat(u32 stat)
{
    return CompareStat(gBattlerAttacker, stat, MAX_STAT_STAGE, CMP_EQUAL, GetBattlerAbility(gBattlerAttacker));
}

u32 RollChemicalOddityBoosts(enum BattlerId battler, u8 *boosts)
{
    u32 total = 0;
    memset(boosts, 0, NUM_STATS * sizeof(*boosts));
    for (u32 roll = 0; roll < 6; roll++)
    {
        enum Stat available[NUM_STATS - 1];
        u32 count = 0;
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            if (gBattleMons[battler].statStages[stat] + boosts[stat] < MAX_STAT_STAGE)
                available[count++] = stat;
        if (!count)
            break;
        boosts[available[RandomUniform(RNG_CHEMICAL_ODDITY, 0, count - 1)]]++;
        total++;
    }
    return total;
}

// gBattlerAttacker is the battler that's trying to lower their stats and due to limitations of RandomUniformExcept, cannot be an argument
bool32 MoodyCantLowerStat(u32 stat)
{
    return stat == gSpecialStatuses[gBattlerAttacker].statStageQueue[0].stat
        || CompareStat(gBattlerAttacker, stat, MIN_STAT_STAGE, CMP_EQUAL, GetBattlerAbility(gBattlerAttacker));
}

void TryToRevertMimicryAndFlags(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        gBattleMons[battler].volatiles.terrainAbilityDone = FALSE;
        ResetParadoxTerrainStat(battler);
        if (IsAbilityAndRecord(battler, GetBattlerAbility(battler), ABILITY_MIMICRY))
            RESTORE_BATTLER_TYPE(battler);
    }
}

// Ingrain, Leech Seed, Strength Sap and Aqua Ring
s32 GetDrainedBigRootHp(enum BattlerId battler, s32 hp)
{
    if (GetBattlerHoldEffect(battler) == HOLD_EFFECT_BIG_ROOT)
        hp = (hp * 1300) / 1000;
    if (hp == 0)
        hp = 1;

    return hp;
}

// Should always be the last check. Otherwise the ability might be wrongly recorded.
bool32 IsAbilityAndRecord(enum BattlerId battler, enum Ability battlerAbility, enum Ability abilityToCheck)
{
    if (battlerAbility != abilityToCheck && !(abilityToCheck == ABILITY_MAGIC_GUARD && HasMagicGuardAbility(battlerAbility)))
        return FALSE;

    RecordAbilityBattle(battler, battlerAbility);
    return TRUE;
}

bool32 HandleFaintedMonActions(void)
{
    if (HasAnyBattleFlags(BATTLE_TYPE_SAFARI))
        return FALSE;

    do
    {
        switch (gBattleStruct->eventState.faintedAction)
        {
        case FAINTED_ACTIONS_NO_MONS_TO_SWITCH:
            gBattleStruct->eventState.faintedActionBattler = 0;
            gBattleStruct->eventState.faintedAction++;
            for (enum BattlerId i = 0; i < gBattlersCount; i++)
            {
                if (gAbsentBattlerFlags & (1u << i) && !HasNoMonsToSwitch(i, PARTY_SLOT_NONE, PARTY_SLOT_NONE))
                    gAbsentBattlerFlags &= ~(1u << i);
            }
            [[fallthrough]];
        case FAINTED_ACTIONS_GIVE_EXP:
            do
            {
                gBattlerFainted = gBattlerTarget = gBattleStruct->eventState.faintedActionBattler;
                if (gBattleMons[gBattlerFainted].hp == 0
                 && !(gBattleStruct->givenExpMons[GetBattlerTrainer(gBattlerFainted) & BIT_FLANK] & (1u << gBattlerPartyIndexes[gBattlerFainted]))
                 && !(gAbsentBattlerFlags & (1u << gBattlerFainted)))
                {
                    BattleScriptExecute(BattleScript_GiveExp);
                    gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_SET_ABSENT_FLAGS;
                    return TRUE;
                }
            } while (++gBattleStruct->eventState.faintedActionBattler != gBattlersCount);
            gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_WAIT_STATE;
            break;
        case FAINTED_ACTIONS_SET_ABSENT_FLAGS:
            OpponentSwitchInResetSentPokesToOpponentValue(gBattlerFainted);
            if (++gBattleStruct->eventState.faintedActionBattler == gBattlersCount)
                gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_WAIT_STATE;
            else
                gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_GIVE_EXP;
            // Don't switch mons until all Pokémon performed their actions or the battle's over.
            if (B_FAINT_SWITCH_IN >= GEN_4
                && gBattleOutcome == 0
                && !NoAliveMonsForEitherParty()
                && gCurrentTurnActionNumber != gBattlersCount)
            {
                gAbsentBattlerFlags |= 1u << gBattlerFainted;
                if (gBattleStruct->eventState.faintedAction != FAINTED_ACTIONS_GIVE_EXP)
                    return FALSE;
            }
            break;
        case FAINTED_ACTIONS_WAIT_STATE:
            // Don't switch mons until all Pokémon performed their actions or the battle's over.
            if (B_FAINT_SWITCH_IN >= GEN_4
                && gBattleOutcome == 0
                && !NoAliveMonsForEitherParty()
                && gCurrentTurnActionNumber != gBattlersCount)
            {
                return FALSE;
            }
            gBattleStruct->eventState.faintedActionBattler = 0;
            gBattleStruct->eventState.faintedAction++;
            [[fallthrough]];
        case FAINTED_ACTIONS_HANDLE_FAINTED_MON:
            do
            {
                gBattlerFainted = gBattlerTarget = gBattleStruct->eventState.faintedActionBattler;
                if (gBattleMons[gBattleStruct->eventState.faintedActionBattler].hp == 0
                 && !(gAbsentBattlerFlags & (1u << gBattleStruct->eventState.faintedActionBattler)))
                {
                    BattleScriptExecute(BattleScript_HandleFaintedMon);
                    gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_HANDLE_NEXT_BATTLER;
                    return TRUE;
                }
            } while (++gBattleStruct->eventState.faintedActionBattler != gBattlersCount);
            gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_MAX_CASE;
            break;
        case FAINTED_ACTIONS_HANDLE_NEXT_BATTLER:
            if (++gBattleStruct->eventState.faintedActionBattler == gBattlersCount)
                gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_MAX_CASE;
            else
                gBattleStruct->eventState.faintedAction = FAINTED_ACTIONS_HANDLE_FAINTED_MON;
            break;
        case FAINTED_ACTIONS_MAX_CASE:
            break;
        }
    } while (gBattleStruct->eventState.faintedAction != FAINTED_ACTIONS_MAX_CASE);
    return FALSE;
}

bool32 HasNoMonsToSwitch(enum BattlerId battler, enum PartySlot partyIdBattlerOn1, enum PartySlot partyIdBattlerOn2)
{
    enum PartySlot i;
    enum BattlerId playerId, flankId;
    s32 lastId = GetAILastPartyIndex(battler); // + 1
    struct Pokemon *party = GetBattlerParty(battler);

    if (!IsDoubleBattle())
        return FALSE;

    bool32 isPlayerSide = IsOnPlayerSide(battler);

    if (IsMultiVsOneOpponentBattle() && !isPlayerSide)
    {
        flankId = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        playerId = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);

        // Edge case: If both opposing Pokemon were knocked out on the same turn,
        // make sure opponent only sends out the final Pokemon once.
        if (battler == playerId
         && (gHitMarker & HITMARKER_FAINTED(flankId))
         && (gHitMarker & HITMARKER_FAINTED(playerId)))
        {
            u8 count = 0;
            for (i = 0; i < lastId; i++)
                if (IsMonValidAndAliveForBattle(&party[i]))
                    count++;

            if (count < 2)
                return TRUE;
        }

        if (partyIdBattlerOn1 == PARTY_SLOT_NONE)
            partyIdBattlerOn1 = gBattlerPartyIndexes[flankId];
        if (partyIdBattlerOn2 == PARTY_SLOT_NONE)
            partyIdBattlerOn2 = gBattlerPartyIndexes[playerId];

        for (i = 0; i < lastId; i++)
        {
            if (IsMonValidAndAliveForBattle(&party[i])
             && i != partyIdBattlerOn1 && i != partyIdBattlerOn2
             && i != gBattleStruct->monToSwitchIntoId[flankId] && i != playerId[gBattleStruct->monToSwitchIntoId])
                break;
        }
        return (i == lastId);
    }
    else if (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER))
    {
        if (!isPlayerSide && IsWildDoubleBattle())
        {
            flankId = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            playerId = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);

            if (partyIdBattlerOn1 == PARTY_SLOT_NONE)
                partyIdBattlerOn1 = gBattlerPartyIndexes[flankId];
            if (partyIdBattlerOn2 == PARTY_SLOT_NONE)
                partyIdBattlerOn2 = gBattlerPartyIndexes[playerId];

            for (i = 0; i < lastId; i++)
            {
                if (IsMonValidAndAliveForBattle(&party[i])
                 && i != partyIdBattlerOn1 && i != partyIdBattlerOn2
                 && i != gBattleStruct->monToSwitchIntoId[flankId] && i != playerId[gBattleStruct->monToSwitchIntoId])
                    break;
            }
            return (i == lastId);
        }
        else
        {
            for (i = 0; i < lastId; i++)
            {
                if (IsMonValidAndAliveForBattle(&party[i]))
                    break;
            }
            return (i == lastId);
        }
    }
    else if (HasAnyBattleFlags(BATTLE_TYPE_MULTI))
    {
        for (i = 0; i < lastId; i++)
        {
            if (IsMonValidAndAliveForBattle(&party[i]))
                break;
        }
        return (i == lastId);
    }
    else if (HasAnyBattleFlags(BATTLE_TYPE_TWO_OPPONENTS) && !isPlayerSide)
    {
        for (i = 0; i < lastId; i++)
        {
            if (IsMonValidAndAliveForBattle(&party[i]))
                break;
        }
        return (i == lastId);
    }
    else
    {
        if (!isPlayerSide)
        {
            flankId = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            playerId = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
        }
        else
        {
            flankId = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
            playerId = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
        }

        if (partyIdBattlerOn1 == PARTY_SLOT_NONE)
            partyIdBattlerOn1 = gBattlerPartyIndexes[flankId];
        if (partyIdBattlerOn2 == PARTY_SLOT_NONE)
            partyIdBattlerOn2 = gBattlerPartyIndexes[playerId];

        for (i = 0; i < lastId; i++)
        {
            if (IsMonValidAndAliveForBattle(&party[i])
             && i != partyIdBattlerOn1 && i != partyIdBattlerOn2
             && i != gBattleStruct->monToSwitchIntoId[flankId] && i != playerId[gBattleStruct->monToSwitchIntoId])
                break;
        }
        return (i == lastId);
    }
}

bool32 TryChangeWeatherWithAbility(enum BattlerId battler, u32 battleWeather, enum Ability ability)
{
    switch (TryChangeBattleWeather(battler, battleWeather, ability))
    {
    case WEATHER_FAILURE_SAME_WEATHER:
        if (ability == ABILITY_ORICHALCUM_PULSE)
        {
            BattleScriptCall(BattleScript_OrichalcumPulseActivatesInSun);
            return TRUE;
        }
        return FALSE;
    case WEATHER_FAILURE_OVERWORLD:
        BattleScriptCall(BattleScript_BlockedByOverworldWeather);
        return TRUE;
    case WEATHER_FAILURE_PRIMAL:
        BattleScriptCall(BattleScript_BlockedByPrimalWeather);
        return TRUE;
    case WEATHER_FAILURE_SKY_ADJUDICATOR:
        return FALSE;
    case WEATHER_FAILURE_SUCCESS:
        if (ability == ABILITY_ORICHALCUM_PULSE)
            BattleScriptCall(BattleScript_OrichalcumPulseActivates);
        else
            BattleScriptCall(BattleScript_WeatherAbilityActivates);
        return TRUE;
    }
    return FALSE;
}

enum BattleWeather GetMoveSummonedWeather(enum Ability ability, enum Type moveType)
{
    if (ability == ABILITY_40_DAY_STORM && moveType == TYPE_FLYING)
        return BATTLE_WEATHER_RAIN;
    if (ability == ABILITY_PHOTOSYNTHETIC && moveType == TYPE_GRASS)
        return BATTLE_WEATHER_SUN;
    if (ability == ABILITY_FROSTED_FUR && moveType == TYPE_ICE)
        return BATTLE_WEATHER_SNOW;
    return BATTLE_WEATHER_NONE;
}

bool32 CanSpicedDreamsSleep(enum BattlerId battler)
{
    // This is self-inflicted sleep and does not occupy Sleep Clause.
    bool32 savedClause = gBattleStruct->sleepClauseNotBlocked;
    gBattleStruct->sleepClauseNotBlocked = TRUE;
    bool32 result = CanSetNonVolatileStatus(battler, battler, ABILITY_SPICED_DREAMS, ABILITY_SPICED_DREAMS, MOVE_EFFECT_SLEEP, CHECK_TRIGGER);
    gBattleStruct->sleepClauseNotBlocked = savedClause;
    return result;
}

bool32 IsSpicedDreamsBoosted(enum BattlerId battler, bool32 aiCalc)
{
    // Damage forecasts precede the sleep tick; a one-tick sleeper wakes first.
    return (gBattleMons[battler].status1 & STATUS1_SLEEP) > (aiCalc ? 1 : 0);
}

u32 GetSeaHeraldBattler(enum BattlerId battler, enum Type type, const enum Ability *abilities)
{
    if (type != TYPE_WATER)
        return MAX_BATTLERS_COUNT;
    enum Ability ability = abilities ? abilities[battler] : GetBattlerAbility(battler);
    if (ability == ABILITY_SEA_HERALD && IsBattlerAlive(battler))
        return battler;
    enum BattlerId partner = GetPartnerBattler(battler);
    if (IsDoubleBattle() && IsBattlerAlive(partner)
     && (abilities ? abilities[partner] : GetBattlerAbility(partner)) == ABILITY_SEA_HERALD)
        return partner;
    return MAX_BATTLERS_COUNT;
}

u32 GetVoodooStrengthStats(enum BattlerId battler, enum Ability ability, enum Stat *stats)
{
    u32 count = 0;
    for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
        if (CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
            stats[count++] = stat;
    return count;
}

bool32 TryVoodooStrength(enum BattlerId battler)
{
    enum Stat stats[NUM_BATTLE_STATS];
    enum BattlerId partner = GetPartnerBattler(battler);
    if (!GetVoodooStrengthStats(battler, GetBattlerAbility(battler), stats)
     && !(IsDoubleBattle() && IsBattlerAlive(partner) && GetVoodooStrengthStats(partner, GetBattlerAbility(partner), stats)))
        return FALSE;
    gBattleScripting.battler = gBattlerAbility = battler;
    BattleScriptCall(BattleScript_VoodooStrengthActivates);
    return TRUE;
}

u32 GetFickleForecastsWeathers(u32 weather, enum BattleWeather *choices)
{
    static const enum BattleWeather weathers[] = { BATTLE_WEATHER_SNOW, BATTLE_WEATHER_RAIN, BATTLE_WEATHER_SUN };
    u32 count = 0;
    for (u32 i = 0; i < ARRAY_COUNT(weathers); i++)
    {
        u32 flag = weathers[i] == BATTLE_WEATHER_RAIN ? B_WEATHER_RAIN
                 : weathers[i] == BATTLE_WEATHER_SUN ? B_WEATHER_SUN : B_WEATHER_SNOW;
        if (!(weather & flag))
            choices[count++] = weathers[i];
    }
    return count;
}

static bool32 TryFickleForecastsWeather(enum BattlerId battler)
{
    enum BattleWeather choices[3];
    u32 count = GetFickleForecastsWeathers(gBattleWeather, choices);
    gBattleScripting.battler = gBattlerAbility = battler;
    return TryChangeWeatherWithAbility(battler, choices[RandomUniform(RNG_FICKLE_FORECASTS, 0, count - 1)], ABILITY_FICKLE_FORECASTS);
}

enum WeatherFailure TryChangeBattleWeather(enum BattlerId battler, u32 battleWeatherId, enum Ability ability)
{
    if (IsSkyAdjudicatorActive())
        return WEATHER_FAILURE_SKY_ADJUDICATOR;
    // Permanent-rain abilities also upgrade an existing temporary rain.
    if ((gBattleWeather & gBattleWeatherInfo[battleWeatherId].flag)
     && !((ability == ABILITY_DROPS_OF_GOD || ability == ABILITY_40_DAY_STORM) && gBattleStruct->weatherDuration != 0)
     && !((ability == ABILITY_TORRENTIAL_TIDE || ability == ABILITY_DESSICATION) && !gBattleStruct->persistentPrimalWeather))
        return WEATHER_FAILURE_SAME_WEATHER;

    if (gBattleStruct->overworldWeatherPresent)
        return WEATHER_FAILURE_OVERWORLD;

    if (gBattleWeather & B_WEATHER_PRIMAL_ANY
          && ability != ABILITY_TORRENTIAL_TIDE && ability != ABILITY_DESSICATION
          && ability != ABILITY_DESOLATE_LAND
          && ability != ABILITY_PRIMORDIAL_SEA
          && ability != ABILITY_DELTA_STREAM)
    {
        return WEATHER_FAILURE_PRIMAL;
    }

    if (ability == ABILITY_DROPS_OF_GOD || ability == ABILITY_40_DAY_STORM || (GetConfig(B_ABILITY_WEATHER) < GEN_6 && ability != ABILITY_NONE
        && ability != ABILITY_PHOTOSYNTHETIC && ability != ABILITY_FROSTED_FUR))
    {
        gBattleWeather = gBattleWeatherInfo[battleWeatherId].flag;
        gBattleStruct->weatherDuration = 0;
        gBattleStruct->weatherDurationTotal = 0;
    }
    else
    {
        u32 rock = gBattleWeatherInfo[battleWeatherId].rock;
        gBattleWeather = gBattleWeatherInfo[battleWeatherId].flag;

        if (gBattleWeather & B_WEATHER_PRIMAL_ANY)
            gBattleStruct->weatherDuration = 0;
        else if (rock != 0 && GetBattlerHoldEffect(battler) == rock)
            gBattleStruct->weatherDuration = 8;
        else
            gBattleStruct->weatherDuration = 5;
        gBattleStruct->weatherDuration = GetBattleEffectDuration(battler, gBattleStruct->weatherDuration);
        gBattleStruct->weatherDurationTotal = gBattleStruct->weatherDuration;
    }
    gBattleStruct->persistentPrimalWeather = ability == ABILITY_TORRENTIAL_TIDE || ability == ABILITY_DESSICATION;
    gBattleStruct->weatherSide = GetBattlerSide(battler);

    if (ability != ABILITY_NONE) // Weather started by Ability
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleWeatherInfo[battleWeatherId].abilityStartMessage;
        gBattleScripting.animArg1 = gBattleWeatherInfo[battleWeatherId].animation;
    }
    else // Weather started by Move
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleWeatherInfo[battleWeatherId].moveStartMessage;
    }

    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        gBattleMons[i].volatiles.weatherAbilityDone = FALSE;
        ResetParadoxWeatherStat(i);
    }

    return WEATHER_FAILURE_SUCCESS;
}

bool32 TryChangeBattleTerrain(enum BattlerId battler, enum BattleTerrain terrain)
{
    if (IsSkyAdjudicatorActive())
        return FALSE;
    if (terrain == B_TERRAIN_NONE || terrain == gFieldTimers.terrain)
        return FALSE;

    if (gBattleStruct->isSkyBattle)
        return FALSE;

    if (gFieldTimers.terrain != terrain)
    {
        gFieldTimers.terrain = terrain;
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleTerrainInfo[terrain].startMessage;

        for (enum BattlerId i = 0; i < gBattlersCount; i++)
        {
            gBattleMons[i].volatiles.terrainAbilityDone = FALSE;
            ResetParadoxTerrainStat(i);
        }
        if (GetBattlerHoldEffect(battler) == HOLD_EFFECT_TERRAIN_EXTENDER)
            gFieldTimers.terrainTimer = 8;
        else
            gFieldTimers.terrainTimer = 5;
        gFieldTimers.terrainTimer = GetBattleEffectDuration(battler, gFieldTimers.terrainTimer);
        gFieldTimers.terrainTimerTotal = gFieldTimers.terrainTimer;
        gFieldTimers.terrainSide = GetBattlerSide(battler);
        gBattleScripting.battler = battler;
        return TRUE;
    }

    return FALSE;
}

static void ForewarnChooseMove(enum BattlerId battler)
{
    struct Forewarn {
        enum BattlerId battler;
        u8 power;
        enum Move moveId;
    };
    u32 i, j, bestId, count;
    struct Forewarn *data = Alloc(sizeof(struct Forewarn) * MAX_BATTLERS_COUNT * MAX_MON_MOVES);

    // Put all moves
    for (count = 0, i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        if (IsBattlerAlive(i) && !IsBattlerAlly(i, battler))
        {
            for (j = 0; j < MAX_MON_MOVES; j++)
            {
                if (gBattleMons[i].moves[j] == MOVE_NONE)
                    continue;
                data[count].moveId = gBattleMons[i].moves[j];
                data[count].battler = i;
                switch (GetMoveEffect(data[count].moveId))
                {
                case EFFECT_OHKO:
                    data[count].power = 150;
                    break;
                case EFFECT_REFLECT_DAMAGE:
                    data[count].power = 120;
                    break;
                default:
                {
                    u32 movePower = GetMovePower(data[count].moveId);
                    if (movePower == 1)
                        data[count].power = 80;
                    else
                        data[count].power = movePower;
                    break;
                }
                }
                count++;
            }
        }
    }

    if (count == 0)
    {
        Free(data);
        return;
    }

    u32 tieCount = 1;
    u8 bestPower = data[0].power;

    bestId = 0;
    for (i = 1; i < count; i++)
    {
        if (data[i].power > bestPower)
        {
            bestPower = data[i].power;
            bestId = i;
            tieCount = 1;
        }
        else if (data[i].power == bestPower)
        {
            tieCount++;
        }
    }

    if (tieCount > 1)
    {
        u32 tieIndex = RandomUniform(RNG_FOREWARN, 0, tieCount - 1);
        for (i = 0, bestId = 0; i < count; i++)
        {
            if (data[i].power != bestPower)
                continue;
            if (tieIndex-- == 0)
            {
                bestId = i;
                break;
            }
        }
    }

    gEffectBattler = data[bestId].battler;
    PREPARE_MOVE_BUFFER(gBattleTextBuff1, data[bestId].moveId)
    RecordKnownMove(data[bestId].battler, data[bestId].moveId);

    Free(data);
}

bool32 ChangeTypeBasedOnTerrain(enum BattlerId battler)
{
    if (gFieldTimers.terrain == B_TERRAIN_NONE)
        return FALSE;

    enum Type battlerType = gBattleTerrainInfo[gFieldTimers.terrain].type;

    SET_BATTLER_TYPE(battler, battlerType);
    PREPARE_TYPE_BUFFER(gBattleTextBuff1, battlerType);
    return TRUE;
}

// Supreme Overlord adds a x0.1 damage boost for each fainted ally.
u32 CountHighlanderFaintedAllies(enum BattlerId battler)
{
    struct Pokemon *party = GetBattlerParty(battler);
    u32 fainted = 0;
    for (u32 slot = 0; slot < PARTY_SIZE; slot++)
        if (IsMonValidForBattle(&party[slot]) && GetMonData(&party[slot], MON_DATA_HP) == 0)
            fainted++;
    return fainted;
}

static inline uq4_12_t GetSupremeOverlordModifier(enum BattlerId battler)
{
    return UQ_4_12(1.0) + (PercentToUQ4_12(gBattleMons[battler].volatiles.supremeOverlordCounter * 10));
}

static u32 CountBoneCollectorFaintedMons(void)
{
    u32 checkedParties = 0;
    u32 fainted = 0;
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        enum BattleTrainer trainer = GetBattlerTrainer(battler);
        if (checkedParties & (1u << trainer))
            continue;

        checkedParties |= 1u << trainer;
        struct Pokemon *party = GetTrainerParty(trainer);
        u32 partyLimit = GetAILastPartyIndex(battler);
        for (u32 slot = 0; slot < partyLimit; slot++)
        {
            struct Pokemon *mon = &party[slot];
            if (IsMonValidForBattle(mon) && GetMonData(mon, MON_DATA_HP) == 0)
            {
                if (++fainted == 10)
                    return fainted;
            }
        }
    }
    return fainted;
}

bool32 HadMoreThanHalfHpNowDoesnt(enum BattlerId battler)
{
    // Had more than half of hp before, now has less
    return gBattleStruct->battlerState[battler].wasAboveHalfHp
        && gBattleMons[battler].hp <= gBattleMons[battler].maxHP / 2;
}

u32 NumFaintedBattlersByAttacker(enum BattlerId battlerAtk)
{
    u32 numMonsFainted = 0;

    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (battler == battlerAtk)
            continue;

        if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES) && !IsBattlerAlive(battler))
            numMonsFainted++;
    }

    return numMonsFainted;
}

bool32 CanShellBurstBlockMove(struct DamageContext *ctx)
{
    return ctx->abilities[ctx->battlerDef] == ABILITY_SHELL_BURST
        && !IsScorchingBlastFireMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
        && !IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
        && !gBattleStruct->battlerState[ctx->battlerDef].shellBurstUsed
        && !ctx->isSelfInflicted && ctx->battlerAtk != ctx->battlerDef
        && IsBattlerAlive(ctx->battlerDef) && IsBattleMovePhysical(ctx->move)
        && !IsSubstituteProtected(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->move);
}

u32 GetAquaticFormDamageFactor(struct DamageContext *ctx)
{
    if (ctx->abilities[ctx->battlerDef] != ABILITY_AQUATIC_FORM || !(ctx->weather & B_WEATHER_RAIN)
     || ctx->isSelfInflicted || ctx->battlerAtk == ctx->battlerDef || IsBattleMoveStatus(ctx->move))
        return 1;
    if (IsBattleMoveSpecial(ctx->move))
        return 2;
    return IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
        || IsScorchingBlastFireMove(ctx->abilities[ctx->battlerAtk], ctx->moveType);
}

static bool32 PredictiveMindDodges(struct DamageContext *ctx, s32 movePriority)
{
    enum MoveTarget target = GetMoveTarget(ctx->move);
    if (ctx->battlerAtk == ctx->battlerDef || target == TARGET_FIELD || target == TARGET_OPPONENTS_FIELD)
        return FALSE;
    if (movePriority > 0)
        return TRUE;
    u32 accuracy = GetMoveAccuracy(ctx->move);
    if (accuracy == 0 || accuracy >= 100)
        return FALSE;

    struct BattleCalcValues cv = { .battlerAtk = ctx->battlerAtk, .battlerDef = ctx->battlerDef, .move = ctx->move };
    memcpy(cv.abilities, ctx->abilities, sizeof(cv.abilities));
    memcpy(cv.holdEffects, ctx->holdEffects, sizeof(cv.holdEffects));
    return !CanMoveSkipAccuracyCalc(&cv, ctx->weather, CHECK_TRIGGER);
}

bool32 CanMoveBeBlockedByTarget(struct DamageContext *ctx, s32 movePriority)
{
    enum Ability ability = ctx->abilities[ctx->battlerDef];
    bool32 mentalMaster = ability == ABILITY_MENTAL_MASTER && movePriority > 0
        && !IsScorchingBlastFireMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
        && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
        && GetMoveTarget(ctx->move) != TARGET_FIELD && GetMoveTarget(ctx->move) != TARGET_OPPONENTS_FIELD;
    if (mentalMaster
     || (ability == ABILITY_GAZE_BEYOND && ctx->battlerAtk != ctx->battlerDef
      && GetMoveTarget(ctx->move) != TARGET_FIELD && GetMoveTarget(ctx->move) != TARGET_OPPONENTS_FIELD
      && GetMoveAccuracy(ctx->move) != 0 && GetMoveAccuracy(ctx->move) < 100)
     || (ability == ABILITY_PREDICTIVE_MIND && PredictiveMindDodges(ctx, movePriority))
     || (ability == ABILITY_AQUATIC_FORM && GetAquaticFormDamageFactor(ctx) == 0))
    {
        if (ctx->runScript)
        {
            gBattleScripting.battler = gBattlerAbility = ctx->battlerDef;
            gLastUsedAbility = ability;
            RecordAbilityBattle(ctx->battlerDef, ability);
            BattleScriptCall(BattleScript_AbilityProtectedTarget);
        }
        return TRUE;
    }
    return CanAbilityAbsorbMove(ctx)
        || CanTargetBlockPranksterMove(ctx, movePriority)
        || IsPowderMoveBlocked(ctx);
}

bool32 CanPsychicTerrainProtectTarget(struct DamageContext *ctx, s32 movePriority)
{
    if (movePriority <= 0
     || !IsPsychicTerrainAffected(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef], ctx->terrain)
     || IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
     || GetMoveTarget(ctx->move) == TARGET_ALL_BATTLERS
     || GetMoveTarget(ctx->move) == TARGET_OPPONENTS_FIELD)
        return FALSE;

    if (ctx->runScript)
        BattleScriptCall(BattleScript_MoveUsedPsychicTerrainPrevents);

    return TRUE;
}

bool32 CanTargetBlockPranksterMove(struct DamageContext *ctx, s32 movePriority)
{
    if (movePriority <= 0
     || !IsBattleMoveStatus(ctx->move)
     || !BlocksPrankster(ctx->move, ctx->battlerAtk, ctx->battlerDef, TRUE)
     || (IsBattleMoveStatus(ctx->move) && (ctx->abilities[ctx->battlerDef] == ABILITY_MAGIC_BOUNCE || gProtectStructs[ctx->battlerDef].bounceMove)))
        return FALSE;

    if (ctx->runScript)
        BattleScriptCall(BattleScript_DoesntAffectScripting);

    return TRUE;
}

bool32 IsPowderMoveBlocked(struct DamageContext *ctx)
{
    if (!IsPowderMove(ctx->move)
     || ctx->battlerAtk == ctx->battlerDef
     || IsAffectedByPowderMove(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]))
        return FALSE;

    if (ctx->runScript)
    {
        gLastUsedAbility = ctx->abilities[ctx->battlerDef];
        gBattlerAbility = ctx->battlerDef;
        BattleScriptCall(BattleScript_PowderMoveNoEffect);
    }

    return TRUE;
}

bool32 CanAbilityAbsorbMove(struct DamageContext *ctx)
{
    if (ctx->move == MOVE_HIDDEN_POWER)
        ResolveHiddenPowerType(ctx);
    if (IsScorchingBlastFireMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
     || IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType))
        return FALSE;
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_TECHNICOLOR)
        ResolveTechnicolorMoveType(ctx);
    const u8 *battleScript = NULL;

    switch (ctx->abilities[ctx->battlerDef])
    {
    case ABILITY_RIGID_FRAME:
        if (!IsBattleMoveStatus(ctx->move) && CalcTypeEffectivenessMultiplier(ctx) <= UQ_4_12(1.0))
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_TRUE_ANCIENT:
        if (ctx->moveType == TYPE_FAIRY)
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_ANCIENT_EFFIGY:
        if (ctx->battlerAtk != ctx->battlerDef && (ctx->moveType == TYPE_DARK || ctx->moveType == TYPE_GHOST))
        {
            if (ctx->runScript)
            {
                gBattleStruct->abilityEffectSource = ctx->battlerDef;
                gBattleStruct->abilityEffectCursor = 0;
            }
            battleScript = BattleScript_AncientEffigy;
        }
        break;
    case ABILITY_MOUNTAIN_TITAN:
        if (ctx->moveType == TYPE_FIGHTING && ctx->battlerAtk != ctx->battlerDef)
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_INNER_FURNACE:
        if (ctx->moveType == TYPE_WATER && ctx->battlerAtk != ctx->battlerDef)
        {
            enum BattleSide side = GetBattlerSide(ctx->battlerDef);
            battleScript = BattleScript_AbilityProtectedTarget;
            if (!(gSideStatuses[side] & SIDE_STATUS_MIST))
            {
                if (ctx->runScript)
                {
                    gSideStatuses[side] |= SIDE_STATUS_MIST;
                    gSideTimers[side].mistTimer = 5;
                    gEffectBattler = ctx->battlerDef;
                }
                battleScript = BattleScript_InnerFurnaceMist;
            }
        }
        break;
    case ABILITY_UMBRAL_THIRST:
        if (ctx->moveType == TYPE_FAIRY && ctx->battlerAtk != ctx->battlerDef)
        {
            battleScript = gBattleMons[ctx->battlerDef].volatiles.umbralThirst
                ? BattleScript_AbilityProtectedTarget : BattleScript_UmbralThirstEmpowered;
            if (ctx->runScript)
                gBattleMons[ctx->battlerDef].volatiles.umbralThirst = TRUE;
        }
        break;
    case ABILITY_ALGAE_ADDICTION:
        if (ctx->moveType == TYPE_GRASS && ctx->battlerAtk != ctx->battlerDef)
            battleScript = BattleScript_AlgaeAddiction;
        break;
    case ABILITY_VOLT_ABSORB:
        if (ctx->moveType == TYPE_ELECTRIC)
            battleScript = AbsorbedByDrainHpAbility(ctx->battlerDef);
        break;
    case ABILITY_ACTUALLY_A_TREE:
    case ABILITY_WATER_ABSORB:
    case ABILITY_DRY_SKIN:
        if (ctx->moveType == TYPE_WATER)
            battleScript = AbsorbedByDrainHpAbility(ctx->battlerDef);
        break;
    case ABILITY_MAGMA_18000F:
    case ABILITY_EARTH_EATER:
    case ABILITY_BLAZING_CALDERA:
    case ABILITY_EARTHEN_MOTHER:
        if (ctx->moveType == TYPE_GROUND)
            battleScript = AbsorbedByDrainHpAbility(ctx->battlerDef);
        break;
    case ABILITY_MUD_WALLOWING:
        if (ctx->moveType == TYPE_WATER || ctx->moveType == TYPE_GROUND)
            battleScript = AbsorbedByDrainHpAbility(ctx->battlerDef);
        break;
    case ABILITY_NO_THOUGHTS:
        if (ctx->moveType == TYPE_PSYCHIC)
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_GEM_GREMLIN:
    case ABILITY_HYPERBUOYANT:
        if (ctx->battlerAtk != ctx->battlerDef
         && ctx->moveType == (ctx->abilities[ctx->battlerDef] == ABILITY_GEM_GREMLIN ? TYPE_ROCK : TYPE_WATER))
        {
            battleScript = BattleScript_AbilityProtectedTarget;
            for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            {
                if (CompareStat(ctx->battlerDef, stat, MAX_STAT_STAGE, CMP_LESS_THAN, ctx->abilities[ctx->battlerDef]))
                {
                    if (ctx->runScript)
                        SetStatChange(ctx->battlerDef, stat, 1);
                    battleScript = BattleScript_AbilityStatChange;
                }
            }
            if (ctx->runScript)
                gEffectBattler = ctx->battlerDef;
        }
        break;
    case ABILITY_TOTAL_ZEN:
        if (ctx->moveType == TYPE_PSYCHIC)
        {
            bool32 raiseAttack = CompareStat(ctx->battlerDef, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_TOTAL_ZEN);
            bool32 raiseDefense = CompareStat(ctx->battlerDef, STAT_SPDEF, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_TOTAL_ZEN);
            battleScript = BattleScript_AbilityProtectedTarget;
            if (raiseAttack || raiseDefense)
            {
                if (ctx->runScript)
                {
                    gEffectBattler = ctx->battlerDef;
                    if (raiseAttack)
                        SetStatChange(ctx->battlerDef, STAT_SPATK, 1);
                    if (raiseDefense)
                        SetStatChange(ctx->battlerDef, STAT_SPDEF, 1);
                }
                // Ability boosts are self-applied, including behind Substitute.
                battleScript = BattleScript_AbilityStatChange;
            }
        }
        break;
    case ABILITY_WATER_COMPACTION:
        if (ctx->moveType == TYPE_WATER)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_DEF, 2);
        break;
    case ABILITY_STEAM_ENGINE:
        if (ctx->moveType == TYPE_FIRE || ctx->moveType == TYPE_WATER)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_SPEED, 6);
        break;
    case ABILITY_MOTOR_DRIVE:
        if (ctx->moveType == TYPE_ELECTRIC)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_SPEED, 1);
        break;
    case ABILITY_LIGHTNING_ROD:
        if (GetConfig(B_REDIRECT_ABILITY_IMMUNITY) >= GEN_5 && ctx->moveType == TYPE_ELECTRIC)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_SPATK, 1);
        break;
    case ABILITY_STORM_DRAIN:
    case ABILITY_SEA_GUARDIAN:
        if (GetConfig(B_REDIRECT_ABILITY_IMMUNITY) >= GEN_5 && ctx->moveType == TYPE_WATER)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_SPATK, 1);
        break;
    case ABILITY_SAP_SIPPER:
        if (ctx->moveType == TYPE_GRASS)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_ATK, 1);
        break;
    case ABILITY_WELL_BAKED_BODY:
        if (ctx->moveType == TYPE_FIRE)
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_DEF, 2);
        break;
    case ABILITY_WIND_RIDER:
        if (IsWindMove(ctx->move))
            battleScript = AbsorbedByStatIncreaseAbility(ctx, STAT_ATK, 1);
        break;
    case ABILITY_EMBLAZENED:
        if (ctx->moveType == TYPE_FIRE)
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_CLAWS_ABLAZE:
    case ABILITY_FLASH_FIRE:
        if (ctx->moveType == TYPE_FIRE && (B_FLASH_FIRE_FROZEN >= GEN_5 || !(gBattleMons[ctx->battlerDef].status1 & STATUS1_FREEZE)))
            battleScript = AbsorbedByFlashFire(ctx);
        break;
    case ABILITY_SOUNDPROOF:
        if (IsSoundMove(ctx->move))
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_BULLETPROOF:
        if (IsBallisticMove(ctx->move))
            battleScript = BattleScript_AbilityProtectedTarget;
        break;
    case ABILITY_FORTIFICATION:
        if (ctx->battlerAtk != ctx->battlerDef && IsBattleMoveStatus(ctx->move))
        {
            enum MoveTarget target = GetBattlerMoveTargetType(ctx->battlerAtk, ctx->move);
            if (target != TARGET_FIELD && target != TARGET_OPPONENTS_FIELD)
                battleScript = BattleScript_AbilityProtectedTarget;
        }
        break;
    case ABILITY_GOOD_AS_GOLD:
        if (IsBattleMoveStatus(ctx->move))
        {
            enum MoveTarget target = GetBattlerMoveTargetType(ctx->battlerAtk, ctx->move);
            if (target != TARGET_OPPONENTS_FIELD && target != TARGET_ALL_BATTLERS)
                battleScript = BattleScript_AbilityProtectedTarget;
        }
        break;
    default:
        break;
    }

    if (battleScript == NULL)
        return FALSE;

    if (ctx->runScript)
    {
        gLastUsedAbility = ctx->abilities[ctx->battlerDef];
        gBattleScripting.battler = gBattlerAbility = ctx->battlerDef;
        BattleScriptCall(battleScript);
    }

    return TRUE;
}

const u8 *AbsorbedByDrainHpAbility(enum BattlerId battlerDef)
{
    if (IsBattlerAtMaxHp(battlerDef) || (GetConfig(B_HEAL_BLOCKING) >= GEN_5 && gBattleMons[battlerDef].volatiles.healBlockTimer))
    {
        return BattleScript_AbilityProtectedTarget;
    }
    else
    {
        SetHealAmount(battlerDef, GetBattlerMaxHP(battlerDef) / 4);
        return BattleScript_MoveHPDrain;
    }
}

const u8 *AbsorbedByStatIncreaseAbility(struct DamageContext *ctx, enum Stat statId, u32 statAmount)
{
    if (!CompareStat(ctx->battlerDef, statId, MAX_STAT_STAGE, CMP_LESS_THAN, ctx->abilities[ctx->battlerDef]))
    {
        return BattleScript_AbilityProtectedTarget;
    }
    else
    {
        if (ctx->runScript)
            SetStatChange(ctx->battlerDef, statId, statAmount);
        return BattleScript_MoveStatDrain;
    }
}

const u8 *AbsorbedByFlashFire(struct DamageContext *ctx)
{
    if (!gBattleMons[ctx->battlerDef].volatiles.flashFireBoosted)
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_FLASH_FIRE_BOOST;
        if (ctx->runScript)
            gBattleMons[ctx->battlerDef].volatiles.flashFireBoosted = TRUE;
        return BattleScript_FlashFireBoost;
    }
    else
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_FLASH_FIRE_NO_BOOST;
        return BattleScript_FlashFireBoost;
    }
}

static u32 GetFirstBattlerOnSide(enum BattleSide side)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (GetBattlerSide(battler) == side && !IsBattlerAlive(battler))
            return battler;
    }

    return GetBattlerAtPosition(side == B_SIDE_PLAYER ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
}

static inline bool32 SetStartingFieldTerrain(enum BattleTerrain terrain, u8 *timer, u16 time)
{
    if (gFieldTimers.terrain != terrain)
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = gBattleTerrainInfo[terrain].startMessage;
        gFieldTimers.terrain = terrain;
        gBattleScripting.animArg1 = 0;
        *timer = time;

        BattleScriptPushCursorAndCallback(BattleScript_OverworldTerrain);

        return TRUE;
    }

    return FALSE;
}

static inline bool32 SetStartingFieldStatus(u32 flag, u32 message, u32 anim, u8 *timer, u16 time)
{
    if (!(gFieldStatuses & flag))
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = message;
        gFieldStatuses |= flag;
        gBattleScripting.animArg1 = anim;
        *timer = time;

        BattleScriptPushCursorAndCallback(BattleScript_OverworldStatusStarts);

        return TRUE;
    }

    return FALSE;
}

static inline bool32 SetStartingSideStatus(u32 flag, enum BattleSide side, u32 message, u32 anim, u16 *timer, u16 time)
{
    if (!(gSideStatuses[side] & flag))
    {
        gEffectBattler = gBattlerAttacker = gBattlerTarget = (enum BattlerId)side;
        gBattleCommunication[MULTISTRING_CHOOSER] = message;
        gSideStatuses[side] |= flag;
        gBattleScripting.animArg1 = anim;
        *timer = time;
        BattleScriptPushCursorAndCallback(BattleScript_OverworldStatusStarts);

        return TRUE;
    }

    return FALSE;
}

static bool32 SetStartingHazardStatus(enum Hazards hazard, u32 targetSide, u8 layers, enum StartingStatusStringID messageId)
{
    bool32 effect = FALSE;
    u32 setterSide = (targetSide == B_SIDE_PLAYER) ? B_SIDE_OPPONENT : B_SIDE_PLAYER;

    switch (hazard)
    {
    case HAZARDS_SPIKES:
        if (layers != 0)
        {
            if (!IsHazardOnSide(targetSide, HAZARDS_SPIKES)) // Add only once to the queue
                PushHazardTypeToQueue(targetSide, HAZARDS_SPIKES);
            gSideTimers[targetSide].spikesAmount = layers;
            effect = TRUE;
        }
        break;
    case HAZARDS_TOXIC_SPIKES:
        if (layers != 0)
        {
            if (!IsHazardOnSide(targetSide, HAZARDS_TOXIC_SPIKES))
                PushHazardTypeToQueue(targetSide, HAZARDS_TOXIC_SPIKES);
            gSideTimers[targetSide].toxicSpikesAmount = layers;
            effect = TRUE;
        }
        break;
    case HAZARDS_MALIGNED_WEB:
    case HAZARDS_STICKY_WEB:
        if (!IsHazardOnSide(targetSide, HAZARDS_STICKY_WEB))
        {
            PushHazardTypeToQueue(targetSide, hazard);
            gSideTimers[targetSide].stickyWebBattlerId = 0xFF;
            gSideTimers[targetSide].stickyWebBattlerSide = setterSide;
            effect = TRUE;
        }
        break;
    case HAZARDS_STEALTH_ROCK:
        if (!IsHazardOnSide(targetSide, HAZARDS_STEALTH_ROCK))
        {
            PushHazardTypeToQueue(targetSide, HAZARDS_STEALTH_ROCK);
            effect = TRUE;
        }
        break;
    case HAZARDS_FRIGID_SPIKES: // No overworld starting-status flag for this hazard.
    case HAZARDS_NONE:
    case HAZARDS_MAX_COUNT:
        break;
    }

    if (effect)
    {
        gBattlerAttacker = GetFirstBattlerOnSide(setterSide);
        gBattleScripting.battler = gBattlerAttacker;
        gBattlerTarget = GetFirstBattlerOnSide(targetSide);
        gBattleCommunication[MULTISTRING_CHOOSER] = messageId;
        BattleScriptPushCursorAndCallback(BattleScript_OverworldHazard);
    }

    return effect;
}

static bool32 SetStartingWeatherStatus(enum BattleWeather weather, bool32 isPermanent)
{
    if (gBattleWeather & gBattleWeatherInfo[weather].flag)
        return FALSE;

    gBattleWeather = gBattleWeatherInfo[weather].flag;
    gBattleCommunication[MULTISTRING_CHOOSER] = gBattleWeatherInfo[weather].moveStartMessage;
    gBattleScripting.animArg1 = gBattleWeatherInfo[weather].animation;
    if (GetConfig(B_OVERWORLD_WEATHER_OVERRIDE) >= GEN_9)
        gBattleStruct->overworldWeatherPresent = TRUE;

    if (isPermanent)
        gBattleStruct->weatherDuration = 0;
    else
        gBattleStruct->weatherDuration = 5;

    BattleScriptPushCursorAndCallback(BattleScript_OverworldSSWeatherStarts);
    return TRUE;
}

bool32 TryFieldEffects(enum FieldEffectCases caseId)
{
    bool32 effect = FALSE;

    if (HasAnyBattleFlags(BATTLE_TYPE_SAFARI))
        return FALSE;

    switch (caseId)
    {
    case FIELD_EFFECT_TRAINER_STATUSES:  // starting field/side/etc statuses with a variable
        if (gStartingStatuses.electricTerrain || gStartingStatuses.electricTerrainTemporary)
        {
            effect = SetStartingFieldTerrain(B_TERRAIN_ELECTRIC, &gFieldTimers.terrainTimer,
                gStartingStatuses.electricTerrain ? 0 : 5);
            gStartingStatuses.electricTerrainTemporary = gStartingStatuses.electricTerrain = FALSE;
            return effect;
        }
        else if (gStartingStatuses.mistyTerrain || gStartingStatuses.mistyTerrainTemporary)
        {
            effect = SetStartingFieldTerrain(B_TERRAIN_MISTY, &gFieldTimers.terrainTimer,
                gStartingStatuses.mistyTerrain ? 0 : 5);
            gStartingStatuses.mistyTerrainTemporary = gStartingStatuses.mistyTerrain = FALSE;
            return effect;
        }
        else if (gStartingStatuses.grassyTerrain || gStartingStatuses.grassyTerrainTemporary)
        {
            effect = SetStartingFieldTerrain(B_TERRAIN_GRASSY, &gFieldTimers.terrainTimer,
                gStartingStatuses.grassyTerrain ? 0 : 5);
            gStartingStatuses.grassyTerrainTemporary = gStartingStatuses.grassyTerrain = FALSE;
            return effect;
        }
        else if (gStartingStatuses.psychicTerrain || gStartingStatuses.psychicTerrainTemporary)
        {
            effect = SetStartingFieldTerrain(B_TERRAIN_PSYCHIC, &gFieldTimers.terrainTimer,
                gStartingStatuses.psychicTerrain ? 0 : 5);
            gStartingStatuses.psychicTerrainTemporary = gStartingStatuses.psychicTerrain = FALSE;
            return effect;
        }
        else if (gStartingStatuses.trickRoom || gStartingStatuses.trickRoomTemporary)
        {
            effect = SetStartingFieldStatus(
                        STATUS_FIELD_TRICK_ROOM,
                        B_MSG_SET_TRICK_ROOM,
                        B_ANIM_TRICK_ROOM,
                        &gFieldTimers.trickRoomTimer, gStartingStatuses.trickRoom ? 0 : 5);
            gStartingStatuses.trickRoomTemporary = gStartingStatuses.trickRoom = FALSE;
            return effect;
        }
        else if (gStartingStatuses.magicRoom || gStartingStatuses.magicRoomTemporary)
        {
            effect = SetStartingFieldStatus(
                        STATUS_FIELD_MAGIC_ROOM,
                        B_MSG_SET_MAGIC_ROOM,
                        B_ANIM_MAGIC_ROOM,
                        &gFieldTimers.magicRoomTimer, gStartingStatuses.magicRoom ? 0 : 5);
            gStartingStatuses.magicRoomTemporary = gStartingStatuses.magicRoom = FALSE;
            return effect;
        }
        else if (gStartingStatuses.wonderRoom || gStartingStatuses.wonderRoomTemporary)
        {
            effect = SetStartingFieldStatus(
                        STATUS_FIELD_WONDER_ROOM,
                        B_MSG_SET_WONDER_ROOM,
                        B_ANIM_WONDER_ROOM,
                        &gFieldTimers.wonderRoomTimer,  gStartingStatuses.wonderRoom ? 0 : 5);
            gStartingStatuses.wonderRoomTemporary = gStartingStatuses.wonderRoom = FALSE;
            return effect;
        }
        else if (gStartingStatuses.tailwindPlayer || gStartingStatuses.tailwindPlayerTemporary)
        {
            gCurrentMove = MOVE_TAILWIND;
            effect = SetStartingSideStatus(
                        SIDE_STATUS_TAILWIND,
                        B_SIDE_PLAYER,
                        B_MSG_SET_TAILWIND,
                        B_ANIM_TAILWIND,
                        &gSideTimers[B_SIDE_PLAYER].tailwindTimer, gStartingStatuses.tailwindPlayer ? 0 : (B_TAILWIND_TURNS >= GEN_5 ? 4 : 3));
            gStartingStatuses.tailwindPlayerTemporary = gStartingStatuses.tailwindPlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.tailwindOpponent || gStartingStatuses.tailwindOpponentTemporary)
        {
            gCurrentMove = MOVE_TAILWIND;
            effect = SetStartingSideStatus(
                        SIDE_STATUS_TAILWIND,
                        B_SIDE_OPPONENT,
                        B_MSG_SET_TAILWIND,
                        B_ANIM_TAILWIND,
                        &gSideTimers[B_SIDE_OPPONENT].tailwindTimer, gStartingStatuses.tailwindOpponent ? 0 : (B_TAILWIND_TURNS >= GEN_5 ? 4 : 3));
            gStartingStatuses.tailwindOpponentTemporary = gStartingStatuses.tailwindOpponent = FALSE;
            return effect;
        }
        else if (gStartingStatuses.rainbowPlayer || gStartingStatuses.rainbowPlayerTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_RAINBOW,
                        B_SIDE_PLAYER,
                        B_MSG_SET_RAINBOW,
                        B_ANIM_RAINBOW,
                        &gSideTimers[B_SIDE_PLAYER].rainbowTimer, gStartingStatuses.rainbowPlayer ? 0 : 4);
            gStartingStatuses.rainbowPlayerTemporary = gStartingStatuses.rainbowPlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.rainbowOpponent || gStartingStatuses.rainbowOpponentTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_RAINBOW,
                        B_SIDE_OPPONENT,
                        B_MSG_SET_RAINBOW,
                        B_ANIM_RAINBOW,
                        &gSideTimers[B_SIDE_OPPONENT].rainbowTimer, gStartingStatuses.rainbowOpponent ? 0 : 4);
            gStartingStatuses.rainbowOpponentTemporary = gStartingStatuses.rainbowOpponent = FALSE;
            return effect;
        }
        else if (gStartingStatuses.seaOfFirePlayer || gStartingStatuses.seaOfFirePlayerTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_SEA_OF_FIRE,
                        B_SIDE_PLAYER,
                        B_MSG_SET_SEA_OF_FIRE,
                        B_ANIM_SEA_OF_FIRE,
                        &gSideTimers[B_SIDE_PLAYER].seaOfFireTimer, gStartingStatuses.seaOfFirePlayer ? 0 : 4);
            gStartingStatuses.seaOfFirePlayerTemporary = gStartingStatuses.seaOfFirePlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.seaOfFireOpponent || gStartingStatuses.seaOfFireOpponentTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_SEA_OF_FIRE,
                        B_SIDE_OPPONENT,
                        B_MSG_SET_SEA_OF_FIRE,
                        B_ANIM_SEA_OF_FIRE,
                        &gSideTimers[B_SIDE_OPPONENT].seaOfFireTimer, gStartingStatuses.seaOfFireOpponent ? 0 : 4);
            gStartingStatuses.seaOfFireOpponentTemporary = gStartingStatuses.seaOfFireOpponent = FALSE;
            return effect;
        }
        else if (gStartingStatuses.swampPlayer || gStartingStatuses.swampPlayerTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_SWAMP,
                        B_SIDE_PLAYER,
                        B_MSG_SET_SWAMP,
                        B_ANIM_SWAMP,
                        &gSideTimers[B_SIDE_PLAYER].swampTimer, gStartingStatuses.swampPlayer ? 0 : 4);
            gStartingStatuses.swampPlayerTemporary = gStartingStatuses.swampPlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.swampOpponent || gStartingStatuses.swampOpponentTemporary)
        {
            effect = SetStartingSideStatus(
                        SIDE_STATUS_SWAMP,
                        B_SIDE_OPPONENT,
                        B_MSG_SET_SWAMP,
                        B_ANIM_SWAMP,
                        &gSideTimers[B_SIDE_OPPONENT].swampTimer, gStartingStatuses.swampOpponent ? 0 : 4);
            gStartingStatuses.swampOpponentTemporary = gStartingStatuses.swampOpponent = FALSE;
            return effect;
        }
        // Hazards - Spikes
        else if (gStartingStatuses.spikesPlayerL1)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_PLAYER, 1, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesPlayerL1 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.spikesPlayerL2)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_PLAYER, 2, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesPlayerL2 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.spikesPlayerL3)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_PLAYER, 3, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesPlayerL3 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.spikesOpponentL1)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_OPPONENT, 1, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesOpponentL1 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.spikesOpponentL2)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_OPPONENT, 2, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesOpponentL2 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.spikesOpponentL3)
        {
            effect = SetStartingHazardStatus(HAZARDS_SPIKES, B_SIDE_OPPONENT, 3, B_MSG_SET_SPIKES);
            gStartingStatuses.spikesOpponentL3 = FALSE;
            return effect;
        }
        // Hazards - Toxic Spikes
        else if (gStartingStatuses.toxicSpikesPlayerL1)
        {
            effect = SetStartingHazardStatus(HAZARDS_TOXIC_SPIKES, B_SIDE_PLAYER, 1, B_MSG_SET_POISON_SPIKES);
            gStartingStatuses.toxicSpikesPlayerL1 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.toxicSpikesPlayerL2)
        {
            effect = SetStartingHazardStatus(HAZARDS_TOXIC_SPIKES, B_SIDE_PLAYER, 2, B_MSG_SET_POISON_SPIKES);
            gStartingStatuses.toxicSpikesPlayerL2 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.toxicSpikesOpponentL1)
        {
            effect = SetStartingHazardStatus(HAZARDS_TOXIC_SPIKES, B_SIDE_OPPONENT, 1, B_MSG_SET_POISON_SPIKES);
            gStartingStatuses.toxicSpikesOpponentL1 = FALSE;
            return effect;
        }
        else if (gStartingStatuses.toxicSpikesOpponentL2)
        {
            effect = SetStartingHazardStatus(HAZARDS_TOXIC_SPIKES, B_SIDE_OPPONENT, 2, B_MSG_SET_POISON_SPIKES);
            gStartingStatuses.toxicSpikesOpponentL2 = FALSE;
            return effect;
        }
        // Hazards - Sticky Web
        else if (gStartingStatuses.stickyWebPlayer)
        {
            effect = SetStartingHazardStatus(HAZARDS_STICKY_WEB, B_SIDE_PLAYER, 1, B_MSG_SET_STICKY_WEB);
            gStartingStatuses.stickyWebPlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.stickyWebOpponent)
        {
            effect = SetStartingHazardStatus(HAZARDS_STICKY_WEB, B_SIDE_OPPONENT, 1, B_MSG_SET_STICKY_WEB);
            gStartingStatuses.stickyWebOpponent = FALSE;
            return effect;
        }
        // Hazards - Stealth Rock
        else if (gStartingStatuses.stealthRockPlayer)
        {
            effect = SetStartingHazardStatus(HAZARDS_STEALTH_ROCK, B_SIDE_PLAYER, 1, B_MSG_SET_STEALTH_ROCK);
            gStartingStatuses.stealthRockPlayer = FALSE;
            return effect;
        }
        else if (gStartingStatuses.stealthRockOpponent)
        {
            effect = SetStartingHazardStatus(HAZARDS_STEALTH_ROCK, B_SIDE_OPPONENT, 1, B_MSG_SET_STEALTH_ROCK);
            gStartingStatuses.stealthRockOpponent = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherSun || gStartingStatuses.weatherSunTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_SUN, gStartingStatuses.weatherSun);
            gStartingStatuses.weatherSun = gStartingStatuses.weatherSunTemporary = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherRain || gStartingStatuses.weatherRainTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_RAIN, gStartingStatuses.weatherRain);
            gStartingStatuses.weatherRain = gStartingStatuses.weatherRainTemporary = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherSandstorm || gStartingStatuses.weatherSandstormTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_SANDSTORM, gStartingStatuses.weatherSandstorm);
            gStartingStatuses.weatherSandstorm = gStartingStatuses.weatherSandstormTemporary = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherHail || gStartingStatuses.weatherHailTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_HAIL, gStartingStatuses.weatherHail);
            gStartingStatuses.weatherHail = gStartingStatuses.weatherHailTemporary = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherSnow || gStartingStatuses.weatherSnowTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_SNOW, gStartingStatuses.weatherSnow);
            gStartingStatuses.weatherSnow = gStartingStatuses.weatherSnowTemporary = FALSE;
            return effect;
        }
        else if (gStartingStatuses.weatherFog || gStartingStatuses.weatherFogTemporary)
        {
            effect = SetStartingWeatherStatus(BATTLE_WEATHER_FOG, gStartingStatuses.weatherFog);
            gStartingStatuses.weatherFog = gStartingStatuses.weatherFogTemporary = FALSE;
            return effect;
        }
        break;
    case FIELD_EFFECT_OVERWORLD_TERRAIN:   // terrain starting from overworld weather
        if (B_THUNDERSTORM_TERRAIN == TRUE
         && gFieldTimers.terrain != B_TERRAIN_ELECTRIC
         && GetCurrentWeather() == WEATHER_RAIN_THUNDERSTORM)
        {
            // overworld weather started rain, so just do electric terrain anim
            gFieldTimers.terrain = B_TERRAIN_ELECTRIC;
            gFieldTimers.terrainTimer = 0;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_TERRAIN_SET_ELECTRIC;
            BattleScriptPushCursorAndCallback(BattleScript_OverworldTerrain);
            effect = TRUE;
        }
        else if (B_OVERWORLD_FOG >= GEN_8
              && (GetCurrentWeather() == WEATHER_FOG_HORIZONTAL || GetCurrentWeather() == WEATHER_FOG_DIAGONAL)
              && gFieldTimers.terrain != B_TERRAIN_MISTY)
        {
            gFieldTimers.terrain = B_TERRAIN_MISTY;
            gFieldTimers.terrainTimer = 0;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_TERRAIN_SET_MISTY;
            BattleScriptPushCursorAndCallback(BattleScript_OverworldTerrain);
            effect = TRUE;
        }
        break;
    case FIELD_EFFECT_OVERWORLD_WEATHER:
        {
            switch (GetCurrentWeather())
            {
            case WEATHER_RAIN:
            case WEATHER_RAIN_THUNDERSTORM:
            case WEATHER_DOWNPOUR:
                if (!(gBattleWeather & B_WEATHER_RAIN))
                {
                    gBattleWeather = B_WEATHER_RAIN_NORMAL;
                    gBattleScripting.animArg1 = B_ANIM_RAIN_CONTINUES;
                    effect = TRUE;
                }
                break;
            case WEATHER_SANDSTORM:
                if (!(gBattleWeather & B_WEATHER_SANDSTORM))
                {
                    gBattleWeather = B_WEATHER_SANDSTORM;
                    gBattleScripting.animArg1 = B_ANIM_SANDSTORM_CONTINUES;
                    effect = TRUE;
                }
                break;
            case WEATHER_DROUGHT:
                if (!(gBattleWeather & B_WEATHER_SUN))
                {
                    gBattleWeather = B_WEATHER_SUN_NORMAL;
                    gBattleScripting.animArg1 = B_ANIM_SUN_CONTINUES;
                    effect = TRUE;
                }
                break;
            case WEATHER_SNOW:
                if (!(gBattleWeather & B_WEATHER_ICY_ANY))
                {
                    if (B_OVERWORLD_SNOW >= GEN_9)
                    {
                        gBattleWeather = B_WEATHER_SNOW;
                        gBattleScripting.animArg1 = B_ANIM_SNOW_CONTINUES;
                    }
                    else
                    {
                        gBattleWeather = B_WEATHER_HAIL;
                        gBattleScripting.animArg1 = B_ANIM_HAIL_CONTINUES;
                    }
                    effect = TRUE;
                }
                break;
            case WEATHER_FOG_DIAGONAL:
            case WEATHER_FOG_HORIZONTAL:
                if (B_OVERWORLD_FOG == GEN_4 && !(gBattleWeather & B_WEATHER_FOG))
                {
                    gBattleWeather = B_WEATHER_FOG;
                    gBattleScripting.animArg1 = B_ANIM_FOG_CONTINUES;
                    effect = TRUE;
                }
                break;
            }
        }
        if (effect)
        {
            if (GetConfig(B_OVERWORLD_WEATHER_OVERRIDE) >= GEN_9)
                gBattleStruct->overworldWeatherPresent = TRUE;
            gBattleCommunication[MULTISTRING_CHOOSER] = GetCurrentWeather();
            BattleScriptPushCursorAndCallback(BattleScript_OverworldWeatherStarts);
        }
        break;
    }

    return effect;
}

static bool32 IsRestrictedAbility(enum BattlerId battler, enum Ability ability)
{
    return GetSpeciesAbility(gBattleMons[battler].species, 0) == ability
        || GetSpeciesAbility(gBattleMons[battler].species, 1) == ability
        || GetSpeciesAbility(gBattleMons[battler].species, 2) == ability;
}

enum BattlerId GetDancerAbilitySource(enum BattlerId battler, const enum Ability *abilities)
{
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo)
        return MAX_BATTLERS_COUNT;

    enum Ability ability = abilities ? abilities[battler] : GetBattlerAbility(battler);
    if (HasDancerAbility(ability))
        return battler;

    if (IsDoubleBattle())
    {
        enum BattlerId partner = GetPartnerBattler(battler);
        if (IsBattlerPresent(partner)
         && (abilities ? abilities[partner] : GetBattlerAbility(partner)) == ABILITY_SHADOW_DANCER)
            return partner;
    }
    return MAX_BATTLERS_COUNT;
}

static bool32 TryDancer(void)
{
    enum BattlerId dancerBattler = MAX_BATTLERS_COUNT;
    enum BattlerId source = MAX_BATTLERS_COUNT;

    if (!IsDanceMove(gCurrentMove))
        return FALSE;

    for (u32 order = 0; order < gBattlersCount; order++)
    {
        if (GetConfig(B_DANCER_ORDER) < GEN_8)
            dancerBattler = gBattlersByRawSpeed[gBattlersCount - order - 1]; // pick from slowest to fastest Raw Speed
        else
            dancerBattler = gBattlersBySpeed[order]; // pick from fastest to slowest Speed including modifiers

        if (!gBattleMons[dancerBattler].volatiles.activateDancer || gSpecialStatuses[dancerBattler].dancerUsedMove)
            continue;

        source = GetDancerAbilitySource(dancerBattler, NULL);
        // An innate Dancer already queued its copy before a switch-in could suppress it.
        if (source >= gBattlersCount && IsBattlerPresent(dancerBattler)
         && !gBattleStruct->battlerState[dancerBattler].commandingDondozo
         && HasDancerAbility(gBattleMons[dancerBattler].ability))
            source = dancerBattler;
        if (source < gBattlersCount)
            break;
    }

    if (source >= gBattlersCount)
        return FALSE;

    // Dance move succeeds
    // Set target for other Dancer mons; set bit so that mon cannot activate Dancer off of its own move
    if (!gSpecialStatuses[gBattlerAttacker].dancerUsedMove)
    {
        gBattleStruct->dancerSavedTarget = gBattlerTarget;
        gBattleStruct->dancerSavedAttacker = gBattlerAttacker;
        gSpecialStatuses[gBattlerAttacker].dancerUsedMove = TRUE;
    }

    gSpecialStatuses[dancerBattler].dancerUsedMove = TRUE;
    gSpecialStatuses[dancerBattler].backUpTarget = gBattleStruct->moveTarget[dancerBattler] + 1;
    gBattleMons[dancerBattler].volatiles.activateDancer = FALSE;
    gBattlerAttacker = dancerBattler;
    gBattlerAbility = source;
    gCalledMove = gCurrentMove;
    gLastUsedAbility = GetBattlerAbility(source);
    if (source == dancerBattler && !HasDancerAbility(gLastUsedAbility))
        gLastUsedAbility = gBattleMons[source].ability;
    gBattleScripting.abilityPopupOverwrite = gLastUsedAbility;
    RecordAbilityBattle(source, gLastUsedAbility);

    // Set the target to the original target of the mon that first used a Dance move
    gBattlerTarget = gBattleStruct->dancerSavedTarget;

    // Make sure that the target isn't an ally - if it is, target the original user
    if (IsBattlerAlly(gBattlerTarget, gBattlerAttacker))
        gBattlerTarget = gBattleStruct->dancerSavedAttacker;

    BattleScriptExecute(BattleScript_AbilityCalledMove);
    return TRUE;
}

bool32 TrySlipstream(struct BattleCalcValues *cv)
{
    enum BattlerId battler = cv->battlerAtk;
    enum BattleSide side = GetBattlerSide(battler);
    if (cv->abilities[battler] != ABILITY_SLIPSTREAM
     || (gSideStatuses[side] & SIDE_STATUS_TAILWIND)
     || GetBattleMovePriorityForTarget(battler, ABILITY_SLIPSTREAM, cv->move, cv->battlerDef) <= 0)
        return FALSE;
    gSideStatuses[side] |= SIDE_STATUS_TAILWIND;
    gSideTimers[side].tailwindTimer = 1;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_SLIPSTREAM;
    RecordAbilityBattle(battler, ABILITY_SLIPSTREAM);
    // The shared script also activates allies' Tailwind abilities.
    BattleScriptCall(BattleScript_FangsFromAbove);
    return TRUE;
}

bool32 TryToxicDustEntry(enum BattlerId battler)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (target != battler && IsBattlerPresent(target)
         && CanSetNonVolatileStatus(battler, target, ABILITY_TOXIC_DUST, GetBattlerAbility(target), MOVE_EFFECT_POISON, CHECK_TRIGGER))
            targets |= 1u << target;
    if (!targets)
        return FALSE;
    gBattleStruct->abilityEffectSource = battler;
    gBattleStruct->abilityEffectTargets = targets;
    gBattleStruct->abilityEffectCursor = 0;
    gBattleScripting.battler = gBattlerAbility = battler;
    BattleScriptCall(BattleScript_ToxicDust);
    return TRUE;
}

bool32 TrySilkSprayer(enum BattlerId battler)
{
    bool32 hasTarget = FALSE;
    for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
        if (!IsBattlerAlly(battler, foe) && IsBattlerPresent(foe))
        {
            SetStatChange(foe, STAT_SPEED, -1);
            SetStatChange(foe, STAT_DEF, -1);
            SetStatChange(foe, STAT_SPDEF, -1);
            hasTarget = TRUE;
        }
    if (!hasTarget)
        return FALSE;
    gEffectBattler = gBattleScripting.battler = gBattlerAbility = battler;
    RecordAbilityBattle(battler, ABILITY_SILK_SPRAYER);
    BattleScriptCall(BattleScript_SilkSprayer);
    return TRUE;
}

bool32 TryNectarHoarder(enum BattlerId battler)
{
    u32 available = 0;
    for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
        if (gBattleMons[battler].statStages[stat] < MAX_STAT_STAGE)
            available |= 1u << stat;
    bool32 canHeal = !IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer;
    if (!available && !canHeal)
        return FALSE;
    if (available)
        SetStatChange(battler, RandomBitIndex(RNG_NECTAR_HOARDER, available), 1);
    gEffectBattler = gBattleScripting.battler = gBattlerAbility = battler;
    BattleScriptCall(BattleScript_NectarHoarder);
    return TRUE;
}

bool32 TryGulpUp(enum BattlerId battler)
{
    enum BattlerId ally = GetPartnerBattler(battler);
    if (!IsDoubleBattle() || !IsBattlerPresent(battler) || !IsBattlerPresent(ally)
     || gBattleStruct->battlerState[battler].gulpUpUsed
     || IsCommanderActive(battler) || IsCommanderActive(ally))
        return FALSE;
    gBattleStruct->battlerState[battler].gulpUpUsed = TRUE;
    gBattleStruct->battlerState[battler].gulpUpActive = TRUE;
    gBattleStruct->battlerState[battler].gulpUpPending = TRUE;
    // An ally arriving during this turn's end sequence must not create a switch loop.
    gBattleStruct->battlerState[battler].gulpUpResolveTurn = (u8)(gBattleResults.battleTurnCounter + AreEndTurnEventsRunning());
    gBattleStruct->battlerState[battler].commanderSpecies = gBattleMons[ally].species;
    gBattleStruct->battlerState[ally].commandingDondozo = TRUE;
    gBattleMons[ally].volatiles.semiInvulnerable = STATE_COMMANDER;
    gBattleStruct->gimmick.toActivate[ally] = GIMMICK_NONE;
    BtlController_EmitSpriteInvisibility(ally, B_COMM_TO_CONTROLLER, TRUE);
    MarkBattlerForControllerExec(ally);
    SetStatChange(battler, STAT_DEF, 2);
    SetStatChange(battler, STAT_SPDEF, 2);
    gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
    BattleScriptCall(BattleScript_GulpUpEntry);
    return TRUE;
}

void ReleaseGulpUp(enum BattlerId battler)
{
    enum BattlerId source = gBattleStruct->battlerState[battler].gulpUpActive ? battler : GetPartnerBattler(battler);
    if (!IsDoubleBattle() || !gBattleStruct->battlerState[source].gulpUpActive)
        return;
    enum BattlerId ally = GetPartnerBattler(source);
    gBattleStruct->battlerState[source].gulpUpActive = FALSE;
    gBattleStruct->battlerState[source].commanderSpecies = SPECIES_NONE;
    gBattleStruct->battlerState[ally].commandingDondozo = FALSE;
    if (gBattleMons[ally].volatiles.semiInvulnerable == STATE_COMMANDER)
    {
        gBattleMons[ally].volatiles.semiInvulnerable = STATE_NONE;
        if (IsBattlerAlive(ally))
        {
            BtlController_EmitSpriteInvisibility(ally, B_COMM_TO_CONTROLLER, FALSE);
            MarkBattlerForControllerExec(ally);
        }
    }
}

bool32 CanGulpUpPairSwitch(enum BattlerId battler)
{
    enum BattlerId ally = GetPartnerBattler(battler);
    if (!IsDoubleBattle() || !IsBattlerPresent(battler) || !IsBattlerPresent(ally))
        return FALSE;
    if (!BattlersShareParty(battler, ally))
        return HasBattlerViablePartyMonsForSwitch(battler) && HasBattlerViablePartyMonsForSwitch(ally);
    struct Pokemon *party = GetBattlerParty(battler);
    u32 count = 0;
    u32 slots = BattleSideHasTwoTrainers(GetBattlerSide(battler)) && AreMultiPartiesHalfTeams() ? MULTI_PARTY_SIZE : PARTY_SIZE;
    for (u32 slot = 0; slot < slots; slot++)
        if (slot != gBattlerPartyIndexes[battler] && slot != gBattlerPartyIndexes[ally]
         && IsMonValidAndAliveForBattle(&party[slot]) && ++count >= 2)
            return TRUE;
    return FALSE;
}

bool32 TryGulpUpEndTurn(enum BattlerId battler)
{
    if (!gBattleStruct->battlerState[battler].gulpUpPending
     || gBattleResults.battleTurnCounter != gBattleStruct->battlerState[battler].gulpUpResolveTurn)
        return FALSE;
    bool32 canSwitch = gBattleStruct->battlerState[battler].gulpUpActive && CanGulpUpPairSwitch(battler);
    gBattleStruct->battlerState[battler].gulpUpPending = FALSE;
    ReleaseGulpUp(battler);
    if (!IsBattlerPresent(battler))
        return FALSE;
    gBattleStruct->gulpUpSource = battler;
    gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
    gLastUsedAbility = ABILITY_GULP_UP;
    if (canSwitch)
        BattleScriptCall(BattleScript_GulpUpSwitch);
    else if (!IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
    {
        SetHealAmount(battler, max(1, GetBattlerMaxHP(battler) / 2));
        BattleScriptCall(BattleScript_CheekPouchActivates);
    }
    else
        return FALSE;
    return TRUE;
}

bool32 TryGulpUpForcedExit(enum BattlerId battler)
{
    if (!gBattleStruct->battlerState[battler].gulpUpActive || !IsBattlerAlive(battler))
        return FALSE;

    enum BattlerId ally = GetPartnerBattler(battler);
    enum PartySlot valid[PARTY_SIZE];
    u32 count = 0;
    if (CanGulpUpPairSwitch(battler))
    {
        struct Pokemon *party = GetBattlerParty(ally);
        u32 slots = BattleSideHasTwoTrainers(GetBattlerSide(ally)) && AreMultiPartiesHalfTeams() ? MULTI_PARTY_SIZE : PARTY_SIZE;
        for (enum PartySlot slot = 0; slot < slots; slot++)
            if (IsMonValidAndAliveForBattle(&party[slot]) && slot != gBattlerPartyIndexes[ally]
             && (!BattlersShareParty(battler, ally)
              || (slot != gBattlerPartyIndexes[battler] && slot != gBattleStruct->monToSwitchIntoId[battler])))
                valid[count++] = slot;
    }
    gBattleStruct->battlerState[battler].gulpUpPending = FALSE;
    ReleaseGulpUp(battler);
    if (!count)
        return FALSE; // The holder can still leave; its ally simply reappears.

    gBattleStruct->battlerPartyIndexes[ally] = gBattlerPartyIndexes[ally];
    gBattleStruct->monToSwitchIntoId[ally] = valid[RandomUniform(RNG_FORCE_RANDOM_SWITCH, 0, count - 1)];
    gSpecialStatuses[ally].queuedSwitch = QUEUED_SWITCH_GULP_UP;
    gProtectStructs[ally].forcedSwitch = TRUE;
    if (!IsMultiBattle())
        SwitchPartyOrder(ally);
    if (HasAllBattleFlags(BATTLE_TYPE_LINK | BATTLE_TYPE_MULTI))
    {
        SwitchPartyOrderLinkMulti(ally, gBattleStruct->monToSwitchIntoId[ally], PARTY_BATTLE_ORDER_0);
        SwitchPartyOrderLinkMulti(battler, gBattleStruct->monToSwitchIntoId[ally], PARTY_BATTLE_ORDER_1);
    }
    if (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER))
        SwitchPartyOrderInGameMulti(ally, gBattleStruct->monToSwitchIntoId[ally]);
    gBattleStruct->gulpUpSource = battler;
    gBattleStruct->gulpUpSavedScripting = gBattleScripting.battler;
    BattleScriptCall(BattleScript_GulpUpForcedWithdraw);
    return TRUE;
}

bool32 TrySnotRocks(enum BattlerId battler)
{
    if (gBattleStruct->isSkyBattle || gBattlerAttacker == battler
     || !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
     || gBattleStruct->moveDamage[battler] <= 0 || gBattleStruct->battlerState[battler].substituteBlocked)
        return FALSE;
    enum BattleSide side = GetBattlerSide(battler) ^ BIT_SIDE;
    enum Hazards hazard = RandomUniform(RNG_SNOT_ROCKS, 0, 1) ? HAZARDS_STEALTH_ROCK : HAZARDS_SPIKES;
    if (!IsHazardOnSide(side, hazard))
        PushHazardTypeToQueue(side, hazard);
    if (hazard == HAZARDS_SPIKES && gSideTimers[side].spikesAmount < 3)
        gSideTimers[side].spikesAmount++;
    gBattleStruct->returnFireHazard = hazard;
    gBattleStruct->abilityEffectSource = battler;
    gBattleStruct->abilityEffectCursor = 0;
    gBattlerAbility = gBattleScripting.battler = battler;
    gLastUsedAbility = ABILITY_SNOT_ROCKS;
    BattleScriptCall(BattleScript_SnotRocks);
    return TRUE;
}

u32 GetAvailableCoreStatBoostMask(enum BattlerId battler, enum Stat excluded)
{
    u32 available = 0;
    bool32 contrary = GetBattlerAbility(battler) == ABILITY_CONTRARY;
    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
        if (stat != excluded && (contrary ? gBattleMons[battler].statStages[stat] > MIN_STAT_STAGE
                                          : gBattleMons[battler].statStages[stat] < MAX_STAT_STAGE))
            available |= 1u << stat;
    return available;
}

bool32 TryShiningSignalOrStimScent(enum BattlerId battler, enum Ability ability)
{
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo)
        return FALSE;
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
    {
        if (!IsBattlerAlly(battler, target) || !IsBattlerPresent(target)
         || gBattleStruct->battlerState[target].commandingDondozo)
            continue;
        if (GetAvailableCoreStatBoostMask(target, STAT_HP))
            targets |= 1u << target;
    }
    if (!targets)
        return FALSE;
    gBattleStruct->abilityEffectSource = battler;
    gBattleStruct->abilityEffectTargets = targets;
    gBattleStruct->abilityEffectCursor = 0;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ability;
    BattleScriptCall(BattleScript_SignalBoosts);
    return TRUE;
}

void ApplyEntryBinding(enum BattlerId source, enum BattlerId target, enum Move move)
{
    enum HoldEffect holdEffect = GetBattlerHoldEffect(source);
    u32 normalTurns = B_WRAP_TURNS - 2;
    gBattleMons[target].volatiles.wrapTurns = holdEffect == HOLD_EFFECT_GRIP_CLAW
        ? (GetConfig(B_BINDING_TURNS) >= GEN_5 ? B_WRAP_TURNS : normalTurns)
        : (GetConfig(B_BINDING_TURNS) >= GEN_5 ? RandomUniform(RNG_WRAP, 4, normalTurns) : RandomUniform(RNG_WRAP, 2, normalTurns));
    gBattleMons[target].volatiles.wrappedBindingBand = holdEffect == HOLD_EFFECT_BINDING_BAND;
    gBattleMons[target].volatiles.wrapped = TRUE;
    gBattleMons[target].volatiles.wrappedBy = source;
    gBattleMons[target].volatiles.wrappedMove = move;
}

static bool32 StartTargetedEntryAbility(enum BattlerId battler, enum Ability ability, u32 targets, const u8 *script)
{
    gBattleStruct->abilityEffectSource = battler;
    gBattleStruct->abilityEffectTargets = targets;
    gBattleStruct->abilityEffectCursor = 0;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ability;
    BattleScriptCall(script);
    return TRUE;
}

bool32 TryThornsEmbraceEntry(enum BattlerId battler)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (!IsBattlerAlly(battler, target) && CanThornsEmbraceInfatuate(target))
            targets |= 1u << target;
    if (!targets)
        return FALSE;
    return StartTargetedEntryAbility(battler, GetBattlerAbility(battler), targets, BattleScript_ThornsEmbraceEntry);
}

static bool32 TryEntryBindingAbility(enum BattlerId battler, enum Ability ability)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (!IsBattlerAlly(battler, target) && IsBattlerPresent(target)
         && !gBattleStruct->battlerState[target].commandingDondozo && !gBattleMons[target].volatiles.wrapped)
            targets |= 1u << target;
    if (!targets)
        return FALSE;
    return StartTargetedEntryAbility(battler, ability, targets, BattleScript_EntryBinding);
}

bool32 TryLordOfTheSeaEntry(enum BattlerId battler)
{
    return TryEntryBindingAbility(battler, ABILITY_LORD_OF_THE_SEA);
}

bool32 TrySandTrapEntry(enum BattlerId battler)
{
    return TryEntryBindingAbility(battler, ABILITY_SAND_TRAP);
}

bool32 TryBlazingCalderaEntry(enum BattlerId battler)
{
    enum BattleSide foeSide = GetBattlerSide(battler) ^ BIT_SIDE;
    if (GetBattlerPartyState(battler)->blazingCalderaUsed || (gSideStatuses[foeSide] & SIDE_STATUS_SEA_OF_FIRE))
        return FALSE;
    GetBattlerPartyState(battler)->blazingCalderaUsed = TRUE;
    gSideStatuses[foeSide] |= SIDE_STATUS_SEA_OF_FIRE;
    gSideTimers[foeSide].seaOfFireTimer = 4;
    gEffectBattler = GetOppositeBattler(battler);
    return StartTargetedEntryAbility(battler, ABILITY_BLAZING_CALDERA, 0, BattleScript_BlazingCaldera);
}

void ApplyLordOfTheSeaWhirlpool(enum BattlerId source, enum BattlerId target)
{
    ApplyEntryBinding(source, target, MOVE_WHIRLPOOL);
}

bool32 TryPearlPower(enum BattlerId battler, bool32 entry)
{
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo)
        return FALSE;
    u8 old = gBattleStruct->pearlPowerStats[battler];
    u8 pairs[10], count = 0;
    for (enum Stat first = STAT_ATK; first <= STAT_SPDEF; first++)
        for (enum Stat second = first + 1; second <= STAT_SPDEF; second++)
            if (!(old & ((1u << first) | (1u << second))))
                pairs[count++] = (1u << first) | (1u << second);
    u8 selected = pairs[RandomUniform(entry ? RNG_PEARL_POWER_ENTRY : RNG_PEARL_POWER_TURN, 0, count - 1)];
    gBattleStruct->pearlPowerStats[battler] = selected;
    bool32 first = TRUE;
    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
        if (selected & (1u << stat))
        {
            if (first)
            {
                PREPARE_STAT_BUFFER(gBattleTextBuff1, stat);
            }
            else
            {
                PREPARE_STAT_BUFFER(gBattleTextBuff2, stat);
            }
            first = FALSE;
        }
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_PEARL_POWER;
    BattleScriptCall(BattleScript_PearlPower);
    return TRUE;
}

bool32 TryFanTheFlamesEntry(enum BattlerId battler)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (!IsBattlerAlly(battler, target) && IsBattlerPresent(target)
         && !gBattleStruct->battlerState[target].commandingDondozo)
        {
            SetStatChange(target, STAT_ACC, -1);
            targets |= 1u << target;
        }
    if (!targets)
        return FALSE;
    gEffectBattler = GetOppositeBattler(battler);
    if (!IsBattlerPresent(gEffectBattler))
        gEffectBattler = GetPartnerBattler(gEffectBattler);
    return StartTargetedEntryAbility(battler, ABILITY_FAN_THE_FLAMES, targets, BattleScript_FanTheFlames);
}

bool32 TryDizzyingDanceEntry(enum BattlerId battler)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (IsBattlerPresent(target) && !gBattleStruct->battlerState[target].commandingDondozo && CanBeConfused(battler, target))
            targets |= 1u << target;
    if (!targets)
        return FALSE;
    return StartTargetedEntryAbility(battler, ABILITY_DIZZYING_DANCE, targets, BattleScript_DizzyingDance);
}

static void PrepareNaughtyOrNice(enum BattlerId battler)
{
    gBattleStruct->naughtyNiceTargets = 0;
    gBattleStruct->naughtyNiceCursor = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
    {
        if (target == battler || !IsBattlerPresent(target))
            continue;
        u32 fraction = 16 >> RandomUniform(RNG_NAUGHTY_OR_NICE, 0, 2);
        u32 amount = max(1, GetBattlerMaxHP(target) / fraction);
        if (IsBattlerAlly(battler, target))
        {
            if (IsBattlerAtMaxHp(target) || gBattleMons[target].volatiles.healBlockTimer)
                continue;
            SetHealAmount(target, amount);
        }
        else
        {
            if (HasMagicGuardAbility(GetBattlerAbility(target)))
                continue;
            SetPassiveDamageAmount(target, amount);
        }
        gBattleStruct->naughtyNiceTargets |= 1u << target;
    }
}

static bool32 StartEntryAbilityScript(enum BattlerId battler, enum Ability ability, const u8 *script)
{
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ability;
    BattleScriptCall(script);
    return TRUE;
}

bool32 TryPurifyingNomadEntry(enum BattlerId battler)
{
    if (!PurifyingNomadCanCureParty(battler))
        return FALSE;
    return StartEntryAbilityScript(battler, ABILITY_PURIFYING_NOMAD, BattleScript_PurifyingNomad);
}

bool32 TryGoldenRainbowEntry(enum BattlerId battler)
{
    if (!GetGoldenRainbowRevivalMask(battler))
        return FALSE;
    return StartEntryAbilityScript(battler, ABILITY_GOLDEN_RAINBOW, BattleScript_GoldenRainbow);
}

bool32 TryNaughtyOrNiceEntry(enum BattlerId battler)
{
    PrepareNaughtyOrNice(battler);
    if (!gBattleStruct->naughtyNiceTargets)
        return FALSE;
    return StartEntryAbilityScript(battler, ABILITY_NAUGHTY_OR_NICE, BattleScript_NaughtyOrNice);
}

bool32 TryGracefulGlideEntry(enum BattlerId battler)
{
    enum BattleSide side = GetBattlerSide(battler);
    if (gSideStatuses[side] & SIDE_STATUS_TAILWIND)
        return FALSE;
    gSideStatuses[side] |= SIDE_STATUS_TAILWIND;
    gSideTimers[side].tailwindTimer = 2;
    return StartEntryAbilityScript(battler, GetBattlerAbility(battler), BattleScript_FangsFromAbove);
}

bool32 TryUnstoppableRollEntry(enum BattlerId battler)
{
    if (gBattleMons[battler].statStages[STAT_SPEED] >= MAX_STAT_STAGE)
        return FALSE;
    SetStatChange(battler, STAT_SPEED, MAX_STAT_STAGE - gBattleMons[battler].statStages[STAT_SPEED]);
    return StartEntryAbilityScript(battler, ABILITY_UNSTOPPABLE_ROLL, BattleScript_UnstoppableRoll);
}

bool32 TryForestWeirdingEntry(enum BattlerId battler)
{
    TryChangeBattleTerrain(battler, B_TERRAIN_GRASSY);
    if (gFieldTimers.terrain == B_TERRAIN_GRASSY)
        gFieldTimers.terrainTimer = gFieldTimers.terrainTimerTotal = 1;
    gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
    gFieldTimers.trickRoomTimer = 1;
    return StartEntryAbilityScript(battler, ABILITY_FOREST_WEIRDING, BattleScript_ForestWeirding);
}

bool32 TryCopyrightFraudEntry(enum BattlerId battler)
{
    if (GetCopyrightFraudTarget(battler) >= gBattlersCount)
        return FALSE;
    return StartEntryAbilityScript(battler, ABILITY_COPYRIGHT_FRAUD, BattleScript_CopyrightFraud);
}

bool32 TryLonLonBredEntry(enum BattlerId battler)
{
    enum BattlerId target = GetLonLonBredTarget(battler);
    if (GetBattlerPartyState(battler)->lonLonBredUses >= 2
     || IsBattlerAtMaxHp(target) || gBattleMons[target].volatiles.healBlockTimer)
        return FALSE;
    GetBattlerPartyState(battler)->lonLonBredUses++;
    gEffectBattler = target;
    SetHealAmount(target, max(1, GetBattlerMaxHP(target) / 2));
    return StartEntryAbilityScript(battler, ABILITY_LON_LON_BRED, BattleScript_HospitalityActivates);
}

bool32 TryThunderRunnerTerrainBoost(enum BattlerId battler)
{
    if (gFieldTimers.terrain != B_TERRAIN_ELECTRIC || gBattleMons[battler].volatiles.terrainAbilityDone)
        return FALSE;
    gBattleMons[battler].volatiles.terrainAbilityDone = TRUE;
    bool32 changes = FALSE;
    const enum Stat stats[] = { STAT_SPEED, STAT_EVASION };
    for (u32 i = 0; i < ARRAY_COUNT(stats); i++)
        if (gBattleMons[battler].statStages[stats[i]] < MAX_STAT_STAGE)
        {
            SetStatChange(battler, stats[i], 1);
            changes = TRUE;
        }
    if (changes)
    {
        gBattleScripting.battler = gBattlerAbility = gEffectBattler = battler;
        gLastUsedAbility = ABILITY_THUNDER_RUNNER;
        BattleScriptCall(BattleScript_ThunderRunnerTerrain);
    }
    return changes;
}

bool32 IsPondshakerSportActive(enum BattlerId battler)
{
    if (GetConfig(B_SPORT_TURNS) >= GEN_6)
        return (gFieldStatuses & (STATUS_FIELD_WATERSPORT | STATUS_FIELD_MUDSPORT)) != 0;
    return gBattleMons[battler].volatiles.waterSport || gBattleMons[battler].volatiles.mudSport;
}

bool32 IsSkyAdjudicatorActive(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (gBattleMons[battler].ability != ABILITY_SKY_ADJUDICATOR
         && (gBattleMons[battler].item != ITEM_APEX_METEORITE || GetBattlerApexAbility(battler) != ABILITY_SKY_ADJUDICATOR))
            continue;
        if (IsBattlerPresent(battler) && !gBattleStruct->battlerState[battler].commandingDondozo
         && GetBattlerAbility(battler) == ABILITY_SKY_ADJUDICATOR)
            return TRUE;
    }
    return FALSE;
}

bool32 IsWeatherTerrainAbility(enum Ability ability)
{
    switch (ability)
    {
    case ABILITY_DRIZZLE: case ABILITY_DROUGHT: case ABILITY_SAND_STREAM: case ABILITY_SNOW_WARNING:
    case ABILITY_PRIMORDIAL_SEA: case ABILITY_DESOLATE_LAND: case ABILITY_DELTA_STREAM:
    case ABILITY_SWIFT_SWIM: case ABILITY_CHLOROPHYLL: case ABILITY_SOLAR_POWER:
    case ABILITY_RAIN_DISH: case ABILITY_DRY_SKIN: case ABILITY_HYDRATION: case ABILITY_LEAF_GUARD:
    case ABILITY_SAND_RUSH: case ABILITY_SAND_FORCE: case ABILITY_SAND_VEIL:
    case ABILITY_SNOW_CLOAK: case ABILITY_ICE_BODY: case ABILITY_SLUSH_RUSH:
    case ABILITY_FORECAST: case ABILITY_FLOWER_GIFT: case ABILITY_ICE_FACE:
    case ABILITY_ELECTRIC_SURGE: case ABILITY_GRASSY_SURGE: case ABILITY_MISTY_SURGE: case ABILITY_PSYCHIC_SURGE:
    case ABILITY_SURGE_SURFER: case ABILITY_GRASS_PELT: case ABILITY_MIMICRY: case ABILITY_PROTOSYNTHESIS: case ABILITY_QUARK_DRIVE:
    case ABILITY_HADRON_ENGINE: case ABILITY_ORICHALCUM_PULSE: case ABILITY_SEED_SOWER:
    case ABILITY_CONDUCTION_ZONE:
    case ABILITY_DROPS_OF_GOD:
    case ABILITY_40_DAY_STORM:
    case ABILITY_FICKLE_FORECASTS:
    case ABILITY_ADAPTIVE_BUILD:
    case ABILITY_AMPED_BLOOM:
    case ABILITY_TIDAL_RULER:
    case ABILITY_PHOTOSYNTHETIC:
    case ABILITY_FROSTED_FUR:
    case ABILITY_SNOW_SIREN:
    case ABILITY_ICEBORN:
    case ABILITY_WINTERS_CARESS:
    case ABILITY_SHOCKBORN:
    case ABILITY_FLAMEBORN:
    case ABILITY_THUNDER_RUNNER:
    case ABILITY_MOUNTAIN_TITAN:
    case ABILITY_SOL_STRENGTH:
    case ABILITY_AQUA_ARTISTE:
    case ABILITY_SONIC_SANDRIDER:
    case ABILITY_DUST_TO_DUST:
    case ABILITY_SANDSTALKER:
    case ABILITY_FOREST_WEIRDING:
    case ABILITY_AMPED_UP:
    case ABILITY_AQUATIC_FORM:
    case ABILITY_PEAK_VOLTAGE:
    case ABILITY_HONED_HUNTER:
    case ABILITY_PRIMAL_PREDATOR:
    case ABILITY_FLORAL_HEALING:
    case ABILITY_YAOI_ON_ICE:
    case ABILITY_HARVEST:
    case ABILITY_OVERCOAT:
    case ABILITY_RAINBOW_RIDER:
    case ABILITY_BLACKENED_WINGS:
    case ABILITY_TORRENTIAL_TIDE:
    case ABILITY_DESSICATION:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 TryMatchmakerEntry(enum BattlerId battler)
{
    enum BattlerId target = GetOppositeBattler(battler);
    if (!CanThornsEmbraceInfatuate(target))
        return FALSE;
    gEffectBattler = target;
    gBattleScripting.moveEffect = MOVE_EFFECT_ATTRACT;
    gBattleScripting.battler = gBattlerAbility = battler;
    BattleScriptCall(BattleScript_AbilityStatusEffect);
    return TRUE;
}

bool32 TryPermafrostEntry(enum BattlerId battler)
{
    u32 targets = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
        if (IsBattlerPresent(target) && !IS_BATTLER_OF_TYPE(target, TYPE_ICE))
            targets |= 1u << target;
    return targets && StartTargetedEntryAbility(battler, ABILITY_PERMAFROST, targets, BattleScript_Permafrost);
}

bool32 TryAncientRubbleEntry(enum BattlerId battler)
{
    enum BattleSide side = GetBattlerSide(battler) ^ BIT_SIDE;
    u32 added = 0;
    if (!IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
    {
        PushHazardTypeToQueue(side, HAZARDS_STEALTH_ROCK);
        added |= 1;
    }
    if (gSideTimers[side].spikesAmount < 3)
    {
        if (!IsHazardOnSide(side, HAZARDS_SPIKES))
            PushHazardTypeToQueue(side, HAZARDS_SPIKES);
        gSideTimers[side].spikesAmount++;
        added |= 2;
    }
    if (!added)
        return FALSE;
    gBattleCommunication[MULTISTRING_CHOOSER] = added;
    gBattleScripting.battler = gBattlerAbility = battler;
    BattleScriptCall(BattleScript_AncientRubble);
    return TRUE;
}

bool32 TrySkyAdjudicatorEntry(enum BattlerId battler)
{
    ClearBattleWeather();
    gFieldTimers.terrain = B_TERRAIN_NONE;
    gFieldTimers.terrainTimer = gFieldTimers.terrainTimerTotal = 0;
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
    {
        gBattleMons[other].volatiles.terrainAbilityDone = FALSE;
        ResetParadoxTerrainStat(other);
    }
    return StartEntryAbilityScript(battler, ABILITY_SKY_ADJUDICATOR, BattleScript_SkyAdjudicator);
}

static bool32 IsCosmicEnigmaSpecies(enum Species species)
{
    return species == SPECIES_DEOXYS_NORMAL || species == SPECIES_DEOXYS_ATTACK
        || species == SPECIES_DEOXYS_DEFENSE || species == SPECIES_DEOXYS_SPEED || species == SPECIES_DEOXYS_COSMIC;
}

bool32 TryCosmicEnigma(enum BattlerId battler)
{
    if (!IsCosmicEnigmaSpecies(gBattleMons[battler].species) || gBattleMons[battler].volatiles.transformed)
        return FALSE;
    u32 turns = ++gBattleStruct->cosmicEnigmaTurns[battler];
    enum Species target = SPECIES_DEOXYS_COSMIC;
    if (turns < 3)
    {
        const enum Species forms[] = {SPECIES_DEOXYS_NORMAL, SPECIES_DEOXYS_ATTACK, SPECIES_DEOXYS_DEFENSE, SPECIES_DEOXYS_SPEED};
        enum Species choices[ARRAY_COUNT(forms)];
        u32 count = 0;
        for (u32 i = 0; i < ARRAY_COUNT(forms); i++)
            if (forms[i] != gBattleMons[battler].species)
                choices[count++] = forms[i];
        target = choices[RandomUniform(RNG_COSMIC_ENIGMA_FORM, 0, count - 1)];
    }
    gBattleStruct->cosmicEnigmaTarget[battler] = target;
    if (!TryBattleFormChange(battler, FORM_CHANGE_BATTLE_TURN_END, ABILITY_COSMIC_ENIGMA))
        return FALSE;
    gBattleScripting.battler = gBattlerAbility = battler;
    gBattleScripting.abilityPopupOverwrite = ABILITY_COSMIC_ENIGMA;
    RecordAbilityBattle(battler, GetBattlerAbility(battler));
    BattleScriptCall(BattleScript_BattlerFormChange);
    return TRUE;
}

bool32 IsAbyssalJawsMove(enum BattlerId battler, enum Move move)
{
    if (move == MOVE_NONE || move == MOVE_UNAVAILABLE || IsBattleMoveStatus(move)
     || gBattleMoveEffects[GetMoveEffect(move)].twoTurnEffect
     || gBattleMoveEffects[GetMoveEffect(move)].semiInvulnerableEffect)
        return FALSE;
    enum MoveTarget target = GetBattlerMoveTargetType(battler, move);
    return target == TARGET_SELECTED || target == TARGET_OPPONENT || target == TARGET_RANDOM;
}

void SetTrueAncientCategoryContext(enum BattlerId attacker, enum BattlerId defender, const enum Ability *abilities)
{
    enum Ability abilityAtk = abilities ? abilities[attacker] : GetBattlerAbility(attacker);
    enum Ability abilityDef = abilities ? abilities[defender] : GetBattlerAbility(defender);
    gBattleStruct->trueAncientSplit = abilityAtk == ABILITY_TRUE_ANCIENT || abilityDef == ABILITY_TRUE_ANCIENT;
}

bool32 CanMasterPuppetryRetarget(enum BattlerId holder, enum BattlerId attacker, enum Move move)
{
    if (!IsDoubleBattle() || !IsBattlerPresent(attacker)
     || !IsBattlerPresent(GetPartnerBattler(attacker))
     || GetBattlerPartyState(holder)->masterPuppetryUsed
     || gChosenActionByBattler[attacker] != B_ACTION_USE_MOVE
     || HasBattlerActedThisTurn(attacker) || move == MOVE_NONE || move == MOVE_UNAVAILABLE)
        return FALSE;
    enum MoveTarget target = GetBattlerMoveTargetType(attacker, move);
    enum Ability ability = GetBattlerAbility(attacker);
    return (target == TARGET_SELECTED || target == TARGET_SMART)
        && CanTargetBattler(attacker, GetPartnerBattler(attacker), move)
        && ability != ABILITY_STALWART && ability != ABILITY_PROPELLER_TAIL && ability != ABILITY_IMMOBILE_FEEDER
        && GetMoveEffect(move) != EFFECT_SNIPE_SHOT && GetMoveEffect(move) != EFFECT_SKY_DROP;
}

bool32 TryMasterPuppetryEntry(enum BattlerId battler)
{
    if (gBattleStruct->actionSwitchInMask & (1u << battler))
    {
        enum BattlerId opponent = GetOppositeBattler(battler);
        enum Move move = GetBattlerChosenMove(opponent);
        if (!CanMasterPuppetryRetarget(battler, opponent, move))
            return FALSE;
        GetBattlerPartyState(battler)->masterPuppetryUsed = TRUE;
        gBattleStruct->masterPuppetryTargets[opponent] = GetPartnerBattler(opponent) + 1;
        gBattleStruct->masterPuppetryMoves[opponent] = move;
        gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
        // This is a cost, not an attack or indirect damage: it can knock out its user.
        gBattleStruct->passiveHpUpdate[battler] = max(1, GetBattlerMaxHP(battler) / 2);
        BattleScriptCall(BattleScript_MasterPuppetry);
    }
    else
    {
        // The entry turn and the next turn. Initial entry consumes a tick in
        // FIRST_TURN_EVENTS_END, so only the first battle turn is redirected.
        gBattleStruct->masterPuppetryRedirectTurns[battler] = 2;
        gBattleScripting.battler = gBattlerAbility = battler;
        BattleScriptCall(BattleScript_PuppetryAttention);
    }
    return TRUE;
}

bool32 CanShiveringMessFrostbite(enum BattlerId source, enum BattlerId target, enum Ability targetAbility)
{
    if (!IsBattlerPresent(target))
        return FALSE;
    enum BattlerId savedAbilityBattler = gBattlerAbility;
    bool32 canFrostbite = CanSetNonVolatileStatus(source, target, ABILITY_SHIVERING_MESS, targetAbility, MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER);
    gBattlerAbility = savedAbilityBattler;
    return canFrostbite;
}

static bool32 TryFrigidFaceContact(enum BattlerId source, enum BattlerId target, enum Move move)
{
    if (source == target || !IsBattlerPresent(target)
     || gSpecialStatuses[gBattlerAttacker].attackerInParty
     || !IsBattlerTurnDamaged(gBattlerTarget, EXCLUDING_SUBSTITUTES)
     || CanBattlerAvoidContactEffects(gBattlerAttacker, gBattlerTarget, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
     || !CanSetNonVolatileStatus(source, target, ABILITY_FRIGID_FACE, GetBattlerAbility(target), MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER))
        return FALSE;
    gEffectBattler = target;
    gBattleScripting.battler = gBattlerAbility = source;
    gBattleScripting.moveEffect = MOVE_EFFECT_FROSTBITE;
    BattleScriptCall(BattleScript_AbilityStatusEffect);
    return TRUE;
}

bool32 TryPondshakerEntry(enum BattlerId battler)
{
    if (gBattleStruct->isSkyBattle)
        return FALSE;
    bool32 changed = FALSE;
    if (GetConfig(B_SPORT_TURNS) >= GEN_6)
    {
        if (!(gFieldStatuses & STATUS_FIELD_WATERSPORT))
        {
            gFieldStatuses |= STATUS_FIELD_WATERSPORT;
            gFieldTimers.waterSportTimer = GetBattleEffectDuration(battler, 5);
            changed = TRUE;
        }
        if (!(gFieldStatuses & STATUS_FIELD_MUDSPORT))
        {
            gFieldStatuses |= STATUS_FIELD_MUDSPORT;
            gFieldTimers.mudSportTimer = GetBattleEffectDuration(battler, 5);
            changed = TRUE;
        }
    }
    else
    {
        changed = !gBattleMons[battler].volatiles.waterSport || !gBattleMons[battler].volatiles.mudSport;
        gBattleMons[battler].volatiles.waterSport = gBattleMons[battler].volatiles.mudSport = TRUE;
    }
    if (!changed)
        return FALSE;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_PONDSHAKER;
    BattleScriptCall(BattleScript_Pondshaker);
    return TRUE;
}

bool32 IsHpDrainingMove(enum Move move)
{
    for (u32 i = 0; i < GetMoveAdditionalEffectCount(move); i++)
        if (GetMoveAdditionalEffectById(move, i)->moveEffect == MOVE_EFFECT_ABSORB)
            return TRUE;
    return FALSE;
}

u32 AbilityBattleEffects(enum AbilityEffect caseID, enum BattlerId battler, enum Ability ability, enum Move move, bool32 shouldAbilityTrigger)
{
    u32 effect = 0;
    enum Type moveType = 0;
    u32 side = 0;
    u32 i = 0, j = 0;
    u32 partner = 0;
    enum Species speciesForm = SPECIES_NONE;

    if (HasAnyBattleFlags(BATTLE_TYPE_SAFARI))
        return 0;

    if (gBattlerAttacker >= gBattlersCount)
        gBattlerAttacker = battler;

    if (ability)
        gLastUsedAbility = ability;
    else
        gLastUsedAbility = GetBattlerAbility(battler);

    if (move == MOVE_NONE)
        move = gCurrentMove;

    moveType = GetBattleMoveType(move);

    switch (caseID)
    {
    case ABILITYEFFECT_ON_FORM_CHANGE:
        switch (gLastUsedAbility)
        {
        case ABILITY_TERAFORM_ZERO:
            if (gBattleStruct->overworldWeatherPresent)
            {
                if (gFieldTimers.terrain != B_TERRAIN_NONE)
                    BattleScriptCall(BattleScript_ActivateTeraformZeroRemovesOnlyTerrain);
                else
                    BattleScriptCall(BattleScript_BlockedByOverworldWeather);
                effect++;
            }
            else if (gBattleWeather != WEATHER_NONE || gFieldTimers.terrain != B_TERRAIN_NONE)
            {
                BattleScriptCall(BattleScript_ActivateTeraformZero);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_ON_SWITCHIN:
        gBattleScripting.battler = battler;
        switch (gLastUsedAbility)
        {
        case ABILITY_TRACE:
            if (!HasApexAbility(battler) && !gBattleMons[battler].volatiles.traceActivated)
            {
                enum BattlerId chosenTarget;
                enum BattlerId target1;
                enum BattlerId target2;

                side = (GetBattlerSide(battler) ^ BIT_SIDE);
                target1 = GetBattlerAtPosition(side);
                target2 = GetBattlerAtPosition(side + BIT_FLANK);
                if (IsDoubleBattle())
                {
                    if (!HasApexAbility(target1) && !gAbilitiesInfo[gBattleMons[target1].ability].cantBeTraced && gBattleMons[target1].hp != 0
                        && !HasApexAbility(target2) && !gAbilitiesInfo[gBattleMons[target2].ability].cantBeTraced && gBattleMons[target2].hp != 0)
                        chosenTarget = GetBattlerAtPosition((RandomPercentage(RNG_TRACE, 50) * 2) | side), effect++;
                    else if (!HasApexAbility(target1) && !gAbilitiesInfo[gBattleMons[target1].ability].cantBeTraced && gBattleMons[target1].hp != 0)
                        chosenTarget = target1, effect++;
                    else if (!HasApexAbility(target2) && !gAbilitiesInfo[gBattleMons[target2].ability].cantBeTraced && gBattleMons[target2].hp != 0)
                        chosenTarget = target2, effect++;
                }
                else
                {
                    if (!HasApexAbility(target1) && !gAbilitiesInfo[gBattleMons[target1].ability].cantBeTraced && gBattleMons[target1].hp != 0)
                        chosenTarget = target1, effect++;
                }

                if (effect != 0)
                {
                    gBattleMons[battler].volatiles.traceActivated = TRUE;
                    if (GetBattlerHoldEffectIgnoreAbility(battler) == HOLD_EFFECT_ABILITY_SHIELD)
                        break;
                    BattleScriptCall(BattleScript_TraceActivates);
                    gBattleStruct->tracedAbility[battler] = gLastUsedAbility = gBattleMons[chosenTarget].ability;
                    RecordAbilityBattle(chosenTarget, gLastUsedAbility); // Record the opposing battler has this ability
                    PREPARE_MON_NICK_WITH_PREFIX_LOWER_BUFFER(gBattleTextBuff1, chosenTarget, gBattlerPartyIndexes[chosenTarget])
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff2, gLastUsedAbility)
                }
            }
            break;
        case ABILITY_IMPOSTER:
            if (gBattleStruct->battlerState[battler].switchIn)
            {
                enum BattlerId diagonalBattler = GetOppositeBattler(battler);
                if (IsDoubleBattle())
                    diagonalBattler = GetPartnerBattler(diagonalBattler);

                // Imposter only activates when the battler first switches in
                if (!gBattleMons[battler].volatiles.overwrittenAbility
                    && IsBattlerAlive(diagonalBattler)
                    && !gBattleMons[diagonalBattler].volatiles.substitute
                    && !gBattleMons[diagonalBattler].volatiles.transformed
                    && !gBattleMons[battler].volatiles.transformed
                    && gBattleStruct->illusion[diagonalBattler].state != ILLUSION_ON
                    && !IsSemiInvulnerable(diagonalBattler, EXCLUDE_COMMANDER))
                {
                    gEffectBattler = battler;
                    gBattleScripting.battler = diagonalBattler;
                    BattleScriptCall(BattleScript_ImposterActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_MOLD_BREAKER:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_MOLDBREAKER;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_TERAVOLT:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_TERAVOLT;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_TURBOBLAZE:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_TURBOBLAZE;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_SLOW_START:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.slowStartTimer = B_SLOW_START_TIMER;
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_SLOWSTART;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_CURIOUS_MEDICINE:
            if (shouldAbilityTrigger && IsDoubleBattle() && IsBattlerAlive(GetPartnerBattler(battler)))
            {
                enum BattlerId partner = GetPartnerBattler(battler);
                bool32 resetStats = TryResetBattlerStatChanges(partner);
                bool32 cureStatus = gBattleMons[partner].status1 & STATUS1_ANY;
                if (resetStats || cureStatus)
                {
                    gEffectBattler = partner;
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_CURIOUS_MEDICINE;
                    BattleScriptCall(resetStats ? BattleScript_CuriousMedicine : BattleScript_CuriousMedicineCure);
                    effect++;
                }
            }
            break;
        case ABILITY_PASTEL_VEIL:
            if (shouldAbilityTrigger)
            {
                gEffectBattler = battler;
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_PASTEL_VEIL;
                BattleScriptCall(BattleScript_PastelVeilActivates);
                effect++;
            }
            break;
        case ABILITY_ANTICIPATION:
            if (shouldAbilityTrigger)
            {
                struct DamageContext ctx = {0};
                uq4_12_t modifier = UQ_4_12(1.0);
                for (i = 0; i < gBattlersCount && effect == 0; i++)
                {
                    if (IsBattlerAlive(i) && !IsBattlerAlly(i, battler))
                    {
                        for (j = 0; j < MAX_MON_MOVES; j++)
                        {
                            move = gBattleMons[i].moves[j];
                            if (move == MOVE_NONE)
                                continue;
                            enum BattleMoveEffects moveEffect = GetMoveEffect(move);
                            moveType = GetBattleMoveType(move);

                            ctx.battlerAtk = i;
                            ctx.battlerDef = battler;
                            ctx.move = ctx.chosenMove = move;
                            ctx.moveType = moveType;
                            ctx.isAnticipation = TRUE;
                            modifier = CalcTypeEffectivenessMultiplier(&ctx);

                            if (modifier >= UQ_4_12(2.0) || moveEffect == EFFECT_OHKO)
                            {
                                PREPARE_MOVE_BUFFER(gBattleTextBuff1, move);
                                RecordKnownMove(i, move);
                                effect++;
                                break;
                            }
                        }
                    }
                }

                if (effect != 0)
                {
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_ANTICIPATION;
                    BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                }
            }
            break;
        case ABILITY_MENTAL_MASTER:
            if (shouldAbilityTrigger && !IsOpposingSideEmpty(battler))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_MentalMasterActivates);
                effect++;
            }
            break;
        case ABILITY_FRISK:
            if (shouldAbilityTrigger)
            {
                enum BattlerId battlerDef = B_BATTLER_0;

                for (battlerDef = B_BATTLER_0; battlerDef < gBattlersCount; battlerDef++)
                {
                    if (IsBattlerAlly(battler, battlerDef) || !IsBattlerAlive(battlerDef))
                        continue;
                    if (gBattleMons[battlerDef].item != ITEM_NONE)
                        break;
                }

                if (battlerDef == gBattlersCount)
                    break; // no item found

                gBattlerAbility = gEffectBattler = battler;
                BattleScriptCall(BattleScript_FriskActivates);
                effect++;
            }
            return effect; // Note: It returns effect as to not record the ability if Frisk does not activate.
        case ABILITY_FOREWARN:
            if (shouldAbilityTrigger && !IsOpposingSideEmpty(battler))
            {
                ForewarnChooseMove(battler);
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_FOREWARN;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_DOWNLOAD:
            if (shouldAbilityTrigger)
            {
                enum Stat statId = GetDownloadStat(battler);

                if (CompareStat(battler, statId, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                {
                    gEffectBattler = gBattlerAbility = battler;
                    SetStatChange(battler, statId, 1);
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_PRESSURE:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_PRESSURE;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_DARK_AURA:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_DARKAURA;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_FAIRY_AURA:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_FAIRYAURA;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_AURA_BREAK:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_AURABREAK;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_I_CHOOSE_YOU:
            if (shouldAbilityTrigger && TryIChooseYouEntry(battler))
                effect++;
            break;
        case ABILITY_COMATOSE:
            if (shouldAbilityTrigger)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_COMATOSE;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_SCREEN_CLEANER:
            if (shouldAbilityTrigger && TryRemoveScreens(battler))
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_SCREENCLEANER;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_SPICED_DREAMS:
            if (shouldAbilityTrigger && CanSpicedDreamsSleep(battler))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_SpicedDreamsActivates);
                effect++;
            }
            break;
        case ABILITY_NOBLESSE_OBLIGE:
        {
            enum BattlerId partner = GetPartnerBattler(battler);
            if (shouldAbilityTrigger && IsDoubleBattle() && IsBattlerAlive(partner)
             && (CompareStat(partner, STAT_DEF, MAX_STAT_STAGE, CMP_LESS_THAN, GetBattlerAbility(partner))
              || CompareStat(partner, STAT_SPDEF, MAX_STAT_STAGE, CMP_LESS_THAN, GetBattlerAbility(partner))))
            {
                gEffectBattler = partner;
                gBattleScripting.battler = gBattlerAbility = battler;
                SetStatChange(partner, STAT_DEF, 1);
                SetStatChange(partner, STAT_SPDEF, 1);
                BattleScriptCall(BattleScript_NoblesseObligeEntry);
                effect++;
            }
            break;
        }
        case ABILITY_VOODOO_STRENGTH:
            if (shouldAbilityTrigger && TryVoodooStrength(battler))
                effect++;
            break;
        case ABILITY_FICKLE_FORECASTS:
            if (shouldAbilityTrigger && TryFickleForecastsWeather(battler))
                effect++;
            break;
        case ABILITY_DROPS_OF_GOD:
        case ABILITY_DRIZZLE:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_RAIN, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_SAND_STREAM:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SANDSTORM, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_DROUGHT:
        case ABILITY_ORICHALCUM_PULSE:
        case ABILITY_FLAMEBORN:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SUN, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_SNOW_WARNING:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, GetConfig(B_SNOW_WARNING) >= GEN_9 ? BATTLE_WEATHER_SNOW : BATTLE_WEATHER_HAIL, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_YAOI_ON_ICE:
        case ABILITY_ICEBORN:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SNOW, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_WINTERS_CARESS:
            if (!shouldAbilityTrigger)
                break;
            if (gBattleWeather & B_WEATHER_SNOW)
            {
                gBattleStruct->pendingSwitchInAbilityMoves |= 1u << battler;
                effect++;
            }
            else if (TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SNOW, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_ELECTRIC_SURGE:
        case ABILITY_CONDUCTION_ZONE:
        case ABILITY_SHOCKBORN:
            if (!shouldAbilityTrigger)
                break;
            if (TryChangeBattleTerrain(battler, B_TERRAIN_ELECTRIC))
            {
                BattleScriptCall(BattleScript_ElectricSurgeActivates);
                effect++;
            }
            break;
        case ABILITY_STICKY_SPRAY:
            side = GetBattlerSide(battler) ^ BIT_SIDE;
            if (shouldAbilityTrigger && !IsHazardOnSide(side, HAZARDS_STICKY_WEB))
            {
                PushHazardTypeToQueue(side, HAZARDS_STICKY_WEB);
                gSideTimers[side].stickyWebBattlerId = battler;
                gSideTimers[side].stickyWebBattlerSide = GetBattlerSide(battler);
                gBattlerAbility = battler;
                gEffectBattler = GetOppositeBattler(battler);
                BattleScriptCall(BattleScript_StickySprayActivates);
                effect++;
            }
            break;
        case ABILITY_CHEMICAL_ODDITY:
            if (shouldAbilityTrigger)
            {
                u8 boosts[NUM_STATS];
                if (RollChemicalOddityBoosts(battler, boosts))
                {
                    for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                        if (boosts[stat])
                            SetStatChange(battler, stat, boosts[stat]);
                    gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_FURCHARGED:
            if (shouldAbilityTrigger && CompareStat(battler, STAT_SPDEF, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
            {
                SetStatChange(battler, STAT_SPDEF, 1);
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_SERENE_SKIES:
        case ABILITY_LIVING_CLOUD:
            if (shouldAbilityTrigger && !(gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_RAINBOW))
            {
                enum BattleSide side = GetBattlerSide(battler);
                gSideStatuses[side] |= SIDE_STATUS_RAINBOW;
                gSideTimers[side].rainbowTimer = GetBattleEffectDuration(battler, 4);
                BattleScriptCall(BattleScript_RainbowSkiesOnlyCreatesRainbow);
                effect++;
            }
            break;
        case ABILITY_PEOPLES_CHAMP:
            if (shouldAbilityTrigger)
            {
                for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                    SetStatChange(battler, stat, 1);
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_UMBRAL_WITCH:
            if (shouldAbilityTrigger && gBattleMons[battler].statStages[STAT_SPATK] < MAX_STAT_STAGE)
            {
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                SetStatChange(battler, STAT_SPATK, 2);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_TRAINING_PUPIL:
            if (shouldAbilityTrigger)
            {
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                SetStatChange(battler, STAT_ATK, 1);
                SetStatChange(battler, STAT_DEF, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_ROADRUNNIN:
            if (shouldAbilityTrigger && gBattleMons[battler].statStages[STAT_SPEED] < MAX_STAT_STAGE)
            {
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_BLAZING_RUSH:
            if (shouldAbilityTrigger)
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_BlazingRushActivates);
                effect++;
            }
            break;
        case ABILITY_TECHNICOLOR:
            if (shouldAbilityTrigger && TryTechnicolorTypeChange(battler))
            {
                BattleScriptCall(BattleScript_TechnicolorActivates);
                effect++;
            }
            break;
        case ABILITY_SHELL_INVERSION:
            if (shouldAbilityTrigger)
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_DEF, -1);
                SetStatChange(battler, STAT_SPDEF, -1);
                SetStatChange(battler, STAT_ATK, 1);
                SetStatChange(battler, STAT_SPATK, 1);
                SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_ROOTBOUND:
            if (shouldAbilityTrigger)
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_DEF, 1);
                SetStatChange(battler, STAT_SPDEF, 1);
                gBattleMons[battler].volatiles.root = TRUE;
                BattleScriptCall(BattleScript_RootboundActivates);
                effect++;
            }
            break;
        case ABILITY_MATCHMAKER:
            if (shouldAbilityTrigger && TryMatchmakerEntry(battler)) effect++;
            break;
        case ABILITY_ANCIENT_RUBBLE:
            if (shouldAbilityTrigger && TryAncientRubbleEntry(battler)) effect++;
            break;
        case ABILITY_PERMAFROST:
            if (shouldAbilityTrigger && TryPermafrostEntry(battler)) effect++;
            break;
        case ABILITY_JETSTREAM_RIDER:
            if (shouldAbilityTrigger && TryGracefulGlideEntry(battler)) effect++;
            break;
        case ABILITY_SKY_ADJUDICATOR:
            if (shouldAbilityTrigger && TrySkyAdjudicatorEntry(battler)) effect++;
            break;
        case ABILITY_MASTER_PUPPETRY:
            if (shouldAbilityTrigger && TryMasterPuppetryEntry(battler))
                effect++;
            break;
        case ABILITY_BELLS_OF_DEATH:
            if (shouldAbilityTrigger)
            {
                gBattleStruct->abilityEffectSource = battler;
                gBattleStruct->abilityEffectCursor = 0;
                gBattleStruct->messagePrinted = FALSE;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_BellsOfDeath);
                effect++;
            }
            break;
        case ABILITY_CALAMITY_HERALD:
            if (shouldAbilityTrigger && !gBattleStruct->meteoricWrathTimer)
            {
                gBattleStruct->calamityHeraldMeteor = TRUE;
                gBattleStruct->meteoricWrathTimer = 3;
                gBattleStruct->meteoricWrathBattler = battler;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_CalamityHerald);
                effect++;
            }
            break;
        case ABILITY_SHIVERING_MESS:
            if (shouldAbilityTrigger)
            {
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    if (!CanShiveringMessFrostbite(battler, target, GetBattlerAbility(target)))
                        continue;
                    BattleScriptCall(BattleScript_FrigidStareActivates);
                    effect++;
                    break;
                }
            }
            break;
        case ABILITY_PONDSHAKER:
            if (shouldAbilityTrigger && TryPondshakerEntry(battler))
                effect++;
            break;
        case ABILITY_FAN_THE_FLAMES:
            if (shouldAbilityTrigger && TryFanTheFlamesEntry(battler))
                effect++;
            break;
        case ABILITY_PEARL_POWER:
            if (shouldAbilityTrigger && TryPearlPower(battler, TRUE))
                effect++;
            break;
        case ABILITY_DIZZYING_DANCE:
            if (shouldAbilityTrigger && TryDizzyingDanceEntry(battler))
                effect++;
            break;
        case ABILITY_SAND_TRAP:
            if (shouldAbilityTrigger && TrySandTrapEntry(battler))
                effect++;
            break;
        case ABILITY_OTHERWORDLY:
        case ABILITY_THORNS_EMBRACE:
            if (shouldAbilityTrigger && TryThornsEmbraceEntry(battler))
                effect++;
            break;
        case ABILITY_LORD_OF_THE_SEA:
            if (shouldAbilityTrigger && TryLordOfTheSeaEntry(battler))
                effect++;
            break;
        case ABILITY_BLAZING_CALDERA:
            if (shouldAbilityTrigger && TryBlazingCalderaEntry(battler))
                effect++;
            break;
        case ABILITY_ILEX_WHIMSY:
            if (shouldAbilityTrigger)
            {
                side = GetBattlerSide(battler);
                u32 protections = SIDE_STATUS_MIST | SIDE_STATUS_SAFEGUARD | SIDE_STATUS_LUCKY_CHANT;
                if ((gSideStatuses[side] & protections) != protections)
                {
                    if (!(gSideStatuses[side] & SIDE_STATUS_MIST))
                        gSideTimers[side].mistTimer = 5;
                    if (!(gSideStatuses[side] & SIDE_STATUS_SAFEGUARD))
                        gSideTimers[side].safeguardTimer = 5;
                    if (!(gSideStatuses[side] & SIDE_STATUS_LUCKY_CHANT))
                        gSideTimers[side].luckyChantTimer = 5;
                    gSideStatuses[side] |= protections;
                    BattleScriptCall(BattleScript_IlexWhimsyActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_MIME_BOX:
            side = GetBattlerSide(battler);
            if (shouldAbilityTrigger
             && (gSideStatuses[side] & (SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHTSCREEN)) != (SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHTSCREEN))
            {
                BattleScriptCall(BattleScript_MimeBoxSetsScreens);
                effect++;
            }
            break;
        case ABILITY_LUNAR_MAGIC:
        case ABILITY_SOLAR_PULL:
        case ABILITY_GRAVITATION:
        case ABILITY_UNKNOWN_ORIGIN:
            if (shouldAbilityTrigger && !(gFieldStatuses & STATUS_FIELD_GRAVITY))
            {
                gFieldStatuses |= STATUS_FIELD_GRAVITY;
                gFieldTimers.gravityTimer = 5;
                BattleScriptCall(BattleScript_GravitationActivates);
                effect++;
            }
            break;
        case ABILITY_THUNDER_RUNNER:
            if (shouldAbilityTrigger && TryThunderRunnerTerrainBoost(battler))
                effect++;
            break;
        case ABILITY_PURIFYING_NOMAD:
            if (shouldAbilityTrigger && TryPurifyingNomadEntry(battler))
                effect++;
            break;
        case ABILITY_GOLDEN_RAINBOW:
            if (shouldAbilityTrigger && TryGoldenRainbowEntry(battler))
                effect++;
            break;
        case ABILITY_NAUGHTY_OR_NICE:
            if (shouldAbilityTrigger && TryNaughtyOrNiceEntry(battler))
                effect++;
            break;
        case ABILITY_GRACEFUL_GLIDE:
            if (shouldAbilityTrigger && TryGracefulGlideEntry(battler))
                effect++;
            break;
        case ABILITY_UNSTOPPABLE_ROLL:
            if (shouldAbilityTrigger && TryUnstoppableRollEntry(battler))
                effect++;
            break;
        case ABILITY_FOREST_WEIRDING:
            if (shouldAbilityTrigger && TryForestWeirdingEntry(battler))
                effect++;
            break;
        case ABILITY_COPYRIGHT_FRAUD:
            if (shouldAbilityTrigger && TryCopyrightFraudEntry(battler))
                effect++;
            break;
        case ABILITY_LON_LON_BRED:
            if (shouldAbilityTrigger && TryLonLonBredEntry(battler))
                effect++;
            break;
        case ABILITY_ENIGMA_CODE:
            if (shouldAbilityTrigger && !(gFieldStatuses & STATUS_FIELD_TRICK_ROOM))
            {
                gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
                gFieldTimers.trickRoomTimer = 1;
                BattleScriptCall(BattleScript_EnigmaCodeActivates);
                effect++;
            }
            break;
        case ABILITY_HADRON_ENGINE:
            if (!shouldAbilityTrigger)
                break;
            if (gFieldTimers.terrain == B_TERRAIN_ELECTRIC)
            {
                BattleScriptCall(BattleScript_HadronEngineActivatesInTerrain);
                effect++;
            }
            else if (TryChangeBattleTerrain(battler, B_TERRAIN_ELECTRIC))
            {
                BattleScriptCall(BattleScript_HadronEngineActivates);
                effect++;
            }
            break;
        case ABILITY_GRASSY_SURGE:
            if (!shouldAbilityTrigger)
                break;
            if (TryChangeBattleTerrain(battler, B_TERRAIN_GRASSY))
            {
                BattleScriptCall(BattleScript_GrassySurgeActivates);
                effect++;
            }
            break;
        case ABILITY_RAINBOW_RIDER:
        case ABILITY_MISTY_SURGE:
            if (!shouldAbilityTrigger)
                break;
            if (TryChangeBattleTerrain(battler, B_TERRAIN_MISTY))
            {
                BattleScriptCall(BattleScript_MistySurgeActivates);
                effect++;
            }
            break;
        case ABILITY_RAINBOW_SKIES:
            if (shouldAbilityTrigger)
            {
                enum BattleSide side = GetBattlerSide(battler);
                bool32 hasFieldEffects = gBattleWeather != B_WEATHER_NONE || gFieldTimers.terrain != B_TERRAIN_NONE;
                if (!(gSideStatuses[side] & SIDE_STATUS_RAINBOW))
                {
                    gSideStatuses[side] |= SIDE_STATUS_RAINBOW;
                    gSideTimers[side].rainbowTimer = 0;
                    BattleScriptCall(hasFieldEffects ? BattleScript_RainbowSkiesCreatesRainbow : BattleScript_RainbowSkiesOnlyCreatesRainbow);
                    effect++;
                }
                else if (hasFieldEffects)
                {
                    BattleScriptCall(BattleScript_RainbowSkiesClearsField);
                    effect++;
                }
            }
            break;
        case ABILITY_PSYCHIC_SURGE:
            if (!shouldAbilityTrigger)
                break;
            if (TryChangeBattleTerrain(battler, B_TERRAIN_PSYCHIC))
            {
                BattleScriptCall(BattleScript_PsychicSurgeActivates);
                effect++;
            }
            break;
        case ABILITY_HONED_HUNTER:
            if (shouldAbilityTrigger
             && (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, ability)
              || CompareStat(battler, STAT_ACC, MAX_STAT_STAGE, CMP_LESS_THAN, ability)))
            {
                SetStatChange(battler, STAT_ATK, 1);
                SetStatChange(battler, STAT_ACC, 1);
                BattleScriptCall(BattleScript_HonedHunterActivates);
                effect++;
            }
            break;
        case ABILITY_FRIGID_STARE:
            if (shouldAbilityTrigger)
            {
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    if (!CanFrigidStareFrostbite(battler, target, GetBattlerAbility(target)))
                        continue;
                    BattleScriptCall(BattleScript_FrigidStareActivates);
                    effect++;
                    break;
                }
            }
            break;
        case ABILITY_SICKENING_STENCH:
            if (shouldAbilityTrigger && !IsOpposingSideEmpty(battler))
            {
                bool32 hasTarget = FALSE;
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    if (IsBattlerAlly(battler, target) || !IsBattlerAlive(target)
                     || HasObliviousAbility(GetBattlerAbility(target)))
                        continue;
                    s32 stages = gBattleMons[target].status1 & (STATUS1_POISON | STATUS1_TOXIC_POISON) ? -2 : -1;
                    SetStatChange(target, STAT_DEF, stages);
                    SetStatChange(target, STAT_SPDEF, stages);
                    hasTarget = TRUE;
                }
                if (hasTarget)
                {
                    gEffectBattler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_SickeningStenchActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_GUARDIANS_GROWL:
        case ABILITY_INTIMIDATE:
        case ABILITY_FEROCIOUS_FANGS:
        case ABILITY_SCAREDY_MAW:
        case ABILITY_AERIAL_TERROR:
        case ABILITY_FURIOUS_CHARGE:
        case ABILITY_MINDLESS_RAMPAGE:
            if (shouldAbilityTrigger && !IsOpposingSideEmpty(battler))
            {
                gEffectBattler = battler;
                gBattleStruct->intimidateActivated = TRUE; // For Rattled and Adrenaline Orb.
                if (ability == ABILITY_GUARDIANS_GROWL)
                    gBattleStruct->guardiansGrowlRattled = 0;
                for (enum BattlerId i = 0; i < gBattlersCount; i++)
                {
                    if (IsBattlerAlly(battler, i) || !IsBattlerAlive(i))
                        continue;
                    SetStatChange(i, STAT_ATK, -1);
                    if (ability == ABILITY_GUARDIANS_GROWL)
                        SetStatChange(i, STAT_SPATK, -1);
                }
                BattleScriptCall(ability == ABILITY_GUARDIANS_GROWL ? BattleScript_GuardiansGrowlActivates : BattleScript_IntimidateActivates); // Sets a flag to check for intim failure. Similar abilities should use BattleScript_AbilityStatChange.
                effect++;
            }
            break;
        case ABILITY_TOXIC_DUST:
            if (shouldAbilityTrigger && TryToxicDustEntry(battler))
                effect++;
            break;
        case ABILITY_PROTECTIVE_POWER:
            if (shouldAbilityTrigger && CountHealthyTrainerMons(battler) == 1)
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_BLAZE_HERITAGE:
        case ABILITY_AQUA_HERITAGE:
            if (shouldAbilityTrigger)
            {
                bool32 blaze = ability == ABILITY_BLAZE_HERITAGE;
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, blaze ? STAT_ATK : STAT_DEF, 1);
                SetStatChange(battler, blaze ? STAT_SPEED : STAT_SPDEF, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_ABYSSAL_EMBRACE:
            if (shouldAbilityTrigger && IsBattlerPresent(GetOppositeBattler(battler)))
            {
                enum BattlerId target = GetOppositeBattler(battler);
                if (!gBattleMons[target].volatiles.abyssalEmbrace)
                {
                    // Store the source plus one; zero means no embrace. It is not Baton Passable.
                    gBattleMons[target].volatiles.abyssalEmbrace = battler + 1;
                    gEffectBattler = target;
                    gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_AbyssalEmbraceActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_SUCCULENT_TRAP:
            if (shouldAbilityTrigger && !IsOpposingSideEmpty(battler))
            {
                gBattleStruct->succulentTrapPoisonTargets = 0;
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    if (IsBattlerAlly(battler, target) || !IsBattlerAlive(target))
                        continue;
                    if (gBattleMons[target].statStages[STAT_EVASION] < DEFAULT_STAT_STAGE)
                        gBattleStruct->succulentTrapPoisonTargets |= 1u << target;
                    SetStatChange(target, STAT_EVASION, -1);
                }
                gEffectBattler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_SucculentTrapActivates);
                effect++;
            }
            break;
        case ABILITY_HONEY_GATHER:
            if (shouldAbilityTrigger && !GetBattlerPartyState(battler)->honeyGather && !IsOpposingSideEmpty(battler))
            {
                GetBattlerPartyState(battler)->honeyGather = TRUE;
                for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
                {
                    if (IsBattlerAlly(battler, foe) || !IsBattlerAlive(foe))
                        continue;
                    SetStatChange(foe, STAT_SPEED, -1);
                    SetStatChange(foe, STAT_EVASION, -1);
                }
                BattleScriptCall(BattleScript_HoneyGather);
                effect++;
            }
            break;
        case ABILITY_MAGICIAN:
            if (shouldAbilityTrigger && !(gFieldStatuses & STATUS_FIELD_MAGIC_ROOM))
            {
                gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
                gFieldTimers.magicRoomTimer = 5;
                BattleScriptCall(BattleScript_MagicShow);
                effect++;
            }
            break;
        case ABILITY_SUPERSWEET_SYRUP:
            if (shouldAbilityTrigger
             && !IsOpposingSideEmpty(battler))
            {
                gEffectBattler = battler;
                for (enum BattlerId i = 0; i < gBattlersCount; i++)
                {
                    if (IsBattlerAlly(battler, i) || !IsBattlerAlive(i))
                        continue;
                    SetStatChange(i, STAT_EVASION, -1);
                }
                BattleScriptCall(BattleScript_SupersweetSyrupActivates);
                effect++;
            }
            break;
        case ABILITY_CLOUD_NINE:
        case ABILITY_AIR_LOCK:
            if (shouldAbilityTrigger)
            {
                BattleScriptCall(BattleScript_AnnounceAirLockCloudNine);
                effect++;
            }
            break;
        case ABILITY_INTREPID_SWORD:
            if (shouldAbilityTrigger && !GetBattlerPartyState(battler)->intrepidSwordBoost)
            {
                if (GetConfig(B_INTREPID_SWORD) >= GEN_9)
                    GetBattlerPartyState(battler)->intrepidSwordBoost = TRUE;

                if (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                {
                    gEffectBattler = gBattlerAbility = battler;
                    SetStatChange(battler, STAT_ATK, 1);
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_DAUNTLESS_SHIELD:
            if (shouldAbilityTrigger && !GetBattlerPartyState(battler)->dauntlessShieldBoost)
            {
                if (GetConfig(B_DAUNTLESS_SHIELD) >= GEN_9)
                    GetBattlerPartyState(battler)->dauntlessShieldBoost = TRUE;

                if (CompareStat(battler, STAT_DEF, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                {
                    gEffectBattler = gBattlerAbility = battler;
                    SetStatChange(battler, STAT_DEF, 1);
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_WINDBORNE:
            if (shouldAbilityTrigger
             && (gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND)
             && CompareStat(battler, STAT_EVASION, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_EVASION, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_MONKEY_BUSINESS:
            if (shouldAbilityTrigger)
            {
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    if (CanMonkeyBusinessRemoveItem(battler, target, GetBattlerAbility(target), gBattleMons[target].item))
                    {
                        BattleScriptCall(BattleScript_MonkeyBusinessActivates);
                        effect++;
                        break;
                    }
                }
            }
            break;
        case ABILITY_WIND_RIDER:
            if (shouldAbilityTrigger
             && CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility)
             && gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND)
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_ATK, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_DESSICATION:
        case ABILITY_DESOLATE_LAND:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SUN_PRIMAL, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_TORRENTIAL_TIDE:
        case ABILITY_PRIMORDIAL_SEA:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_RAIN_PRIMAL, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_DELTA_STREAM:
            if (shouldAbilityTrigger && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_STRONG_WINDS, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_VESSEL_OF_RUIN:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.vesselOfRuin = TRUE;
                PREPARE_STAT_BUFFER(gBattleTextBuff1, STAT_SPATK);
                BattleScriptCall(BattleScript_RuinAbilityActivates);
                effect++;
            }
            break;
        case ABILITY_SWORD_OF_RUIN:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.swordOfRuin = TRUE;
                PREPARE_STAT_BUFFER(gBattleTextBuff1, STAT_DEF);
                BattleScriptCall(BattleScript_RuinAbilityActivates);
                effect++;
            }
            break;
        case ABILITY_TABLETS_OF_RUIN:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.tabletsOfRuin = TRUE;
                PREPARE_STAT_BUFFER(gBattleTextBuff1, STAT_ATK);
                BattleScriptCall(BattleScript_RuinAbilityActivates);
                effect++;
            }
            break;
        case ABILITY_BEADS_OF_RUIN:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.beadsOfRuin = TRUE;
                PREPARE_STAT_BUFFER(gBattleTextBuff1, STAT_SPDEF);
                BattleScriptCall(BattleScript_RuinAbilityActivates);
                effect++;
            }
            break;
        case ABILITY_SUPREME_OVERLORD:
            if (shouldAbilityTrigger)
            {
                gBattleMons[battler].volatiles.supremeOverlordCounter = min(5, gBattleStruct->faintCounter[GetBattlerTrainer(battler)]);
                if (gBattleMons[battler].volatiles.supremeOverlordCounter > 0)
                {
                    BattleScriptCall(BattleScript_SupremeOverlordActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_ZERO_TO_HERO:
            if (GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES) == SPECIES_PALAFIN_HERO
             && !GetBattlerPartyState(battler)->transformZeroToHero)
            {
                GetBattlerPartyState(battler)->transformZeroToHero = TRUE;
                BattleScriptCall(BattleScript_ZeroToHeroActivates);
                effect++;
            }
            break;
        case ABILITY_EMBODY_ASPECT_TEAL_MASK:
        case ABILITY_EMBODY_ASPECT_HEARTHFLAME_MASK:
        case ABILITY_EMBODY_ASPECT_WELLSPRING_MASK:
        case ABILITY_EMBODY_ASPECT_CORNERSTONE_MASK:
            if (shouldAbilityTrigger && !gBattleMons[battler].volatiles.embodyAspectActivated)
            {
                enum Stat stat;
                gBattleMons[battler].volatiles.embodyAspectActivated = TRUE;

                if (gLastUsedAbility == ABILITY_EMBODY_ASPECT_HEARTHFLAME_MASK)
                    stat = STAT_ATK;
                else if (gLastUsedAbility == ABILITY_EMBODY_ASPECT_WELLSPRING_MASK)
                    stat = STAT_SPDEF;
                else if (gLastUsedAbility == ABILITY_EMBODY_ASPECT_CORNERSTONE_MASK)
                    stat = STAT_DEF;
                else //ABILITY_EMBODY_ASPECT_TEAL_MASK
                    stat = STAT_SPEED;

                if (CompareStat(battler, stat, MAX_STAT_STAGE, CMP_EQUAL, gLastUsedAbility))
                    break;

                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, stat, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_SWITCH_IN_FORM_CHANGE:
        if (shouldAbilityTrigger && TryBattleFormChange(battler, FORM_CHANGE_BATTLE_HP_PERCENT_SEND_OUT, ability))
        {
            gBattleScripting.battler = battler;
            // To prevent the new form's ability from pop up
            gBattleScripting.abilityPopupOverwrite = ability;
            BattleScriptCall(BattleScript_BattlerFormChange);
            effect++;
        }
        break;
    case ABILITYEFFECT_ENDTURN:
        if (IsBattlerAlive(battler))
        {
            gBattlerAttacker = battler;
            switch (gLastUsedAbility)
            {
            case ABILITY_MATCHMAKER:
                if (IsBattlerPresent(GetOppositeBattler(battler)))
                {
                    gBattleStruct->apexDrainSource = battler;
                    gBattleStruct->apexDrainCursor = gBattleStruct->apexDrainHealing = 0;
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_MatchmakerDrain);
                    effect++;
                }
                break;
            case ABILITY_VOID_HORROR:
                gBattleStruct->apexDrainSource = battler;
                gBattleStruct->apexDrainCursor = gBattleStruct->apexDrainHealing = 0;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_VoidHorror);
                effect++;
                break;
            case ABILITY_COSMIC_ENIGMA:
                if (TryCosmicEnigma(battler)) effect++;
                break;
            case ABILITY_TALLY_ME_BANANA:
                if (gBattleStruct->bananaCount[battler] < 3)
                {
                    gBattleStruct->bananaCount[battler]++;
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_TallyMeBananaGrows);
                    effect++;
                }
                break;
            case ABILITY_PICKUP:
                if (gBattleMons[battler].item == ITEM_NONE
                 && PickupHasValidTarget(battler))
                {
                    gBattlerTarget = RandomUniformExcept(RNG_PICKUP, 0, gBattlersCount - 1, CantPickupItem);
                    gLastUsedItem = GetBattlerPartyState(gBattlerTarget)->usedHeldItem;
                    BattleScriptCall(BattleScript_PickupActivates);
                    effect++;
                }
                break;
            case ABILITY_VOODOO_STRENGTH:
                if (TryVoodooStrength(battler))
                    effect++;
                break;
            case ABILITY_FICKLE_FORECASTS:
                if (TryFickleForecastsWeather(battler))
                    effect++;
                break;
            case ABILITY_TECHNICOLOR:
                if (TryTechnicolorTypeChange(battler))
                {
                    BattleScriptCall(BattleScript_TechnicolorActivates);
                    effect++;
                }
                break;
            case ABILITY_INFINITE_STASH:
                gLastUsedItem = GetInfiniteStashEndTurnBerry(battler, TRUE);
                if (gLastUsedItem != ITEM_NONE)
                {
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_InfiniteStashEatsBerry);
                    effect++;
                }
                break;
            case ABILITY_HARVEST:
                if ((IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_SUN) || RandomPercentage(RNG_HARVEST, 50))
                 && gBattleMons[battler].item == ITEM_NONE
                 && GetItemPocket(GetBattlerPartyState(battler)->usedHeldItem) == POCKET_BERRIES)
                {
                    gLastUsedItem = GetBattlerPartyState(battler)->usedHeldItem;
                    BattleScriptCall(BattleScript_HarvestActivates);
                    effect++;
                }
                break;
            case ABILITY_HANGER_ATTACK:
                if (!IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    SetHealAmount(battler, GetBattlerMaxHP(battler) / 16);
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_SOL_STRENGTH:
            case ABILITY_PHOTOSYNTHETIC:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_SUN)
                 && !IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    SetHealAmount(battler, GetBattlerMaxHP(battler) / 8);
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_ICE_BODY:
            case ABILITY_FROSTED_FUR:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), ability == ABILITY_FROSTED_FUR ? B_WEATHER_SNOW : B_WEATHER_ICY_ANY)
                 && !IsBattlerAtMaxHp(battler)
                 && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERGROUND
                 && gBattleMons[battler].volatiles.semiInvulnerable != STATE_UNDERWATER
                 && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    BattleScriptCall(BattleScript_IceBodyHeal);
                    SetHealAmount(battler, GetBattlerMaxHP(battler) / (ability == ABILITY_ICE_BODY ? 8 : 16));
                    effect++;
                }
                break;
            case ABILITY_DROPS_OF_GOD:
                if (!IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_RAIN))
                    goto SOLAR_POWER_HP_DROP;
                if (!IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    SetHealAmount(battler, GetBattlerMaxHP(battler) / 8);
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_DRY_SKIN:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_SUN))
                    goto SOLAR_POWER_HP_DROP;
            // Dry Skin works similarly to Rain Dish in Rain
                [[fallthrough]];
            case ABILITY_AQUA_ARTISTE:
            case ABILITY_RAIN_DISH:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_RAIN)
                 && !IsBattlerAtMaxHp(battler)
                 && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    s32 healAmount = gLastUsedAbility == ABILITY_AQUA_ARTISTE ? 16 : 8;
                    SetHealAmount(battler, GetBattlerMaxHP(battler) / healAmount);
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_HYDRATION:
            case ABILITY_TIDAL_RULER:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_RAIN)
                 && gBattleMons[battler].status1 & STATUS1_ANY)
                {
                    goto ABILITY_HEAL_MON_STATUS;
                }
                break;
            case ABILITY_SHED_SKIN:
                if ((gBattleMons[battler].status1 & STATUS1_ANY)
                 && (GetConfig(B_ABILITY_TRIGGER_CHANCE) == GEN_4 ? RandomPercentage(RNG_SHED_SKIN, 30) : RandomChance(RNG_SHED_SKIN, 1, 3)))
                {
                ABILITY_HEAL_MON_STATUS:
                    if (gBattleMons[battler].status1 & (STATUS1_POISON | STATUS1_TOXIC_POISON))
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_POISON;
                    if (gBattleMons[battler].status1 & STATUS1_SLEEP)
                    {
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_SLEEP;
                        TryDeactivateSleepClause(battler, gBattlerPartyIndexes[battler]);
                    }
                    if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_PARALYSIS;
                    if (gBattleMons[battler].status1 & STATUS1_BURN)
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_BURN;
                    if (gBattleMons[battler].status1 & STATUS1_FREEZE)
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_FREEZE;
                    if (gBattleMons[battler].status1 & STATUS1_FROSTBITE)
                        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_FROSTBITE;

                    gBattleMons[battler].status1 = 0;
                    gBattleMons[battler].volatiles.nightmare = FALSE;
                    gBattleScripting.battler = battler;
                    BattleScriptCall(BattleScript_ShedSkinActivates);
                    BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0, 4, &gBattleMons[battler].status1);
                    MarkBattlerForControllerExec(battler);
                    effect++;
                }
                break;
            case ABILITY_BLAZING_GLORY:
            {
                u32 damage = max(1, GetBattlerMaxHP(battler) / 6);
                gBattleScripting.battler = gEffectBattler = gBattlerAbility = battler;
                SetPassiveDamageAmount(battler, damage);
                // Fainting holders cannot receive boosts or offer them to Opportunist.
                if (damage < gBattleMons[battler].hp)
                {
                    if (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                        SetStatChange(battler, STAT_ATK, 1);
                    if (CompareStat(battler, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                        SetStatChange(battler, STAT_SPATK, 1);
                    if (CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                        SetStatChange(battler, STAT_SPEED, 1);
                }
                BattleScriptCall(BattleScript_BlazingGloryActivates);
                effect++;
                break;
            }
            case ABILITY_HYPERENERGETIC:
            case ABILITY_SPEED_BOOST:
                if (CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility) && !BattlerJustSwitchedIn(battler))
                {
                    gEffectBattler = gBattlerAbility = battler;
                    SetStatChange(battler, STAT_SPEED, 1);
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
                break;
            case ABILITY_PEARL_POWER:
                if (TryPearlPower(battler, FALSE))
                    effect++;
                break;
            case ABILITY_PONDSHAKER:
                if (IsPondshakerSportActive(battler) && !IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    SetHealAmount(battler, max(1, GetBattlerMaxHP(battler) / 4));
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_DREAMS_OF_BEAUTY:
                if (gBattleMons[battler].status1 & STATUS1_SLEEP)
                {
                    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
                        if (CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                            SetStatChange(battler, stat, 1);
                    if (gSpecialStatuses[battler].statStageAmount)
                    {
                        gEffectBattler = gBattleScripting.battler = gBattlerAbility = battler;
                        BattleScriptCall(BattleScript_AbilityStatChange);
                        effect++;
                    }
                }
                break;
            case ABILITY_SANDSTALKER:
                if ((GetWeather() & B_WEATHER_SANDSTORM) && !IsBattlerAtMaxHp(battler) && !gBattleMons[battler].volatiles.healBlockTimer)
                {
                    SetHealAmount(battler, max(1, GetBattlerMaxHP(battler) / 8));
                    BattleScriptCall(BattleScript_AbilityHpHeal);
                    effect++;
                }
                break;
            case ABILITY_SHINING_SIGNAL:
            case ABILITY_STIM_SCENT:
                if (TryShiningSignalOrStimScent(battler, gLastUsedAbility))
                    effect++;
                break;
            case ABILITY_NECTAR_HOARDER:
                if (TryNectarHoarder(battler))
                    effect++;
                break;
            case ABILITY_MOODY:
                {
                    enum Stat stat = STAT_ATK;
                    u32 validToRaise = 0, validToLower = 0;
                    u32 statsNum = GetConfig(B_MOODY_ACC_EVASION) >= GEN_8 ? NUM_STATS : NUM_BATTLE_STATS;

                    for (stat = STAT_ATK; stat < statsNum; stat++)
                    {
                        if (CompareStat(battler, stat, MIN_STAT_STAGE, CMP_GREATER_THAN, gLastUsedAbility))
                            validToLower |= 1u << stat;
                        if (CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                            validToRaise |= 1u << stat;
                    }

                    if (validToRaise) // Find stat to raise
                    {
                        stat = RandomUniformExcept(RNG_MOODY_INCREASE, STAT_ATK, statsNum - 1, MoodyCantRaiseStat);
                        SetStatChange(battler, stat, 2);
                        validToLower &= ~(1u << stat); // Can't lower the same stat as raising.
                    }
                    if (validToLower) // Find stat to lower
                    {
                        // MoodyCantLowerStat already checks that both stats are different
                        stat = RandomUniformExcept(RNG_MOODY_DECREASE, STAT_ATK, statsNum - 1, MoodyCantLowerStat);
                        SetStatChange(battler, stat, -1);
                    }

                    gEffectBattler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
                break;
            case ABILITY_TRUANT:
                if (GetConfig(B_TRUANT) <= GEN_4)
                    gBattleMons[battler].volatiles.truantToggle ^= 1;
                break;
            case ABILITY_SLOW_START:
                if (gBattleMons[battler].volatiles.slowStartTimer > 0 && --gBattleMons[battler].volatiles.slowStartTimer == 0)
                {
                    BattleScriptCall(BattleScript_SlowStartEnds);
                    effect++;
                }
                break;
            case ABILITY_BAD_DREAMS:
                BattleScriptCall(BattleScript_BadDreamsActivates);
                effect++;
                break;
            case ABILITY_SOLAR_POWER:
                if (IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), GetWeather(), B_WEATHER_SUN))
                {
                SOLAR_POWER_HP_DROP:
                    SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 8);
                    BattleScriptCall(BattleScript_SolarPowerActivates);
                    effect++;
                }
                break;
            case ABILITY_HEALER:
                gBattleScripting.battler = GetPartnerBattler(battler);
                if (IsBattlerAlive(gBattleScripting.battler)
                 && gBattleMons[gBattleScripting.battler].status1 & STATUS1_ANY
                 && RandomPercentage(RNG_HEALER, 30))
                {
                    BattleScriptCall(BattleScript_HealerActivates);
                    effect++;
                }
                break;
            case ABILITY_BALL_FETCH:
                if (!HasAnyBattleFlags(BATTLE_TYPE_RAID)
                 && gBattleMons[battler].item == ITEM_NONE
                 && gBattleResults.catchAttempts[ItemIdToBallId(gLastUsedBall)] >= 1
                 && !gHasFetchedBall)
                {
                    gLastUsedItem = gLastUsedBall;
                    gBattleScripting.battler = battler;
                    gBattleMons[battler].item = gLastUsedItem;
                    BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_HELDITEM_BATTLE, 0, 2, &gLastUsedItem);
                    MarkBattlerForControllerExec(battler);
                    gHasFetchedBall = TRUE;
                    BattleScriptCall(BattleScript_BallFetch);
                    effect++;
                }
                break;
            case ABILITY_CUD_CHEW:
                if (gBattleMons[battler].volatiles.cudChewTimer > 0 && --gBattleMons[battler].volatiles.cudChewTimer == 0)
                {
                    gBattleScripting.battler = battler;
                    gLastUsedItem = GetBattlerPartyState(battler)->usedHeldItem;
                    GetBattlerPartyState(battler)->usedHeldItem = ITEM_NONE;
                    BattleScriptCall(BattleScript_CudChewActivates);
                    effect++;
                }
                break;
            default:
                break;
            }
        }
        break;
    case ABILITYEFFECT_COLOR_CHANGE:
        switch (gLastUsedAbility)
        {
        case ABILITY_COLOR_CHANGE:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !IS_BATTLER_OF_TYPE(battler, moveType)
             && move != MOVE_STRUGGLE
             && moveType != TYPE_STELLAR
             && moveType != TYPE_MYSTERY)
            {
                gEffectBattler = gBattlerAbility = battler;
                SET_BATTLER_TYPE(battler, moveType);
                PREPARE_TYPE_BUFFER(gBattleTextBuff1, moveType);
                BattleScriptCall(BattleScript_ColorChangeActivates);
                effect++;
            }
            break;
        case ABILITY_BERSERK:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && HadMoreThanHalfHpNowDoesnt(battler)
             && CompareStat(battler, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_SPATK, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_ANGER_SHELL:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && HadMoreThanHalfHpNowDoesnt(battler))
            {
                gEffectBattler = gBattlerAbility = battler;
                if (CompareStat(battler, STAT_DEF, MIN_STAT_STAGE, CMP_GREATER_THAN, ABILITY_NONE))
                    SetStatChange(battler, STAT_DEF, -1);

                if (CompareStat(battler, STAT_SPDEF, MIN_STAT_STAGE, CMP_GREATER_THAN, ABILITY_NONE))
                    SetStatChange(battler, STAT_SPDEF, -1);

                if (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_NONE))
                    SetStatChange(battler, STAT_ATK, 1);

                if (CompareStat(battler, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_NONE))
                    SetStatChange(battler, STAT_SPATK, 1);

                if (CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_NONE))
                    SetStatChange(battler, STAT_SPEED, 1);

                if (gSpecialStatuses[battler].statStageAmount > 0)
                    BattleScriptCall(BattleScript_AbilityStatChange);
                else // Not sure if there is an actual ability popup in this case
                    BattleScriptCall(BattleScript_AbilityPopUp);

                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_MOVE_END: // Think contact abilities.
        switch (gLastUsedAbility)
        {
        case ABILITY_PEAK_VOLTAGE:
            if (!gBattleStruct->unableToUseMove
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && moveType == TYPE_ELECTRIC)
            {
                for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                {
                    if (CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
                        SetStatChange(battler, stat, 1);
                }
                if (gSpecialStatuses[battler].statStageAmount > 0)
                {
                    gEffectBattler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_JUSTIFIED:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && moveType == TYPE_DARK
             && (gBattleMons[battler].statStages[STAT_ATK] < MAX_STAT_STAGE
              || gBattleMons[battler].statStages[STAT_SPATK] < MAX_STAT_STAGE))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_ATK, 1);
                SetStatChange(battler, STAT_SPATK, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_RATTLED:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && (moveType == TYPE_DARK || moveType == TYPE_BUG || moveType == TYPE_GHOST)
             && CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_FRIGID_FACE:
            if (TryFrigidFaceContact(battler, gBattlerAttacker, move))
                effect++;
            break;
        case ABILITY_PEARL_TRAP:
            if (gBattlerAttacker != battler && IsBattlerPresent(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && !HasMagicGuardAbility(GetBattlerAbility(gBattlerAttacker)))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                SetPassiveDamageAmount(gBattlerAttacker, max(1, GetBattlerMaxHP(gBattlerAttacker) / 4));
                BattleScriptCall(BattleScript_AftermathDmg);
                effect++;
            }
            break;
        case ABILITY_RUBBER_BLUBBER:
            if (gBattlerAttacker != battler && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerPresent(gBattlerAttacker) && IsBattleMovePhysical(move)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && gBattleStruct->rubberBlubberHpLost[battler]
             && !HasMagicGuardAbility(GetBattlerAbility(gBattlerAttacker)))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                SetPassiveDamageAmount(gBattlerAttacker, max(1, gBattleStruct->rubberBlubberHpLost[battler] / 2));
                gBattleStruct->rubberBlubberHpLost[battler] = 0;
                BattleScriptCall(BattleScript_AftermathDmg);
                effect++;
            }
            break;
        case ABILITY_SILK_SPRAYER:
            if (!IsBattlerAlly(gBattlerAttacker, battler)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && TrySilkSprayer(battler))
                effect++;
            break;
        case ABILITY_BOULDER_BREAKER:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler) && moveType == TYPE_ROCK
             && !gBattleMons[battler].volatiles.boulderBreakerBoosted)
            {
                gBattleMons[battler].volatiles.boulderBreakerBoosted = TRUE;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_BoulderBreakerBoost);
                effect++;
            }
            break;
        case ABILITY_STAMINA:
            if (gBattlerAttacker != battler
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && CompareStat(battler, STAT_DEF, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_DEF, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_WEAK_ARMOR:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && IsBattleMovePhysical(gCurrentMove)
             && (CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility) // Don't activate if both Speed and Defense cannot be raised.
               || CompareStat(battler, STAT_DEF, MIN_STAT_STAGE, CMP_GREATER_THAN, gLastUsedAbility)))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_DEF, -1);
                if (GetConfig(B_WEAK_ARMOR_SPEED) >= GEN_7)
                    SetStatChange(battler, STAT_SPEED, 2);
                else
                    SetStatChange(battler, STAT_SPEED, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_NINE_TAIL_LEGEND:
            if (!gBattleStruct->unableToUseMove
             && !IsBattlerAlly(gBattlerAttacker, battler)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
            {
                bool32 futureAttack = GetMoveEffect(move) == EFFECT_FUTURE_SIGHT;
                enum BattleTrainer trainer = GetBattlerTrainer(gBattlerAttacker);
                enum PartySlot partyIndex = futureAttack ? gBattleStruct->futureSight[battler].partyIndex : gBattlerPartyIndexes[gBattlerAttacker];
                struct NineTailLegendState *state = &gBattleStruct->nineTailLegend[trainer][partyIndex];
                u32 holderBit = 1u << (GetBattlerTrainer(battler) * PARTY_SIZE + gBattlerPartyIndexes[battler]);
                if (!(state->triggeredHolders & holderBit))
                {
                    enum Move sealedMove = futureAttack ? move : gChosenMove;
                    state->triggeredHolders |= holderBit;
                    bool32 alreadySealed = FALSE;
                    for (u32 index = 0; index < state->disabledCount; index++)
                        if (state->disabledMoves[index] == sealedMove)
                            alreadySealed = TRUE;
                    // Struggle must remain usable even if every regular move is sealed.
                    if (sealedMove != MOVE_NONE && sealedMove != MOVE_STRUGGLE && !alreadySealed
                     && state->disabledCount < ARRAY_COUNT(state->disabledMoves))
                    {
                        state->disabledMoves[state->disabledCount++] = sealedMove;
                        gBattleStruct->hasNineTailLegendSeals = TRUE;
                        gBattleScripting.battler = gBattlerAbility = battler;
                        PREPARE_MOVE_BUFFER(gBattleTextBuff1, sealedMove);
                        PREPARE_MON_NICK_WITH_PREFIX_BUFFER(gBattleTextBuff2, gBattlerAttacker, partyIndex);
                        BattleScriptCall(BattleScript_NineTailLegendActivates);
                        effect++;
                    }
                }
            }
            break;
        case ABILITY_CURSED_BODY:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && GetMoveEffect(move) != EFFECT_FUTURE_SIGHT
             && gBattleMons[gBattlerAttacker].volatiles.disabledMove == MOVE_NONE
             && IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && !IsAbilityOnSide(gBattlerAttacker, ABILITY_AROMA_VEIL)
             && gChosenMove != MOVE_STRUGGLE
             && RandomPercentage(RNG_CURSED_BODY, 30))
            {
                gBattleMons[gBattlerAttacker].volatiles.disabledMove = gChosenMove;
                gBattleMons[gBattlerAttacker].volatiles.disableTimer = B_DISABLE_TIMER;
                PREPARE_MOVE_BUFFER(gBattleTextBuff1, gChosenMove);
                BattleScriptCall(BattleScript_CursedBodyActivates);
                effect++;
            }
            break;
        case ABILITY_LINGERING_AROMA:
        case ABILITY_MUMMY:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && gBattleMons[gBattlerAttacker].ability != ability
             && !HasApexAbility(gBattlerAttacker)
             && !HasApexAbility(battler)
             && !gAbilitiesInfo[gBattleMons[gBattlerAttacker].ability].cantBeSuppressed)
            {
                if (GetBattlerHoldEffectIgnoreAbility(gBattlerAttacker) == HOLD_EFFECT_ABILITY_SHIELD)
                {
                    RecordItemEffectBattle(gBattlerAttacker, HOLD_EFFECT_ABILITY_SHIELD);
                    break;
                }

                RemoveAbilityFlags(gBattlerAttacker);
                gBattleScripting.battler = battler;
                gLastUsedAbility = gBattleMons[gBattlerAttacker].ability;
                OverwriteBattlerAbility(gBattlerAttacker, gBattleMons[battler].ability);
                BattleScriptCall(BattleScript_MummyActivates);
                effect++;
                break;
            }
            break;
        case ABILITY_WANDERING_SPIRIT:
            if (IsBattlerAlive(gBattlerAttacker)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && !HasApexAbility(gBattlerAttacker)
             && !HasApexAbility(battler)
             && !gAbilitiesInfo[gBattleMons[gBattlerAttacker].ability].cantBeSwapped)
            {
                if (GetBattlerHoldEffectIgnoreAbility(gBattlerAttacker) == HOLD_EFFECT_ABILITY_SHIELD)
                {
                    RecordItemEffectBattle(gBattlerAttacker, HOLD_EFFECT_ABILITY_SHIELD);
                    break;
                }
                if (GetBattlerHoldEffectIgnoreAbility(battler) == HOLD_EFFECT_ABILITY_SHIELD)
                {
                    RecordItemEffectBattle(battler, HOLD_EFFECT_ABILITY_SHIELD);
                    break;
                }

                RemoveAbilityFlags(gBattlerAttacker);
                gBattleScripting.battler = battler;
                gLastUsedAbility = gBattleMons[gBattlerAttacker].ability;
                OverwriteBattlerAbility(gBattlerAttacker, gBattleMons[battler].ability);
                OverwriteBattlerAbility(battler, gLastUsedAbility);
                BattleScriptCall(BattleScript_WanderingSpiritActivates);
                effect++;
                break;
            }
            break;
        case ABILITY_ANGER_POINT:
            if (gSpecialStatuses[battler].criticalHit
             && IsBattlerTurnDamaged(battler, GetConfig(B_UPDATED_ABILITY_DATA) <= GEN_4 ? INCLUDING_SUBSTITUTES : EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_ATK, MAX_STAT_STAGE);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_GLORIOUS_MANE:
            if (!gProtectStructs[battler].gloriousManeProtectedHit)
                break;
            [[fallthrough]];
        case ABILITY_GOOEY:
        case ABILITY_TANGLING_HAIR:
        case ABILITY_TANGLEVINES:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !gBattleStruct->unableToUseMove)
            {
                struct BattleCalcValues cv = {
                    .battlerAtk = battler,
                    .battlerDef = gBattlerAttacker,
                    .move = MOVE_NONE,
                };

                for (enum BattlerId i = 0; i < gBattlersCount; i++)
                {
                    cv.abilities[i] = GetBattlerAbility(i);
                    cv.holdEffects[i] = GetBattlerHoldEffect(i);
                }

                struct StatChange st = {
                    .onlyChecking = TRUE,
                };

                struct StatStages change = {
                    .stat = STAT_SPEED,
                    .stage = -1,
                };

                st.statStageQueue = &change;
                st.statStageAmount = 1;

                if (CanBattlerAvoidContactEffects(gBattlerAttacker, battler, cv.abilities[gBattlerAttacker], cv.holdEffects[gBattlerAttacker], move))
                    break;

                bool32 canLowerSpeed = TryStatChange(&cv, &st) == STAT_CHANGE_WORKED
                    || cv.abilities[gBattlerAttacker] == ABILITY_MIRROR_ARMOR;
                bool32 tanglevines = ability == ABILITY_TANGLEVINES;
                bool32 canEntangle = tanglevines && (CanApplyLeechSeed(gBattlerAttacker)
                    || (IsBattlerAlive(battler) && CanApplyMeanLook(gBattlerAttacker)));

                if (canLowerSpeed || canEntangle)
                {
                    gEffectBattler = gBattlerAbility = battler;
                    if (canLowerSpeed)
                        SetStatChange(gBattlerAttacker, STAT_SPEED, -1);
                    if (tanglevines)
                        BattleScriptCall(canLowerSpeed ? BattleScript_TanglevinesStatChange : BattleScript_TanglevinesActivates);
                    else
                        BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_UNBROKEN_STONE:
            side = GetBattlerSide(gBattlerAttacker);
            if (battler != gBattlerAttacker
             && !gBattleStruct->unableToUseMove && !gBattleStruct->isSkyBattle
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !IsHazardOnSide(side, HAZARDS_STEALTH_ROCK)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move))
            {
                PushHazardTypeToQueue(side, HAZARDS_STEALTH_ROCK);
                gBattleScripting.battler = gBattlerAbility = battler;
                SaveBattlerTarget(gBattlerTarget);
                gBattlerTarget = gBattlerAttacker;
                BattleScriptCall(BattleScript_UnbrokenStoneStealthRock);
                effect++;
            }
            break;
        case ABILITY_FROZEN_SHRAPNEL:
            side = GetBattlerSide(battler) ^ BIT_SIDE;
            if (!gBattleStruct->unableToUseMove
             && !gBattleStruct->isSkyBattle
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && gSideTimers[side].frigidSpikesAmount < 3
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move))
            {
                PushHazardTypeToQueue(side, HAZARDS_FRIGID_SPIKES);
                gSideTimers[side].frigidSpikesAmount++;
                gBattleScripting.battler = battler;
                SaveBattlerTarget(gBattlerTarget);
                gBattlerTarget = GetOppositeBattler(battler);
                BattleScriptCall(BattleScript_FrozenShrapnelActivates);
                effect++;
            }
            break;
        case ABILITY_SERPENTS_RETORT:
            if (battler != gBattlerAttacker
             && IsBattlerAlive(battler) && IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && !gBattleStruct->unableToUseMove
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
            {
                u32 damage = GetSerpentsRetortDamage(gBattlerAttacker);
                if (damage != 0)
                {
                    gBattleScripting.battler = gBattlerAbility = battler;
                    SetPassiveDamageAmount(gBattlerAttacker, damage);
                    BattleScriptCall(BattleScript_SerpentsRetortActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_ROUGH_SKIN:
        case ABILITY_IRON_BARBS:
        case ABILITY_SCALY_SCRAPPER:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move))
            {
                if (!IsAbilityAndRecord(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), ABILITY_MAGIC_GUARD))
                {
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    SetPassiveDamageAmount(gBattlerAttacker, GetBattlerMaxHP(gBattlerAttacker) / (B_ROUGH_SKIN_DMG >= GEN_4 ? 8 : 16));
                    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_HURT;
                    BattleScriptCall(BattleScript_RoughSkinActivates);
                }
                else
                {
                    BattleScriptCall(BattleScript_AbilityPopUp);
                }
                effect++;
            }
            break;
        case ABILITY_AFTERMATH:
            if (!IsBattlerUnaffectedByMove(battler)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && !IsBattlerAlive(battler)
             && IsBattlerAlive(gBattlerAttacker)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move))
            {
                enum BattlerId dampBattler = IsAbilityOnField(ABILITY_DAMP);
                if (dampBattler)
                {
                    gBattleScripting.battler = dampBattler - 1;
                    BattleScriptCall(BattleScript_DampPreventsAftermath);
                }
                else
                {
                    gBattleScripting.battler = battler;
                    SetPassiveDamageAmount(gBattlerAttacker, GetBattlerMaxHP(gBattlerAttacker) / 4);
                    BattleScriptCall(BattleScript_AftermathDmg);
                }
                effect++;
            }
            break;
        case ABILITY_INNARDS_OUT:
            if (!IsBattlerUnaffectedByMove(battler)
             && !IsBattlerAlive(battler)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerAlive(gBattlerAttacker))
            {
                s32 damage = gBattleStruct->moveDamage[battler];

                if (gBattleStruct->innardsOutHpLost[battler] != 0)
                    damage = gBattleStruct->innardsOutHpLost[battler];

                gBattleScripting.battler = battler;
                SetPassiveDamageAmount(gBattlerAttacker, damage);
                BattleScriptCall(BattleScript_AftermathDmg);
                effect++;
            }
            break;
        case ABILITY_BLOOM_BOXER:
        case ABILITY_EFFECT_SPORE:
        {
            enum Ability abilityAtk = GetBattlerAbility(gBattlerAttacker);
            enum HoldEffect holdEffectAtk = GetBattlerHoldEffect(gBattlerAttacker);
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, abilityAtk, holdEffectAtk, move)
             && IsAffectedByPowderMove(gBattlerAttacker, abilityAtk, holdEffectAtk))
            {
                u32 poison, paralysis, sleep;

                if (GetConfig(B_ABILITY_TRIGGER_CHANCE) >= GEN_5)
                {
                    poison = 9;
                    paralysis = 19;
                }
                else
                {
                    poison = 10;
                    paralysis = 20;
                }
                sleep = 30;

                if (gLastUsedAbility == ABILITY_BLOOM_BOXER)
                {
                    poison = 1;
                    paralysis = 2;
                    sleep = 3;
                    i = RandomUniform(RNG_EFFECT_SPORE, 0, 2);
                }
                else
                    i = RandomUniform(RNG_EFFECT_SPORE, 0, GetConfig(B_ABILITY_TRIGGER_CHANCE) >= GEN_4 ? 99 : 299);
                if (i < poison)
                    goto POISON_POINT;
                if (i < paralysis)
                    goto STATIC;
                // Sleep
                if (i < sleep && CanBeSlept(battler, gBattlerAttacker, abilityAtk, NOT_BLOCKED_BY_SLEEP_CLAUSE))
                {
                    if (IsSleepClauseEnabled())
                        gBattleStruct->battlerState[gBattlerAttacker].sleepClauseEffectExempt = TRUE;
                    gEffectBattler = gBattlerAttacker;
                    gBattleScripting.battler = battler;
                    gBattleScripting.moveEffect = MOVE_EFFECT_SLEEP;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    BattleScriptCall(BattleScript_AbilityStatusEffect);
                    effect++;
                }
            }
        }
            break;
        case ABILITY_NOXIOUS_CLOUD:
        {
            enum BattlerId attacker = gBattlerAttacker;
            enum Ability abilityAtk = GetBattlerAbility(attacker);
            if (!IsBattlerAlive(attacker) || gSpecialStatuses[attacker].attackerInParty
             || gBattleStruct->unableToUseMove || !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             || CanBattlerAvoidContactEffects(attacker, battler, abilityAtk, GetBattlerHoldEffect(attacker), move))
                break;

            if (gBattleMons[attacker].status1 & STATUS1_TOXIC_POISON)
            {
                u32 damage = AdvanceBadPoisonDamage(attacker);
                if (IsAbilityAndRecord(attacker, abilityAtk, ABILITY_MAGIC_GUARD))
                    break;
                if (abilityAtk == ABILITY_POISON_HEAL)
                {
                    if (IsBattlerAtMaxHp(attacker) || gBattleMons[attacker].volatiles.healBlockTimer)
                        break;
                    SetHealAmount(attacker, GetBattlerMaxHP(attacker) / 8);
                    BattleScriptCall(BattleScript_PoisonHealActivates);
                }
                else
                {
                    gBattlerAbility = battler;
                    SetPassiveDamageAmount(attacker, damage);
                    BattleScriptCall(BattleScript_NoxiousCloudToxicDamage);
                }
                effect++;
            }
            else if (CanSetNonVolatileStatus(battler, attacker, ABILITY_NOXIOUS_CLOUD, abilityAtk, MOVE_EFFECT_TOXIC, CHECK_TOXIC_UPGRADE))
            {
                gEffectBattler = attacker;
                gBattleScripting.battler = gBattlerAbility = battler;
                gBattleScripting.moveEffect = MOVE_EFFECT_TOXIC;
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        }
        case ABILITY_BARBED_STRIKES:
        case ABILITY_POISON_POINT:
            if (RandomPercentage(RNG_POISON_POINT, 50))
            {
            POISON_POINT:
            {
                enum Ability abilityAtk = GetBattlerAbility(gBattlerAttacker);
                if (IsBattlerAlive(gBattlerAttacker)
                 && !gSpecialStatuses[gBattlerAttacker].attackerInParty
                 && !gBattleStruct->unableToUseMove
                 && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
                 && CanBePoisoned(battler, gBattlerAttacker, gLastUsedAbility, abilityAtk)
                 && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, abilityAtk, GetBattlerHoldEffect(gBattlerAttacker), move))
                {
                    gEffectBattler = gBattlerAttacker;
                    gBattleScripting.battler = battler;
                    gBattleScripting.moveEffect = (gLastUsedAbility == ABILITY_POISON_POINT && RandomPercentage(RNG_POISON_POINT_TOXIC, 50))
                        ? MOVE_EFFECT_TOXIC : MOVE_EFFECT_POISON;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    BattleScriptCall(BattleScript_AbilityStatusEffect);
                    effect++;
                }
            }
            }
            break;
        case ABILITY_FURCHARGED:
        case ABILITY_THUNDER_RUNNER:
        case ABILITY_STATIC:
            if (gLastUsedAbility == ABILITY_THUNDER_RUNNER
             || (GetConfig(B_ABILITY_TRIGGER_CHANCE) >= GEN_4 ? RandomPercentage(RNG_STATIC, 30) : RandomChance(RNG_STATIC, 1, 3)))
            {
            STATIC:
            {
                if (gLastUsedAbility == ABILITY_THUNDER_RUNNER && IsBattlerAlly(battler, gBattlerAttacker))
                    break;
                enum Ability abilityAtk = GetBattlerAbility(gBattlerAttacker);
                if (IsBattlerAlive(gBattlerAttacker)
                 && !gSpecialStatuses[gBattlerAttacker].attackerInParty
                 && !gBattleStruct->unableToUseMove
                 && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
                 && CanBeParalyzed(battler, gBattlerAttacker, abilityAtk)
                 && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, abilityAtk, GetBattlerHoldEffect(gBattlerAttacker), move))
                {
                    gEffectBattler = gBattlerAttacker;
                    gBattleScripting.battler = battler;
                    gBattleScripting.moveEffect = MOVE_EFFECT_PARALYSIS;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    BattleScriptCall(BattleScript_AbilityStatusEffect);
                    effect++;
                }
            }
            }
            break;
        case ABILITY_FLAME_BODY:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && CanBeBurned(battler, gBattlerAttacker, GetBattlerAbility(gBattlerAttacker))
             && (GetConfig(B_ABILITY_TRIGGER_CHANCE) >= GEN_4 ? RandomPercentage(RNG_FLAME_BODY, 30) : RandomChance(RNG_FLAME_BODY, 1, 3)))
            {
                gEffectBattler = gBattlerAttacker;
                gBattleScripting.battler = battler;
                gBattleScripting.moveEffect = MOVE_EFFECT_BURN;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        case ABILITY_CUTE_CHARM:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && (GetConfig(B_ABILITY_TRIGGER_CHANCE) >= GEN_4 ? RandomPercentage(RNG_CUTE_CHARM, 30) : RandomChance(RNG_CUTE_CHARM, 1, 3))
             && !(gBattleMons[gBattlerAttacker].volatiles.infatuation)
             && !IsAbilityAndRecord(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), ABILITY_OBLIVIOUS)
             && !IsAbilityAndRecord(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), ABILITY_TOTAL_ZEN)
             && !IsAbilityAndRecord(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), ABILITY_NO_THOUGHTS)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && !IsAbilityOnSide(gBattlerAttacker, ABILITY_AROMA_VEIL))
            {
                gBattleMons[gBattlerAttacker].volatiles.infatuation = INFATUATED_WITH(battler);
                BattleScriptCall(BattleScript_CuteCharmActivates);
                effect++;
            }
            break;
        case ABILITY_ILLUSION:
            if (gBattleStruct->illusion[battler].state == ILLUSION_ON && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
            {
                gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_IllusionOff);
                effect++;
            }
            break;
        case ABILITY_COTTON_DOWN:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
            {
                gEffectBattler = gBattlerAbility = battler;
                for (enum BattlerId i = 0; i < gBattlersCount; i++)
                {
                    if (battler == i || !IsBattlerAlive(i))
                        continue;
                    SetStatChange(i, STAT_SPEED, -1);
                }
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        case ABILITY_MOUNTAIN_TITAN:
        case ABILITY_SAND_SPIT:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES) && TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SANDSTORM, gLastUsedAbility))
                effect++;
            break;
        case ABILITY_PERISH_BODY:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && !gBattleMons[gBattlerAttacker].volatiles.perishSong)
            {
                gBattleMons[gBattlerAttacker].volatiles.perishSong = TRUE;
                gBattleMons[gBattlerAttacker].volatiles.perishSongTimer = 3;
                BattleScriptCall(BattleScript_PerishBodyActivates);
                effect++;
            }
            break;
        case ABILITY_SEED_SOWER:
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && TryChangeBattleTerrain(battler, B_TERRAIN_GRASSY))
            {
                BattleScriptCall(BattleScript_SeedSowerActivates);
                effect++;
            }
            break;
        case ABILITY_FULLY_CHARGED:
        case ABILITY_THERMAL_EXCHANGE:
        {
            bool32 fullyCharged = ability == ABILITY_FULLY_CHARGED;
            enum Stat stat = fullyCharged ? STAT_SPEED : STAT_ATK;
            if (IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsBattlerAlive(battler)
             && moveType == (fullyCharged ? TYPE_ELECTRIC : TYPE_FIRE)
             && CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, gLastUsedAbility))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, stat, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        }
        case ABILITY_WIND_POWER:
            if (!IsWindMove(gCurrentMove))
                break;
            [[fallthrough]];
        case ABILITY_ELECTROMORPHOSIS:
            if (!gBattleStruct->unableToUseMove && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
            {
                gBattlerAbility = battler;
                BattleScriptCall(BattleScript_WindPowerActivates);
                effect++;
            }
            break;
        case ABILITY_PRICKLY_DEFENSE:
        {
            enum BattleSide side = GetBattlerSide(battler) ^ BIT_SIDE;
            if (gBattleStruct->isSkyBattle || !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             || CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), gCurrentMove))
                break;
            gBattleStruct->pricklyDefenseHazards = (gSideTimers[side].spikesAmount < 3 ? 1 : 0)
                | (gSideTimers[side].toxicSpikesAmount < 2 ? 2 : 0);
            if (gBattleStruct->pricklyDefenseHazards)
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_PricklyDefense);
                effect++;
            }
            break;
        }
        case ABILITY_TRAPJAW:
            if (IsBattlerAlive(battler) && IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty && battler != gBattlerAttacker
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && IsMoveMakingContact(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && !CanBattlerAvoidContactEffects(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move))
            {
                gBattleStruct->trapjawSources[gBattlerAttacker] = battler + 1;
                gEffectBattler = gBattlerAttacker;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_TrapjawActivates);
                effect++;
            }
            break;
        case ABILITY_SNOT_ROCKS:
            if (TrySnotRocks(battler))
                effect++;
            break;
        case ABILITY_RETURN_FIRE:
        {
            enum BattleSide side = GetBattlerSide(battler) ^ BIT_SIDE;
            if (gBattleStruct->isSkyBattle || !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
                break;
            const enum Hazards hazards[] = {HAZARDS_SPIKES, HAZARDS_TOXIC_SPIKES, HAZARDS_STEALTH_ROCK, HAZARDS_STICKY_WEB};
            enum Hazards choices[ARRAY_COUNT(hazards)];
            u32 count = 0;
            for (u32 i = 0; i < ARRAY_COUNT(hazards); i++)
                if (!IsHazardOnSide(side, hazards[i]))
                    choices[count++] = hazards[i];
            if (!count)
            {
                if (gSideTimers[side].spikesAmount < 3)
                    choices[count++] = HAZARDS_SPIKES;
                if (gSideTimers[side].toxicSpikesAmount < 2)
                    choices[count++] = HAZARDS_TOXIC_SPIKES;
            }
            if (!count)
                break;
            enum Hazards hazard = choices[count == 1 ? 0 : RandomUniform(RNG_RETURN_FIRE, 0, count - 1)];
            if (!IsHazardOnSide(side, hazard))
                PushHazardTypeToQueue(side, hazard);
            if (hazard == HAZARDS_SPIKES)
                gSideTimers[side].spikesAmount++;
            else if (hazard == HAZARDS_TOXIC_SPIKES)
                gSideTimers[side].toxicSpikesAmount++;
            else if (hazard == HAZARDS_STICKY_WEB)
            {
                gSideTimers[side].stickyWebBattlerId = battler;
                gSideTimers[side].stickyWebBattlerSide = GetBattlerSide(battler);
            }
            gBattleStruct->returnFireHazard = hazard;
            gBattlerAbility = gBattleScripting.battler = battler;
            BattleScriptCall(BattleScript_ReturnFireActivates);
            effect++;
            break;
        }
        case ABILITY_TOXIC_DEBRIS:
        {
            enum BattlerId toxicSpikesTarget = GetOppositeBattler(battler);
            enum BattleSide side = GetBattlerSide(toxicSpikesTarget);
            if (!gBattleStruct->isSkyBattle
             && IsBattleMovePhysical(gCurrentMove)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && (gSideTimers[side].toxicSpikesAmount != 2))
            {
                if (gSideTimers[side].toxicSpikesAmount == 0) // Add only once to the queue
                    PushHazardTypeToQueue(side, HAZARDS_TOXIC_SPIKES);
                gSideTimers[side].toxicSpikesAmount++;
                SaveBattlerTarget(battler);
                SaveBattlerAttacker(gBattlerAttacker);
                gBattlerAttacker = battler;
                gBattlerTarget = GetOppositeBattler(gBattlerAttacker);
                BattleScriptCall(BattleScript_ToxicDebrisActivates);
                effect++;
            }
            break;
        }
        case ABILITY_SPICY_SPRAY:
            if (IsBattlerAlive(gBattlerAttacker)
             && !gSpecialStatuses[gBattlerAttacker].attackerInParty
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && CanBeBurned(battler, gBattlerAttacker, GetBattlerAbility(gBattlerAttacker)))
            {
                gEffectBattler = gBattlerAttacker;
                gBattleScripting.battler = battler;
                gBattleScripting.moveEffect = MOVE_EFFECT_BURN;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_MOVE_END_ATTACKER: // Same as above, but for attacker. battler should be the target instead of the attacker.
        switch (gLastUsedAbility) // Should always reset battler to gBattlerAttacker to have correct gBattlerAbility at the end
        {
        case ABILITY_FRIGID_FACE:
            if (TryFrigidFaceContact(gBattlerAttacker, battler, move))
            {
                battler = gBattlerAttacker;
                effect++;
            }
            break;
        case ABILITY_FROSTFELT_HATRED:
        {
            enum Move selectedMove = GetFrostfeltHatredTargetMove(battler);
            if (!gBattleStruct->unableToUseMove && !IsBattlerAlly(gBattlerAttacker, battler)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && selectedMove != MOVE_NONE)
            {
                enum MoveSlot slot = gBattleStruct->chosenMovePositions[battler];
                u32 oldPP = gBattleMons[battler].pp[slot];
                gBattleMons[battler].pp[slot] = (oldPP + 1) / 2;
                gProtectStructs[battler].frostfeltHatredMove = selectedMove;
                PREPARE_MOVE_BUFFER(gBattleTextBuff1, selectedMove);
                PREPARE_BYTE_NUMBER_BUFFER(gBattleTextBuff2, 3, oldPP - gBattleMons[battler].pp[slot]);
                gBattleCommunication[MULTISTRING_CHOOSER] = oldPP != gBattleMons[battler].pp[slot];
                gEffectBattler = battler;
                gBattleScripting.battler = battler = gBattlerAttacker;
                BattleScriptCall(BattleScript_FrostfeltHatredActivates);
                effect++;
            }
            break;
        }
        case ABILITY_SPICED_DREAMS:
            if (IsSpicedDreamsBoosted(gBattlerAttacker, FALSE)
             && !IsBattleMoveStatus(move) && !gBattleStruct->unableToUseMove
             && IsBattlerAlive(battler) && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && GetBattlerHoldEffect(battler) != HOLD_EFFECT_COVERT_CLOAK
             && GetBattlerAbility(battler) != ABILITY_SHIELD_DUST
             && CanSetNonVolatileStatus(gBattlerAttacker, battler, ABILITY_SPICED_DREAMS, GetBattlerAbility(battler), MOVE_EFFECT_BURN, CHECK_TRIGGER)
             && RandomPercentage(RNG_SPICED_DREAMS, 50))
            {
                gEffectBattler = battler;
                gBattleScripting.battler = battler = gBattlerAttacker;
                gBattleScripting.moveEffect = MOVE_EFFECT_BURN;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        case ABILITY_LULLING_MELODIES:
            if (IsLullingMelodiesMove(move)
             && !gBattleStruct->unableToUseMove
             && IsBattlerAlive(battler)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && GetBattlerHoldEffect(battler) != HOLD_EFFECT_COVERT_CLOAK
             && GetBattlerAbility(battler) != ABILITY_SHIELD_DUST
             && CanSetNonVolatileStatus(gBattlerAttacker, battler, ABILITY_LULLING_MELODIES, GetBattlerAbility(battler), MOVE_EFFECT_SLEEP, CHECK_TRIGGER)
             && RandomPercentage(RNG_LULLING_MELODIES, 30))
            {
                // Offensive sleep respects Sleep Clause; friendly fire is exempt.
                gBattleStruct->battlerState[battler].sleepClauseEffectExempt = IsBattlerAlly(gBattlerAttacker, battler);
                gEffectBattler = battler;
                gBattleScripting.battler = battler = gBattlerAttacker;
                gBattleScripting.moveEffect = MOVE_EFFECT_SLEEP;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        case ABILITY_CLAWS_ABLAZE:
            if (IsBattlerAlive(battler)
             && !IsMoveEffectBlockedByTarget(GetBattlerAbility(battler))
             && CanBeBurned(gBattlerAttacker, battler, GetBattlerAbility(battler))
             && IsMoveMakingContact(gBattlerAttacker, battler, gLastUsedAbility, GetBattlerHoldEffect(gBattlerAttacker), move)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && RandomPercentage(RNG_CLAWS_ABLAZE, 50))
            {
                gEffectBattler = battler;
                gBattleScripting.battler = gBattlerAttacker;
                gBattleScripting.moveEffect = MOVE_EFFECT_BURN;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        case ABILITY_POISON_TOUCH:
            if (IsBattlerAlive(battler)
             && !IsMoveEffectBlockedByTarget(GetBattlerAbility(battler))
             && CanBePoisoned(gBattlerAttacker, battler, gLastUsedAbility, GetBattlerAbility(battler))
             && IsMoveMakingContact(gBattlerAttacker, battler, GetBattlerAbility(gBattlerAttacker), GetBattlerHoldEffect(gBattlerAttacker), move)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES) // Need to actually hit the target
             && RandomPercentage(RNG_POISON_TOUCH, 30))
            {
                gEffectBattler = battler;
                gBattleScripting.battler = gBattlerAttacker;
                gBattleScripting.moveEffect = MOVE_EFFECT_POISON;
                PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                BattleScriptCall(BattleScript_AbilityStatusEffect);
                effect++;
            }
            break;
        case ABILITY_TOXIC_CHAIN:
            if (gBattleStruct->battlerState[battler].toxicChainActivates)
            {
                gBattleStruct->battlerState[battler].toxicChainActivates = FALSE;
                if (!IsMoveEffectBlockedByTarget(GetBattlerAbility(battler)))
                {
                    gEffectBattler = battler;
                    gBattleScripting.battler = gBattlerAttacker;
                    gBattleScripting.moveEffect = MOVE_EFFECT_TOXIC;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    BattleScriptCall(BattleScript_AbilityStatusEffect);
                    effect++;
                }
            }
            break;
        case ABILITY_STENCH:
            if (IsBattlerAlive(battler)
             && !gBattleStruct->unableToUseMove
             && RandomChance(RNG_STENCH, 1, 10)
             && IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
             && !MoveHasAdditionalEffect(gCurrentMove, MOVE_EFFECT_FLINCH))
            {
                SetMoveEffectHelper(gBattlerAttacker, battler, MOVE_EFFECT_FLINCH, gBattlescriptCurrInstr, NO_FLAGS);
                effect++;
            }
            break;
        default:
            break;
        }
        // Set the battler back to attacker to have the correct gBattlerAbility
        battler = gBattlerAttacker;
        break;
    case ABILITYEFFECT_ON_STATUS_CHANGE:
        switch (ability)
        {
        case ABILITY_POISON_PUPPETEER:
            if (IsRestrictedAbility(battler, ABILITY_POISON_PUPPETEER)
             && gBattleStruct->statusInflicterBattler == battler // Is the battler that applied status
             && gSpecialStatuses[gBattleStruct->statusedBattler].poisonPuppeteer)
            {
                gSpecialStatuses[gBattleStruct->statusedBattler].poisonPuppeteer = FALSE;
                if (CanBeConfused(battler, gBattleStruct->statusedBattler))
                {
                    gBattleScripting.battler = battler;
                    gEffectBattler = gBattleStruct->statusedBattler;
                    gBattleScripting.moveEffect = MOVE_EFFECT_CONFUSION;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
                    BattleScriptCall(BattleScript_AbilityStatusEffect);
                    effect++;
                }
            }
            break;
        case ABILITY_SYNCHRONIZE:
            if (gSpecialStatuses[battler].synchronize)
            {
                switch (gBattleStruct->synchronizeStatus)
                {
                case MOVE_EFFECT_NONE:
                    break;
                case MOVE_EFFECT_TOXIC:
                    if (GetConfig(B_SYNCHRONIZE_TOXIC) < GEN_5)
                        gBattleStruct->synchronizeStatus = MOVE_EFFECT_POISON;
                    [[fallthrough]];
                default:
                    gEffectBattler = gBattleStruct->statusInflicterBattler; // battler that originally inflicted status
                    gBattleScripting.battler = gBattlerAbility = battler; // battler originally inflicted by status
                    gBattleScripting.moveEffect = gBattleStruct->synchronizeStatus;
                    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, ABILITY_SYNCHRONIZE);
                    enum Ability abilityEff = GetBattlerAbility(gEffectBattler);

                    if (CanSetNonVolatileStatus(
                            battler,
                            gEffectBattler,
                            ability,
                            abilityEff,
                            gBattleScripting.moveEffect,
                            CHECK_TRIGGER))
                    {
                        BattleScriptCall(BattleScript_SynchronizeActivates);
                        effect++;
                        break;
                    }

                    BattleScriptPush(gBattlescriptCurrInstr);
                    if (!CanSetNonVolatileStatus(
                            battler,
                            gEffectBattler,
                            ability,
                            abilityEff,
                            gBattleScripting.moveEffect,
                            RUN_SCRIPT))
                    {
                        gSpecialStatuses[battler].synchronize = FALSE;
                        effect++;
                    }
                    break;
                }
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_FORM_CHANGE_ON_HIT:
        speciesForm = gBattleMons[battler].species;

        if (gBattleStruct->unableToUseMove
         || !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES)
         || ((ability == ABILITY_DISGUISE || ability == ABILITY_ICE_FACE)
          && IsScorchingBlastFireMove(GetBattlerAbility(gBattlerAttacker), moveType))
         || !TryBattleFormChange(battler, FORM_CHANGE_BATTLE_HIT_BY_MOVE_CATEGORY, ability))
            break;

        gBattleScripting.abilityPopupOverwrite = ability;
        gBattleScripting.battler = gBattlerAbility = battler;
        effect++;

        switch (ability)
        {
        case ABILITY_GULP_MISSILE:
            if (!IsBattlerAlive(gBattlerAttacker))
                break;

            if (!IsAbilityAndRecord(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), ABILITY_MAGIC_GUARD))
                SetPassiveDamageAmount(gBattlerAttacker, GetBattlerMaxHP(gBattlerAttacker) / 4);

            switch (speciesForm)
            {
            case SPECIES_CRAMORANT_GORGING:
                BattleScriptCall(BattleScript_GulpMissileGorging);
                break;
            case SPECIES_CRAMORANT_GULPING:
                SetStatChange(gBattlerAttacker, STAT_DEF, -1);
                BattleScriptCall(BattleScript_GulpMissileGulping);
                break;
            default:
                BattleScriptCall(BattleScript_BattlerFormChange); // Fallback
                break;
            }
            break;
        case ABILITY_DISGUISE:
            if (GetConfig(B_DISGUISE_HP_LOSS) >= GEN_8 && ability == ABILITY_DISGUISE)
                SetPassiveDamageAmount(battler, GetBattlerMaxHP(battler) / 8);
            BattleScriptCall(BattleScript_BattlerFormChangeDisguise);
            break;
        case ABILITY_ICE_FACE:
            BattleScriptCall(BattleScript_IceFaceNullsDamage);
            break;
        default:
            BattleScriptCall(BattleScript_BattlerFormChange);
            break;
        }
        break;
    case ABILITYEFFECT_DANCER:
        return TryDancer();
    case ABILITYEFFECT_MOVE_END_FOES_FAINTED:
        switch (ability)
        {
        case ABILITY_CLAW_BASHER:
            if (!IsBattleMoveStatus(move) && !gBattleStruct->unableToUseMove && !gBattleMons[battler].volatiles.chargeTurn
             && IsBattlerPresent(battler) && !gSpecialStatuses[battler].attackerInParty
             && gBattleStruct->battlerState[battler].originalBattlerPartyId == PARTY_SIZE && !NoAliveMonsForEitherParty())
            {
                SetStatChange(battler, STAT_ATK, -1);
                SetStatChange(battler, STAT_SPEED, 1);
                gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                gLastUsedAbility = ability;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect = TRUE;
            }
            break;
        case ABILITY_FAN_THE_FLAMES:
        case ABILITY_RIP_AND_TEAR:
            if ((ability == ABILITY_FAN_THE_FLAMES ? moveType == TYPE_FIRE : IsSlicingMove(move))
             && !gBattleStruct->unableToUseMove && !gBattleMons[battler].volatiles.chargeTurn
             && IsBattlerPresent(battler) && !gSpecialStatuses[battler].attackerInParty
             && gBattleStruct->battlerState[battler].originalBattlerPartyId == PARTY_SIZE && !NoAliveMonsForEitherParty())
            {
                for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
                    if ((ability == ABILITY_FAN_THE_FLAMES || stat == STAT_SPEED)
                     && CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                        SetStatChange(battler, stat, 1);
                if (gSpecialStatuses[battler].statStageAmount)
                {
                    gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
                    gLastUsedAbility = ability;
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect = TRUE;
                }
            }
            break;
        case ABILITY_RAPID_RUNNER:
            if (IsKickingMove(move) && !gBattleStruct->unableToUseMove
             && IsBattlerPresent(battler) && !gSpecialStatuses[battler].attackerInParty
             && gBattleStruct->battlerState[battler].originalBattlerPartyId == PARTY_SIZE
             && !NoAliveMonsForEitherParty()
             && (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, ability)
              || CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, ability)))
            {
                SetStatChange(battler, STAT_ATK, 1);
                SetStatChange(battler, STAT_SPEED, 1);
                gLastUsedAbility = ability;
                gEffectBattler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect = TRUE;
            }
            break;
        case ABILITY_ROADRUNNIN:
        case ABILITY_FISTS_OF_FURY:
            if ((ability == ABILITY_ROADRUNNIN
                 ? !IsBattleMoveStatus(move) && !gBattleMons[battler].volatiles.chargeTurn
                   && !gBattleMons[battler].volatiles.bideTurns
                 : IsPunchingMove(move))
             && !gBattleStruct->unableToUseMove
             && IsBattlerAlive(battler) && !gSpecialStatuses[battler].attackerInParty
             && gBattleStruct->battlerState[battler].originalBattlerPartyId == PARTY_SIZE
             && !NoAliveMonsForEitherParty()
             && CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
            {
                SetStatChange(battler, STAT_SPEED, 1);
                gLastUsedAbility = ability;
                gEffectBattler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect = TRUE;
            }
            break;
        case ABILITY_PEOPLES_CHAMP:
        case ABILITY_SADISTIC_STREAK:
        case ABILITY_SICKENING_GREED:
        {
            if (!IsBattlerAlive(battler) || gSpecialStatuses[battler].attackerInParty
             || gBattleStruct->battlerState[battler].originalBattlerPartyId != PARTY_SIZE
             || NoAliveMonsForEitherParty())
                break;

            u32 boosts = NumFaintedBattlersByAttacker(battler);
            if (ability == ABILITY_SICKENING_GREED && move == MOVE_PAY_DAY && !gBattleStruct->unableToUseMove)
                boosts++;

            if (boosts == 0)
                break;

            // This phase runs once after all hits and spread targets resolve.
            // Pay Day and each directly caused knockout contribute separately.
            for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            {
                if ((ability == ABILITY_PEOPLES_CHAMP || ability == ABILITY_SICKENING_GREED || stat == STAT_ATK || stat == STAT_SPATK || stat == STAT_SPEED)
                 && CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                    SetStatChange(battler, stat, boosts);
            }
            if (gSpecialStatuses[battler].statStageAmount > 0)
            {
                gLastUsedAbility = ability;
                gEffectBattler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect = TRUE;
            }
            break;
        }
        case ABILITY_SONIC_SANDRIDER:
        case ABILITY_DUST_TO_DUST:
            // This phase runs once after every strike and target has resolved.
            if (!gBattleStruct->unableToUseMove
             && !gBattleMons[battler].volatiles.chargeTurn
             && (moveType == TYPE_GROUND || (ability == ABILITY_DUST_TO_DUST && moveType == TYPE_ROCK)))
            {
                gBattleScripting.battler = battler;
                if (TryChangeWeatherWithAbility(battler, BATTLE_WEATHER_SANDSTORM, ability))
                    effect = TRUE;
            }
            break;
        case ABILITY_PICKPOCKET:
            if (GetMoveEffect(move) != EFFECT_FLING
             && GetMoveEffect(move) != EFFECT_NATURAL_GIFT
             && GetMoveEffect(move) != EFFECT_FUTURE_SIGHT
             && gBattleMons[battler].item == ITEM_NONE
             && !gSpecialStatuses[battler].gemBoost) // In base game, gems are consumed after pickpocket would activate.
            {
                u32 numFoePickpocketTargets = 0;
                u32 numAllyPickpocketTargets = 0;
                u32 foePickpocketTargets = 0;
                u32 allyPickpocketTargets = 0;

                for (enum BattlerId battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
                {
                    if (gBattleMons[battlerDef].item != ITEM_NONE
                     && battlerDef != battler
                     && IsBattlerTurnDamaged(battlerDef, EXCLUDING_SUBSTITUTES)
                     && IsMoveMakingContact(battler, battlerDef, ability, GetBattlerHoldEffect(battler), move)
                     && CanStealItem(battler, battlerDef, gBattleMons[battlerDef].item)
                     && !GetBattlerPartyState(battlerDef)->isKnockedOff)
                    {
                        if (IsBattlerAlly(battler, battlerDef))
                        {
                            allyPickpocketTargets |= 1u << battlerDef;
                            numAllyPickpocketTargets++;
                        }
                        else
                        {
                            foePickpocketTargets |= 1u << battlerDef;
                            numFoePickpocketTargets++;
                        }
                    }
                }

                if (numFoePickpocketTargets == 0 && numAllyPickpocketTargets == 0)
                {
                    effect = FALSE;
                    break;
                }

                // For spread moves, Pickpocket prioritizes opponents over allies.
                u32 pickpocketTargets = (numFoePickpocketTargets != 0) ? foePickpocketTargets : allyPickpocketTargets;
                u32 numPickpocketTargets = (numFoePickpocketTargets != 0) ? numFoePickpocketTargets : numAllyPickpocketTargets;
                enum BattlerId battlers[MAX_BATTLERS_COUNT] = {0, 1, 2, 3};

                if (numPickpocketTargets > 1)
                    SortBattlersBySpeed(battlers, (gFieldStatuses & STATUS_FIELD_TRICK_ROOM) != 0);

                for (u32 i = 0; i < gBattlersCount; i++)
                {
                    enum BattlerId targetBattler = battlers[i];

                    if (!(pickpocketTargets & 1u << targetBattler))
                        continue;

                    if (GetBattlerAbility(targetBattler) == ABILITY_STICKY_HOLD)
                    {
                        effect = FALSE;
                        break;
                    }

                    StealTargetItem(battler, targetBattler, ITEM_NONE, FALSE);
                    gBattlerAbility = battler;
                    gEffectBattler = targetBattler;
                    BattleScriptCall(BattleScript_Pickpocket);
                    effect = TRUE;
                    break; // found target to steal from
                }
            }
            break;
        case ABILITY_SKY_SOVEREIGN:
            if (IsBattlerPresent(battler) && !gSpecialStatuses[battler].attackerInParty && !NoAliveMonsForEitherParty())
            {
                u32 flying = 0, other = 0;
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                {
                    flying += !!(gBattleStruct->skySovereignFlyingKOs & (1u << target));
                    other += !!(gBattleStruct->skySovereignOtherKOs & (1u << target));
                }
                if (flying) SetStatChange(battler, STAT_SPEED, flying);
                if (other) { SetStatChange(battler, STAT_ATK, other); SetStatChange(battler, STAT_SPATK, other); }
                if (flying || other)
                {
                    gEffectBattler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect++;
                }
            }
            break;
        case ABILITY_MOXIE:
        case ABILITY_CHILLING_NEIGH:
        case ABILITY_AS_ONE_ICE_RIDER:
        case ABILITY_GRIM_NEIGH:
        case ABILITY_AS_ONE_SHADOW_RIDER:
        case ABILITY_BEAST_BOOST:
        case ABILITY_EELEVATE:
            {
                if (NoAliveMonsForEitherParty())
                    break;

                enum Stat stat = STAT_ATK;
                u32 numMonsFainted = NumFaintedBattlersByAttacker(battler);

                if (ability == ABILITY_BEAST_BOOST || ability == ABILITY_EELEVATE)
                    stat = GetHighestStatId(battler);
                else if (ability == ABILITY_GRIM_NEIGH || ability == ABILITY_AS_ONE_SHADOW_RIDER)
                    stat = STAT_SPATK;

                if (numMonsFainted && CompareStat(battler, stat, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                {
                    gLastUsedAbility = ability;
                    if (ability == ABILITY_AS_ONE_ICE_RIDER)
                        gBattleScripting.abilityPopupOverwrite = gLastUsedAbility = ABILITY_CHILLING_NEIGH;
                    else if (ability == ABILITY_AS_ONE_SHADOW_RIDER)
                        gBattleScripting.abilityPopupOverwrite = gLastUsedAbility = ABILITY_GRIM_NEIGH;

                    gEffectBattler = gBattlerAbility = battler;
                    SetStatChange(battler, stat, numMonsFainted);
                    BattleScriptCall(BattleScript_AbilityStatChange);
                    effect = TRUE;
                }
            }
            break;
        case ABILITY_BATTLE_BOND:
            {
                if (NoAliveMonsForEitherParty()
                 || NumFaintedBattlersByAttacker(battler) == 0)
                    break;

                if (GetBattlerPartyState(battler)->battleBondBoost || gBattleMons[battler].species != SPECIES_GRENINJA_BATTLE_BOND)
                    break;

                if (GetConfig(B_BATTLE_BOND) < GEN_9)
                {
                    gLastUsedAbility = ability;
                    GetBattlerPartyState(battler)->battleBondBoost = TRUE;
                    PREPARE_SPECIES_BUFFER(gBattleTextBuff1, gBattleMons[battler].species);
                    TryBattleFormChange(battler, FORM_CHANGE_BATTLE_BOND, ability);
                    BattleScriptCall(BattleScript_BattleBondActivatesOnMoveEndAttacker);
                    effect = TRUE;
                }
                else
                {
                    if (CompareStat(battler, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                        SetStatChange(battler, STAT_ATK, 1);
                    if (CompareStat(battler, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                        SetStatChange(battler, STAT_SPATK, 1);
                    if (CompareStat(battler, STAT_SPEED, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
                        SetStatChange(battler, STAT_SPEED, 1);

                    if (gSpecialStatuses[battler].statStageAmount > 0)
                    {
                        gLastUsedAbility = ability;
                        gEffectBattler = gBattlerAbility = battler;

                        GetBattlerPartyState(battler)->battleBondBoost = TRUE;
                        BattleScriptCall(BattleScript_AbilityStatChange);
                        effect = TRUE;
                    }
                }
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_RECEIVER:
        switch (ability)
        {
        case ABILITY_RECEIVER:
        case ABILITY_POWER_OF_ALCHEMY:
            if (GetBattlerHoldEffectIgnoreAbility(battler) != HOLD_EFFECT_ABILITY_SHIELD
             && !HasApexAbility(gBattlerFainted)
             && !HasApexAbility(battler)
             && !gAbilitiesInfo[gBattleMons[gBattlerFainted].ability].cantBeCopied)
            {
                gBattlerAbility = battler;
                gBattleStruct->tracedAbility[battler] = gBattleMons[gBattlerFainted].ability; // re-using the variable for trace
                gBattleScripting.battler = gBattlerFainted;
                BattleScriptCall(BattleScript_ReceiverActivates);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_ON_FAINT:
        switch (ability)
        {
        case ABILITY_SOUL_HEART:
            if (!NoAliveMonsForEitherParty()
             && CompareStat(battler, STAT_SPATK, MAX_STAT_STAGE, CMP_LESS_THAN, ability))
            {
                gEffectBattler = gBattlerAbility = battler;
                SetStatChange(battler, STAT_SPATK, 1);
                BattleScriptCall(BattleScript_AbilityStatChange);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_OPPORTUNIST:
        switch (ability)
        {
        case ABILITY_RIVALRY:
        {
            struct BattlerState *state = &gBattleStruct->battlerState[battler];
            if (state->rivalrySource != 0)
            {
                for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
                {
                    s32 stages = state->rivalryBoosts[stat - STAT_ATK];
                    if (stages != 0)
                        SetStatChange(battler, stat, stages);
                }
                state->rivalrySource = 0;
                memset(state->rivalryBoosts, 0, sizeof(state->rivalryBoosts));
                gBattleMons[battler].volatiles.usedRivalry = TRUE;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_OpportunistCopyStatChange);
                effect = TRUE;
            }
            break;
        }
        case ABILITY_OPPORTUNIST:
            if (gProtectStructs[battler].activateOpportunist)
            {
                for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
                {
                    u32 queuedStat = stat - 1;
                    if (gQueuedStatBoosts[battler].stats & (1 << queuedStat))
                        SetStatChange(battler, stat, gQueuedStatBoosts[battler].statChanges[queuedStat]);

                }
                gBattleScripting.battler = gBattlerAbility = battler;
                gProtectStructs[battler].activateOpportunist = FALSE;
                BattleScriptCall(BattleScript_OpportunistCopyStatChange);
                effect = 1;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_IMMUNITY:
        effect = TryImmunityAbilityHealStatus(battler);
        if (effect)
            return effect;
        break;
    case ABILITYEFFECT_TERA_SHIFT:
        if (TryBattleFormChange(battler, FORM_CHANGE_BATTLE_SWITCH_IN, ability))
        {
            gBattleScripting.battler = battler;
            gBattleScripting.abilityPopupOverwrite = gLastUsedAbility = ability;
            if (ability == ABILITY_ZEN_MODE)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_ZEN_MODE_TRIGGERED;
                BattleScriptCall(BattleScript_ZenMode);
            }
            else
            {
                BattleScriptCall(BattleScript_BattlerFormChangeWithString);
            }
            effect++;
        }
        break;
    case ABILITYEFFECT_NEUTRALIZINGGAS:
        if (ability == ABILITY_NEUTRALIZING_GAS && !gBattleMons[battler].volatiles.neutralizingGas)
        {
            for (enum BattlerId battlerDef = B_BATTLER_0; battlerDef < gBattlersCount; battlerDef++)
            {
                if (battler == battlerDef || GetBattlerHoldEffectIgnoreAbility(battlerDef) == HOLD_EFFECT_ABILITY_SHIELD)
                    continue;
                ResetTruantToggleOnAbilitySuppression(battlerDef);
                RemoveRuinAbilityFlags(battlerDef);
            }

            gBattleMons[battler].volatiles.neutralizingGas = TRUE;
            gBattlerAbility = battler;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_NEUTRALIZING_GAS;
            BattleScriptCall(BattleScript_SwitchInNeutralizingGas);
            effect++;
        }
        break;
    case ABILITYEFFECT_UNNERVE:
        switch (ability)
        {
        case ABILITY_UNNERVE:
        case ABILITY_NOXIOUS_CLOUD:
        case ABILITY_AERIAL_TERROR:
            if (shouldAbilityTrigger && !gBattleMons[battler].volatiles.unnerveActivated)
            {
                gBattleScripting.battler = battler;
                gEffectBattler = GetOppositeBattler(battler);
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_UNNERVE;
                gBattleMons[battler].volatiles.unnerveActivated = TRUE;
                BattleScriptCall(BattleScript_SwitchInAbilityMsg);
                effect++;
            }
            break;
        case ABILITY_AS_ONE_ICE_RIDER:
        case ABILITY_AS_ONE_SHADOW_RIDER:
            if (shouldAbilityTrigger && !gBattleMons[battler].volatiles.unnerveActivated)
            {
                gBattleScripting.battler = battler;
                gEffectBattler = GetOppositeBattler(battler);
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_SWITCHIN_ASONE;
                gBattleMons[battler].volatiles.unnerveActivated = TRUE;
                BattleScriptCall(BattleScript_ActivateAsOne);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_DEPENDS_ON_ALLY:
        gBattleScripting.battler = battler;
        partner = GetPartnerBattler(battler);
        switch (ability)
        {
        case ABILITY_GULP_UP:
            if (TryGulpUp(battler))
                effect++;
            break;
        case ABILITY_COMMANDER:
        case ABILITY_GENTLE_GIANT:
        {
            bool32 gentleGiant = ability == ABILITY_GENTLE_GIANT;
            enum BattlerId host = gentleGiant ? battler : partner;
            enum BattlerId passenger = gentleGiant ? partner : battler;
            if (IsDoubleBattle()
             && IsBattlerAlive(host)
             && IsBattlerAlive(passenger)
             && !HasPartnerTrainer(battler)
             && !IsCommanderActive(host)
             && !IsCommanderActive(passenger)
             && (gChosenActionByBattler[battler] != B_ACTION_SWITCH || HasBattlerActedThisTurn(battler))
             && (gChosenActionByBattler[partner] != B_ACTION_SWITCH || HasBattlerActedThisTurn(partner))
             && (gentleGiant
                ? GetSpeciesHeight(gBattleMons[passenger].species) < GetSpeciesHeight(gBattleMons[host].species)
                  && GetSpeciesWeight(gBattleMons[passenger].species) < GetSpeciesWeight(gBattleMons[host].species)
                : gBattleMons[host].species == SPECIES_DONDOZO
                  && GetBaseSpecies(GetMonData(GetBattlerMon(passenger), MON_DATA_SPECIES)) == SPECIES_TATSUGIRI))
            {
                gEffectBattler = host;
                gBattlerAbility = battler;
                gBattleScripting.battler = passenger;
                PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, host, gBattlerPartyIndexes[host]);
                gBattleStruct->battlerState[passenger].commandingDondozo = TRUE;
                gBattleStruct->battlerState[host].commanderSpecies = gBattleMons[passenger].species;
                gBattleMons[passenger].volatiles.semiInvulnerable = STATE_COMMANDER;
                if (gBattleStruct->gimmick.toActivate[passenger] != GIMMICK_NONE && GetUsableGimmick(passenger) != GIMMICK_NONE)
                    gBattleStruct->gimmick.toActivate[passenger] = GIMMICK_NONE;

                struct Volatiles *vol = &gBattleMons[passenger].volatiles;
                if (vol->confusionTimer > 0 && vol->confusionTimer != PERMANENT_VOLATILE)
                    vol->confusionTimer--;

                BtlController_EmitSpriteInvisibility(passenger, B_COMM_TO_CONTROLLER, TRUE);
                MarkBattlerForControllerExec(passenger);
                s32 stages = gentleGiant ? 3 : 2;
                SetStatChange(host, STAT_ATK, stages);
                SetStatChange(host, STAT_DEF, stages);
                SetStatChange(host, STAT_SPATK, stages);
                SetStatChange(host, STAT_SPDEF, stages);
                SetStatChange(host, STAT_SPEED, stages);
                BattleScriptCall(BattleScript_CommanderActivates);
                effect++;
            }
            break;
        }
        case ABILITY_HYPNOTIC_PATTERN:
            if (shouldAbilityTrigger && IsBattlerAlive(battler))
            {
                bool32 hasTarget = FALSE;
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                    if (CanHypnoticPatternSleep(battler, target, GetBattlerAbility(target)))
                        hasTarget = TRUE;
                if (hasTarget)
                {
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_HypnoticPatternActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_SPORE_CLOUD:
            if (shouldAbilityTrigger && IsBattlerAlive(battler))
            {
                bool32 hasTarget = FALSE;
                for (enum BattlerId target = 0; target < gBattlersCount; target++)
                    if (GetSporeCloudEffects(battler, target, GetBattlerAbility(target)))
                        hasTarget = TRUE;
                if (hasTarget)
                {
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_SporeCloudActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_AURORAL_HERALD:
            if (shouldAbilityTrigger && CanAuroralHeraldSetVeil(battler, GetWeather(), GetBattlerHoldEffect(battler)))
            {
                side = GetBattlerSide(battler);
                u32 turns = GetBattlerHoldEffect(battler) == HOLD_EFFECT_LIGHT_CLAY ? 8 : 5;
                gSideStatuses[side] |= SIDE_STATUS_AURORA_VEIL;
                gSideTimers[side].auroraVeilTimer = GetBattleEffectDuration(battler, turns);
                gSideTimers[side].auroraVeilTimerTotal = gSideTimers[side].auroraVeilTimer;
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_AuroralHeraldActivates);
                effect++;
            }
            break;
        case ABILITY_AIR_PURIFIER:
            if (shouldAbilityTrigger && IsBattlerPresent(battler))
            {
                u32 cleansed = CanAirPurifierCleanse(battler) + (IsDoubleBattle() && CanAirPurifierCleanse(partner));
                if (cleansed != 0)
                {
                    for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
                        SetStatChange(battler, stat, cleansed);
                    gBattleScripting.battler = gBattlerAbility = battler;
                    BattleScriptCall(BattleScript_AirPurifierActivates);
                    effect++;
                }
            }
            break;
        case ABILITY_MOON_ATTUNED:
            if (shouldAbilityTrigger && IsBattlerAlive(battler)
             && (CanMoonAttunedRestore(battler) || (IsDoubleBattle() && CanMoonAttunedRestore(partner))))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                BattleScriptCall(BattleScript_MoonAttunedActivates);
                effect++;
            }
            break;
        case ABILITY_CLEANING_STATION:
            if (shouldAbilityTrigger && IsDoubleBattle() && CleaningStationCanHelp(partner))
            {
                gBattleScripting.battler = gBattlerAbility = battler;
                gEffectBattler = partner;
                BattleScriptCall(BattleScript_CleaningStation);
                effect++;
            }
            break;
        case ABILITY_HOSPITALITY:
            if (shouldAbilityTrigger
             && IsDoubleBattle()
             && !gBattleMons[partner].volatiles.healBlockTimer
             && gBattleMons[partner].hp < gBattleMons[partner].maxHP
             && IsBattlerAlive(partner))
            {
                gBattleScripting.battler = battler;
                gEffectBattler = partner;
                SetHealAmount(partner, GetBattlerMaxHP(partner) / 4);
                BattleScriptCall(BattleScript_HospitalityActivates);
                effect++;
            }
            break;
        case ABILITY_COSTAR:
            if (shouldAbilityTrigger
             && IsDoubleBattle()
             && IsBattlerAlive(partner)
             && BattlerHasCopyableChanges(partner))
            {
                for (i = 0; i < NUM_BATTLE_STATS; i++)
                    gBattleMons[battler].statStages[i] = gBattleMons[partner].statStages[i];
                // Copy crit boosts from Focus Energy and Dragon Cheer.
                gBattleMons[battler].volatiles.criticalHitBoost = gBattleMons[partner].volatiles.criticalHitBoost;
                gEffectBattler = partner;
                BattleScriptCall(BattleScript_CostarActivates);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_ON_WEATHER: // For ability effects that activate when the battle weather changes.
        gLastUsedAbility = GetBattlerAbility(battler);
        switch (gLastUsedAbility)
        {
        case ABILITY_FORECAST:
        case ABILITY_FICKLE_FORECASTS:
        case ABILITY_FLOWER_GIFT:
        case ABILITY_ICE_FACE:
        {
            u32 weather = GetWeather();
            bool32 battlerWeatherAffected = IsBattlerWeatherAffected(GetBattlerHoldEffect(battler), weather, gBattleWeather);
            if (battlerWeatherAffected && !CanBattlerFormChange(battler, FORM_CHANGE_BATTLE_WEATHER))
            {
                // If Hail/Snow activates when in Eiscue is in base, prevent reversion when Eiscue Noice gets broken
                gBattleMons[battler].volatiles.weatherAbilityDone = TRUE;
            }

            if (((!gBattleMons[battler].volatiles.weatherAbilityDone && battlerWeatherAffected) || weather == B_WEATHER_NONE)
             && TryBattleFormChange(battler, FORM_CHANGE_BATTLE_WEATHER, gLastUsedAbility))
            {
                gBattleScripting.battler = battler;
                gBattleMons[battler].volatiles.weatherAbilityDone = TRUE;
                BattleScriptCall(BattleScript_BattlerFormChangeWithString);
                effect++;
            }
            break;
        }
        case ABILITY_PROTOSYNTHESIS:
            if (!gBattleMons[battler].volatiles.weatherAbilityDone
             && (GetWeather() & B_WEATHER_SUN)
             && !gBattleMons[battler].volatiles.transformed
             && !gBattleMons[battler].volatiles.boosterEnergyActivated)
            {
                gBattleMons[battler].volatiles.weatherAbilityDone = TRUE;
                gBattleMons[battler].volatiles.paradoxBoostedStat = GetParadoxHighestStatId(battler);
                PREPARE_STAT_BUFFER(gBattleTextBuff1, gBattleMons[battler].volatiles.paradoxBoostedStat);
                gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_ProtosynthesisActivates);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    case ABILITYEFFECT_ON_TERRAIN:  // For ability effects that activate when the field terrain changes.
        gLastUsedAbility = GetBattlerAbility(battler);
        switch (gLastUsedAbility)
        {
        case ABILITY_THUNDER_RUNNER:
            effect += TryThunderRunnerTerrainBoost(battler);
            break;
        case ABILITY_MIMICRY:
            if (!gBattleMons[battler].volatiles.terrainAbilityDone && ChangeTypeBasedOnTerrain(battler))
            {
                gBattleMons[battler].volatiles.terrainAbilityDone = TRUE;
                ChangeTypeBasedOnTerrain(battler);
                gBattlerAbility = gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_MimicryActivates);
                effect++;
            }
            break;
        case ABILITY_QUARK_DRIVE:
            if (!gBattleMons[battler].volatiles.terrainAbilityDone
             && gFieldTimers.terrain == B_TERRAIN_ELECTRIC
             && !gBattleMons[battler].volatiles.transformed
             && !gBattleMons[battler].volatiles.boosterEnergyActivated)
            {
                gBattleMons[battler].volatiles.terrainAbilityDone = TRUE;
                gBattleMons[battler].volatiles.paradoxBoostedStat = GetParadoxHighestStatId(battler);
                PREPARE_STAT_BUFFER(gBattleTextBuff1, gBattleMons[battler].volatiles.paradoxBoostedStat);
                gBattlerAbility = gBattleScripting.battler = battler;
                BattleScriptCall(BattleScript_QuarkDriveActivates);
                effect++;
            }
            break;
        default:
            break;
        }
        break;
    }

    if (effect)
    {
        RecordAbilityBattle(battler, gLastUsedAbility);
        gBattlerAbility = battler;
    }

    return effect;
}

bool32 TryPrimalReversion(enum BattlerId battler)
{
    if (TryBattleFormChange(battler, FORM_CHANGE_BATTLE_PRIMAL_REVERSION, GetBattlerAbility(battler)))
    {
        gBattleScripting.battler = battler;
        BattleScriptCall(BattleScript_PrimalReversion);
        return TRUE;
    }
    return FALSE;
}

bool32 IsNeutralizingGasOnField(void)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (gBattleMons[i].volatiles.neutralizingGas && !gBattleMons[i].volatiles.gastroAcid)
            return TRUE;
    }

    return FALSE;
}

bool32 IsMoldBreakerTypeAbility(enum BattlerId battler, enum Ability ability, enum Move move)
{
    if (gBattleMons[battler].volatiles.gastroAcid)
        return FALSE;

    if (ability == ABILITY_MOLD_BREAKER
     || ability == ABILITY_TERAVOLT
     || ability == ABILITY_TURBOBLAZE
     || (ability == ABILITY_MYCELIUM_MIGHT && IsBattleMoveStatus(move)))
    {
        RecordAbilityBattle(battler, ability);
        return TRUE;
    }

    return FALSE;
}

static inline bool32 CanBreakThroughAbility(enum BattlerId battlerAtk, enum BattlerId battlerDef, bool32 hasAbilityShield, bool32 ignoreMoldBreaker)
{
    if (hasAbilityShield || ignoreMoldBreaker || battlerDef == battlerAtk)
        return FALSE;
    return gBattleStruct->moldBreakerActive && gAbilitiesInfo[gBattleMons[battlerDef].ability].breakable;
}

enum Ability GetBattlerAbilityNoAbilityShield(enum BattlerId battler)
{
    return GetBattlerAbilityInternal(battler, FALSE, TRUE);
}

enum Ability GetBattlerAbilityIgnoreMoldBreaker(enum BattlerId battler)
{
    return GetBattlerAbilityInternal(battler, TRUE, FALSE);
}

u32 GetBattleEffectDuration(enum BattlerId battler, u32 normalDuration)
{
    // Zero denotes an already endless effect; do not shorten it to 255 turns.
    if (normalDuration != 0 && GetBattlerAbility(battler) == ABILITY_TIME_DOMINUS)
    {
        if (!gAiLogicData->aiCalcInProgress)
        {
            RecordAbilityBattle(battler, ABILITY_TIME_DOMINUS);
            if (HasApexAbility(battler))
                RecordItemEffectBattle(battler, HOLD_EFFECT_APEX_METEORITE);
        }
        return 255;
    }
    return normalDuration;
}

// Querying without randomness lets AI evaluate the same useful-berry pool.
enum Item GetInfiniteStashEndTurnBerry(enum BattlerId battler, bool32 chooseRandom)
{
    enum Item candidates[7];
    u32 count = 0;
    if (!IsBattlerAlive(battler) || IsUnnerveBlocked(battler, ITEM_SITRUS_BERRY))
        return ITEM_NONE;

    if (!IsBattlerAtMaxHp(battler))
    {
        if (gBattleMons[battler].volatiles.healBlockTimer && GetConfig(B_HEAL_BLOCKING) >= GEN_5)
            return ITEM_NONE;
        candidates[count++] = ITEM_SITRUS_BERRY;
        static const enum Item healingBerries[] = { ITEM_FIGY_BERRY, ITEM_WIKI_BERRY, ITEM_MAGO_BERRY, ITEM_AGUAV_BERRY, ITEM_IAPAPA_BERRY };
        for (u32 i = 0; i < ARRAY_COUNT(healingBerries); i++)
            if (GetFlavorRelationByPersonality(gBattleMons[battler].personality, GetItemSecondaryId(healingBerries[i])) >= 0)
                candidates[count++] = healingBerries[i];
    }
    else
    {
        static const struct { enum Item item; enum Stat stat; } statBerries[] = {
            { ITEM_LIECHI_BERRY, STAT_ATK }, { ITEM_GANLON_BERRY, STAT_DEF },
            { ITEM_SALAC_BERRY, STAT_SPEED }, { ITEM_PETAYA_BERRY, STAT_SPATK },
            { ITEM_APICOT_BERRY, STAT_SPDEF },
        };
        for (u32 i = 0; i < ARRAY_COUNT(statBerries); i++)
            if (CompareStat(battler, statBerries[i].stat, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_INFINITE_STASH))
                candidates[count++] = statBerries[i].item;
        if (count != 0)
            candidates[count++] = ITEM_STARF_BERRY;
    }
    if (count == 0)
        return ITEM_NONE;
    return candidates[chooseRandom ? RandomUniform(RNG_INFINITE_STASH, 0, count - 1) : 0];
}

enum Item GetInfiniteStashResistBerry(enum Type type)
{
    static const enum Item berries[NUMBER_OF_MON_TYPES] = {
        [TYPE_NORMAL] = ITEM_CHILAN_BERRY, [TYPE_FIGHTING] = ITEM_CHOPLE_BERRY,
        [TYPE_FLYING] = ITEM_COBA_BERRY, [TYPE_POISON] = ITEM_KEBIA_BERRY,
        [TYPE_GROUND] = ITEM_SHUCA_BERRY, [TYPE_ROCK] = ITEM_CHARTI_BERRY,
        [TYPE_BUG] = ITEM_TANGA_BERRY, [TYPE_GHOST] = ITEM_KASIB_BERRY,
        [TYPE_STEEL] = ITEM_BABIRI_BERRY, [TYPE_FIRE] = ITEM_OCCA_BERRY,
        [TYPE_WATER] = ITEM_PASSHO_BERRY, [TYPE_GRASS] = ITEM_RINDO_BERRY,
        [TYPE_ELECTRIC] = ITEM_WACAN_BERRY, [TYPE_PSYCHIC] = ITEM_PAYAPA_BERRY,
        [TYPE_ICE] = ITEM_YACHE_BERRY, [TYPE_DRAGON] = ITEM_HABAN_BERRY,
        [TYPE_DARK] = ITEM_COLBUR_BERRY, [TYPE_FAIRY] = ITEM_ROSELI_BERRY,
    };
    return type < ARRAY_COUNT(berries) ? berries[type] : ITEM_NONE;
}

bool32 HasApexAbility(enum BattlerId battler)
{
    return gBattleMons[battler].item == ITEM_APEX_METEORITE;
}

enum Ability GetBattlerApexAbility(enum BattlerId battler)
{
    enum Species species = gBattleMons[battler].volatiles.transformed && !gBattleMons[battler].volatiles.multivolved
        ? gBattleMons[battler].volatiles.transformedMonSpecies : gBattleMons[battler].species;
    return GetSpeciesApexAbility(species);
}

enum Ability GetBattlerAbility(enum BattlerId battler)
{
    return GetBattlerAbilityInternal(battler, FALSE, FALSE);
}

enum Ability GetBattlerAbilityInternal(enum BattlerId battler, bool32 ignoreMoldBreaker, bool32 noAbilityShield)
{
    bool32 hasAbilityShield = !noAbilityShield && GetBattlerHoldEffectIgnoreAbility(battler) == HOLD_EFFECT_ABILITY_SHIELD;
    bool32 abilityCantBeSuppressed = gAbilitiesInfo[gBattleMons[battler].ability].cantBeSuppressed;

    if (gBattleStruct->battlerState[battler].notOnField || gSpecialStatuses[battler].attackerInParty)
        return ABILITY_NONE;

    // Apex activation uses the raw item, not its suppressible hold effect.
    if (HasApexAbility(battler))
        return GetBattlerApexAbility(battler);

    if (abilityCantBeSuppressed)
    {
        // Edge case: Pokémon under the effect of gastro acid transforms into a Pokémon with Comatose (Todo: verify how other unsuppressable abilities behave)
        if (gBattleMons[battler].volatiles.transformed
            && gBattleMons[battler].volatiles.gastroAcid
            && gBattleMons[battler].ability == ABILITY_COMATOSE)
                return ABILITY_NONE;

        if (CanBreakThroughAbility(gBattlerAttacker, battler, hasAbilityShield, ignoreMoldBreaker))
            return ABILITY_NONE;

        return gBattleMons[battler].ability;
    }

    if (gBattleMons[battler].volatiles.gastroAcid)
        return ABILITY_NONE;

    if (!hasAbilityShield
     && IsNeutralizingGasOnField()
     && (gBattleMons[battler].ability != ABILITY_NEUTRALIZING_GAS || gBattleMons[battler].volatiles.gastroAcid))
        return ABILITY_NONE;

    if (CanBreakThroughAbility(gBattlerAttacker, battler, hasAbilityShield, ignoreMoldBreaker))
        return ABILITY_NONE;

    return gBattleMons[battler].ability;
}

bool32 IsBattlerLoafing(enum BattlerId battler)
{
    return GetBattlerAbility(battler) == ABILITY_TRUANT
        && gBattleMons[battler].volatiles.truantToggle;
}

bool32 AreEndTurnEventsRunning(void)
{
    if (gBattleMainFunc == BattleTurnPassed)
        return TRUE;

    for (u32 i = 0; i < gBattleResources->battleCallbackStack->size; i++)
    {
        if (gBattleResources->battleCallbackStack->function[i] == BattleTurnPassed)
            return TRUE;
    }
    return FALSE;
}

static bool32 HasBattlerUsedItsMoveThisTurn(enum BattlerId battler)
{
    for (u32 i = 0; i <= gCurrentTurnActionNumber && i < gBattlersCount; i++)
    {
        if (gBattlerByTurnOrder[i] == battler)
            return gActionsByTurnOrder[i] == B_ACTION_USE_MOVE;
    }
    return FALSE;
}

void UpdateTruantToggle(enum BattlerId battler)
{
    if (GetConfig(B_TRUANT) < GEN_5)
        return;

    if ((HasBattlerUsedItsMoveThisTurn(battler) && !gBattleStruct->battlerState[battler].switchIn)
     || (gBattleStruct->gimmick.activatedThisTurn & (1u << battler)))
        gBattleMons[battler].volatiles.truantToggle = 1;
    else
        gBattleMons[battler].volatiles.truantToggle = 0;
}

void UpdateTruantToggleForAbilityChange(enum BattlerId battler, enum Ability oldAbility)
{
    enum Ability newAbility = gBattleMons[battler].ability;

    if (oldAbility == ABILITY_TRUANT && newAbility != ABILITY_TRUANT)
    {
        if (GetConfig(B_TRUANT) >= GEN_4)
            gBattleMons[battler].volatiles.truantToggle = 0;
    }
    else if (oldAbility != ABILITY_TRUANT && newAbility == ABILITY_TRUANT)
    {
        if (IsNeutralizingGasOnField()
         && GetBattlerHoldEffectIgnoreAbility(battler) != HOLD_EFFECT_ABILITY_SHIELD)
            gBattleMons[battler].volatiles.truantToggle = 0;
        else if (GetConfig(B_TRUANT) <= GEN_4 && gBattleStruct->battlerState[battler].switchIn)
        {
            // Trace and friends copying Truant as the battler enters. Gen 3-4 advance the toggle at
            // the end of every turn, so store the value it needs to hold before that advance.
            // isDuringEndTurn is FALSE for battlers entering during the action phase, which still
            // have that advance ahead of them this turn.
            bool32 isDuringEndTurn = AreEndTurnEventsRunning();
            bool32 endTurnUpdatePending = !isDuringEndTurn || gBattleStruct->eventState.endTurn <= ENDTURN_THIRD_EVENT_BLOCK;
            // Gen 3 advances the toggle before the copying ability resolves, so a battler entering
            // outside of the end turn block misses that advance and loafs on its first turn.
            bool32 loafsOnFirstTurn = GetConfig(B_TRUANT) == GEN_3 && !isDuringEndTurn;

            if (gBattleStruct->eventState.beforeFirstTurn != 0) // Sent out at the start of the battle
                gBattleMons[battler].volatiles.truantToggle = 0;
            else
                gBattleMons[battler].volatiles.truantToggle = endTurnUpdatePending ^ loafsOnFirstTurn;
        }
        else
        {
            UpdateTruantToggle(battler);
        }
    }
}

void OverwriteBattlerAbility(enum BattlerId battler, enum Ability ability)
{
    if (HasApexAbility(battler))
        return;
    enum Ability oldAbility = gBattleMons[battler].ability;

    gBattleMons[battler].ability = gBattleMons[battler].volatiles.overwrittenAbility = ability;
    UpdateTruantToggleForAbilityChange(battler, oldAbility);
}

void ResetTruantToggleOnAbilitySuppression(enum BattlerId battler)
{
    if (GetConfig(B_TRUANT) >= GEN_4 && gBattleMons[battler].ability == ABILITY_TRUANT)
        gBattleMons[battler].volatiles.truantToggle = 0;
}

void UpdateTruantTogglesOnNeutralizingGasEnd(void)
{
    if (GetConfig(B_TRUANT) < GEN_5)
        return;

    for (enum BattlerId battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        if (IsBattlerAlive(battler)
         && gBattleMons[battler].ability == ABILITY_TRUANT
         && !gBattleMons[battler].volatiles.gastroAcid
         && GetBattlerHoldEffectIgnoreAbility(battler) != HOLD_EFFECT_ABILITY_SHIELD)
            UpdateTruantToggle(battler);
    }
}

static bool32 IsAbilityOnFieldWithArr(enum Ability ability, enum Ability abilities[], enum BattlerId *battler)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (abilities[i] == ability)
        {
            *battler = i;
            return TRUE;
        }
    }

    return FALSE;
}

bool32 IsAbilityOnSideWithArr(enum BattlerId effectBattler, enum Ability ability, enum Ability abilities[], enum BattlerId *abilityBattler)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlly(effectBattler, battler))
            continue;

        if (abilities[battler] == ability)
        {
            *abilityBattler = battler;
            return TRUE;
        }
    }

    return FALSE;
}

u32 IsAbilityOnSide(enum BattlerId battler, enum Ability ability)
{
    if (IsBattlerAlive(battler) && GetBattlerAbility(battler) == ability)
        return battler + 1;
    else if (IsBattlerAlive(GetPartnerBattler(battler)) && GetBattlerAbility(GetPartnerBattler(battler)) == ability)
        return GetPartnerBattler(battler) + 1;
    else
        return 0;
}

u32 IsAbilityOnField(enum Ability ability)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (IsBattlerAlive(i) && GetBattlerAbility(i) == ability)
            return i + 1;
    }

    return 0;
}

u32 IsAbilityPreventingEscape(enum BattlerId battler)
{
    if (GetConfig(B_GHOSTS_ESCAPE) >= GEN_6 && IS_BATTLER_OF_TYPE(battler, TYPE_GHOST))
        return 0;

    bool32 isBattlerGrounded = IsBattlerGrounded(battler, GetBattlerAbility(battler), GetBattlerHoldEffect(battler));
    for (enum BattlerId battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
    {
        if (battler == battlerDef || IsBattlerAlly(battler, battlerDef))
            continue;

        enum Ability ability = GetBattlerAbility(battlerDef);

        if (ability == ABILITY_SHADOW_TAG && (B_SHADOW_TAG_ESCAPE <= GEN_3 || GetBattlerAbility(battler) != ABILITY_SHADOW_TAG))
            return battlerDef + 1;

        if (ability == ABILITY_ARENA_TRAP && isBattlerGrounded)
            return battlerDef + 1;

        if (ability == ABILITY_MAGNET_PULL && IS_BATTLER_OF_TYPE(battler, TYPE_STEEL))
            return battlerDef + 1;
    }

    return 0;
}

u32 GetBleedDamage(enum BattlerId battler)
{
    return gBattleMons[battler].volatiles.bleedTurns ? max(1, GetBattlerMaxHP(battler) / 8) : 0;
}

bool32 IsHypnotistTarget(enum BattlerId attacker, enum BattlerId target, enum Move move)
{
    if (attacker == target || !IsBattleMoveStatus(move))
        return FALSE;

    enum MoveTarget moveTarget = GetBattlerMoveTargetType(attacker, move);
    return moveTarget != TARGET_USER && moveTarget != TARGET_FIELD && moveTarget != TARGET_OPPONENTS_FIELD;
}

u32 GetAbyssalEmbraceDamage(enum BattlerId battler)
{
    u32 source = gBattleMons[battler].volatiles.abyssalEmbrace;
    if (!source || !IsBattlerAlive(source - 1))
        return 0;
    u32 divisor = (u32)gBattleMons[battler].hp * 2 < GetBattlerMaxHP(battler) ? 8 : 16;
    return max(1, GetBattlerMaxHP(battler) / divisor);
}

u32 GetSpikyGripDamage(enum BattlerId battler)
{
    u32 source = gBattleMons[battler].volatiles.spikyGrip;
    if (!source || !IsBattlerPresent(source - 1))
        return 0;
    return max(1, GetBattlerMaxHP(battler) / 6);
}

u32 GetScalyScrapperDamage(enum BattlerId battler)
{
    u32 source = gBattleMons[battler].volatiles.scalyScrapper;
    if (!source || !IsBattlerPresent(source - 1))
        return 0;
    return max(1, GetBattlerMaxHP(battler) / 4);
}

enum BattlerId GetVolcanismBattler(enum BattlerId target)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlly(battler, target) && IsBattlerPresent(battler)
         && GetBattlerAbility(battler) == ABILITY_VOLCANISM)
            return battler;
    }
    return MAX_BATTLERS_COUNT;
}

bool32 IsRagebaiterActive(void)
{
    // Avoid resolving every battler's ability during hot move-limit checks.
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        if (gBattleMons[battler].ability == ABILITY_RAGEBAITER
         && IsBattlerPresent(battler) && GetBattlerAbility(battler) == ABILITY_RAGEBAITER)
            return TRUE;
    return FALSE;
}

bool32 IsTrapjawActive(enum BattlerId battler)
{
    u32 source = gBattleStruct->trapjawSources[battler];
    if (!source || source > gBattlersCount || !IsBattlerPresent(source - 1))
        return FALSE;
    enum Ability ability = gAiLogicData->aiCalcInProgress ? gAiLogicData->abilities[source - 1] : GetBattlerAbility(source - 1);
    return ability == ABILITY_TRAPJAW;
}

u32 GetTrapjawDamage(enum BattlerId battler)
{
    return IsTrapjawActive(battler) ? max(1, GetBattlerMaxHP(battler) / 4) : 0;
}

bool32 CanThornsEmbraceInfatuate(enum BattlerId target)
{
    return IsBattlerPresent(target) && !gBattleStruct->battlerState[target].commandingDondozo
        && !gBattleMons[target].volatiles.infatuation
        && !HasObliviousAbility(GetBattlerAbility(target))
        && !IsAbilityOnSide(target, ABILITY_AROMA_VEIL);
}

u32 GetEmblazenedBurnDamage(enum BattlerId battler)
{
    return max(1, GetBattlerMaxHP(battler) / 8) << gBattleMons[battler].volatiles.emblazenedStage;
}

bool32 IsRapidNRashRecoilMove(enum Move move)
{
    enum BattleMoveEffects effect = GetMoveEffect(move);
    return effect == EFFECT_RECOIL || effect == EFFECT_RECOIL_IF_MISS
        || effect == EFFECT_MAX_HP_50_RECOIL || effect == EFFECT_CHLOROBLAST || effect == EFFECT_STRUGGLE;
}

bool32 CanBattlerEscape(enum BattlerId battler)
{
    enum Ability ability = GetBattlerAbility(battler);
    if (gBattleStruct->battlerState[battler].commanderSpecies != SPECIES_NONE)
        return FALSE;
    else if (GetConfig(B_GHOSTS_ESCAPE) >= GEN_6 && IS_BATTLER_OF_TYPE(battler, TYPE_GHOST))
        return TRUE;
    else if (GetConfig(B_RUN_AWAY) >= GEN_CHAMPIONS && ability == ABILITY_RUN_AWAY)
        return TRUE;
    else if (gBattleMons[battler].volatiles.abyssalEmbrace || gBattleMons[battler].volatiles.spikyGrip
          || gBattleMons[battler].volatiles.scalyScrapper || IsTrapjawActive(battler))
        return FALSE;
    else if (gBattleMons[battler].volatiles.escapePrevention)
        return FALSE;
    else if (IsBattlerJawLocked(battler))
        return FALSE;
    else if (gBattleMons[battler].volatiles.wrapped)
        return FALSE;
    else if (gBattleMons[battler].volatiles.root)
        return FALSE;
    else if (gFieldStatuses & STATUS_FIELD_FAIRY_LOCK)
        return FALSE;
    else if (gBattleMons[battler].volatiles.semiInvulnerable == STATE_SKY_DROP_TARGET)
        return FALSE;
    else
        return TRUE;
}

static enum DamageCategory GetStatAdaptiveMoveCategory(enum BattlerId battler, enum BattleMoveEffects effect)
{
    if (effect == EFFECT_PHOTON_GEYSER
     || (GetActiveGimmick(battler) == GIMMICK_TERA
      && (effect == EFFECT_TERA_BLAST
       || (effect == EFFECT_TERA_STARSTORM
        && GetBaseSpecies(GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES)) == SPECIES_TERAPAGOS))))
        return GetCategoryBasedOnStats(battler);
    return DAMAGE_CATEGORY_NONE;
}

bool32 IsSpikyGripPreventingMove(enum BattlerId battler, enum Move move, bool32 categoryResolved)
{
    if (!gBattleMons[battler].volatiles.spikyGrip || move == MOVE_NONE || move == MOVE_UNAVAILABLE || move == MOVE_STRUGGLE)
        return FALSE;

    if (!categoryResolved && !IsDistortionActive())
    {
        enum DamageCategory category = GetStatAdaptiveMoveCategory(battler, GetMoveEffect(move));
        if (category != DAMAGE_CATEGORY_NONE)
            return category == DAMAGE_CATEGORY_PHYSICAL;
    }
    return IsBattleMovePhysical(move);
}

bool32 IsBattlerTaunted(enum BattlerId battler, enum Ability ability)
{
    return ability == ABILITY_FURIOUS_CHARGE || ability == ABILITY_MINDLESS_RAMPAGE
        || gBattleMons[battler].volatiles.tauntTimer != 0 || IsRagebaiterActive();
}

bool32 IsTauntPreventingMove(enum BattlerId battler, enum Ability ability, enum Move move)
{
    return IsBattlerTaunted(battler, ability) && IsBattleMoveStatus(move)
        && (GetConfig(B_TAUNT_ME_FIRST) < GEN_5 || GetMoveEffect(move) != EFFECT_ME_FIRST);
}

bool32 CanApplyMeanLook(enum BattlerId battler)
{
    return !gBattleMons[battler].volatiles.escapePrevention
        && !(GetConfig(B_GHOSTS_ESCAPE) >= GEN_6 && IS_BATTLER_OF_TYPE(battler, TYPE_GHOST));
}

bool32 CanApplyLeechSeed(enum BattlerId battler)
{
    return !gBattleMons[battler].volatiles.leechSeed && !IS_BATTLER_OF_TYPE(battler, TYPE_GRASS);
}

bool32 IsPsychicTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain)
{
    return IsBattlerTerrainAffected(battler, ability, holdEffect, B_TERRAIN_PSYCHIC, currTerrain);
}

bool32 IsMistyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain)
{
    return IsBattlerTerrainAffected(battler, ability, holdEffect, B_TERRAIN_MISTY, currTerrain);
}

bool32 IsGrassyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain)
{
    return IsBattlerTerrainAffected(battler, ability, holdEffect, B_TERRAIN_GRASSY, currTerrain);
}

bool32 IsElectricTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain)
{
    return IsBattlerTerrainAffected(battler, ability, holdEffect, B_TERRAIN_ELECTRIC, currTerrain);
}

bool32 IsAnyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain)
{
    if (currTerrain == B_TERRAIN_NONE)
        return FALSE;
    return IsBattlerTerrainAffected(battler, ability, holdEffect, currTerrain, currTerrain);
}

bool32 IsBattlerTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain terrain, enum BattleTerrain currTerrain)
{
    if (currTerrain != terrain)
        return FALSE;
    if (IsSemiInvulnerable(battler, CHECK_ALL))
        return FALSE;
    if (ability == ABILITY_SHOCKBORN && terrain == B_TERRAIN_ELECTRIC)
        return TRUE;

    return IsBattlerGrounded(battler, ability, holdEffect);
}

enum Stat GetHighestStatId(enum BattlerId battler)
{
    enum Stat highestId = STAT_ATK;
    bool32 wonderRoom = (gFieldStatuses & STATUS_FIELD_WONDER_ROOM) != 0;
    u32 highestStat = gBattleMons[battler].attack;

    for (enum Stat stat = STAT_DEF; stat < NUM_STATS; stat++)
    {
        if (stat == STAT_SPEED)
            continue;

        u32 statVal;
        switch (stat)
        {
        case STAT_ATK:
            statVal = gBattleMons[battler].attack;
            break;
        case STAT_DEF:
            statVal = wonderRoom ? gBattleMons[battler].spDefense : gBattleMons[battler].defense;
            break;
        case STAT_SPATK:
            statVal = gBattleMons[battler].spAttack;
            break;
        case STAT_SPDEF:
            statVal = wonderRoom ? gBattleMons[battler].defense : gBattleMons[battler].spDefense;
            break;
        default:
            continue;
        }

        if (statVal > highestStat)
        {
            highestStat = statVal;
            highestId = stat;
        }
    }

    if (gBattleMons[battler].speed > highestStat)
        highestId = STAT_SPEED;

    return highestId;
}

static u32 GetStatValueWithStages(enum BattlerId battler, enum Stat stat)
{
    u32 statValue;

    switch (stat)
    {
    case STAT_ATK:
        statValue = gBattleMons[battler].attack;
        break;
    case STAT_DEF:
        statValue = gBattleMons[battler].defense;
        break;
    case STAT_SPATK:
        statValue = gBattleMons[battler].spAttack;
        break;
    case STAT_SPDEF:
        statValue = gBattleMons[battler].spDefense;
        break;
    case STAT_SPEED:
        statValue = gBattleMons[battler].speed;
        break;
    default:
        return 0;
    }

    statValue *= gStatStageRatios[gBattleMons[battler].statStages[stat]][0];
    statValue /= gStatStageRatios[gBattleMons[battler].statStages[stat]][1];

    return statValue;
}

enum Stat GetParadoxHighestStatId(enum BattlerId battler)
{
    enum Stat highestId = STAT_ATK;
    bool32 wonderRoom = gFieldStatuses & STATUS_FIELD_WONDER_ROOM;
    u32 highestStat = GetStatValueWithStages(battler, STAT_ATK);

    for (enum Stat stat = STAT_DEF; stat < NUM_STATS; stat++)
    {
        if (stat == STAT_SPEED)
            continue;

        u32 statValue;
        switch (stat)
        {
        case STAT_DEF:
            statValue = wonderRoom ? gBattleMons[battler].spDefense : gBattleMons[battler].defense;
            statValue *= gStatStageRatios[gBattleMons[battler].statStages[STAT_DEF]][0];
            statValue /= gStatStageRatios[gBattleMons[battler].statStages[STAT_DEF]][1];
            break;
        case STAT_SPDEF:
            statValue = wonderRoom ? gBattleMons[battler].defense : gBattleMons[battler].spDefense;
            statValue *= gStatStageRatios[gBattleMons[battler].statStages[STAT_SPDEF]][0];
            statValue /= gStatStageRatios[gBattleMons[battler].statStages[STAT_SPDEF]][1];
            break;
        default:
            statValue = GetStatValueWithStages(battler, stat);
            break;
        }
        if (statValue > highestStat)
        {
            highestStat = statValue;
            highestId = stat;
        }
    }

    u32 speed = GetStatValueWithStages(battler, STAT_SPEED);
    if (speed > highestStat)
        highestId = STAT_SPEED;

    return highestId;
}

static void ResetParadoxWeatherStat(enum BattlerId battler)
{
    if (gBattleMons[battler].ability == ABILITY_PROTOSYNTHESIS
     && !gBattleMons[battler].volatiles.boosterEnergyActivated)
        gBattleMons[battler].volatiles.paradoxBoostedStat = 0;
}

static void ResetParadoxTerrainStat(enum BattlerId battler)
{
    if (gBattleMons[battler].ability == ABILITY_QUARK_DRIVE
     && !gBattleMons[battler].volatiles.boosterEnergyActivated)
        gBattleMons[battler].volatiles.paradoxBoostedStat = 0;
}

enum Stat GetParadoxBoostedStatId(enum BattlerId battler)
{
    if (gBattleMons[battler].volatiles.paradoxBoostedStat == 0)
        gBattleMons[battler].volatiles.paradoxBoostedStat = GetParadoxHighestStatId(battler);

    return gBattleMons[battler].volatiles.paradoxBoostedStat;
}

// Return only effects that can currently affect this particular opponent.
// Re-evaluate between targets so the first sleep can activate Sleep Clause.
u32 GetSporeCloudEffects(enum BattlerId source, enum BattlerId target, enum Ability targetAbility)
{
    u32 effects = 0;
    if (!IsBattlerAlive(source) || !IsBattlerAlive(target) || IsBattlerAlly(source, target)
     || !IsAffectedByPowderMove(target, targetAbility, GetBattlerHoldEffect(target)))
        return 0;

    enum BattlerId savedAbilityBattler = gBattlerAbility;
    const enum MoveEffect statuses[] = {MOVE_EFFECT_TOXIC, MOVE_EFFECT_SLEEP, MOVE_EFFECT_PARALYSIS};
    for (u32 i = 0; i < ARRAY_COUNT(statuses); i++)
        if (CanSetNonVolatileStatus(source, target, ABILITY_SPORE_CLOUD, targetAbility, statuses[i], CHECK_TRIGGER))
            effects |= 1u << statuses[i];
    gBattlerAbility = savedAbilityBattler;
    return effects;
}

bool32 CanHypnoticPatternSleep(enum BattlerId source, enum BattlerId target, enum Ability targetAbility)
{
    if (!IsBattlerAlive(source) || !IsBattlerAlive(target) || IsBattlerAlly(source, target))
        return FALSE;

    enum BattlerId savedAbilityBattler = gBattlerAbility;
    bool32 canSleep = CanSetNonVolatileStatus(source, target, ABILITY_HYPNOTIC_PATTERN, targetAbility, MOVE_EFFECT_SLEEP, CHECK_TRIGGER);
    gBattlerAbility = savedAbilityBattler;
    return canSleep;
}

enum MoveEffect GetApexMoveStatus(enum Ability ability, enum Type moveType)
{
    if (ability == ABILITY_ICEBORN && moveType == TYPE_ICE)
        return MOVE_EFFECT_FROSTBITE;
    if (ability == ABILITY_SHOCKBORN && moveType == TYPE_ELECTRIC)
        return MOVE_EFFECT_PARALYSIS;
    if ((ability == ABILITY_FLAMEBORN && moveType == TYPE_FIRE)
     || (ability == ABILITY_BLACKENED_WINGS && moveType == TYPE_DARK))
        return MOVE_EFFECT_BURN;
    return MOVE_EFFECT_NONE;
}

bool32 CanFrigidStareFrostbite(enum BattlerId battler, enum BattlerId target, enum Ability targetAbility)
{
    if (IsBattlerAlly(battler, target) || !IsBattlerPresent(target))
        return FALSE;

    enum BattlerId savedAbilityBattler = gBattlerAbility;
    bool32 canFrostbite = CanSetNonVolatileStatus(battler, target, ABILITY_FRIGID_STARE, targetAbility, MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER);
    gBattlerAbility = savedAbilityBattler;
    return canFrostbite;
}

enum MoveEffect GetHighVoltageStatus(enum BattlerId source, enum BattlerId target, enum Ability targetAbility, bool32 choose)
{
    enum BattlerId savedAbilityBattler = gBattlerAbility;
    bool32 burn = CanSetNonVolatileStatus(source, target, ABILITY_HIGH_VOLTAGE, targetAbility, MOVE_EFFECT_BURN, CHECK_TRIGGER);
    bool32 paralysis = CanSetNonVolatileStatus(source, target, ABILITY_HIGH_VOLTAGE, targetAbility, MOVE_EFFECT_PARALYSIS, CHECK_TRIGGER);
    gBattlerAbility = savedAbilityBattler;
    if (burn && paralysis && choose)
        return RandomUniform(RNG_HIGH_VOLTAGE, 0, 1) ? MOVE_EFFECT_BURN : MOVE_EFFECT_PARALYSIS;
    if (burn)
        return MOVE_EFFECT_BURN;
    return paralysis ? MOVE_EFFECT_PARALYSIS : MOVE_EFFECT_NONE;
}

bool32 CanBeSlept(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef, enum SleepClauseBlock isBlockedBySleepClause)
{
    if (IsSleepClauseActiveForSide(GetBattlerSide(battlerDef)) && isBlockedBySleepClause != NOT_BLOCKED_BY_SLEEP_CLAUSE)
        return FALSE;

    if (isBlockedBySleepClause == NOT_BLOCKED_BY_SLEEP_CLAUSE)
        gBattleStruct->sleepClauseNotBlocked = TRUE;

    bool32 effect = FALSE;
    if (CanSetNonVolatileStatus(
            battlerAtk,
            battlerDef,
            ABILITY_NONE, // attacker ability does not matter
            abilityDef,
            MOVE_EFFECT_SLEEP, // also covers yawn
            CHECK_TRIGGER))
        effect = TRUE;

    gBattleStruct->sleepClauseNotBlocked = FALSE;
    return effect;
}

u32 AdvanceBadPoisonDamage(enum BattlerId battler)
{
    if ((gBattleMons[battler].status1 & STATUS1_TOXIC_COUNTER) < STATUS1_TOXIC_TURN(15))
        gBattleMons[battler].status1 += STATUS1_TOXIC_TURN(1);
    u32 stage = (gBattleMons[battler].status1 & STATUS1_TOXIC_COUNTER) / STATUS1_TOXIC_TURN(1);
    u32 damage = max(1, GetBattlerMaxHP(battler) / 16) * stage;
    return HasOpposingNeurotoxic(battler, NULL) ? damage * 2 : damage;
}

bool32 CanBePoisoned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef)
{
    if (CanSetNonVolatileStatus(
            battlerAtk,
            battlerDef,
            abilityAtk,
            abilityDef,
            MOVE_EFFECT_TOXIC, // also covers poison
            CHECK_TRIGGER))
        return TRUE;
    return FALSE;
}

// TODO: check order of battlerAtk and battlerDef
bool32 CanBeBurned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef)
{
    if (CanSetNonVolatileStatus(
            battlerAtk,
            battlerDef,
            ABILITY_NONE, // attacker ability does not matter
            abilityDef,
            MOVE_EFFECT_BURN,
            CHECK_TRIGGER))
        return TRUE;
    return FALSE;
}

bool32 CanBeParalyzed(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef)
{
    if (CanSetNonVolatileStatus(
            battlerAtk,
            battlerDef,
            ABILITY_NONE, // attacker ability does not matter
            abilityDef,
            MOVE_EFFECT_PARALYSIS,
            CHECK_TRIGGER))
        return TRUE;
    return FALSE;
}

bool32 CanFrigidSpikesFrostbite(enum BattlerId battler, enum Ability ability)
{
    return CanSetNonVolatileStatus(battler, battler, ABILITY_NONE, ability, MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER);
}

bool32 CanBeFrozen(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef)
{
    if (CanSetNonVolatileStatus(
            battlerAtk,
            battlerDef,
            ABILITY_NONE, // attacker ability does not matter
            abilityDef,
            MOVE_EFFECT_FREEZE,
            CHECK_TRIGGER))
        return TRUE;
    return FALSE;
}

bool32 IsSafeguardProtected(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk)
{
    if (!(gSideStatuses[GetBattlerSide(battlerDef)] & SIDE_STATUS_SAFEGUARD))
        return FALSE;
    if (IsBattlerAlly(battlerAtk, battlerDef))
        return TRUE;
    if (abilityAtk == ABILITY_INFILTRATOR)
        return FALSE;
    return TRUE;
}

bool32 CanSetNonVolatileStatus(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum MoveEffect effect, enum ResultOption option)
{
    bool32 upgradePoison = effect == MOVE_EFFECT_TOXIC && option == CHECK_TOXIC_UPGRADE
        && (gBattleMons[battlerDef].status1 & STATUS1_ANY) == STATUS1_POISON;
    const u8 *battleScript = NULL;
    u32 sideBattler = 0;
    bool32 abilityAffected = FALSE;
    gBattlerAbility = battlerDef;

    // Move specific checks
    switch (effect)
    {
    case MOVE_EFFECT_POISON:
    case MOVE_EFFECT_TOXIC:
        if ((gBattleMons[battlerDef].status1 & STATUS1_PSN_ANY) && !upgradePoison)
        {
            battleScript = BattleScript_AlreadyPoisoned;
        }
        else if (abilityAtk != ABILITY_CORROSION && IS_BATTLER_ANY_TYPE(battlerDef, TYPE_POISON, TYPE_STEEL))
        {
            battleScript = BattleScript_DoesntAffectScripting;
        }
        else if ((sideBattler = IsAbilityOnSide(battlerDef, ABILITY_PASTEL_VEIL)))
        {
            abilityAffected = TRUE;
            gBattlerAbility = sideBattler - 1;
            abilityDef = ABILITY_PASTEL_VEIL;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        else if (abilityDef == ABILITY_IMMUNITY)
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        break;
    case MOVE_EFFECT_PARALYSIS:
        if (gBattleMons[battlerDef].status1 & STATUS1_PARALYSIS)
        {
            battleScript = BattleScript_AlreadyParalyzed;
        }
        else if (GetConfig(B_PARALYZE_ELECTRIC) >= GEN_6 && IS_BATTLER_OF_TYPE(battlerDef, TYPE_ELECTRIC))
        {
            battleScript = BattleScript_DoesntAffectScripting;
        }
        else if (abilityDef == ABILITY_LIMBER)
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        break;
    case MOVE_EFFECT_BURN:
        if (gBattleMons[battlerDef].status1 & STATUS1_BURN)
        {
            battleScript = BattleScript_AlreadyBurned;
        }
        else if (IS_BATTLER_OF_TYPE(battlerDef, TYPE_FIRE))
        {
            battleScript = BattleScript_DoesntAffectScripting;
        }
        else if (abilityDef == ABILITY_WATER_VEIL || abilityDef == ABILITY_WATER_BUBBLE)
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        else if (abilityDef == ABILITY_THERMAL_EXCHANGE)
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        break;
    case MOVE_EFFECT_SLEEP:
        if (gBattleMons[battlerDef].status1 & STATUS1_SLEEP)
        {
            battleScript = BattleScript_AlreadyAsleep;
        }
        else if (UproarWakeUpCheck(battlerDef))
        {
            battleScript = BattleScript_CantMakeAsleep;
        }
        else if (!gBattleStruct->sleepClauseNotBlocked && CanSleepDueToSleepClause(battlerAtk, battlerDef, option))
        {
            battleScript = BattleScript_SleepClauseBlocked;
        }
        else if (IsElectricTerrainAffected(battlerDef, abilityDef, GetBattlerHoldEffect(battlerDef), gFieldTimers.terrain))
        {
            battleScript = BattleScript_ElectricTerrainPrevents;
        }
        else if ((sideBattler = IsAbilityOnSide(battlerDef, ABILITY_SWEET_VEIL)))
        {
            abilityAffected = TRUE;
            gBattlerAbility = sideBattler - 1;
            abilityDef = ABILITY_SWEET_VEIL;
            battleScript = BattleScript_AbilityProtectedTarget;
        }
        else if ((abilityDef == ABILITY_VITAL_SPIRIT || abilityDef == ABILITY_BEAR_NECESSITIES) || HasInsomniaAbility(abilityDef))
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_PrintAbilityMadeIneffectiveRet;
        }
        break;
    case MOVE_EFFECT_FREEZE:
    case MOVE_EFFECT_FROSTBITE:
        if (gBattleMons[battlerDef].status1 & STATUS1_ICY_ANY)
        {
            battleScript = BattleScript_AlreadyBurned;
        }
        else if ((abilityAtk != ABILITY_SHIVERING_MESS && IS_BATTLER_OF_TYPE(battlerDef, TYPE_ICE)) || IsBattlerWeatherAffected(GetBattlerHoldEffect(battlerDef), GetWeather(), B_WEATHER_SUN))
        {
            battleScript = BattleScript_DoesntAffectScripting;
        }
        else if (abilityDef == ABILITY_MAGMA_ARMOR)
        {
            abilityAffected = TRUE;
            battleScript = BattleScript_DoesntAffectScripting;
        }
        break;
    default:
        break;
    }

    if (IsNonVolatileStatusBlocked(battlerDef, abilityDef, abilityAffected, battleScript, option))
        return FALSE;

    // Checks that apply to all non volatile statuses
    if (HasComatoseAbility(battlerDef, abilityDef) || abilityDef == ABILITY_PURIFYING_SALT
     || abilityDef == ABILITY_FURIOUS_CHARGE || abilityDef == ABILITY_INNER_FURNACE)
    {
        abilityAffected = TRUE;
        battleScript = BattleScript_AbilityProtectedTarget;
    }
    else if (IsMistyTerrainAffected(battlerDef, abilityDef, GetBattlerHoldEffect(battlerDef), gFieldTimers.terrain))
    {
        battleScript = BattleScript_MistyTerrainPrevents;
    }
    else if (IsLeafGuardProtected(battlerDef, abilityDef))
    {
        abilityAffected = TRUE;
        battleScript = BattleScript_AbilityProtectedTarget;
    }
    else if (IsShieldsDownProtected(battlerDef, abilityDef))
    {
        abilityAffected = TRUE;
        battleScript = BattleScript_AbilityProtectedTarget;
    }
    else if (!gBattleStruct->ignoreOrbFailure && (sideBattler = IsFlowerVeilProtected(battlerDef)))
    {
        abilityAffected = TRUE;
        gBattlerAbility = sideBattler - 1;
        abilityDef = GetBattlerAbility(gBattlerAbility);
        battleScript = BattleScript_FlowerVeilProtects;
    }
    else if (!gBattleStruct->ignoreOrbFailure && IsSafeguardProtected(battlerAtk, battlerDef, abilityAtk))
    {
        battleScript = BattleScript_SafeguardProtectedRet;
    }
    else if ((gBattleMons[battlerDef].status1 & STATUS1_ANY) && !upgradePoison)
    {
        battleScript = BattleScript_ButItFailedRet;
    }

    if (IsNonVolatileStatusBlocked(battlerDef, abilityDef, abilityAffected, battleScript, option))
        return FALSE;

    return TRUE;
}

static bool32 IsNonVolatileStatusBlocked(enum BattlerId battlerDef, enum Ability abilityDef, bool32 abilityAffected, const u8 *battleScript, enum ResultOption option)
{
    if (battleScript != NULL)
    {
        if (option == RUN_SCRIPT)
        {
            gBattleScripting.battler = gEffectBattler = battlerDef;
            if (abilityAffected)
            {
                gLastUsedAbility = abilityDef;
                RecordAbilityBattle(gBattlerAbility, abilityDef);
            }
            gBattlescriptCurrInstr = battleScript;
        }

        return TRUE;
    }

    return FALSE;
}

static bool32 CanSleepDueToSleepClause(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum ResultOption option)
{
    // Can freely sleep own partner
    if (IsDoubleBattle() && IsSleepClauseEnabled() && IsBattlerAlly(battlerAtk, battlerDef))
    {
        if (option == RUN_SCRIPT)
            gBattleStruct->battlerState[battlerDef].sleepClauseEffectExempt = TRUE;
        return FALSE;
    }

    if (option == RUN_SCRIPT)
        gBattleStruct->battlerState[battlerDef].sleepClauseEffectExempt = FALSE;
    // Can't sleep if clause is active otherwise
    if (IsSleepClauseActiveForSide(GetBattlerSide(battlerDef)))
        return TRUE;

    return FALSE;
}

bool32 CanBeConfused(enum BattlerId battlerAtk, enum BattlerId effectBattler)
{
    enum Ability effectAbility = GetBattlerAbility(effectBattler);

    if (gBattleMons[effectBattler].volatiles.confusionTimer > 0
     || IsSafeguardProtected(battlerAtk, effectBattler, GetBattlerAbility(battlerAtk))
     || IsMistyTerrainAffected(effectBattler, effectAbility, GetBattlerHoldEffect(effectBattler), gFieldTimers.terrain)
     || IsAbilityAndRecord(effectBattler, effectAbility, ABILITY_OWN_TEMPO))
        return FALSE;

    return TRUE;
}

// second argument is 1/X of current hp compared to max hp
bool32 HasEnoughHpToEatBerry(enum BattlerId battler, enum Ability ability, u32 hpFraction, enum Item itemId)
{
    if (!IsBattlerAlive(battler))
        return FALSE;
    if (gBattleScripting.overrideBerryRequirements)
        return TRUE;
    if (gBattleMons[battler].hp <= gBattleMons[battler].maxHP / hpFraction)
        return TRUE;

    if (hpFraction <= 4 && GetItemPocket(itemId) == POCKET_BERRIES
         && gBattleMons[battler].hp <= gBattleMons[battler].maxHP / 2
         && IsAbilityAndRecord(battler, GetBattlerAbility(battler), ABILITY_GLUTTONY))
        return TRUE;

    return FALSE;
}

void ClearVariousBattlerFlags(enum BattlerId battler)
{
    gBattleMons[battler].volatiles.furyCutterCounter = 0;
    gBattleMons[battler].volatiles.destinyBond = 0;
    gBattleMons[battler].volatiles.glaiveRush = FALSE;
    gBattleMons[battler].volatiles.grudge = FALSE;
}

void HandleAction_RunBattleScript(void)
{
    RunBattleScriptCommands();
}

u32 SetRandomTarget(enum BattlerId battlerAtk)
{
    enum BattlerId target;
    static const u8 targets[NUM_BATTLE_SIDES][MAX_BATTLERS_COUNT / 2] =
    {
        [B_SIDE_PLAYER] = {B_POSITION_OPPONENT_LEFT, B_POSITION_OPPONENT_RIGHT},
        [B_SIDE_OPPONENT] = {B_POSITION_PLAYER_LEFT, B_POSITION_PLAYER_RIGHT},
    };

    if (IsDoubleBattle())
    {
        target = GetBattlerAtPosition(targets[GetBattlerSide(battlerAtk)][RandomUniform(RNG_RANDOM_TARGET, 0, 1)]);
        if (!IsBattlerAlive(target))
            target ^= BIT_FLANK;
    }
    else
    {
        target = GetBattlerAtPosition(targets[GetBattlerSide(battlerAtk)][0]);
    }

    return target;
}

u32 GetBattleMoveTarget(enum Move move, enum MoveTarget moveTarget)
{
    u32 targetBattler = 0;
    enum BattleSide side;

    if (moveTarget == TARGET_NONE)
        moveTarget = GetBattlerMoveTargetType(gBattlerAttacker, move);

    switch (moveTarget)
    {
    case TARGET_SELECTED:
    case TARGET_SMART:
    case TARGET_OPPONENT:
    case TARGET_RANDOM:
        side = (GetBattlerSide(gBattlerAttacker) ^ BIT_SIDE);
        if (IsAffectedByFollowMe(gBattlerAttacker, side, move))
            targetBattler = GetFollowMeTarget(gBattlerAttacker, side, move);
        else
            targetBattler = SetRandomTarget(gBattlerAttacker);
        break;
    case TARGET_DEPENDS:
    case TARGET_BOTH:
    case TARGET_FOES_AND_ALLY:
        targetBattler = GetBattlerLeftFoe(gBattlerAttacker);
        if (IsDoubleBattle() && !IsBattlerAlive(targetBattler))
            targetBattler ^= BIT_FLANK;
        break;
    case TARGET_OPPONENTS_FIELD:
        targetBattler = GetBattlerLeftFoe(gBattlerAttacker);
        break;
    case TARGET_USER_OR_ALLY:
        if (!IsBattlerAlive(GetPartnerBattler(gBattlerAttacker)))
            targetBattler = gBattlerAttacker;
        break;
    case TARGET_USER:
    default:
        targetBattler = gBattlerAttacker;
        break;
    case TARGET_ALLY:
        if (IsBattlerAlive(GetPartnerBattler(gBattlerAttacker)))
            targetBattler = GetPartnerBattler(gBattlerAttacker);
        else
            targetBattler = gBattlerAttacker;
        break;
    }

    gBattleStruct->moveTarget[gBattlerAttacker] = targetBattler;

    return targetBattler;
}

enum HoldEffect GetBattlerHoldEffect(enum BattlerId battler)
{
    return GetBattlerHoldEffectInternal(battler, GetBattlerAbility(battler));
}

enum HoldEffect GetBattlerHoldEffectIgnoreAbility(enum BattlerId battler)
{
    return GetBattlerHoldEffectInternal(battler, ABILITY_NONE);
}

enum HoldEffect GetBattlerHoldEffectInternal(enum BattlerId battler, enum Ability ability)
{
    enum HoldEffect holdEffect;

    if (gBattleStruct->battlerState[battler].notOnField)
        return HOLD_EFFECT_NONE;
    if (gSpecialStatuses[battler].attackerInParty)
        return HOLD_EFFECT_NONE;

    if (HasApexAbility(battler))
    {
        gPotentialItemEffectBattler = battler;
        return HOLD_EFFECT_APEX_METEORITE;
    }

    if (gBattleMons[battler].volatiles.embargoTimer
     || gFieldStatuses & STATUS_FIELD_MAGIC_ROOM
     || (ability == ABILITY_KLUTZ && !gBattleMons[battler].volatiles.gastroAcid))
    {
        holdEffect = GetItemHoldEffect(gBattleMons[battler].item);

        if (holdEffect == HOLD_EFFECT_DOUBLE_PRIZE)
        {
            gPotentialItemEffectBattler = battler;
            return holdEffect;
        }
        return HOLD_EFFECT_NONE;
    }

    gPotentialItemEffectBattler = battler;
    return GetItemHoldEffect(gBattleMons[battler].item);
}

enum HoldEffect GetBattlerHoldEffectIgnoreNegation(enum BattlerId battler)
{
    if (gBattleStruct->battlerState[battler].notOnField)
        return HOLD_EFFECT_NONE;
    if (gSpecialStatuses[battler].attackerInParty)
        return HOLD_EFFECT_NONE;

    gPotentialItemEffectBattler = battler;
    return GetItemHoldEffect(gBattleMons[battler].item);
}

u32 GetBattlerHoldEffectParam(enum BattlerId battler)
{
    return GetItemHoldEffectParam(gBattleMons[battler].item);
}

bool32 CanBattlerAvoidContactEffects(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move)
{
    if (holdEffectAtk == HOLD_EFFECT_PROTECTIVE_PADS)
    {
        RecordItemEffectBattle(battlerAtk, HOLD_EFFECT_PROTECTIVE_PADS);
        return TRUE;
    }

    return !IsMoveMakingContact(battlerAtk, battlerDef, abilityAtk, holdEffectAtk, move);
}

bool32 IsMoveMakingContact(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move)
{
    if (!(MoveMakesContact(move) || (GetMoveEffect(move) == EFFECT_SHELL_SIDE_ARM
                                  && gBattleStruct->shellSideArmCategory[battlerAtk][battlerDef] == DAMAGE_CATEGORY_PHYSICAL)))
    {
        return FALSE;
    }
    else if (holdEffectAtk == HOLD_EFFECT_PUNCHING_GLOVE && IsPunchingMove(move))
    {
        RecordItemEffectBattle(battlerAtk, HOLD_EFFECT_PUNCHING_GLOVE);
        return FALSE;
    }
    else if (abilityAtk == ABILITY_AFTERIMAGE_SLASH && gSpecialStatuses[battlerAtk].parentalBondState == PARENTAL_BOND_2ND_HIT
          && IsSlicingMove(move))
    {
        return FALSE;
    }
    else if (abilityAtk == ABILITY_LONG_REACH)
    {
        RecordAbilityBattle(battlerAtk, ABILITY_LONG_REACH);
        return FALSE;
    }
    return TRUE;
}

static inline bool32 IsSideProtected(enum BattlerId battler, enum ProtectMethod method)
{
    return gProtectStructs[battler].protected == method
        || gProtectStructs[GetPartnerBattler(battler)].protected == method;
}

static bool32 IsCraftyShieldProtected(u32 battlerAtk, u32 battlerDef, u32 move)
{
    if (!IsBattleMoveStatus(move))
        return FALSE;

    if (!IsSideProtected(battlerDef, PROTECT_CRAFTY_SHIELD))
        return FALSE;

    if (GetMoveEffect(move) == EFFECT_HOLD_HANDS)
        return TRUE;

    u32 moveTarget = GetBattlerMoveTargetType(battlerAtk, move);
    if (!IsBattlerAlly(battlerAtk, battlerDef)
     && moveTarget != TARGET_OPPONENTS_FIELD
     && moveTarget != TARGET_ALL_BATTLERS)
        return TRUE;

    return FALSE;
}

bool32 CanApexAbilityBypassProtect(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability ability, enum Move move)
{
    if (move == MOVE_NONE || move == MOVE_UNAVAILABLE)
        return FALSE;
    if (ability == ABILITY_40_DAY_STORM && GetBattleMoveType(move) == TYPE_FLYING
     && IsBattlerWeatherAffected(GetBattlerHoldEffect(battlerAtk), GetWeather(), B_WEATHER_RAIN))
        return TRUE;
    if (ability == ABILITY_ABYSSAL_JAWS && IsBitingMove(move))
        return gAiLogicData->aiCalcInProgress ? IsAbyssalJawsMove(battlerAtk, move)
            : gBattleStruct->abyssalJawsReleasedMoves[battlerAtk] == move;
    if (ability == ABILITY_SOUL_STRIKES)
        return !IsBattleMoveStatus(move);
    if (ability == ABILITY_SPACE_DOMINUS)
        return GetMoveCriticalHitStage(move) > 0;
    if (ability == ABILITY_OMNIPOTENCE)
        return GetBattleMovePriorityForTarget(battlerAtk, ability, move, battlerDef) <= 0;
    if (ability == ABILITY_RIP_AND_TEAR)
        return IsSlicingMove(move);
    if (ability == ABILITY_BALANCE_MASTER)
        return IsMoveMakingContact(battlerAtk, battlerDef, ability, GetBattlerHoldEffect(battlerAtk), move);
    return FALSE;
}

bool32 IsBattlerProtected(struct BattleCalcValues *cv)
{
    if (gProtectStructs[cv->battlerDef].protected == PROTECT_NONE
     && gProtectStructs[GetPartnerBattler(cv->battlerDef)].protected == PROTECT_NONE)
        return FALSE;

    if (GetMoveEffect(cv->move) == EFFECT_CURSE && !IS_BATTLER_OF_TYPE(cv->battlerAtk, TYPE_GHOST))
        return FALSE;

    if (GetBattleMoveType(cv->move) == TYPE_WATER && (GetWeather() & B_WEATHER_RAIN))
    {
        u32 herald = GetSeaHeraldBattler(cv->battlerAtk, TYPE_WATER, cv->abilities);
        if (herald < MAX_BATTLERS_COUNT)
        {
            gSpecialStatuses[cv->battlerDef].breaksThroughProtectFully = TRUE;
            RecordAbilityBattle(herald, ABILITY_SEA_HERALD);
            return FALSE;
        }
    }

    if (CanApexAbilityBypassProtect(cv->battlerAtk, cv->battlerDef, cv->abilities[cv->battlerAtk], cv->move))
    {
        gSpecialStatuses[cv->battlerDef].breaksThroughProtectFully = TRUE;
        RecordAbilityBattle(cv->battlerAtk, cv->abilities[cv->battlerAtk]);
        return FALSE;
    }

    enum MoveTarget moveTarget = GetBattlerMoveTargetType(cv->battlerAtk, cv->move);
    if (moveTarget == TARGET_ALL_BATTLERS)
        return FALSE;

    bool32 isProtected = FALSE;

    if (IsCraftyShieldProtected(cv->battlerAtk, cv->battlerDef, cv->move))
        isProtected = TRUE;
    else if (MoveIgnoresProtect(cv->move))
        isProtected = FALSE;
    else if (IsSideProtected(cv->battlerDef, PROTECT_WIDE_GUARD)
         && (moveTarget == TARGET_BOTH || moveTarget == TARGET_FOES_AND_ALLY))
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_NORMAL)
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_SPIKY_SHIELD)
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_BANEFUL_BUNKER)
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_BURNING_BULWARK && !IsBattleMoveStatus(cv->move))
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_OBSTRUCT && !IsBattleMoveStatus(cv->move))
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_SILK_TRAP && !IsBattleMoveStatus(cv->move))
        isProtected = TRUE;
    else if (gProtectStructs[cv->battlerDef].protected == PROTECT_KINGS_SHIELD && !IsBattleMoveStatus(cv->move))
        isProtected = TRUE;
    else if (IsSideProtected(cv->battlerDef, PROTECT_QUICK_GUARD) && GetChosenMovePriority(cv->battlerAtk, cv->abilities[cv->battlerAtk]) > 0)
        isProtected = TRUE;
    else if (IsSideProtected(cv->battlerDef, PROTECT_MAT_BLOCK) && !IsBattleMoveStatus(cv->move))
        isProtected = TRUE;
    else
        isProtected = FALSE;

    // Only record a bypass if protection would otherwise block this move.
    if (isProtected
     && !MoveIgnoresProtect(cv->move)
     && (cv->abilities[cv->battlerAtk] == ABILITY_UNSEEN_FIST || cv->abilities[cv->battlerAtk] == ABILITY_PIERCING_DRILL)
     && IsMoveMakingContact(cv->battlerAtk, cv->battlerDef, cv->abilities[cv->battlerAtk], cv->holdEffects[cv->battlerAtk], cv->move))
    {
        gSpecialStatuses[cv->battlerDef].breaksThroughProtectFully = TRUE;
        return FALSE;
    }

    return isProtected;
}

enum ProtectType GetProtectType(enum ProtectMethod method)
{
    switch (method)
    {
    case PROTECT_NONE:
        return PROTECT_TYPE_NONE;
    case PROTECT_NORMAL:
    case PROTECT_SPIKY_SHIELD:
    case PROTECT_KINGS_SHIELD:
    case PROTECT_BANEFUL_BUNKER:
    case PROTECT_BURNING_BULWARK:
    case PROTECT_OBSTRUCT:
    case PROTECT_SILK_TRAP:
        return PROTECT_TYPE_SINGLE;
    case PROTECT_WIDE_GUARD:
    case PROTECT_QUICK_GUARD:
    case PROTECT_CRAFTY_SHIELD:
    case PROTECT_MAT_BLOCK:
        return PROTECT_TYPE_SIDE;
    }

    return FALSE;
}

enum InverseBattleCheck
{
    INVERSE_BATTLE,
    NOT_INVERSE_BATTLE
};

enum IronBallCheck
{
    CHECK_IRON_BALL,
    IGNORE_IRON_BALL
};

static bool32 IsBattlerUngroundedByAbilityItemOrEffect(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect)
{
    if (gBattleMons[battler].volatiles.telekinesis)
        return TRUE;
    if (gBattleMons[battler].volatiles.magnetRiseTimer > 0)
        return TRUE;
    if (holdEffect == HOLD_EFFECT_AIR_BALLOON)
        return TRUE;
    if (HasLevitateAbility(ability))
        return TRUE;
    return FALSE;
}

static bool32 IsBattlerGroundedInverseCheck(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum InverseBattleCheck checkInverse, bool32 isAnticipation)
{
    if (holdEffect == HOLD_EFFECT_IRON_BALL)
        return TRUE;
    if (gFieldStatuses & STATUS_FIELD_GRAVITY && isAnticipation == FALSE)
        return TRUE;
    if (B_ROOTED_GROUNDING >= GEN_4 && gBattleMons[battler].volatiles.root)
        return TRUE;
    if (gBattleMons[battler].volatiles.smackDown)
        return TRUE;
    if (IsBattlerUngroundedByAbilityItemOrEffect(battler, ability, holdEffect))
        return FALSE;
    if (IS_BATTLER_OF_TYPE(battler, TYPE_FLYING) && (checkInverse != INVERSE_BATTLE || !IsTypeChartInverted()))
        return FALSE;
    return TRUE;
}

bool32 IsCanopyAllyType(enum BattlerId battler, enum Type type)
{
    enum BattlerId ally = GetPartnerBattler(battler);
    return IsDoubleBattle()
        && IsBattlerPresent(ally) && IS_BATTLER_OF_TYPE(ally, type);
}

bool32 IsBattlerGrounded(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect)
{
    return IsBattlerGroundedInverseCheck(battler, ability, holdEffect, NOT_INVERSE_BATTLE, FALSE);
}

u32 GetMoveSlot(enum Move *moves, enum Move move)
{
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (moves[i] == move)
            break;
    }
    return i;
}

u32 CountOtherBattlersKnowingMove(enum BattlerId battler, enum Move move, bool32 aiCalc)
{
    if (move == MOVE_NONE || move == MOVE_UNAVAILABLE
     || GetMoveSlot(gBattleMons[battler].moves, move) == MAX_MON_MOVES)
        return 0;

    u32 count = 0;
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
    {
        if (other == battler || !IsBattlerPresent(other))
            continue;
        enum Move *moves = aiCalc && !gBattleMons[other].volatiles.multivolved
            ? GetMovesArray(other) : gBattleMons[other].moves;
        if (GetMoveSlot(moves, move) != MAX_MON_MOVES)
            count++;
    }
    return count;
}

u32 GetBattlerWeight(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect)
{
    u32 i;
    u32 weight = GetSpeciesWeight(gBattleMons[battler].species);

    // Autotomize's weight reduction is applied before other weight modifiers (e.g. Heavy Metal / Light Metal / Float Stone).
    for (i = 0; i < gBattleMons[battler].volatiles.autotomizeCount; i++)
    {
        if (weight > 1000)
        {
            weight -= 1000;
        }
        else if (weight <= 1000)
        {
            weight = 1;
            break;
        }
    }

    if (ability == ABILITY_HEAVY_METAL)
        weight *= 2;
    else if (ability == ABILITY_LIGHT_METAL)
        weight /= 2;

    if (holdEffect == HOLD_EFFECT_FLOAT_STONE)
        weight /= 2;

    if (weight == 0)
        weight = 1;

    return weight;
}

u32 CountBattlerStatIncreases(enum BattlerId battler, bool32 countEvasionAcc)
{
    enum Stat i;
    u32 count = 0;

    for (i = 0; i < NUM_BATTLE_STATS; i++)
    {
        if ((i == STAT_ACC || i == STAT_EVASION) && !countEvasionAcc)
            continue;
        if (gBattleMons[battler].statStages[i] > DEFAULT_STAT_STAGE) // Stat is increased.
            count += gBattleMons[battler].statStages[i] - DEFAULT_STAT_STAGE;
    }

    return count;
}

bool32 BattlerHasCopyableChanges(enum BattlerId battler)
{
    u32 i;

    for (i = 0; i < NUM_BATTLE_STATS; i++)
    {
        if (gBattleMons[battler].statStages[i] != DEFAULT_STAT_STAGE)
            return TRUE;
    }

    if (gBattleMons[battler].volatiles.criticalHitBoost)
        return TRUE;

    return FALSE;
}

u32 GetMoveTargetCount(struct DamageContext *ctx)
{
    switch (GetBattlerMoveTargetType(ctx->battlerAtk, ctx->move))
    {
    case TARGET_BOTH:
        return CountTrue(
            IsBattlerAlive(ctx->battlerDef),
            IsBattlerAlive(GetPartnerBattler(ctx->battlerDef))
        );
    case TARGET_FOES_AND_ALLY:
        return CountTrue(
            IsBattlerAlive(ctx->battlerDef),
            IsBattlerAlive(GetPartnerBattler(ctx->battlerDef)),
            IsBattlerAlive(GetPartnerBattler(ctx->battlerAtk))
        );
    case TARGET_OPPONENTS_FIELD:
        return 1;
    case TARGET_DEPENDS:
    case TARGET_SELECTED:
    case TARGET_RANDOM:
    case TARGET_OPPONENT:
        return CountTrue(IsBattlerAlive(ctx->battlerDef));
    case TARGET_USER:
        return CountTrue(IsBattlerAlive(ctx->battlerAtk));
    default:
        return 0;
    }
}

static const u8 sFlailHpScaleToPowerTable[] =
{
    1, 200,
    4, 150,
    9, 100,
    16, 80,
    32, 40,
    48, 20
};

// format: min. weight (hectograms), base power
static const u16 sWeightToDamageTable[] =
{
    100, 20,
    250, 40,
    500, 60,
    1000, 80,
    2000, 100,
    0xFFFF, 0xFFFF
};

static const u8 sSpeedDiffPowerTable[] = {40, 60, 80, 120, 150};
static const u8 sHeatCrashPowerTable[] = {40, 40, 60, 80, 100, 120};
static const u8 sTrumpCardPowerTable[] = {200, 80, 60, 50, 40};

static inline u32 CalcRolloutBasePower(enum BattlerId battlerAtk, u32 basePower)
{
    u32 i;
    for (i = 0; i < gBattleMons[battlerAtk].volatiles.rolloutTimer; i++)
        basePower *= 2;
    if (gBattleMons[battlerAtk].volatiles.defenseCurl)
        basePower *= 2;
    return basePower;
}

static inline u32 CalcFuryCutterBasePower(enum BattlerId battlerAtk, u32 basePower)
{
    for (u32 i = 0; i < gBattleMons[battlerAtk].volatiles.furyCutterCounter; i++)
        basePower *= 2;
    return min(basePower, 160); // The duration to reach 160 depends on a gen
}

static inline u32 CalcTerrainBoostedPower(struct DamageContext *ctx, u32 basePower)
{
    bool32 isTerrainAffected = FALSE;

    if (GetMoveTerrainBoost_GroundCheck(ctx->move) == GROUND_CHECK_USER)
        isTerrainAffected = IsBattlerTerrainAffected(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], GetMoveTerrainBoost_Terrain(ctx->move), ctx->terrain);
    else if (GetMoveTerrainBoost_GroundCheck(ctx->move) == GROUND_CHECK_TARGET)
        isTerrainAffected = IsBattlerTerrainAffected(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef], GetMoveTerrainBoost_Terrain(ctx->move), ctx->terrain);
    else if (ctx->terrain == GetMoveTerrainBoost_Terrain(ctx->move)) // no ground check (Psyblade)
        isTerrainAffected = TRUE;

    if (isTerrainAffected)
        basePower = uq4_12_multiply(basePower, PercentToUQ4_12AddOne(GetMoveTerrainBoost_Percent(ctx->move)));

    return basePower;
}

static inline u32 IsFieldMudSportAffected(enum Type moveType)
{
    if (moveType != TYPE_ELECTRIC)
        return FALSE;

    if (gFieldStatuses & STATUS_FIELD_MUDSPORT)
        return TRUE;

    if (B_SPORT_TURNS < GEN_6)
    {
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        {
            if (gBattleMons[battler].volatiles.mudSport)
                return TRUE;
        }
    }

    return FALSE;
}

static inline u32 IsFieldWaterSportAffected(enum Type moveType)
{
    if (moveType != TYPE_FIRE)
        return FALSE;

    if (gFieldStatuses & STATUS_FIELD_WATERSPORT)
        return TRUE;

    if (B_SPORT_TURNS < GEN_6)
    {
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        {
            if (gBattleMons[battler].volatiles.waterSport)
                return TRUE;
        }
    }

    return FALSE;
}

static inline u32 CalcMoveBasePower(struct DamageContext *ctx)
{
    enum BattlerId battlerAtk = ctx->battlerAtk;
    enum BattlerId battlerDef = ctx->battlerDef;
    enum Move move = ctx->move;

    u32 i;
    u32 basePower = move == MOVE_HIDDEN_POWER && ctx->abilities[battlerAtk] == ABILITY_LEGACY_LEXICON ? 120 : GetMovePower(move);
    u32 moveEffect = GetMoveEffect(move);
    u32 weight, hpFraction, speed;


    switch (moveEffect)
    {
    case EFFECT_PLEDGE:
        if (gBattleStruct->pledgeState == PLEDGE_COMBO_ATTACK)
            basePower = 150;
        break;
    case EFFECT_FLING:
        basePower = GetFlingPowerFromItemId(gBattleMons[battlerAtk].item);
        break;
    case EFFECT_POWER_BASED_ON_USER_HP:
        basePower = gBattleMons[battlerAtk].hp * basePower / gBattleMons[battlerAtk].maxHP;
        break;
    case EFFECT_FLAIL:
        hpFraction = GetScaledHPFraction(gBattleMons[battlerAtk].hp, gBattleMons[battlerAtk].maxHP, 48);
        for (i = 0; i < sizeof(sFlailHpScaleToPowerTable); i += 2)
        {
            if (hpFraction <= sFlailHpScaleToPowerTable[i])
                break;
        }
        basePower = sFlailHpScaleToPowerTable[i + 1];
        break;
    case EFFECT_FURY_CUTTER:
        basePower = CalcFuryCutterBasePower(battlerAtk, basePower);
        break;
    case EFFECT_ROLLOUT:
        basePower = CalcRolloutBasePower(battlerAtk, basePower);
        break;
    case EFFECT_MAGNITUDE:
        basePower = gBattleStruct->magnitudeBasePower;
        break;
    case EFFECT_PRESENT:
        basePower = gBattleStruct->presentBasePower;
        break;
    case EFFECT_TRIPLE_KICK:
        basePower *= 1 + GetMoveStrikeCount(move) - gMultiHitCounter;
        break;
    case EFFECT_SPIT_UP:
        basePower = 100 * gBattleMons[battlerAtk].volatiles.stockpileCounter;
        break;
    case EFFECT_REVENGE:
        if (gProtectStructs[battlerAtk].revengeDoubled & 1u << battlerDef)
            basePower *= 2;
        break;
    case EFFECT_WEATHER_BALL:
        if (GetAttackerWeather(ctx->holdEffects[ctx->battlerAtk], ctx->abilities[ctx->battlerAtk], ctx->weather) & (B_WEATHER_ANY & ~B_WEATHER_STRONG_WINDS))
            basePower *= 2;
        break;
    case EFFECT_SUNBLOOM:
        if (ctx->weather & B_WEATHER_SUN)
            basePower = basePower * 3 / 2;
        break;
    case EFFECT_PURSUIT:
        if (gBattleStruct->battlerState[battlerDef].pursuitTarget
         || (ctx->aiCalc && ctx->abilities[battlerAtk] == ABILITY_RELENTLESS_CHASE && AI_IsRelentlessChaseIntercept(battlerAtk, battlerDef, move)))
            basePower *= 2;
        break;
    case EFFECT_NATURAL_GIFT:
        basePower = gBerries[ItemIdToBerryType(gBattleMons[battlerAtk].item)].naturalGiftPower;
        break;
    case EFFECT_DOUBLE_POWER_ON_ARG_STATUS:
        if ((GetEffectiveBattlerStatus(battlerDef, ctx->abilities[battlerDef]) | (STATUS1_SLEEP * HasComatoseAbility(battlerDef, ctx->abilities[battlerDef]))) & GetMoveEffectArg_Status(move)
         && !((GetMoveAdditionalEffectById(move, 0)->moveEffect == MOVE_EFFECT_REMOVE_STATUS) && DoesSubstituteBlockMove(battlerAtk, battlerDef, move)))
            basePower *= 2;
        break;
    case EFFECT_POWER_BASED_ON_TARGET_HP:
        basePower = gBattleMons[battlerDef].hp * basePower / gBattleMons[battlerDef].maxHP;
        break;
    case EFFECT_ASSURANCE:
        if (gProtectStructs[battlerDef].assuranceDoubled)
            basePower *= 2;
        break;
    case EFFECT_TRUMP_CARD:
        i = GetMoveSlot(gBattleMons[battlerAtk].moves, ctx->chosenMove);
        if (i != MAX_MON_MOVES)
        {
            if (gBattleMons[battlerAtk].pp[i] >= ARRAY_COUNT(sTrumpCardPowerTable))
                basePower = sTrumpCardPowerTable[ARRAY_COUNT(sTrumpCardPowerTable) - 1];
            else
                basePower = sTrumpCardPowerTable[gBattleMons[battlerAtk].pp[i]];
        }
        break;
    case EFFECT_ACROBATICS:
        if (gBattleMons[battlerAtk].item == ITEM_NONE
            // Edge case, because removal of items happens after damage calculation.
            || (gSpecialStatuses[battlerAtk].gemBoost && ctx->holdEffects[battlerAtk] == HOLD_EFFECT_GEMS))
            basePower *= 2;
        break;
    case EFFECT_CLOTHESLINE:
        basePower += 40 * max(0, gBattleMons[battlerAtk].statStages[STAT_SPEED] - DEFAULT_STAT_STAGE);
        basePower += 40 * max(0, gBattleMons[battlerDef].statStages[STAT_SPEED] - DEFAULT_STAT_STAGE);
        basePower = min(basePower, 200);
        break;
    case EFFECT_ANGSTY_SCREAM:
        if (gBattleMons[battlerAtk].hp * 2 < gBattleMons[battlerAtk].maxHP || gBattleMons[battlerAtk].status1 != STATUS1_NONE)
            basePower *= 2;
        break;
    case EFFECT_LOW_KICK:
        weight = GetBattlerWeight(battlerDef, ctx->abilities[battlerDef], ctx->holdEffects[battlerDef]);
        for (i = 0; sWeightToDamageTable[i] != 0xFFFF; i += 2)
        {
            if (sWeightToDamageTable[i] > weight)
                break;
        }
        if (sWeightToDamageTable[i] != 0xFFFF)
            basePower = sWeightToDamageTable[i + 1];
        else
            basePower = 120;
        break;
    case EFFECT_HEAT_CRASH:
        weight = GetBattlerWeight(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk]) / GetBattlerWeight(battlerDef, ctx->abilities[battlerDef], ctx->holdEffects[battlerDef]);
        if (weight >= ARRAY_COUNT(sHeatCrashPowerTable))
            basePower = sHeatCrashPowerTable[ARRAY_COUNT(sHeatCrashPowerTable) - 1];
        else
            basePower = sHeatCrashPowerTable[weight];
        break;
    case EFFECT_PUNISHMENT:
        basePower = 60 + (CountBattlerStatIncreases(battlerDef, FALSE) * 20);
        if (basePower > 200)
            basePower = 200;
        break;
    case EFFECT_STORED_POWER:
        basePower += (CountBattlerStatIncreases(battlerAtk, TRUE) * 20);
        break;
    case EFFECT_ELECTRO_BALL:
        speed = GetBattlerTotalSpeedStat(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk]) / GetBattlerTotalSpeedStat(battlerDef, ctx->abilities[battlerDef], ctx->holdEffects[battlerDef]);
        if (speed >= ARRAY_COUNT(sSpeedDiffPowerTable))
            speed = ARRAY_COUNT(sSpeedDiffPowerTable) - 1;
        basePower = sSpeedDiffPowerTable[speed];
        break;
    case EFFECT_GYRO_BALL:
        {
            u32 attackerSpeed = GetBattlerTotalSpeedStat(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk]);
            if (attackerSpeed == 0)
            {
                basePower = 1;
            }
            else
            {
                basePower = ((25 * GetBattlerTotalSpeedStat(battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef])) / attackerSpeed) + 1;
                if (basePower > 150)
                    basePower = 150;
            }
            break;
        }
    case EFFECT_ECHOED_VOICE:
        // gBattleStruct->echoedVoiceCounter incremented in EndTurnVarious called by DoEndTurnEffects
        if (gBattleStruct->echoedVoiceCounter != 0)
        {
            basePower += (basePower * gBattleStruct->echoedVoiceCounter);
            if (basePower > 200)
                basePower = 200;
        }
        break;
    case EFFECT_PAYBACK:
        if (ctx->aiCalc)
        {
            if (Ai_AttackerMovesAfterTarget(battlerAtk, battlerDef))
                basePower *= 2;
        }
        else if (HasBattlerActedThisTurn(battlerDef)
            && (B_PAYBACK_SWITCH_BOOST < GEN_5 || !BattlerJustSwitchedIn(battlerDef)))
        {
            basePower *= 2;
        }
        break;
    case EFFECT_BOLT_BEAK:
        if (ctx->aiCalc)
        {
            if (!Ai_AttackerMovesAfterTarget(battlerAtk, battlerDef))
                basePower *= 2;
        }
        else if (!HasBattlerActedThisTurn(battlerDef)
              || BattlerJustSwitchedIn(battlerDef))
        {
            basePower *= 2;
        }
        break;
    case EFFECT_FUSION_COMBO:
        if (move == gLastUsedMove)
            break;
        [[fallthrough]];
    case EFFECT_ROUND:
        // don't double power due to previous turn's Round/Fusion move
        if (gCurrentTurnActionNumber != 0
         && gActionsByTurnOrder[gCurrentTurnActionNumber - 1] == B_ACTION_USE_MOVE
         && GetMoveEffect(gLastUsedMove) == moveEffect)
            basePower *= 2;
        break;
    case EFFECT_LASH_OUT:
        if (gProtectStructs[battlerAtk].lashOutAffected)
            basePower *= 2;
        break;
    case EFFECT_TERRAIN_BOOST:
        basePower = CalcTerrainBoostedPower(ctx, basePower);
        break;
    case EFFECT_GRAV_APPLE:
        if (gFieldStatuses & STATUS_FIELD_GRAVITY)
            basePower = uq4_12_multiply(basePower, UQ_4_12(1.5));
        break;
    case EFFECT_TERRAIN_PULSE:
        if (IsAnyTerrainAffected(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk], ctx->terrain))
            basePower *= 2;
        break;
    case EFFECT_BEAT_UP:
        if (GetConfig(B_BEAT_UP) >= GEN_5)
            basePower = CalcBeatUpPower();
        break;
    case EFFECT_RAGE_FIST:
        basePower += 50 * GetBattlerPartyState(battlerAtk)->timesGotHit;
        basePower = (basePower > 350) ? 350 : basePower;
        break;
    case EFFECT_FICKLE_BEAM:
        if (gBattleStruct->fickleBeamBoosted)
            basePower *= 2;
        break;
    case EFFECT_TERA_BLAST:
        if (GetActiveGimmick(battlerAtk) == GIMMICK_TERA && GetBattlerTeraType(battlerAtk) == TYPE_STELLAR)
            basePower = 100;
        break;
    case EFFECT_LAST_RESPECTS:
        basePower += (basePower * min(100, gBattleStruct->faintCounter[GetBattlerTrainer(battlerAtk)]));
        break;
    case EFFECT_SPECIES_POWER_OVERRIDE:
        if (gBattleMons[battlerAtk].species == GetMoveSpeciesPowerOverride_Species(ctx->move))
            basePower = GetMoveSpeciesPowerOverride_Power(ctx->move);
    default:
        break;
    }

    if (basePower == 0)
        basePower = 1;
    return basePower;
}

static inline u32 CalcMoveBasePowerAfterModifiers(struct DamageContext *ctx)
{
    u32 holdEffectParamAtk;
    u32 basePower = CalcMoveBasePower(ctx);
    enum BattlerId battlerAtk = ctx->battlerAtk;
    enum BattlerId battlerDef = ctx->battlerDef;
    enum Move move = ctx->move;
    enum Type moveType = ctx->moveType;
    enum BattleMoveEffects moveEffect = GetMoveEffect(move);

    uq4_12_t holdEffectModifier;
    uq4_12_t modifier = UQ_4_12(1.0);
    u32 atkSide = GetBattlerSide(battlerAtk);

    // move effect
    switch (moveEffect)
    {
    case EFFECT_FACADE:
        if (GetEffectiveBattlerStatus(battlerAtk, ctx->abilities[battlerAtk]) & (STATUS1_BURN | STATUS1_PSN_ANY | STATUS1_PARALYSIS | STATUS1_FROSTBITE))
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case EFFECT_BRINE:
        if (gBattleMons[battlerDef].hp <= (gBattleMons[battlerDef].maxHP / 2))
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case EFFECT_RETALIATE:
    {
        u32 retaliateTimer = gSideTimers[atkSide].retaliateTimer;
        if (retaliateTimer  == 1 || (gAiLogicData->switchInCalc && retaliateTimer == 2))
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    }
    case EFFECT_SOLAR_BEAM:
    {
        u32 weather = GetAttackerWeather(ctx->holdEffects[ctx->battlerAtk], ctx->abilities[ctx->battlerAtk], ctx->weather);
        if ((GetConfig(B_SANDSTORM_SOLAR_BEAM) >= GEN_3 && weather & B_WEATHER_LOW_LIGHT)
            || weather & (B_WEATHER_RAIN | B_WEATHER_ICY_ANY | B_WEATHER_FOG)) // Excludes Sandstorm
            modifier = uq4_12_multiply(modifier, UQ_4_12(0.5));
        break;
    }
    case EFFECT_STOMPING_TANTRUM:
        if (!gAiLogicData->switchInCalc && gBattleStruct->battlerState[battlerAtk].stompingTantrumTimer == 1)
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case EFFECT_MAGNITUDE:
    case EFFECT_EARTHQUAKE:
        if (IsGrassyTerrainAffected(battlerDef, ctx->abilities[battlerDef], ctx->holdEffects[battlerDef], ctx->terrain))
            modifier = uq4_12_multiply(modifier, UQ_4_12(0.5));
        break;
    case EFFECT_KNOCK_OFF:
        if (B_KNOCK_OFF_DMG >= GEN_6
            && gBattleMons[battlerDef].item != ITEM_NONE
            && CanBattlerGetOrLoseItem(battlerDef, battlerAtk, gBattleMons[battlerDef].item))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    // various effects
    for (u32 i = 0; i < gProtectStructs[battlerAtk].helpingHand; i++)
        modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));

    if (gSpecialStatuses[battlerAtk].gemBoost)
        modifier = uq4_12_multiply(modifier, PercentToUQ4_12AddOne(gSpecialStatuses[battlerAtk].gemParam));
    if (moveType == TYPE_ELECTRIC && (ctx->abilities[battlerAtk] == ABILITY_FURCHARGED || gBattleMons[battlerAtk].volatiles.chargeTimer > 0))
        modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
    if (GetMoveEffect(ctx->chosenMove) == EFFECT_ME_FIRST)
        modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
    if (IsGrassyTerrainAffected(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk], ctx->terrain) && moveType == TYPE_GRASS)
        modifier = uq4_12_multiply(modifier, (B_TERRAIN_TYPE_BOOST >= GEN_8 ? UQ_4_12(1.3) : UQ_4_12(1.5)));
    if (IsMistyTerrainAffected(battlerDef, ctx->abilities[battlerDef], ctx->holdEffects[battlerDef], ctx->terrain) && moveType == TYPE_DRAGON)
        modifier = uq4_12_multiply(modifier, UQ_4_12(0.5));
    if (IsElectricTerrainAffected(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk], ctx->terrain) && moveType == TYPE_ELECTRIC)
        modifier = uq4_12_multiply(modifier, (B_TERRAIN_TYPE_BOOST >= GEN_8 ? UQ_4_12(1.3) : UQ_4_12(1.5)));
    if (IsPsychicTerrainAffected(battlerAtk, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk], ctx->terrain) && moveType == TYPE_PSYCHIC)
        modifier = uq4_12_multiply(modifier, (B_TERRAIN_TYPE_BOOST >= GEN_8 ? UQ_4_12(1.3) : UQ_4_12(1.5)));
    if (IsFieldMudSportAffected(ctx->moveType))
        modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_SPORT_DMG_REDUCTION) >= GEN_5 ? 0.33 : 0.5));
    if (IsFieldWaterSportAffected(ctx->moveType))
        modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_SPORT_DMG_REDUCTION) >= GEN_5 ? 0.33 : 0.5));

    // attacker's abilities
    switch (ctx->abilities[battlerAtk])
    {
    case ABILITY_DOUBLE_TEAMING:
        if (!ctx->isSelfInflicted)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_SPICED_DREAMS:
        if (!ctx->isSelfInflicted && IsSpicedDreamsBoosted(battlerAtk, ctx->aiCalc))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_BATTLE_KING:
        // Test Technician against the original power, before either boost.
        if (basePower <= 60)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        if (MoveIsAffectedBySheerForce(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_TECHNICIAN:
    case ABILITY_MONKEY_BUSINESS:
        if (basePower <= 60)
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_MYCELIUM_MIGHT:
        if (moveType == TYPE_GRASS || moveType == TYPE_GROUND)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.25));
        break;
    case ABILITY_FLARE_BOOST:
        if (gBattleMons[battlerAtk].status1 & STATUS1_BURN && IsBattleMoveSpecial(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_TOXIC_BOOST:
        if (gBattleMons[battlerAtk].status1 & STATUS1_PSN_ANY && IsBattleMovePhysical(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_IMMOBILE_FEEDER:
        if (IsHpDrainingMove(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_OTHERWORDLY:
        if (gBattleMons[battlerDef].volatiles.infatuation)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_LORD_OF_THE_SEA:
        if ((gBattleMons[battlerDef].volatiles.wrapped && gBattleMons[battlerDef].volatiles.wrappedMove == MOVE_WHIRLPOOL)
         || (ctx->aiCalc && gAiLogicData->switchInCalc && gAiThinkingStruct->saved[battlerAtk].saved
          && !gBattleMons[battlerDef].volatiles.wrapped && !IsBattlerAlly(battlerAtk, battlerDef)))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_RECKLESS:
    case ABILITY_RAPID_N_RASH:
    case ABILITY_FURIOUS_CHARGE:
        if (moveEffect == EFFECT_RECOIL || moveEffect == EFFECT_RECOIL_IF_MISS)
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.2));
        break;
    case ABILITY_RELENTLESS_CHASE:
        if ((!ctx->aiCalc && gBattleStruct->battlerState[battlerDef].pursuitTarget)
         || (ctx->aiCalc && AI_IsRelentlessChaseIntercept(battlerAtk, battlerDef, move)))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_FISTS_OF_FURY:
        if (IsPunchingMove(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_TRAINING_PUPIL:
        if (IsPunchingMove(move) || IsKickingMove(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.2));
        break;
    case ABILITY_PUNCHING_MASTER:
    case ABILITY_KICKING_MASTER:
        if (IsMartialMasterMove(ctx->abilities[battlerAtk], move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.2));
        break;
    case ABILITY_IRON_FIST:
        if (IsPunchingMove(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_SHEER_FORCE:
        if (MoveIsAffectedBySheerForce(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_SAND_FORCE:
        if ((moveType == TYPE_STEEL || moveType == TYPE_ROCK || moveType == TYPE_GROUND)
            && ctx->weather & B_WEATHER_SANDSTORM)
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_ANALYTIC:
        if (moveEffect == EFFECT_FUTURE_SIGHT)
            break;

        if (ctx->aiCalc)
        {
            if (Ai_AttackerMovesLast(battlerAtk))
               modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        }
        else if (IsLastMonToMove(battlerAtk))
        {
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        }
        break;
    case ABILITY_TOUGH_CLAWS:
    case ABILITY_SCRAP_BRAWLER:
        if (IsMoveMakingContact(battlerAtk, battlerDef, ctx->abilities[battlerAtk], ctx->holdEffects[battlerAtk], ctx->move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_FANGS_FROM_ABOVE:
    case ABILITY_FEROCIOUS_FANGS:
    case ABILITY_SCAREDY_MAW:
    case ABILITY_ABYSSAL_JAWS:
    case ABILITY_STRONG_JAW:
    case ABILITY_SAND_TRAP:
    case ABILITY_GNASHING_TEETH:
        if (IsBitingMove(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_OCTOCANNON:
    case ABILITY_MEGA_LAUNCHER:
    case ABILITY_SCORCHING_BLAST:
        if (IsMegaLauncherMove(move))
        {
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
            if (!ctx->aiCalc && ctx->abilities[battlerAtk] == ABILITY_OCTOCANNON && IsImmediateAbilityCounter(battlerAtk))
                modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        }
        break;
    case ABILITY_WATER_BUBBLE:
        if (moveType == TYPE_WATER)
           modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_STEELWORKER:
        if (moveType == TYPE_STEEL)
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_EARTHEN_MOTHER:
        if (moveType == TYPE_GROUND)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_PIXILATE:
    case ABILITY_RAINBOW_SKIES:
        if (moveType == TYPE_FAIRY && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_ATE_MULTIPLIER) >= GEN_7 ? 1.2 : 1.3));
        break;
    case ABILITY_ANCIENT_HELIX:
        if (moveType == TYPE_ROCK && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_MUTUAL_ORIGIN:
        if (!ctx->isSelfInflicted)
        {
            u32 shared = CountOtherBattlersKnowingMove(battlerAtk, move, ctx->aiCalc);
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.0) + shared * UQ_4_12(0.5));
        }
        break;
    case ABILITY_I_CHOOSE_YOU:
        if (moveType == TYPE_FAIRY && gBattleStruct->battlerState[battlerAtk].ateBoost
         && GetBattlerIChooseYouBall(battlerAtk, ctx->abilities[battlerAtk]) == BALL_MOON)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_GALVANIZE:
        if (moveType == TYPE_ELECTRIC && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_ATE_MULTIPLIER) >= GEN_7 ? 1.2 : 1.3));
        break;
    case ABILITY_REFRIGERATE:
        if (moveType == TYPE_ICE && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_ATE_MULTIPLIER) >= GEN_7 ? 1.2 : 1.3));
        break;
    case ABILITY_DREAMS_OF_FLIGHT:
    case ABILITY_AERILATE:
        if (moveType == TYPE_FLYING && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_ATE_MULTIPLIER) >= GEN_7 ? 1.2 : 1.3));
        break;
    case ABILITY_DRAGONIZE:
        if (moveType == TYPE_DRAGON && gBattleStruct->battlerState[battlerAtk].ateBoost)
            modifier = uq4_12_multiply(modifier, UQ_4_12(GetConfig(B_ATE_MULTIPLIER) >= GEN_7 ? 1.2 : 1.3));
        break;
    case ABILITY_NORMALIZE:
        if (moveType == TYPE_NORMAL && gBattleStruct->battlerState[battlerAtk].ateBoost && GetConfig(B_ATE_MULTIPLIER) >= GEN_7)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_PUNK_ROCK:
        if (IsSoundMove(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_STEELY_SPIRIT:
        if (moveType == TYPE_STEEL)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_40_DAY_STORM:
        if (moveType == TYPE_FLYING && IsBattlerWeatherAffected(ctx->holdEffects[battlerAtk], ctx->weather, B_WEATHER_RAIN))
            modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_BLADED_WINGS:
        if (moveType == TYPE_FLYING || IsSlicingMove(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_UNSTOPPABLE_ROLL:
        modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_GALLANT_GUARDIAN:
    case ABILITY_PRIMAL_PREDATOR:
    case ABILITY_SHARPNESS:
    case ABILITY_RIP_AND_TEAR:
    case ABILITY_HONED_HUNTER:
    case ABILITY_BIG_MEATY_CLAWS:
    case ABILITY_DECAPITATOR:
        if (IsSlicingMove(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_SUPREME_OVERLORD:
        modifier = uq4_12_multiply(modifier, GetSupremeOverlordModifier(battlerAtk));
        break;
    case ABILITY_BONE_COLLECTOR:
        if (!ctx->isSelfInflicted)
        {
            u32 fainted = CountBoneCollectorFaintedMons();
            if (fainted != 0)
            {
                if (ctx->updateFlags)
                    RecordAbilityBattle(battlerAtk, ABILITY_BONE_COLLECTOR);
                modifier = uq4_12_multiply(modifier, PercentToUQ4_12AddOne(20 * fainted));
            }
        }
        break;
    default:
        break;
    }

    // field abilities
    enum BattlerId fieldAbilityBattler = MAX_BATTLERS_COUNT;
    if ((moveType == TYPE_DARK && IsAbilityOnFieldWithArr(ABILITY_DARK_AURA, ctx->abilities, &fieldAbilityBattler))
     || (moveType == TYPE_FAIRY && IsAbilityOnFieldWithArr(ABILITY_FAIRY_AURA, ctx->abilities, &fieldAbilityBattler)))
    {
        if (ctx->updateFlags)
            RecordAbilityBattle(fieldAbilityBattler, ctx->abilities[fieldAbilityBattler]);

        if (IsAbilityOnFieldWithArr(ABILITY_AURA_BREAK, ctx->abilities, &fieldAbilityBattler))
        {
            if (ctx->updateFlags)
                RecordAbilityBattle(fieldAbilityBattler, ctx->abilities[fieldAbilityBattler]);
            modifier = uq4_12_multiply(modifier, UQ_4_12(0.75));
        }
        else
        {
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.33));
        }

    }

    // attacker partner's abilities
    switch (ctx->abilities[GetPartnerBattler(battlerAtk)])
    {
    case ABILITY_BATTERY:
        if (IsBattleMoveSpecial(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_POWER_SPOT:
        modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
        break;
    case ABILITY_STEELY_SPIRIT:
        if (moveType == TYPE_STEEL)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    // target's abilities
    switch (ctx->abilities[ctx->battlerDef])
    {
    case ABILITY_HEATPROOF:
    case ABILITY_WATER_BUBBLE:
        if (moveType == TYPE_FIRE)
        {
            modifier = uq4_12_multiply(modifier, UQ_4_12(0.5));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ctx->abilities[ctx->battlerDef]);
        }
        break;
    case ABILITY_DRY_SKIN:
        if (moveType == TYPE_FIRE)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.25));
        break;
    default:
        break;
    }

    // Forecasts without a held-item effect need neither item parameters nor
    // fixed-point conversions. Keep ordinary damage checks on that fast path.
    if (ctx->holdEffects[battlerAtk] != HOLD_EFFECT_NONE)
    {
        holdEffectParamAtk = GetBattlerHoldEffectParam(battlerAtk);
        if (holdEffectParamAtk > 100)
            holdEffectParamAtk = 100;

        holdEffectModifier = uq4_12_add(UQ_4_12(1.0), PercentToUQ4_12(holdEffectParamAtk));

        // attacker's hold effect
        switch (ctx->holdEffects[ctx->battlerAtk])
        {
        case HOLD_EFFECT_MUSCLE_BAND:
            if (IsBattleMovePhysical(move))
                modifier = uq4_12_multiply(modifier, uq4_12_add(UQ_4_12(1.0), PercentToUQ4_12_Floored(holdEffectParamAtk)));
            break;
        case HOLD_EFFECT_WISE_GLASSES:
            if (IsBattleMoveSpecial(move))
                modifier = uq4_12_multiply(modifier, uq4_12_add(UQ_4_12(1.0), PercentToUQ4_12_Floored(holdEffectParamAtk)));
            break;
        case HOLD_EFFECT_LUSTROUS_ORB:
            if (GetBaseSpecies(gBattleMons[battlerAtk].species) == SPECIES_PALKIA && (moveType == TYPE_WATER || moveType == TYPE_DRAGON))
                modifier = uq4_12_multiply(modifier, holdEffectModifier);
            break;
        case HOLD_EFFECT_ADAMANT_ORB:
            if (GetBaseSpecies(gBattleMons[battlerAtk].species) == SPECIES_DIALGA && (moveType == TYPE_STEEL || moveType == TYPE_DRAGON))
                modifier = uq4_12_multiply(modifier, holdEffectModifier);
            break;
        case HOLD_EFFECT_GRISEOUS_ORB:
            if (GetBaseSpecies(gBattleMons[battlerAtk].species) == SPECIES_GIRATINA && (moveType == TYPE_GHOST || moveType == TYPE_DRAGON))
                modifier = uq4_12_multiply(modifier, holdEffectModifier);
            break;
        case HOLD_EFFECT_SOUL_DEW:
            if (((gBattleMons[battlerAtk].species == SPECIES_LATIAS) || (gBattleMons[battlerAtk].species == SPECIES_LATIOS)) && (((B_SOUL_DEW_BOOST >= GEN_7) && ((moveType == TYPE_PSYCHIC) || (moveType == TYPE_DRAGON))) || ((B_SOUL_DEW_BOOST < GEN_7) && IsBattleMoveSpecial(move))))
                modifier = uq4_12_multiply(modifier, holdEffectModifier);
            break;
        case HOLD_EFFECT_TYPE_POWER:
        case HOLD_EFFECT_PLATE:
            if (moveType == GetItemSecondaryId(gBattleMons[battlerAtk].item))
                modifier = uq4_12_multiply(modifier, holdEffectModifier);
            break;
        case HOLD_EFFECT_PUNCHING_GLOVE:
            if (IsPunchingMove(move))
               modifier = uq4_12_multiply(modifier, UQ_4_12(1.1));
            break;
        case HOLD_EFFECT_OGERPON_MASK:
            if (GetBaseSpecies(gBattleMons[battlerAtk].species) == SPECIES_OGERPON)
               modifier = uq4_12_multiply(modifier, UQ_4_12(1.2));
            break;
        default:
            break;
        }
    }

    // Terastallization boosts weak, non-priority, non-multi hit moves after modifiers to 60 BP.
    if (GetActiveGimmick(battlerAtk) == GIMMICK_TERA
        && (moveType == GetBattlerTeraType(battlerAtk)
        || (GetBattlerTeraType(battlerAtk) == TYPE_STELLAR && IsTypeStellarBoosted(battlerAtk, moveType)))
        && uq4_12_multiply_by_int_half_down(modifier, basePower) < 60
        && GetMovePower(move) > 1
        && GetBattlerMoveStrikeCount(battlerAtk, move) < 2
        && !IsMultiHitMove(move)
        && moveEffect != EFFECT_POWER_BASED_ON_USER_HP
        && moveEffect != EFFECT_POWER_BASED_ON_TARGET_HP
        && GetMovePriority(move) <= 0)
    {
        return 60;
    }

    return uq4_12_multiply_by_int_half_down(modifier, basePower);
}

static bool32 IsRuinStatusActive(u32 fieldEffect)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (GetBattlerVolatile(battler, fieldEffect))
            return TRUE;
    }

    return FALSE;
}

static inline uq4_12_t GetParadoxAbilityModifier(enum BattlerId battler, enum Move move, enum Stat physicalStat, enum Stat specialStat)
{
    if (gBattleMons[battler].volatiles.transformed)
        return UQ_4_12(1.0);

    enum Stat highestStat = GetParadoxBoostedStatId(battler);
    enum DamageCategory category = GetBattleMoveCategory(move);

    if ((category == DAMAGE_CATEGORY_PHYSICAL && highestStat == physicalStat)
     || (category == DAMAGE_CATEGORY_SPECIAL && highestStat == specialStat))
        return (physicalStat == STAT_ATK || specialStat == STAT_SPATK) ? UQ_4_12(1.3) : UQ_4_12_FLOORED(1.3);

    return UQ_4_12(1.0);
}

static inline uq4_12_t ApplyOffensiveBadgeBoost(uq4_12_t modifier, enum BattlerId battler, enum Move move)
{
    if (ShouldGetStatBadgeBoost(B_FLAG_BADGE_BOOST_ATTACK, battler) && IsBattleMovePhysical(move))
        modifier = uq4_12_multiply_half_down(modifier, GetBadgeBoostModifier());
    if (ShouldGetStatBadgeBoost(B_FLAG_BADGE_BOOST_SPATK, battler) && IsBattleMoveSpecial(move))
        modifier = uq4_12_multiply_half_down(modifier, GetBadgeBoostModifier());
    return modifier;
}

static inline uq4_12_t ApplyDefensiveBadgeBoost(uq4_12_t modifier, enum BattlerId battler, enum Move move)
{
    if (ShouldGetStatBadgeBoost(B_FLAG_BADGE_BOOST_DEFENSE, battler) && IsBattleMovePhysical(move))
        modifier = uq4_12_multiply_half_down(modifier, GetBadgeBoostModifier());
    if (ShouldGetStatBadgeBoost(B_FLAG_BADGE_BOOST_SPDEF, battler) && IsBattleMoveSpecial(move))
        modifier = uq4_12_multiply_half_down(modifier, GetBadgeBoostModifier());
    return modifier;
}

static u32 CalcWeightedAssaultAttack(const struct DamageContext *ctx)
{
    // Battle weights are in tenths of a kilogram. Round each inclusive limit
    // down to the greatest stored weight difference that still fits the tier.
    static const u16 weightLimits[] = {
        50 * DECAGRAMS_IN_POUND / 100000,
        100 * DECAGRAMS_IN_POUND / 100000,
        150 * DECAGRAMS_IN_POUND / 100000,
        200 * DECAGRAMS_IN_POUND / 100000,
        250 * DECAGRAMS_IN_POUND / 100000,
    };
    enum BattlerId attacker = ctx->battlerAtk;
    enum BattlerId defender = ctx->battlerDef;
    u32 attackerWeight = GetBattlerWeight(attacker, ctx->abilities[attacker], ctx->holdEffects[attacker]);
    u32 defenderWeight = GetBattlerWeight(defender, ctx->abilities[defender], ctx->holdEffects[defender]);
    u32 baseAttack = 60;
    if (attackerWeight > defenderWeight)
    {
        u32 difference = attackerWeight - defenderWeight;
        baseAttack = 80;
        for (u32 tier = 0; tier < ARRAY_COUNT(weightLimits) && difference > weightLimits[tier]; tier++)
            baseAttack += 20;
    }

    struct Pokemon *mon = GetBattlerMon(attacker);
    return CalculateNonHpStat(baseAttack, gBattleMons[attacker].level,
                              GetMonData(mon, MON_DATA_ATK_EV), GetMonData(mon, MON_DATA_HIDDEN_NATURE), STAT_ATK);
}

u32 GetToxicDustDivisor(void)
{
    u32 divisor = 1;
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        if (IsBattlerPresent(battler) && (gBattleMons[battler].status1 & STATUS1_PSN_ANY))
            divisor++;
    return divisor;
}

NOINLINE s32 ApplyToxicDustDamage(struct DamageContext *ctx, s32 damage)
{
    if (damage > 0 && !ctx->isSelfInflicted && ctx->abilities[ctx->battlerDef] == ABILITY_TOXIC_DUST)
        return max(1, damage / GetToxicDustDivisor());
    return damage;
}

static u32 GetDiveBomberSpeed(struct DamageContext *ctx, enum BattlerId battler)
{
    return max(1, GetBattlerTotalSpeedStat(battler, ctx->abilities[battler], ctx->holdEffects[battler]));
}

NOINLINE bool32 DiveBomberAlwaysCrits(struct DamageContext *ctx)
{
    return ctx->abilities[ctx->battlerAtk] == ABILITY_DIVE_BOMBER
        && !ctx->isSelfInflicted && IsBattleMovePhysical(ctx->move)
        && GetDiveBomberSpeed(ctx, ctx->battlerAtk) >= 2 * GetDiveBomberSpeed(ctx, ctx->battlerDef);
}

NOINLINE s32 ApplyDiveBomberDamage(struct DamageContext *ctx, s32 damage)
{
    if (damage <= 0 || ctx->isSelfInflicted || ctx->abilities[ctx->battlerAtk] != ABILITY_DIVE_BOMBER
     || !IsBattleMovePhysical(ctx->move))
        return damage;
    u32 speed = GetDiveBomberSpeed(ctx, ctx->battlerAtk);
    u32 targetSpeed = GetDiveBomberSpeed(ctx, ctx->battlerDef);
    if (speed <= targetSpeed)
        return damage;
    if (ctx->updateFlags)
        RecordAbilityBattle(ctx->battlerAtk, ABILITY_DIVE_BOMBER);
    // Keep the ratio uncapped, including ratios above the 4.12 modifier range.
    return min((u64)INT32_MAX, (u64)damage * speed / targetSpeed);
}

static s32 ApplyLunarSolarDamage(struct DamageContext *ctx, s32 damage)
{
    s32 shift = 0;
    for (enum BattlerId holder = 0; holder < gBattlersCount; holder++)
    {
        if (!IsBattlerPresent(holder) || gBattleStruct->battlerState[holder].commandingDondozo)
            continue;
        enum Ability ability = ctx->aiCalc ? ctx->abilities[holder]
            : HasApexAbility(holder) ? GetBattlerApexAbility(holder) : GetBattlerAbility(holder);
        if (ability == ABILITY_LUNAR_MAGIC)
            shift += ctx->moveType == TYPE_WATER ? 1 : -1;
        else if (ability == ABILITY_SOLAR_PULL)
            shift += ctx->moveType == TYPE_FIRE ? 1 : -1;
    }
    // Combine opposing auras before rounding, and stack each living holder.
    return shift >= 0 ? min((s64)INT32_MAX, (s64)damage << shift) : max(1, damage >> -shift);
}

// Final per-hit adjustments also apply to fixed-damage attacks.
NOINLINE s32 ApplyApexHitDamageModifiers(struct DamageContext *ctx, s32 damage)
{
    if (ctx->abilities[ctx->battlerAtk] != ABILITY_SUMO_STRIKES
     && ctx->abilities[ctx->battlerDef] != ABILITY_SUMO_STRIKES && ctx->abilities[ctx->battlerDef] != ABILITY_CONSTANT_MOLT
     && ctx->abilities[ctx->battlerAtk] != ABILITY_SKY_SOVEREIGN && ctx->abilities[ctx->battlerAtk] != ABILITY_WISH_GRANTED
     && ctx->abilities[ctx->battlerDef] != ABILITY_DREAMS_OF_FLIGHT && ctx->abilities[ctx->battlerDef] != ABILITY_RIGID_FRAME
     && ctx->abilities[ctx->battlerAtk] != ABILITY_ABYSSAL_JAWS
     && ctx->abilities[ctx->battlerAtk] != ABILITY_SOUL_STRIKES
     && ctx->abilities[ctx->battlerDef] != ABILITY_RUBBER_BLUBBER
     && ctx->abilities[ctx->battlerDef] != ABILITY_ARMORED_TITAN && ctx->abilities[ctx->battlerDef] != ABILITY_TRAPJAW
     && ctx->moveType != TYPE_FIRE && ctx->moveType != TYPE_WATER)
        return damage;
    if (damage <= 0 || damage == INT32_MAX || ctx->isSelfInflicted || IsBattleMoveStatus(ctx->move))
        return damage;
    if (ctx->abilities[ctx->battlerDef] == ABILITY_DREAMS_OF_FLIGHT && ctx->moveType == TYPE_GROUND)
        damage = max(1, damage / 2);
    if (ctx->abilities[ctx->battlerDef] == ABILITY_RIGID_FRAME && ctx->typeEffectivenessModifier > UQ_4_12(1.0))
        damage *= 2;
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_SKY_SOVEREIGN && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_FLYING))
        damage = max(1, damage * 3 / 2);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_WISH_GRANTED && ctx->move == MOVE_DOOM_DESIRE)
        damage = max(1, damage * 3 / 2);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_ABYSSAL_JAWS
     && (ctx->aiCalc ? IsAbyssalJawsMove(ctx->battlerAtk, ctx->move) : gBattleStruct->abyssalJawsReleasedMoves[ctx->battlerAtk] == ctx->move))
        damage = max(1, damage * 3 / 2);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_SOUL_STRIKES)
        damage = max(1, damage * 3 / 4);
    if (ctx->abilities[ctx->battlerDef] == ABILITY_RUBBER_BLUBBER && IsBattleMovePhysical(ctx->move))
        damage = max(1, damage / 2);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_SUMO_STRIKES)
        damage = max(1, uq4_12_multiply_by_int_half_down(UQ_4_12(1.3), damage));
    if (ctx->abilities[ctx->battlerDef] == ABILITY_SUMO_STRIKES)
        damage = max(1, uq4_12_multiply_by_int_half_down(UQ_4_12(0.7), damage));
    if (ctx->abilities[ctx->battlerDef] == ABILITY_ARMORED_TITAN && IsBattleMovePhysical(ctx->move))
        damage = max(1, damage / 2);
    if (ctx->abilities[ctx->battlerDef] == ABILITY_TRAPJAW
     && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], ctx->move))
        damage = max(1, damage / 3);
    if (ctx->abilities[ctx->battlerDef] == ABILITY_CONSTANT_MOLT
     && !DoesSubstituteBlockMove(ctx->battlerAtk, ctx->battlerDef, ctx->move))
        damage = max(1, GetBattlerMaxHP(ctx->battlerDef) / 4);
    if (ctx->moveType == TYPE_FIRE || ctx->moveType == TYPE_WATER)
        damage = ApplyLunarSolarDamage(ctx, damage);
    return damage;
}

bool32 HasTruePolarityPartner(enum BattlerId battler, enum Ability ability)
{
    if (!IsDoubleBattle())
        return FALSE;
    enum BattlerId partner = GetPartnerBattler(battler);
    if (!IsBattlerPresent(partner))
        return FALSE;
    enum Ability partnerAbility = gAiLogicData->aiCalcInProgress ? gAiLogicData->abilities[partner] : GetBattlerAbility(partner);
    if (ability == ABILITY_TRUE_ANODE)
        return partnerAbility == ABILITY_MINUS || partnerAbility == ABILITY_TRUE_CATHODE;
    return partnerAbility == ABILITY_PLUS || partnerAbility == ABILITY_TRUE_ANODE;
}

NOINLINE bool32 HasOpposingNeurotoxic(enum BattlerId battler, const enum Ability abilities[])
{
    enum BattlerId foe = GetOppositeBattler(battler);
    for (u32 i = 0; i < (IsDoubleBattle() ? 2u : 1u); i++, foe = GetPartnerBattler(foe))
    {
        if (!IsBattlerPresent(foe) || gBattleStruct->battlerState[foe].commandingDondozo)
            continue;
        // A delayed attacker can temporarily mark this slot as attacking from
        // the party; the aura still belongs to its living field occupant.
        enum Ability ability = abilities ? abilities[foe]
            : HasApexAbility(foe) ? GetBattlerApexAbility(foe) : GetBattlerAbility(foe);
        if (ability == ABILITY_NEUROTOXIC)
            return TRUE;
    }
    return FALSE;
}

bool32 HasApexRawStatBoost(enum BattlerId battler, enum Ability ability, enum Stat stat)
{
    if (ability == ABILITY_PEARL_POWER)
        return (gBattleStruct->pearlPowerStats[battler] & (1u << stat)) != 0;
    if (ability != ABILITY_DIZZYING_DANCE)
        return FALSE;
    return gBattleMons[battler].volatiles.confusionTimer
        || (AI_IsStatBoostSwitchCandidate(battler) && CanBeConfused(battler, battler));
}

NOINLINE u32 ApplyApexRawStatModifiers(enum BattlerId battler, enum Ability ability, enum Stat stat, u32 value)
{
    // Unknown entry pairs average two doubled stats out of five, without RNG.
    if (ability == ABILITY_PEARL_POWER && AI_IsStatBoostSwitchCandidate(battler))
        return value * 14 / 10;
    return HasApexRawStatBoost(battler, ability, stat) ? value * 2 : value;
}

// Follow the actual stat provider for Foul Play, Body Press, and similar moves.
// Keep this resolution out of the main damage calculation's stack frame.
static __attribute__((noinline)) u32 ApplyOffensiveStatAbilityModifiers(struct DamageContext *ctx, u32 value)
{
    enum BattlerId source = ctx->battlerAtk;
    enum Ability ability = ctx->abilities[source];
    enum Stat stat;
    enum BattleMoveEffects effect = GetMoveEffect(ctx->move);
    if (ability == ABILITY_UMBRAL_THIRST && gBattleMons[source].volatiles.umbralThirst && !ctx->isSelfInflicted)
        stat = IsBattleMovePhysical(ctx->move) ? STAT_DEF : STAT_SPDEF;
    else if (ability == ABILITY_ARMORED_TITAN && IsBattleMoveSpecial(ctx->move) && !ctx->isSelfInflicted)
        stat = STAT_ATK;
    else if (effect == EFFECT_HAUNTING_SHRIEKS && GetHauntingShrieksContributor(source, ctx->hitIndex) != NULL)
        return value;
    else if (effect == EFFECT_BODY_PRESS)
        stat = IsBattleMovePhysical(ctx->move) ? STAT_DEF : STAT_SPDEF;
    else
    {
        stat = IsBattleMovePhysical(ctx->move) ? STAT_ATK : STAT_SPATK;
        if (effect == EFFECT_FOUL_PLAY)
            source = ctx->battlerDef;
    }
    ability = ctx->abilities[source];
    if (ability == ABILITY_PEARL_POWER || ability == ABILITY_DIZZYING_DANCE)
        value = ApplyApexRawStatModifiers(source, ability, stat, value);
    if (stat == STAT_SPATK && (gBattleMons[source].status1 & STATUS1_PSN_ANY) && HasOpposingNeurotoxic(source, ctx->aiCalc ? ctx->abilities : NULL))
        value = max(1, value / 2);
    return value;
}

static inline bool32 IsBoundByMove(enum BattlerId battler, enum Move move)
{
    return gBattleMons[battler].volatiles.wrapped && gBattleMons[battler].volatiles.wrappedMove == move;
}

static inline u32 CalcAttackStat(struct DamageContext *ctx)
{
    u8 atkStage;
    u32 atkStat;
    uq4_12_t modifier;
    enum Species atkBaseSpeciesId;
    enum BattlerId battlerAtk = ctx->battlerAtk;
    enum BattlerId battlerDef = ctx->battlerDef;
    enum Move move = ctx->move;
    enum Type moveType = ctx->moveType;
    enum BattleMoveEffects moveEffect = GetMoveEffect(move);
    bool32 usesAttack = FALSE;
    bool32 usesDefense = FALSE;
    enum BattlerId statOwner = battlerAtk;

    atkBaseSpeciesId = GetBaseSpecies(gBattleMons[battlerAtk].species);

    struct Pokemon *contributor = moveEffect == EFFECT_HAUNTING_SHRIEKS
        ? GetHauntingShrieksContributor(battlerAtk, ctx->hitIndex) : NULL;

    if (ctx->abilities[battlerAtk] == ABILITY_UMBRAL_THIRST && gBattleMons[battlerAtk].volatiles.umbralThirst && !ctx->isSelfInflicted)
    {
        bool32 physical = IsBattleMovePhysical(move);
        usesDefense = TRUE;
        atkStat = physical ? gBattleMons[battlerAtk].defense : gBattleMons[battlerAtk].spDefense;
        atkStage = gBattleMons[battlerAtk].statStages[physical ? STAT_DEF : STAT_SPDEF];
    }
    else if (ctx->abilities[battlerAtk] == ABILITY_ARMORED_TITAN && IsBattleMoveSpecial(move) && !ctx->isSelfInflicted)
    {
        usesAttack = TRUE;
        atkStat = gBattleMons[battlerAtk].attack;
        atkStage = gBattleMons[battlerAtk].statStages[STAT_ATK];
    }
    else if (contributor != NULL)
    {
        atkStat = GetMonData(contributor, MON_DATA_SPATK);
        atkStage = DEFAULT_STAT_STAGE;
    }
    else if (moveEffect == EFFECT_FOUL_PLAY)
    {
        if (IsBattleMovePhysical(move))
        {
            usesAttack = TRUE;
            statOwner = battlerDef;
            atkStat = gBattleMons[battlerDef].attack;
            atkStage = gBattleMons[battlerDef].statStages[STAT_ATK];
        }
        else
        {
            atkStat = gBattleMons[battlerDef].spAttack;
            atkStage = gBattleMons[battlerDef].statStages[STAT_SPATK];
        }
    }
    else if (moveEffect == EFFECT_BODY_PRESS)
    {
        usesDefense = TRUE;
        if (IsBattleMovePhysical(move))
        {
            atkStat = gBattleMons[battlerAtk].defense;
            // Edge case: Body Press used during Wonder Room. For some reason, it still uses Defense over Sp.Def, but uses Sp.Def stat changes
            if (gFieldStatuses & STATUS_FIELD_WONDER_ROOM)
                atkStage = gBattleMons[battlerAtk].statStages[STAT_SPDEF];
            else
                atkStage = gBattleMons[battlerAtk].statStages[STAT_DEF];
        }
        else
        {
            atkStat = gBattleMons[battlerAtk].spDefense;
            atkStage = gBattleMons[battlerAtk].statStages[STAT_SPDEF];
        }
    }
    else
    {
        if (IsBattleMovePhysical(move))
        {
            usesAttack = TRUE;
            if (ctx->abilities[battlerAtk] == ABILITY_WEIGHTED_ASSAULT && !ctx->isSelfInflicted
             && !gBattleMons[battlerAtk].volatiles.powerTrick)
                atkStat = CalcWeightedAssaultAttack(ctx);
            else
                atkStat = gBattleMons[battlerAtk].attack;
            atkStage = gBattleMons[battlerAtk].statStages[STAT_ATK];
        }
        else
        {
            atkStat = gBattleMons[battlerAtk].spAttack;
            atkStage = gBattleMons[battlerAtk].statStages[STAT_SPATK];
        }
    }

    if (ctx->abilities[battlerAtk] == ABILITY_PEARL_POWER || ctx->abilities[battlerAtk] == ABILITY_DIZZYING_DANCE
     || (moveEffect == EFFECT_FOUL_PLAY && (ctx->abilities[battlerDef] == ABILITY_PEARL_POWER || ctx->abilities[battlerDef] == ABILITY_DIZZYING_DANCE))
     || (gBattleMons[battlerAtk].status1 & STATUS1_PSN_ANY)
     || (moveEffect == EFFECT_FOUL_PLAY && (gBattleMons[battlerDef].status1 & STATUS1_PSN_ANY)))
        atkStat = ApplyOffensiveStatAbilityModifiers(ctx, atkStat);

    // critical hits ignore attack stat's stage drops
    if (ctx->isCrit && atkStage < DEFAULT_STAT_STAGE)
        atkStage = DEFAULT_STAT_STAGE;
    // A neutral stage or an Unaware defender leaves the stat unchanged.
    if (atkStage != DEFAULT_STAT_STAGE && !HasUnawareAbility(ctx->abilities[ctx->battlerDef]))
        atkStat = atkStat * gStatStageRatios[atkStage][0] / gStatStageRatios[atkStage][1];

    if (usesAttack && IsBoundByMove(statOwner, MOVE_CLAMP))
        atkStat = max(1, atkStat / 2);
    if (usesDefense && IsBoundByMove(statOwner, MOVE_SNAP_TRAP))
        atkStat = max(1, atkStat * 2 / 3);

    // apply attack stat modifiers
    modifier = UQ_4_12(1.0);

    if (ctx->isSelfInflicted)
        return uq4_12_multiply_by_int_half_down(ApplyOffensiveBadgeBoost(modifier, battlerAtk, move), atkStat);

    // attacker's abilities
    switch (ctx->abilities[battlerAtk])
    {
    case ABILITY_WINDBORNE:
        if (IsBattlerInTailwind(battlerAtk, ABILITY_WINDBORNE))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_SOL_STRENGTH:
        if (GetAttackerWeather(ctx->holdEffects[battlerAtk], ABILITY_SOL_STRENGTH, ctx->weather) & B_WEATHER_SUN)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_ADAPTIVE_BUILD:
    {
        u32 weather = GetAttackerWeather(ctx->holdEffects[battlerAtk], ctx->abilities[battlerAtk], ctx->weather);
        if ((IsBattleMovePhysical(move) && (weather & B_WEATHER_SNOW))
         || (IsBattleMoveSpecial(move) && (weather & B_WEATHER_RAIN)))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    }
    case ABILITY_BOULDER_BREAKER:
        if (!gBattleMons[battlerAtk].volatiles.boulderBreakerBoosted)
            break;
        [[fallthrough]];
    case ABILITY_TRUE_POWER:
    case ABILITY_LEEK_MASTER:
    case ABILITY_CLAW_BASHER:
    case ABILITY_HUGE_POWER:
    case ABILITY_PURE_POWER:
        if (IsBattleMovePhysical(move))
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
            if (ctx->abilities[battlerAtk] == ABILITY_TRUE_POWER && (gBattleMons[battlerAtk].status1 & STATUS1_ANY))
                modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        }
        break;
    case ABILITY_TRUE_ANODE:
    case ABILITY_TRUE_CATHODE:
        if (IsBattleMoveSpecial(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_AMPED_UP:
        if (IsBattleMoveSpecial(move) && ctx->terrain == B_TERRAIN_ELECTRIC
         && (GetAttackerWeather(ctx->holdEffects[battlerAtk], ABILITY_AMPED_UP, ctx->weather) & B_WEATHER_RAIN))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_PROTECTIVE_POWER:
        if (IsBattleMoveSpecial(move) && IsProtectivePowerOutnumbered(battlerAtk))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_TIDAL_RULER:
        if (GetAttackerWeather(ctx->holdEffects[battlerAtk], ABILITY_TIDAL_RULER, ctx->weather) & B_WEATHER_RAIN)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_SLOW_START:
        if (gBattleMons[battlerAtk].volatiles.slowStartTimer > 0 && IsBattleMovePhysical(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.5));
        break;
    case ABILITY_SOLAR_POWER:
        if (IsBattleMoveSpecial(move) && IsBattlerWeatherAffected(ctx->holdEffects[ctx->battlerAtk], ctx->weather, B_WEATHER_SUN))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_DEFEATIST:
        if (gBattleMons[battlerAtk].hp <= (gBattleMons[battlerAtk].maxHP / 4))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.5));
        break;
    case ABILITY_EMBLAZENED:
        if (moveType == TYPE_FIRE)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_CLAWS_ABLAZE:
    case ABILITY_FLASH_FIRE:
        if (moveType == TYPE_FIRE && gBattleMons[battlerAtk].volatiles.flashFireBoosted)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_SWARM:
        if (moveType == TYPE_BUG && gBattleMons[battlerAtk].hp <= (gBattleMons[battlerAtk].maxHP / 3))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_TORRENT:
        if (moveType == TYPE_WATER && gBattleMons[battlerAtk].hp <= (gBattleMons[battlerAtk].maxHP / 3))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_BLAZE:
        if (moveType == TYPE_FIRE && gBattleMons[battlerAtk].hp <= (gBattleMons[battlerAtk].maxHP / 3))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_OVERGROW:
        if (moveType == TYPE_GRASS && gBattleMons[battlerAtk].hp <= (gBattleMons[battlerAtk].maxHP / 3))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_PLUS:
        if (IsBattleMoveSpecial(move))
        {
            enum Ability partnerAbility = ctx->abilities[GetPartnerBattler(battlerAtk)];
            if ((partnerAbility == ABILITY_MINUS || partnerAbility == ABILITY_TRUE_CATHODE)
            || (B_PLUS_MINUS_INTERACTION >= GEN_5 && partnerAbility == ABILITY_PLUS))
                modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        }
        break;
    case ABILITY_MINUS:
        if (IsBattleMoveSpecial(move))
        {
            enum Ability partnerAbility = ctx->abilities[GetPartnerBattler(battlerAtk)];
            if ((partnerAbility == ABILITY_PLUS || partnerAbility == ABILITY_TRUE_ANODE)
            || (B_PLUS_MINUS_INTERACTION >= GEN_5 && partnerAbility == ABILITY_MINUS))
                modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        }
        break;
    case ABILITY_FLOWER_GIFT:
        if (IsBattlerWeatherAffected(ctx->holdEffects[ctx->battlerAtk], ctx->weather, B_WEATHER_SUN))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_HUSTLE:
        if (IsBattleMovePhysical(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_STAKEOUT:
        if (BattlerJustSwitchedIn(battlerDef))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_HYPERENERGETIC:
    case ABILITY_BEAR_NECESSITIES:
    case ABILITY_GUTS:
    case ABILITY_INNER_FURNACE:
        if (GetEffectiveBattlerStatus(battlerAtk, ctx->abilities[battlerAtk]) & STATUS1_ANY && IsBattleMovePhysical(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_TRANSISTOR:
        if (moveType == TYPE_ELECTRIC)
        {
            if (GetConfig(B_TRANSISTOR_BOOST) >= GEN_9)
                modifier = uq4_12_multiply(modifier, UQ_4_12(1.3));
            else
                modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        }
        break;
    case ABILITY_DRAGONS_MAW:
        if (moveType == TYPE_DRAGON)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_GORILLA_TACTICS:
        if (IsBattleMovePhysical(move))
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_ROCKY_PAYLOAD:
        if (moveType == TYPE_ROCK)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_PROTOSYNTHESIS:
        if (ctx->weather & B_WEATHER_SUN || gBattleMons[battlerAtk].volatiles.boosterEnergyActivated)
            modifier = uq4_12_multiply(modifier, GetParadoxAbilityModifier(battlerAtk, move, STAT_ATK, STAT_SPATK));
        break;
    case ABILITY_QUARK_DRIVE:
        if (ctx->terrain == B_TERRAIN_ELECTRIC || gBattleMons[battlerAtk].volatiles.boosterEnergyActivated)
            modifier = uq4_12_multiply(modifier, GetParadoxAbilityModifier(battlerAtk, move, STAT_ATK, STAT_SPATK));
        break;
    case ABILITY_ORICHALCUM_PULSE:
        if (ctx->weather & B_WEATHER_SUN && IsBattleMovePhysical(move)
         && ctx->holdEffects[ctx->battlerAtk] != HOLD_EFFECT_UTILITY_UMBRELLA)
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3333));
        break;
    case ABILITY_HADRON_ENGINE:
        if (ctx->terrain == B_TERRAIN_ELECTRIC && IsBattleMoveSpecial(move))
           modifier = uq4_12_multiply(modifier, UQ_4_12(1.3333));
        break;
    case ABILITY_FIRE_MANE:
        if (moveType == TYPE_FIRE)
            modifier = uq4_12_multiply(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    // target's abilities
    switch (ctx->abilities[ctx->battlerDef])
    {
    case ABILITY_SILK_SHIELD:
    case ABILITY_ANCIENT_WOOL:
    case ABILITY_ADAPTIVE_BUILD:
    case ABILITY_RUBBER_BLUBBER:
    case ABILITY_THICK_FAT:
        if (moveType == TYPE_FIRE || moveType == TYPE_ICE)
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.5));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ctx->abilities[battlerDef]);
        }
        break;
    case ABILITY_PURIFYING_SALT:
        if (moveType == TYPE_GHOST)
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.5));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ABILITY_PURIFYING_SALT);
        }
        break;
    default:
        break;
    }

    // ally's abilities
    switch (ctx->abilities[GetPartnerBattler(battlerAtk)])
    {
    case ABILITY_FLOWER_GIFT:
        if (IsBattlerPresent(GetPartnerBattler(battlerAtk))
         && IsBattlerWeatherAffected(ctx->holdEffects[GetPartnerBattler(battlerAtk)], ctx->weather, B_WEATHER_SUN))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    // Ruin field effects
    if (IsBattleMoveSpecial(move) && ctx->abilities[ctx->battlerAtk] != ABILITY_VESSEL_OF_RUIN && IsRuinStatusActive(VOLATILE_VESSEL_OF_RUIN))
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.75));

    if (IsBattleMovePhysical(move) && ctx->abilities[ctx->battlerAtk] != ABILITY_TABLETS_OF_RUIN && IsRuinStatusActive(VOLATILE_TABLETS_OF_RUIN))
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.75));

    // attacker's hold effect
    switch (ctx->holdEffects[ctx->battlerAtk])
    {
    case HOLD_EFFECT_THICK_CLUB:
        if ((atkBaseSpeciesId == SPECIES_CUBONE || atkBaseSpeciesId == SPECIES_MAROWAK) && IsBattleMovePhysical(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case HOLD_EFFECT_DEEP_SEA_TOOTH:
        if (gBattleMons[battlerAtk].species == SPECIES_CLAMPERL && IsBattleMoveSpecial(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case HOLD_EFFECT_LIGHT_BALL:
        if (atkBaseSpeciesId == SPECIES_PIKACHU && (GetConfig(B_LIGHT_BALL_ATTACK_BOOST) >= GEN_4 || IsBattleMoveSpecial(move)))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case HOLD_EFFECT_CHOICE_BAND:
        if (IsBattleMovePhysical(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case HOLD_EFFECT_CHOICE_SPECS:
        if (IsBattleMoveSpecial(move))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    modifier = ApplyOffensiveBadgeBoost(modifier, battlerAtk, move);

    return uq4_12_multiply_by_int_half_down(modifier, atkStat);
}

static bool32 CanEvolve(enum Species species)
{
    u32 i;
    const struct Evolution *evolutions = GetSpeciesEvolutions(species);

    if (evolutions != NULL)
    {
        for (i = 0; evolutions[i].method != EVOLUTIONS_END; i++)
        {
            if (evolutions[i].method
             && SanitizeSpeciesId(evolutions[i].targetSpecies) != SPECIES_NONE)
                return TRUE;
        }
    }
    return FALSE;
}

static inline u32 CalcDefenseStat(struct DamageContext *ctx)
{
    bool32 usesDefStat;
    u8 defStage;
    u32 defStat, def, spDef;
    uq4_12_t modifier;
    enum BattlerId battlerDef = ctx->battlerDef;
    enum Move move = ctx->move;
    enum BattleMoveEffects moveEffect = GetMoveEffect(move);
    def = gBattleMons[battlerDef].defense;
    spDef = gBattleMons[battlerDef].spDefense;

    if (moveEffect == EFFECT_PSYSHOCK || IsBattleMovePhysical(move)) // uses defense stat instead of sp.def
    {
        if (gFieldStatuses & STATUS_FIELD_WONDER_ROOM) // the defense stats are swapped
        {
            defStat = spDef;
            usesDefStat = FALSE;
        }
        else
        {
            defStat = def;
            usesDefStat = TRUE;
        }
        defStage = gBattleMons[battlerDef].statStages[STAT_DEF];
    }
    else // is special
    {
        if (gFieldStatuses & STATUS_FIELD_WONDER_ROOM) // the defense stats are swapped
        {
            defStat = def;
            usesDefStat = TRUE;
        }
        else
        {
            defStat = spDef;
            usesDefStat = FALSE;
        }
        defStage = gBattleMons[battlerDef].statStages[STAT_SPDEF];
    }

    if (ctx->abilities[battlerDef] == ABILITY_PEARL_POWER || ctx->abilities[battlerDef] == ABILITY_DIZZYING_DANCE)
        defStat = ApplyApexRawStatModifiers(battlerDef, ctx->abilities[battlerDef], usesDefStat ? STAT_DEF : STAT_SPDEF, defStat);

    // Self-destruct / Explosion cut defense in half
    if (GetConfig(B_EXPLOSION_DEFENSE) < GEN_5 && IsExplosionMove(ctx->move))
        defStat /= 2;

    // critical hits ignore positive stat changes
    if (ctx->isCrit && defStage > DEFAULT_STAT_STAGE)
        defStage = DEFAULT_STAT_STAGE;
    if (defStage != DEFAULT_STAT_STAGE && !HasUnawareAbility(ctx->abilities[ctx->battlerAtk])
     && !MoveIgnoresDefenseEvasionStages(move))
        defStat = defStat * gStatStageRatios[defStage][0] / gStatStageRatios[defStage][1];

    if (IsBoundByMove(battlerDef, MOVE_SNAP_TRAP))
        defStat = max(1, defStat * 2 / 3);

    // apply defense stat modifiers
    modifier = UQ_4_12(1.0);

    if (ctx->isSelfInflicted)
        return uq4_12_multiply_by_int_half_down(ApplyDefensiveBadgeBoost(modifier, battlerDef, move), defStat);

    // target's abilities
    switch (ctx->abilities[ctx->battlerDef])
    {
    case ABILITY_ADAPTIVE_BUILD:
    {
        u32 weather = GetAttackerWeather(ctx->holdEffects[battlerDef], ctx->abilities[battlerDef], ctx->weather);
        // Match the actual defensive stat, including Psyshock and Wonder Room.
        if ((usesDefStat && (weather & B_WEATHER_SNOW))
         || (!usesDefStat && (weather & B_WEATHER_RAIN)))
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ABILITY_ADAPTIVE_BUILD);
        }
        break;
    }
    case ABILITY_TIDAL_RULER:
        if (GetAttackerWeather(ctx->holdEffects[battlerDef], ABILITY_TIDAL_RULER, ctx->weather) & B_WEATHER_RAIN)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case ABILITY_SOL_STRENGTH:
        if (GetAttackerWeather(ctx->holdEffects[battlerDef], ABILITY_SOL_STRENGTH, ctx->weather) & B_WEATHER_SUN)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case ABILITY_MARVEL_SCALE:
        if (gBattleMons[battlerDef].status1 & STATUS1_ANY)
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ABILITY_MARVEL_SCALE);
        }
        break;
    case ABILITY_FROSTED_FUR:
        if (!(ctx->weather & B_WEATHER_SNOW))
            break;
        [[fallthrough]];
    case ABILITY_LAP_OF_LUXURY:
    case ABILITY_SILK_SHIELD:
    case ABILITY_ANCIENT_WOOL:
    case ABILITY_FUR_COAT:
        if (usesDefStat)
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ctx->abilities[battlerDef]);
        }
        break;
    case ABILITY_GRASS_PELT:
        if (ctx->terrain == B_TERRAIN_GRASSY && usesDefStat)
        {
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDef, ABILITY_GRASS_PELT);
        }
        break;
    case ABILITY_PROTOSYNTHESIS:
        if (ctx->weather & B_WEATHER_SUN || gBattleMons[battlerDef].volatiles.boosterEnergyActivated)
            modifier = uq4_12_multiply(modifier, GetParadoxAbilityModifier(battlerDef, move, STAT_DEF, STAT_SPDEF));
        break;
    case ABILITY_QUARK_DRIVE:
        if (ctx->terrain == B_TERRAIN_ELECTRIC || gBattleMons[battlerDef].volatiles.boosterEnergyActivated)
            modifier = uq4_12_multiply(modifier, GetParadoxAbilityModifier(battlerDef, move, STAT_DEF, STAT_SPDEF));
        break;
    default:
        break;
    }

    // ally's abilities
    switch (ctx->abilities[GetPartnerBattler(battlerDef)])
    {
    default:
        break;
    }

    // Ruin field effects
    if (usesDefStat && ctx->abilities[ctx->battlerDef] != ABILITY_SWORD_OF_RUIN && IsRuinStatusActive(VOLATILE_SWORD_OF_RUIN))
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.75));

    if (!usesDefStat && ctx->abilities[ctx->battlerDef] != ABILITY_BEADS_OF_RUIN && IsRuinStatusActive(VOLATILE_BEADS_OF_RUIN))
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(0.75));

    // target's hold effects
    switch (ctx->holdEffects[ctx->battlerDef])
    {
    case HOLD_EFFECT_DEEP_SEA_SCALE:
        if (gBattleMons[battlerDef].species == SPECIES_CLAMPERL && !usesDefStat)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case HOLD_EFFECT_METAL_POWDER:
        if (gBattleMons[battlerDef].species == SPECIES_DITTO && usesDefStat && !(gBattleMons[battlerDef].volatiles.transformed))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(2.0));
        break;
    case HOLD_EFFECT_EVIOLITE:
        {
            enum Species species = gBattleMons[battlerDef].species;
            if (gBattleMons[battlerDef].volatiles.transformed && gBattleMons[battlerDef].volatiles.transformedMonSpecies != SPECIES_NONE)
                species = gBattleMons[battlerDef].volatiles.transformedMonSpecies;
            if (CanEvolve(species))
                modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        }
        break;
    case HOLD_EFFECT_ASSAULT_VEST:
        if (!usesDefStat)
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    case HOLD_EFFECT_SOUL_DEW:
        if (((B_SOUL_DEW_BOOST < GEN_7) && ((gBattleMons[battlerDef].species == SPECIES_LATIAS) || (gBattleMons[battlerDef].species == SPECIES_LATIOS))) && !(usesDefStat))
            modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
        break;
    default:
        break;
    }

    u32 attackerWeather = GetAttackerWeather(ctx->holdEffects[ctx->battlerAtk], ctx->abilities[ctx->battlerAtk], ctx->weather);
    // sandstorm sp.def boost for rock types
    if (GetConfig(B_SANDSTORM_SPDEF_BOOST) >= GEN_4
	 && attackerWeather & B_WEATHER_SANDSTORM
	 && (IS_BATTLER_OF_TYPE(battlerDef, TYPE_ROCK) || ctx->abilities[battlerDef] == ABILITY_DUST_TO_DUST)
	 && !usesDefStat)
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));
    // snow def boost for ice types
    if (attackerWeather  & B_WEATHER_SNOW
	 && IS_BATTLER_OF_TYPE(battlerDef, TYPE_ICE)
	 && usesDefStat)
        modifier = uq4_12_multiply_half_down(modifier, UQ_4_12(1.5));

    modifier = ApplyDefensiveBadgeBoost(modifier, battlerDef, move);

    defStat = uq4_12_multiply_by_int_half_down(modifier, defStat);
    // Pierce physical Defense after stages, abilities, items and weather.
    // Confusion damage returned above and fixed-damage moves do not use this path.
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_PIERCING_BEAK && usesDefStat)
        defStat = max(1, defStat / 2);
    return defStat;
}

// base damage formula before adding any modifiers
static inline s32 CalculateBaseDamage(u32 power, u32 userFinalAttack, u32 level, u32 targetFinalDefense)
{
    return power * userFinalAttack * (2 * level / 5 + 2) / targetFinalDefense / 50 + 2;
}

static inline uq4_12_t GetTargetDamageModifier(struct DamageContext *ctx)
{
    if (IsDoubleBattle())
    {
        u32 targetCount = GetMoveTargetCount(ctx);
        if (targetCount == 2)
            return B_MULTIPLE_TARGETS_DMG >= GEN_4 ? UQ_4_12(0.75) : UQ_4_12(0.5);
        else if (targetCount >= 3)
            return B_MULTIPLE_TARGETS_DMG >= GEN_4 ? UQ_4_12(0.75) : UQ_4_12(1.0);
    }
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetParentalBondModifier(struct DamageContext *ctx)
{
    enum BattlerId battlerAtk = ctx->battlerAtk;
    if (gSpecialStatuses[battlerAtk].parentalBondState != PARENTAL_BOND_2ND_HIT)
        return UQ_4_12(1.0);
    if (ctx->abilities[battlerAtk] == ABILITY_REVERBERATION
     && (ctx->aiCalc ? gBattleStruct->reverberationLastMoves[battlerAtk] == ctx->move : gSpecialStatuses[battlerAtk].reverberationFullEcho))
        return UQ_4_12(1.0);
    if (ctx->abilities[battlerAtk] == ABILITY_AFTERIMAGE_SLASH)
        return (gSpecialStatuses[battlerAtk].afterimageCritTargets & (1u << ctx->battlerDef)) ? UQ_4_12(1.0) : UQ_4_12(0.3);
    if (gSpecialStatuses[battlerAtk].multiHitTargets || ctx->abilities[battlerAtk] == ABILITY_GNASHING_TEETH
     || IsMartialMasterMove(ctx->abilities[battlerAtk], ctx->move))
        return UQ_4_12(0.3);
    return B_PARENTAL_BOND_DMG >= GEN_7 ? UQ_4_12(0.25) : UQ_4_12(0.5);
}

bool32 IsBattlerInTailwind(enum BattlerId battler, enum Ability ability)
{
    return ability == ABILITY_MACH_FLIGHT || (gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_TAILWIND);
}

bool32 AbilityGrantsStab(enum Ability ability, enum Type moveType)
{
    return (ability == ABILITY_PSISIGHT && moveType == TYPE_PSYCHIC)
        || (ability == ABILITY_VICIOUS_STINGS && moveType == TYPE_DARK)
        || (ability == ABILITY_DUST_TO_DUST && moveType == TYPE_ROCK)
        || (ability == ABILITY_SONIC_SANDRIDER && moveType == TYPE_GROUND)
        || (ability == ABILITY_MINDLESS_RAMPAGE && moveType == TYPE_DRAGON)
        || (ability == ABILITY_ICY_EMPEROR && moveType == TYPE_ICE)
        || (ability == ABILITY_ACTUALLY_A_TREE && moveType == TYPE_GRASS);
}

uq4_12_t GetSameTypeAttackBonusModifier(struct DamageContext *ctx)
{
    if (GetMoveEffect(ctx->move) == EFFECT_HAUNTING_SHRIEKS && ctx->hitIndex != 0)
    {
        struct Pokemon *contributor = GetHauntingShrieksContributor(ctx->battlerAtk, ctx->hitIndex);
        if (contributor != NULL)
        {
            enum Species species = GetMonData(contributor, MON_DATA_SPECIES);
            return (gSpeciesInfo[species].types[0] == ctx->moveType || gSpeciesInfo[species].types[1] == ctx->moveType)
                ? UQ_4_12(1.5) : UQ_4_12(1.0);
        }
    }
    if (ctx->moveType != TYPE_MYSTERY)
    {
        if (((IS_BATTLER_OF_TYPE(ctx->battlerAtk, ctx->moveType) || AbilityGrantsStab(ctx->abilities[ctx->battlerAtk], ctx->moveType)) && ctx->move != MOVE_STRUGGLE)
         || (gBattleStruct->pledgeState == PLEDGE_COMBO_ATTACK && IS_BATTLER_OF_TYPE(GetPartnerBattler(ctx->battlerAtk), ctx->moveType)))
        {
            return HasAdaptabilityAbility(ctx->abilities[ctx->battlerAtk]) ? UQ_4_12(2.0) : UQ_4_12(1.5);
        }
    }

    return UQ_4_12(1.0);
}

// Utility Umbrella holders take normal damage from what would be rain- and sun-weakened attacks.
static uq4_12_t GetWeatherDamageModifier(struct DamageContext *ctx)
{
    u32 attackerWeather = GetAttackerWeather(ctx->holdEffects[ctx->battlerAtk], ctx->abilities[ctx->battlerAtk], ctx->weather);
    if ((attackerWeather | ctx->weather) == B_WEATHER_NONE)
        return UQ_4_12(1.0);// This early exit helps limit AI thinking time
    if (GetMoveEffect(ctx->move) == EFFECT_HYDRO_STEAM && (attackerWeather & B_WEATHER_SUN))
        return UQ_4_12(1.5);
    if (ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_UTILITY_UMBRELLA)
        return UQ_4_12(1.0);

    if (ctx->weather & B_WEATHER_SUN || attackerWeather & B_WEATHER_SUN) // called because utility umbrella is only active on the defender for this calc.
    {
        if (ctx->moveType != TYPE_FIRE && ctx->moveType != TYPE_WATER)
            return UQ_4_12(1.0);
        return (ctx->moveType == TYPE_WATER) ? UQ_4_12(0.5) : UQ_4_12(1.5);
    }

    if (ctx->weather & B_WEATHER_RAIN || attackerWeather & B_WEATHER_RAIN)
    {
        if (ctx->moveType != TYPE_FIRE && ctx->moveType != TYPE_WATER)
            return UQ_4_12(1.0);
        return (ctx->moveType == TYPE_FIRE) ? UQ_4_12(0.5) : UQ_4_12(1.5);
    }

    return UQ_4_12(1.0);
}

u32 GetEffectiveBattlerStatus(enum BattlerId battler, enum Ability ability)
{
    return gBattleMons[battler].status1 | (ability == ABILITY_INNER_FURNACE ? STATUS1_BURN : 0);
}

uq4_12_t GetBurnOrFrostBiteModifier(struct DamageContext *ctx)
{
    enum BattleMoveEffects moveEffect = GetMoveEffect(ctx->move);

    if (gBattleMons[ctx->battlerAtk].status1 & STATUS1_BURN
        && IsBattleMovePhysical(ctx->move)
        && (GetConfig(B_BURN_FACADE_DMG) < GEN_6 || moveEffect != EFFECT_FACADE)
        && ctx->abilities[ctx->battlerAtk] != ABILITY_HYPERENERGETIC
        && ctx->abilities[ctx->battlerAtk] != ABILITY_GUTS
        && ctx->abilities[ctx->battlerAtk] != ABILITY_BEAR_NECESSITIES
        && ctx->abilities[ctx->battlerAtk] != ABILITY_INNER_FURNACE
        && ctx->abilities[ctx->battlerAtk] != ABILITY_TRUE_POWER)
        return UQ_4_12(0.5);
    if (gBattleMons[ctx->battlerAtk].status1 & STATUS1_FROSTBITE
        && IsBattleMoveSpecial(ctx->move)
        && (GetConfig(B_BURN_FACADE_DMG) < GEN_6 || moveEffect != EFFECT_FACADE))
        return UQ_4_12(0.5);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetCriticalModifier(bool32 isCrit)
{
    if (isCrit)
        return GetConfig(B_CRIT_MULTIPLIER) >= GEN_6 ? UQ_4_12(1.5) : UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetGlaiveRushModifier(enum BattlerId battlerDef)
{
    if (gBattleMons[battlerDef].volatiles.glaiveRush)
        return UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

uq4_12_t GetMoveAgainstProtectionModifier(struct DamageContext *ctx)
{
    enum Ability ability = ctx->abilities[ctx->battlerAtk];
    if (ability != ABILITY_UNSEEN_FIST && ability != ABILITY_PIERCING_DRILL)
        return UQ_4_12(1.0);

    if (GetProtectType(gProtectStructs[ctx->battlerDef].protected) == PROTECT_TYPE_SINGLE
     && !MoveIgnoresProtect(ctx->move) && GetConfig(B_UNSEEN_FIST_PIERCING_DRILL) >= GEN_CHAMPIONS
     && !(ctx->moveType == TYPE_WATER && (ctx->weather & B_WEATHER_RAIN)
       && GetSeaHeraldBattler(ctx->battlerAtk, TYPE_WATER, ctx->abilities) < MAX_BATTLERS_COUNT))
        return UQ_4_12(0.25);

    return UQ_4_12(1.0);
}

static inline uq4_12_t GetMinimizeModifier(enum Move move, enum BattlerId battlerDef)
{
    if (gBattleMons[battlerDef].volatiles.minimize && MoveIncreasesPowerToMinimizedTargets(move))
        return UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetUndergroundModifier(enum Move move, enum BattlerId battlerDef)
{
    if (gBattleMons[battlerDef].volatiles.semiInvulnerable == STATE_UNDERGROUND && MoveDamagesUnderground(move))
        return UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetDiveModifier(enum Move move, enum BattlerId battlerDef)
{
    if (gBattleMons[battlerDef].volatiles.semiInvulnerable == STATE_UNDERWATER && MoveDamagesUnderWater(move))
        return UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetAirborneModifier(enum Move move, enum BattlerId battlerDef)
{
    if (MoveDamagesAirborneDoubleDamage(move) && IsBattlerOnAir(battlerDef))
        return UQ_4_12(2.0);
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetScreensModifier(struct DamageContext *ctx)
{
    u32 sideStatus = gSideStatuses[GetBattlerSide(ctx->battlerDef)];
    bool32 lightScreen = (sideStatus & SIDE_STATUS_LIGHTSCREEN) && IsBattleMoveSpecial(ctx->move);
    bool32 reflect = (sideStatus & SIDE_STATUS_REFLECT) && IsBattleMovePhysical(ctx->move);
    bool32 auroraVeil = sideStatus & SIDE_STATUS_AURORA_VEIL;

    if (ctx->isCrit || ctx->isSelfInflicted)
    {
        return UQ_4_12(1.0);
    }
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_INFILTRATOR && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef))
    {
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk]);
        return UQ_4_12(1.0);
    }
    if (reflect || lightScreen || auroraVeil)
    {
        return (IsDoubleBattle()) ? UQ_4_12(0.667) : UQ_4_12(0.5);
    }
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetCollisionCourseElectroDriftModifier(enum Move move, uq4_12_t typeEffectivenessModifier)
{
    if (GetMoveEffect(move) == EFFECT_COLLISION_COURSE && typeEffectivenessModifier >= UQ_4_12(2.0))
        return UQ_4_12(1.3333);
    return UQ_4_12(1.0);
}

uq4_12_t GetGravityFallsDamageModifier(u32 height, u32 targetHeight, bool32 gravity)
{
    if (targetHeight >= height)
        return UQ_4_12(1.0);

    // Compare ratios without rounding the heights before choosing a tier.
    u32 bonusQuarters = 1;
    if (targetHeight * 4 <= height)
        bonusQuarters = 4;
    else if (targetHeight * 2 <= height)
        bonusQuarters = 3;
    else if (targetHeight * 4 <= height * 3)
        bonusQuarters = 2;

    if (gravity)
        bonusQuarters *= 2;
    return UQ_4_12(1.0) + bonusQuarters * UQ_4_12(0.25);
}

static inline uq4_12_t GetAttackerAbilitiesModifier(struct DamageContext *ctx)
{
    switch (ctx->abilities[ctx->battlerAtk])
    {
    case ABILITY_VOLCANISM:
        if (!ctx->isSelfInflicted && ctx->moveType == TYPE_FIRE)
            return UQ_4_12(1.3);
        break;
    case ABILITY_SOULSCORCHER:
        if (!ctx->isSelfInflicted)
            return gBattleMons[ctx->battlerDef].status1 & STATUS1_ANY ? UQ_4_12(2.0) : UQ_4_12(0.5);
        break;
    case ABILITY_BLACKENED_WINGS:
    {
        u32 weather = ctx->aiCalc ? ctx->weather : gBattleWeather;
        // Weather can be present even when its effects are suppressed.
        if (ctx->aiCalc && weather == B_WEATHER_NONE && GetWeather() == B_WEATHER_NONE)
            weather = gBattleWeather;
        if (ctx->moveType == TYPE_FLYING
         && ((weather & B_WEATHER_ANY) || ctx->terrain != B_TERRAIN_NONE))
            return UQ_4_12(1.5);
        break;
    }
    case ABILITY_FULLY_CHARGED:
        if (ctx->moveType == TYPE_ELECTRIC)
            return UQ_4_12(2.0);
        break;
    case ABILITY_SNOW_SIREN:
        if ((ctx->weather & B_WEATHER_SNOW) && IsSoundMove(ctx->move))
            return UQ_4_12(1.5);
        break;
    case ABILITY_PIERCING_HORN:
        if (IsHornMove(ctx->move))
            return UQ_4_12(2.0);
        break;
    case ABILITY_I_CHOOSE_YOU:
        return GetIChooseYouDamageModifier(ctx);
    case ABILITY_BALANCE_MASTER:
        if (!ctx->isSelfInflicted && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ABILITY_BALANCE_MASTER, ctx->holdEffects[ctx->battlerAtk], ctx->move))
            return UQ_4_12(1.2);
        break;
    case ABILITY_GRAVITY_FALLS:
        if (!ctx->isSelfInflicted && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef))
        {
            uq4_12_t modifier = GetGravityFallsDamageModifier(
                GetSpeciesHeight(gBattleMons[ctx->battlerAtk].species),
                GetSpeciesHeight(gBattleMons[ctx->battlerDef].species),
                gFieldStatuses & STATUS_FIELD_GRAVITY);
            if (ctx->updateFlags && modifier > UQ_4_12(1.0))
                RecordAbilityBattle(ctx->battlerAtk, ABILITY_GRAVITY_FALLS);
            return modifier;
        }
        break;
    case ABILITY_ROADRUNNIN:
        if (!ctx->isSelfInflicted)
        {
            u32 speed = GetBattlerTotalSpeedStat(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk]);
            u32 targetSpeed = GetBattlerTotalSpeedStat(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]);
            if (speed >= targetSpeed * 3)
                return UQ_4_12(2.0);
            if (speed * 2 >= targetSpeed * 5)
                return UQ_4_12(1.75);
            if (speed >= targetSpeed * 2)
                return UQ_4_12(1.5);
            if (speed * 2 >= targetSpeed * 3)
                return UQ_4_12(1.25);
        }
        break;
    case ABILITY_MAGLEV_POLARITY:
        if (!ctx->isSelfInflicted && IS_BATTLER_ANY_TYPE(ctx->battlerDef, TYPE_ELECTRIC, TYPE_STEEL))
            return UQ_4_12(2.0);
        break;
    case ABILITY_UNBROKEN_STONE:
        if (!ctx->isSelfInflicted && ctx->moveType == TYPE_ROCK
         && (ctx->aiCalc ? IsHazardOnSide(GetBattlerSide(ctx->battlerAtk), HAZARDS_STEALTH_ROCK)
                         : gProtectStructs[ctx->battlerAtk].unbrokenStoneBoosted))
            return UQ_4_12(2.0);
        break;
    case ABILITY_MUSHROOM_MADNESS:
        if (!ctx->isSelfInflicted && (gProtectStructs[ctx->battlerAtk].mushroomMadnessBoosted
         || (ctx->aiCalc && !ctx->skipMushroomMadnessPrediction && AI_PredictMushroomMadnessBoost(ctx))))
            return UQ_4_12(2.0);
        break;
    case ABILITY_VAMPIRISM:
        if (!ctx->isSelfInflicted && !IsBattlerAtMaxHp(ctx->battlerDef))
            return UQ_4_12(1.3);
        break;
    case ABILITY_HYPNOTIC_PATTERN:
        if (!ctx->isSelfInflicted && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
         && IsAsleepOrComatose(ctx->battlerDef, ctx->abilities[ctx->battlerDef]))
        {
            // This short sleep often expires before a slower attack lands.
            u32 wakeTicks = ctx->abilities[ctx->battlerDef] == ABILITY_EARLY_BIRD ? 2 : 1;
            if (!ctx->aiCalc || HasComatoseAbility(ctx->battlerDef, ctx->abilities[ctx->battlerDef])
             || (gBattleMons[ctx->battlerDef].status1 & STATUS1_SLEEP) > wakeTicks
             || !AI_IsSlower(ctx->battlerAtk, ctx->battlerDef, ctx->chosenMove,
                 GetPredictedMove(ctx->battlerAtk, ctx->battlerDef, gAiLogicData), CONSIDER_PRIORITY))
                return UQ_4_12(2.0);
        }
        break;
    case ABILITY_LULLING_MELODIES:
        if (!ctx->isSelfInflicted && IsAsleepOrComatose(ctx->battlerDef, ctx->abilities[ctx->battlerDef]))
            return UQ_4_12(2.0);
        break;
    case ABILITY_NEUROFORCE:
        if (ctx->typeEffectivenessModifier >= UQ_4_12(2.0))
            return UQ_4_12(1.25);
        break;
    case ABILITY_SNIPER:
        if (ctx->isCrit)
            return UQ_4_12(1.5);
        break;
    case ABILITY_TINTED_LENS:
        if (ctx->typeEffectivenessModifier <= UQ_4_12(0.5))
            return UQ_4_12(2.0);
        break;
    default:
        break;
    }
    return UQ_4_12(1.0);
}

static inline bool32 IsAerialTerrorDamageReduced(struct DamageContext *ctx)
{
    return !ctx->isSelfInflicted && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
        && IsBattlerGrounded(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk]);
}

static inline uq4_12_t GetDefenderAbilitiesModifier(struct DamageContext *ctx)
{
    bool32 recordAbility = FALSE;
    uq4_12_t modifier = UQ_4_12(1.0);

    switch (ctx->abilities[ctx->battlerDef])
    {
    case ABILITY_UMBRAL_WITCH:
        if (!ctx->isSelfInflicted && ctx->moveType == TYPE_DARK)
        {
            modifier = UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_AERIAL_TERROR:
        if (IsAerialTerrorDamageReduced(ctx))
        {
            modifier = UQ_4_12(2.0 / 3);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_RAINBOW_RIDER:
        if (!ctx->isSelfInflicted && ctx->terrain == B_TERRAIN_MISTY)
        {
            modifier = UQ_4_12(0.67);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_FROZEN_SHRAPNEL:
        if (gBattleMons[ctx->battlerAtk].status1 & STATUS1_FROSTBITE)
        {
            modifier = UQ_4_12(0.75);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_MULTISCALE:
    case ABILITY_SHADOW_SHIELD:
        if (IsBattlerAtMaxHp(ctx->battlerDef))
        {
            modifier = UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_FILTER:
    case ABILITY_SOLID_ROCK:
    case ABILITY_PRISM_ARMOR:
        if (ctx->typeEffectivenessModifier >= UQ_4_12(2.0))
        {
            modifier = UQ_4_12(0.75);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_FLUFFY:
        if (ctx->moveType == TYPE_FIRE && !IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], ctx->move))
        {
            modifier = UQ_4_12(2.0);
            recordAbility = TRUE;
        }
        if (ctx->moveType != TYPE_FIRE && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], ctx->move))
        {
            modifier = UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_PUNK_ROCK:
        if (IsSoundMove(ctx->move))
        {
            modifier = UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_ICE_SCALES:
        if (IsBattleMoveSpecial(ctx->move))
        {
            modifier =  UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    case ABILITY_AURA_GUARD:
        if (IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], ctx->move))
        {
            modifier = UQ_4_12(0.5);
            recordAbility = TRUE;
        }
        break;
    default:
        break;
    }

    if (recordAbility && ctx->updateFlags)
        RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);

    return modifier;
}

static inline uq4_12_t GetDefenderPartnerAbilitiesModifier(struct DamageContext *ctx)
{
    enum BattlerId battlerDefPartner = GetPartnerBattler(ctx->battlerDef);
    if (!IsBattlerAlive(battlerDefPartner))
        return UQ_4_12(1.0);

    switch (ctx->abilities[battlerDefPartner])
    {
    case ABILITY_RAINBOW_RIDER:
        // Multiple holders grant the same shield once, including to airborne allies.
        if (!ctx->isSelfInflicted && ctx->terrain == B_TERRAIN_MISTY
         && ctx->abilities[ctx->battlerDef] != ABILITY_RAINBOW_RIDER)
        {
            if (ctx->updateFlags)
                RecordAbilityBattle(battlerDefPartner, ABILITY_RAINBOW_RIDER);
            return UQ_4_12(0.67);
        }
        break;
    case ABILITY_FRIEND_GUARD:
    case ABILITY_EARTHEN_MOTHER:
    case ABILITY_SEA_GUARDIAN:
    case ABILITY_GENTLE_SOUL:
    {
        if (ctx->battlerAtk != ctx->battlerDef) // Friend Guard doesn't reduce Confusion damage
            return UQ_4_12(0.75);
        break;
    }
    default:
        break;
    }
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetAttackerItemsModifier(enum BattlerId battlerAtk, uq4_12_t typeEffectivenessModifier, enum HoldEffect holdEffectAtk)
{
    u32 metronomeTurns;
    uq4_12_t metronomeBoostBase;
    switch (holdEffectAtk)
    {
    case HOLD_EFFECT_METRONOME:
        metronomeBoostBase = PercentToUQ4_12(GetBattlerHoldEffectParam(battlerAtk));
        metronomeTurns = min(gBattleMons[battlerAtk].volatiles.metronomeItemCounter, 5);
        // according to bulbapedia this is the "correct" way to calculate the metronome boost
        // due to the limited domain of damage numbers it will never really matter whether this is off by one
        return uq4_12_add(UQ_4_12(1.0), metronomeBoostBase * metronomeTurns);
        break;
    case HOLD_EFFECT_EXPERT_BELT:
        if (typeEffectivenessModifier >= UQ_4_12(2.0))
            return UQ_4_12(1.2);
        break;
    case HOLD_EFFECT_LIFE_ORB:
        return UQ_4_12_FLOORED(1.3);
        break;
    default:
        break;
    }
    return UQ_4_12(1.0);
}

static inline uq4_12_t GetDefenderItemsModifier(struct DamageContext *ctx)
{
    // Each hit can draw a fresh resistance berry, including in AI calculations.
    // This is independent of held-item suppression and one-use berry KO heuristics.
    if (ctx->abilities[ctx->battlerDef] == ABILITY_INFINITE_STASH
     && !ctx->isSelfInflicted && ctx->typeEffectivenessModifier >= UQ_4_12(2.0))
    {
        enum Item berry = GetInfiniteStashResistBerry(ctx->moveType);
        if (berry != ITEM_NONE && !IsUnnerveBlocked(ctx->battlerDef, berry))
        {
            if (ctx->updateFlags)
            {
                gSpecialStatuses[ctx->battlerDef].berryReduced = TRUE;
                gSpecialStatuses[ctx->battlerDef].infiniteStashBerry = berry;
            }
            return UQ_4_12(0.5);
        }
    }

    switch (ctx->holdEffects[ctx->battlerDef])
    {
    case HOLD_EFFECT_RESIST_BERRY:
        if (IsUnnerveBlocked(ctx->battlerDef, gBattleMons[ctx->battlerDef].item))
            return UQ_4_12(1.0);
        if (ctx->moveType == GetBattlerHoldEffectParam(ctx->battlerDef) && (ctx->moveType == TYPE_NORMAL || ctx->typeEffectivenessModifier >= UQ_4_12(2.0)))
        {
            if (ctx->updateFlags)
                gSpecialStatuses[ctx->battlerDef].berryReduced = TRUE;
            if (ctx->aiCalc && AI_DAMAGES_THROUGH_BERRIES)
                ctx->aiCheckBerryModifier = TRUE;
            return (ctx->abilities[ctx->battlerDef] == ABILITY_RIPEN) ? UQ_4_12(0.25) : UQ_4_12(0.5);
        }
        break;
    default:
        break;
    }
    return UQ_4_12(1.0);
}

#define DAMAGE_MULTIPLY_MODIFIER(modifier) do {                     \
    finalModifier = uq4_12_multiply_half_down(modifier, finalModifier); \
} while (0)

// Calculates the "other" modifier which accounts for held items, abilities,
// or very specific interactions of moves that are not handled in the basic
// damage calculation. It is implemented as described by bulbapedia:
// https://bulbapedia.bulbagarden.net/wiki/Damage#Generation_V_onward
// Please Note: Fixed Point Multiplication is not associative.
// The order of operations is relevant.
uq4_12_t GetOtherModifiers(struct DamageContext *ctx)
{
    uq4_12_t finalModifier = UQ_4_12(1.0);
    if (ctx->isCrit && !ctx->isSelfInflicted && ctx->abilities[ctx->battlerAtk] == ABILITY_ICY_ASSASSIN)
        DAMAGE_MULTIPLY_MODIFIER(UQ_4_12(1.3));
    if (!ctx->isSelfInflicted && ctx->abilities[ctx->battlerAtk] == ABILITY_HIGHLANDER)
    {
        struct Pokemon *party = GetBattlerParty(ctx->battlerAtk);
        u32 alive = 0;
        for (u32 slot = 0; slot < PARTY_SIZE; slot++)
            if (IsMonValidAndAliveForBattle(&party[slot]))
                alive++;
        if (alive == 1)
            DAMAGE_MULTIPLY_MODIFIER(UQ_4_12(1.5));
    }
    u32 unmodifiedAttackerSpeed = gBattleMons[ctx->battlerAtk].speed;
    u32 unmodifiedDefenderSpeed = gBattleMons[ctx->battlerDef].speed;

    if ((ctx->abilities[ctx->battlerDef] == ABILITY_ABYSSAL_SHOCK
      || ctx->abilities[GetPartnerBattler(ctx->battlerDef)] == ABILITY_ABYSSAL_SHOCK)
     && !ctx->isSelfInflicted && (gBattleMons[ctx->battlerAtk].status1 & STATUS1_PARALYSIS)
     && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef))
    {
        u32 source = GetAbyssalShockBattler(ctx->battlerDef, ctx->abilities);
        if (source < MAX_BATTLERS_COUNT)
        {
            DAMAGE_MULTIPLY_MODIFIER(UQ_4_12(2.0 / 3));
            if (ctx->updateFlags)
                RecordAbilityBattle(source, ABILITY_ABYSSAL_SHOCK);
        }
    }
    DAMAGE_MULTIPLY_MODIFIER(GetMinimizeModifier(ctx->move, ctx->battlerDef));
    DAMAGE_MULTIPLY_MODIFIER(GetUndergroundModifier(ctx->move, ctx->battlerDef));
    DAMAGE_MULTIPLY_MODIFIER(GetDiveModifier(ctx->move, ctx->battlerDef));
    DAMAGE_MULTIPLY_MODIFIER(GetAirborneModifier(ctx->move, ctx->battlerDef));
    DAMAGE_MULTIPLY_MODIFIER(GetScreensModifier(ctx));
    if (!ctx->isSelfInflicted
     && (gSideStatuses[GetBattlerSide(ctx->battlerAtk)] & SIDE_STATUS_AURORA_VEIL)
     && GetAuroralHeraldBattler(ctx->battlerAtk, ctx->abilities) < MAX_BATTLERS_COUNT)
        DAMAGE_MULTIPLY_MODIFIER(UQ_4_12(1.3));
    if (IsMoonAttunedMove(ctx->move) && IsMoonAttunedActive(ctx->battlerAtk, ctx->abilities))
        DAMAGE_MULTIPLY_MODIFIER(UQ_4_12(1.5));
    DAMAGE_MULTIPLY_MODIFIER(GetCollisionCourseElectroDriftModifier(ctx->move, ctx->typeEffectivenessModifier));

    if (unmodifiedAttackerSpeed >= unmodifiedDefenderSpeed)
    {
        DAMAGE_MULTIPLY_MODIFIER(GetAttackerAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderPartnerAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetAttackerItemsModifier(ctx->battlerAtk, ctx->typeEffectivenessModifier, ctx->holdEffects[ctx->battlerAtk]));
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderItemsModifier(ctx));
    }
    else
    {
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderPartnerAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetAttackerAbilitiesModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetDefenderItemsModifier(ctx));
        DAMAGE_MULTIPLY_MODIFIER(GetAttackerItemsModifier(ctx->battlerAtk, ctx->typeEffectivenessModifier, ctx->holdEffects[ctx->battlerAtk]));
    }
    return finalModifier;
}

#undef DAMAGE_ACCUMULATE_MULTIPLIER

#define DAMAGE_APPLY_MODIFIER(modifier) do {               \
    dmg = uq4_12_multiply_by_int_half_down(modifier, dmg); \
} while (0)

static inline s32 DoMoveDamageCalcVars(struct DamageContext *ctx)
{
    s32 dmg;
    u32 userFinalAttack;
    u32 targetFinalDefense;

    if (ctx->fixedBasePower)
        gBattleMovePower = ctx->fixedBasePower;
    else
        gBattleMovePower = CalcMoveBasePowerAfterModifiers(ctx);

    if (gBattleMovePower == 0)
        return 0;

    userFinalAttack = CalcAttackStat(ctx);
    targetFinalDefense = CalcDefenseStat(ctx);

    dmg = CalculateBaseDamage(gBattleMovePower, userFinalAttack, gBattleMons[ctx->battlerAtk].level, targetFinalDefense);
    DAMAGE_APPLY_MODIFIER(GetTargetDamageModifier(ctx));
    DAMAGE_APPLY_MODIFIER(GetParentalBondModifier(ctx));
    DAMAGE_APPLY_MODIFIER(GetWeatherDamageModifier(ctx));
    DAMAGE_APPLY_MODIFIER(GetCriticalModifier(ctx->isCrit));
    DAMAGE_APPLY_MODIFIER(GetGlaiveRushModifier(ctx->battlerDef));
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_STALL)
        DAMAGE_APPLY_MODIFIER(UQ_4_12(2.0));
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_BALL_FETCH
     && GetMonData(GetBattlerMon(ctx->battlerAtk), MON_DATA_POKEBALL) != GetMonData(GetBattlerMon(ctx->battlerDef), MON_DATA_POKEBALL))
        DAMAGE_APPLY_MODIFIER(UQ_4_12(1.25));

    if (ctx->randomFactor)
    {
        dmg *= DMG_ROLL_PERCENT_HI - RandomUniform(RNG_DAMAGE_MODIFIER, 0, DMG_ROLL_PERCENT_HI - DMG_ROLL_PERCENT_LO);
        dmg /= 100;
    }
    else // Apply rest of modifiers in the ai function
    {
        if (dmg == 0)
            dmg = 1;
        return dmg;
    }

    dmg = ApplyModifiersAfterDmgRoll(ctx, dmg);

    if (dmg == 0)
        dmg = 1;
    return dmg;
}

s32 ApplyModifiersAfterDmgRoll(struct DamageContext *ctx, s32 dmg)
{
    // When adding a new modifier here, also add it to AI_ApplyModifiersAfterDmgRoll
    if (GetActiveGimmick(ctx->battlerAtk) == GIMMICK_TERA
     && !(GetMoveEffect(ctx->move) == EFFECT_HAUNTING_SHRIEKS && ctx->hitIndex != 0))
        DAMAGE_APPLY_MODIFIER(GetTeraMultiplier(ctx));
    else
        DAMAGE_APPLY_MODIFIER(GetSameTypeAttackBonusModifier(ctx));
    DAMAGE_APPLY_MODIFIER(ctx->typeEffectivenessModifier);
    DAMAGE_APPLY_MODIFIER(GetBurnOrFrostBiteModifier(ctx));
    DAMAGE_APPLY_MODIFIER(GetMoveAgainstProtectionModifier(ctx));
    DAMAGE_APPLY_MODIFIER(GetOtherModifiers(ctx));

    return ApplyDiveBomberDamage(ctx, dmg);
}

static s32 CalculateFixedMoveDamage(struct DamageContext *ctx)
{
    s32 dmg = INT32_MAX;
    s32 randDamage;

    switch (GetMoveEffect(ctx->move))
    {
    case EFFECT_LEVEL_DAMAGE:
        dmg = gBattleMons[ctx->battlerAtk].level;
        break;
    case EFFECT_PSYWAVE:
        if (B_PSYWAVE_DMG >= GEN_5)
        {
            randDamage = Random() % 101;
            dmg = gBattleMons[ctx->battlerAtk].level * (randDamage + 50) / 100;
        }
        else if (B_PSYWAVE_DMG >= GEN_3)
        {
            randDamage = Random() % 11;
            dmg = gBattleMons[ctx->battlerAtk].level * ((randDamage * 10) + 50) / 100;
        }
        else
        {
            dmg = Random() % ((gBattleMons[ctx->battlerAtk].level + (gBattleMons[ctx->battlerAtk].level / 2)) + 1);
        }
        break;
    case EFFECT_FIXED_HP_DAMAGE:
        dmg = GetMoveFixedHPDamage(ctx->move);
        break;
    case EFFECT_FIXED_PERCENT_DAMAGE:
        dmg = GetBattlerHP(ctx->battlerDef) * GetMoveDamagePercentage(ctx->move) / 100;
        break;
    case EFFECT_FINAL_GAMBIT:
        dmg = GetBattlerHP(ctx->battlerAtk);
        break;
    case EFFECT_BEAT_UP:
        if (GetConfig(B_BEAT_UP) < GEN_5)
            dmg = CalcBeatUpDamage(ctx);
        break;
    case EFFECT_REFLECT_DAMAGE:
        if (!ctx->aiCalc)
        {
            u32 percentMultiplier = GetMoveReflectDamage_DamagePercent(ctx->move);
            enum DamageCategory reflectCategory = GetReflectDamageMoveDamageCategory(ctx->battlerAtk, ctx->move);
            s32 baseDamage;

            if (reflectCategory == DAMAGE_CATEGORY_PHYSICAL)
                baseDamage = gProtectStructs[ctx->battlerAtk].physicalDmg;
            else
                baseDamage = gProtectStructs[ctx->battlerAtk].specialDmg;

            dmg = (baseDamage - 1) * percentMultiplier / 100;
        }
        break;
    case EFFECT_ENDEAVOR:
        if (GetBattlerHP(ctx->battlerDef) <= gBattleMons[ctx->battlerAtk].hp) // for accurate ai calcs but otherwise failure is handled prior
        {
            dmg = 0;
        }
        else
        {
            dmg = GetBattlerHP(ctx->battlerDef) - gBattleMons[ctx->battlerAtk].hp;
        }
        break;
    case EFFECT_OHKO:
        dmg = gBattleMons[ctx->battlerDef].hp;
        if (IsPiercingHornMove(ctx->abilities[ctx->battlerAtk], ctx->move))
            dmg *= 2;
        break;
    case EFFECT_BIDE:
        dmg = gBideDmg[ctx->battlerAtk] * 2;
        break;
    default:
        break;
    }

    if (dmg == INT32_MAX)
        return dmg;
    if (dmg > 0 && ctx->abilities[ctx->battlerDef] == ABILITY_AERIAL_TERROR && IsAerialTerrorDamageReduced(ctx))
    {
        dmg = max(1, dmg * 2 / 3);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerDef, ABILITY_AERIAL_TERROR);
    }
    if (dmg > 0 && ctx->aiCalc && ctx->frostfeltHatredWeakened)
        dmg = max(1, dmg / 2);

    gBattleStruct->moveResultFlags[ctx->battlerDef] &= ~(MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE | MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_EXTREMELY_EFFECTIVE);
    gSpecialStatuses[ctx->battlerDef].criticalHit = FALSE;

    if (dmg == 0)
        dmg = 1;

    return dmg;
}

s32 DoFixedDamageMoveCalc(struct DamageContext *ctx)
{
    s32 damage = CalculateFixedMoveDamage(ctx);
    if (damage != INT32_MAX && damage > 0)
    {
        if (ctx->abilities[ctx->battlerDef] == ABILITY_AQUATIC_FORM)
            damage *= GetAquaticFormDamageFactor(ctx);
        damage = ApplyToxicDustDamage(ctx, damage);
        if (damage > 0 && IsPureBlissActive())
            damage = max(1, damage / 2);
        damage = ApplyApexHitDamageModifiers(ctx, damage);
    }
    return damage;
}

static inline s32 DoMoveDamageCalc(struct DamageContext *ctx)
{
    if (ctx->useStoredTypeEffectiveness)
        ctx->typeEffectivenessModifier = gSpecialStatuses[ctx->battlerDef].storedTypeEffectiveness;
    else
        ctx->typeEffectivenessModifier = CalcTypeEffectivenessMultiplier(ctx);

    if (ctx->typeEffectivenessModifier == UQ_4_12(0.0))
        return 0;

    s32 dmg = CalculateFixedMoveDamage(ctx);
    if (dmg != INT32_MAX)
        return dmg;

    ctx->isCrit = IsCriticalHit(ctx);
    if (ctx->isCrit && ctx->abilities[ctx->battlerAtk] == ABILITY_BLADED_WINGS)
        ctx->typeEffectivenessModifier = CalcTypeEffectivenessMultiplier(ctx);
    return DoMoveDamageCalcVars(ctx);
}

enum Ability GetFutureSightSourceAbility(enum BattlerId attacker, enum BattlerId target)
{
    struct Pokemon *party = GetBattlerParty(attacker);
    enum Ability ability = GetMonAbility(&party[gBattleStruct->futureSight[target].partyIndex]);
    return ability == ABILITY_GAZE_BEYOND || ability == ABILITY_TRUE_ANCIENT || ability == ABILITY_WISH_GRANTED ? ability : ABILITY_NONE;
}

static inline s32 DoFutureSightAttackDamageCalc(struct DamageContext *ctx)
{
    struct Pokemon *party = GetBattlerParty(ctx->battlerAtk);
    struct Pokemon *partyMon = &party[gBattleStruct->futureSight[ctx->battlerDef].partyIndex];
    struct BattlePokemon *savedBattleMons = AllocSaveBattleMons();

    bool32 vesselOrRuin = gBattleMons[ctx->battlerAtk].volatiles.vesselOfRuin;
    bool32 tabletsOfRuin = gBattleMons[ctx->battlerAtk].volatiles.tabletsOfRuin;
    bool32 swordOfRuin = gBattleMons[ctx->battlerAtk].volatiles.swordOfRuin;
    bool32 beadsOfRuin = gBattleMons[ctx->battlerAtk].volatiles.beadsOfRuin;

    PokemonToBattleMon(partyMon , &gBattleMons[ctx->battlerAtk]);

    gBattleMons[ctx->battlerAtk].volatiles.vesselOfRuin = vesselOrRuin;
    gBattleMons[ctx->battlerAtk].volatiles.tabletsOfRuin = tabletsOfRuin;
    gBattleMons[ctx->battlerAtk].volatiles.swordOfRuin = swordOfRuin;
    gBattleMons[ctx->battlerAtk].volatiles.beadsOfRuin = beadsOfRuin;

    ctx->abilities[ctx->battlerAtk] = GetFutureSightSourceAbility(ctx->battlerAtk, ctx->battlerDef);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_TRUE_ANCIENT || ctx->abilities[ctx->battlerDef] == ABILITY_TRUE_ANCIENT)
        gBattleStruct->resolvedMoveCategory = gBattleStruct->resolvedTargetCategories[ctx->battlerDef] = gTypesInfo[ctx->moveType].damageCategory;
    ctx->holdEffects[ctx->battlerAtk] = HOLD_EFFECT_NONE;
    ctx->typeEffectivenessModifier = CalcTypeEffectivenessMultiplier(ctx);
    ctx->isCrit = IsCriticalHit(ctx);

    if (ctx->typeEffectivenessModifier == UQ_4_12(0.0))
	{
		FreeRestoreBattleMons(savedBattleMons);
        return 0;
	}

    s32 dmg = DoMoveDamageCalc(ctx);

    FreeRestoreBattleMons(savedBattleMons);
    return dmg;
}

#undef DAMAGE_APPLY_MODIFIER

// The chance is 1/N for each stage.
static const u32 sGen7CriticalHitOdds[] = {24,  8,  2,  1,   1}; // 1/X
static const u32 sGen6CriticalHitOdds[] = {16,  8,  2,  1,   1}; // 1/X
static const u32 sCriticalHitOdds[]     = {16,  8,  4,  3,   2}; // 1/X, Gens 3,4,5
static const u32 sGen2CriticalHitOdds[] = {17, 32, 64, 85, 128}; // X/256

u32 GetCriticalHitOdds(u32 critChance)
{
    if (GetConfig(B_CRIT_CHANCE) >= GEN_7)
        return sGen7CriticalHitOdds[critChance];
    if (GetConfig(B_CRIT_CHANCE) == GEN_6)
        return sGen6CriticalHitOdds[critChance];
    if (GetConfig(B_CRIT_CHANCE) == GEN_2)
        return sGen2CriticalHitOdds[critChance];

    return sCriticalHitOdds[critChance];
}

static inline bool32 IsBattlerLeekAffected(enum BattlerId battler, enum HoldEffect holdEffect)
{
    if (holdEffect == HOLD_EFFECT_LEEK)
    {
        return GetBaseSpecies(gBattleMons[battler].species) == SPECIES_FARFETCHD
            || gBattleMons[battler].species == SPECIES_SIRFETCHD;
    }
    return FALSE;
}

static inline u32 GetHoldEffectCritChanceIncrease(enum BattlerId battler, enum HoldEffect holdEffect)
{
    u32 critStageIncrease = 0;

    switch (holdEffect)
    {
    case HOLD_EFFECT_SCOPE_LENS:
        critStageIncrease = 1;
        break;
    case HOLD_EFFECT_LUCKY_PUNCH:
        if (gBattleMons[battler].species == SPECIES_CHANSEY)
            critStageIncrease = 2;
        break;
    case HOLD_EFFECT_LEEK:
        if (IsBattlerLeekAffected(battler, holdEffect))
            critStageIncrease = 2;
        break;
    default:
        critStageIncrease = 0;
        break;
    }

    return critStageIncrease;
}

static bool32 ShouldApplyMachFlightCritBoost(struct DamageContext *ctx)
{
    if (ctx->abilities[ctx->battlerAtk] != ABILITY_MACH_FLIGHT
     || ctx->isSelfInflicted || ctx->battlerAtk == ctx->battlerDef)
        return FALSE;
    if (ctx->aiCalc)
    {
        if (IsBattlerPredictedToSwitch(ctx->battlerDef))
            return FALSE;
        return AI_IsFaster(ctx->battlerAtk, ctx->battlerDef, ctx->chosenMove,
            GetPredictedMove(ctx->battlerAtk, ctx->battlerDef, gAiLogicData), CONSIDER_PRIORITY);
    }
    return !HasBattlerActedThisTurn(ctx->battlerDef);
}

static inline bool32 HasConditionalApexCrit(struct DamageContext *ctx)
{
    enum Ability ability = ctx->abilities[ctx->battlerAtk];
    return (ability == ABILITY_DIVE_BOMBER && DiveBomberAlwaysCrits(ctx))
        || (ability == ABILITY_GRACEFUL_GLIDE && ctx->moveType == TYPE_FLYING && IsBattlerInTailwind(ctx->battlerAtk, ability))
        || (ability == ABILITY_CLAWS_ABLAZE && (GetEffectiveBattlerStatus(ctx->battlerDef, ctx->abilities[ctx->battlerDef]) & STATUS1_BURN)
         && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ability, ctx->holdEffects[ctx->battlerAtk], ctx->move))
        || ability == ABILITY_ICY_ASSASSIN || ability == ABILITY_SOUL_STRIKES
        || (ability == ABILITY_GIGA_DRILL_BREAK && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ability, ctx->holdEffects[ctx->battlerAtk], ctx->move))
        || (ctx->move == MOVE_FUTURE_SIGHT && ability == ABILITY_GAZE_BEYOND)
        || (ability == ABILITY_HANGER_ATTACK && IsBattlerBelowHalfHp(ctx->battlerAtk))
        || (ability == ABILITY_FRIGID_STARE && ctx->moveType == TYPE_PSYCHIC
         && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
         && gBattleMons[ctx->battlerDef].status1 & STATUS1_FROSTBITE);
}

s32 CalcCritChanceStage(struct DamageContext *ctx)
{
    s32 critChance = 0;

    if (gSideStatuses[GetBattlerSide(ctx->battlerDef)] & SIDE_STATUS_LUCKY_CHANT)
    {
        critChance = CRITICAL_HIT_BLOCKED;
    }
    else if (gBattleMons[ctx->battlerAtk].volatiles.laserFocusTimer > 0
          || MoveAlwaysCrits(ctx->move)
          || (ctx->move == MOVE_DOOM_DESIRE && IsBattlerAtMaxHp(ctx->battlerDef))
          || ctx->abilities[ctx->battlerAtk] == ABILITY_QUANTUM_THOUGHT
          || ctx->abilities[ctx->battlerAtk] == ABILITY_LEEK_MASTER
          || HasConditionalApexCrit(ctx)
          || (ctx->abilities[ctx->battlerAtk] == ABILITY_FULLY_CHARGED && (gBattleMons[ctx->battlerDef].status1 & STATUS1_PARALYSIS))
          || (ctx->move == MOVE_INFERNAL_FISTS && GetEffectiveBattlerStatus(ctx->battlerDef, ctx->abilities[ctx->battlerDef]) & STATUS1_BURN)
          || (ctx->move == MOVE_DAZZLING_DASH
           && GetBattlerTotalSpeedStat(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk])
            > GetBattlerTotalSpeedStat(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]))
          || ((ctx->abilities[ctx->battlerAtk] == ABILITY_MERCILESS || ctx->abilities[ctx->battlerAtk] == ABILITY_VICIOUS_STINGS || ctx->abilities[ctx->battlerAtk] == ABILITY_SADISTIC_STREAK) && gBattleMons[ctx->battlerDef].status1 & STATUS1_PSN_ANY))
    {
        critChance = CRITICAL_HIT_ALWAYS;
    }
    else
    {
        critChance  = gBattleMons[ctx->battlerAtk].volatiles.criticalHitBoost
                    + GetMoveCriticalHitStage(ctx->move)
                    + GetHoldEffectCritChanceIncrease(ctx->battlerAtk, ctx->holdEffects[ctx->battlerAtk])
                    + ((ctx->abilities[ctx->battlerAtk] == ABILITY_SUPER_LUCK || ctx->abilities[ctx->battlerAtk] == ABILITY_PIERCING_BEAK) ? 1 : 0)
                    + (ctx->abilities[ctx->battlerAtk] == ABILITY_BIG_PECKS
                      && ctx->moveType == TYPE_FLYING && IsBattleMovePhysical(ctx->move))
                    + ShouldApplyMachFlightCritBoost(ctx)
                    + (ctx->abilities[ctx->battlerAtk] == ABILITY_NOBLESSE_OBLIGE ? 2 : 0)
                    + (ctx->abilities[ctx->battlerAtk] == ABILITY_HIGHLANDER ? CountHighlanderFaintedAllies(ctx->battlerAtk) : 0);

        if (ctx->abilities[ctx->battlerAtk] == ABILITY_SKY_SOVEREIGN
         && IsBattlerGrounded(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]))
            critChance = min((s32)ARRAY_COUNT(sCriticalHitOdds) - 1, critChance + 2);

        // Avoid the field lookup in the AI's many damage simulations without a holder.
        if (ctx->abilities[ctx->battlerAtk] == ABILITY_NINE_TAIL_LEGEND
         || ctx->abilities[GetPartnerBattler(ctx->battlerAtk)] == ABILITY_NINE_TAIL_LEGEND)
            critChance += GetNineTailLegendCritBoost(ctx->battlerAtk, ctx->abilities);

        if (critChance >= ARRAY_COUNT(sCriticalHitOdds))
            critChance = ARRAY_COUNT(sCriticalHitOdds) - 1;
    }

    if (critChance != CRITICAL_HIT_BLOCKED && HasCriticalHitImmunityAbility(ctx->abilities[ctx->battlerDef]))
    {
        // Record ability only if move had 100% chance to get a crit
        if (ctx->updateFlags)
        {
            if (critChance == CRITICAL_HIT_ALWAYS)
                RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);
            else if (GetCriticalHitOdds(critChance) == 1)
                RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);
        }
        critChance = CRITICAL_HIT_BLOCKED;
    }

    return critChance;
}

// Bulbapedia: https://bulbapedia.bulbagarden.net/wiki/Critical_hit#Generation_I
// Crit chance = Threshold / 256, Threshold maximum of 255
// Threshold = Base Speed / 2
// High crit move = 8 * (Base Speed / 2)
// Focus Energy = 4 * (Base Speed / 2)
s32 CalcCritChanceStageGen1(struct DamageContext *ctx)
{
    s32 critChance = 0;
    s32 moveCritStage = GetMoveCriticalHitStage(ctx->move);
    u32 holdEffectCritStage = GetHoldEffectCritChanceIncrease(ctx->battlerAtk, ctx->holdEffects[ctx->battlerAtk]);
    u16 baseSpeed = GetSpeciesBaseSpeed(gBattleMons[ctx->battlerAtk].species);

    critChance = baseSpeed / 2;

    // Crit scaling
    if (moveCritStage > 0)
        critChance *= 8 * moveCritStage;

    if (gBattleMons[ctx->battlerAtk].volatiles.criticalHitBoost == CRIT_BOOST_TWO_STAGES)
        critChance *= 4;
    else if (gBattleMons[ctx->battlerAtk].volatiles.criticalHitBoost == CRIT_BOOST_ONE_STAGE)
        critChance *= 2;

    if (holdEffectCritStage > 0)
        critChance *= 4 * holdEffectCritStage;

    if (ctx->abilities[ctx->battlerAtk] == ABILITY_SUPER_LUCK
     || ctx->abilities[ctx->battlerAtk] == ABILITY_PIERCING_BEAK || ShouldApplyMachFlightCritBoost(ctx))
        critChance *= 4;

    if (ctx->abilities[ctx->battlerAtk] == ABILITY_NOBLESSE_OBLIGE)
        critChance *= 4;

    // In Gen 1, two critical stages use Focus Energy's fourfold threshold.
    if ((ctx->abilities[ctx->battlerAtk] == ABILITY_NINE_TAIL_LEGEND
      || ctx->abilities[GetPartnerBattler(ctx->battlerAtk)] == ABILITY_NINE_TAIL_LEGEND)
     && GetNineTailLegendCritBoost(ctx->battlerAtk, ctx->abilities))
        critChance *= 4;

    if (critChance > 255)
        critChance = 255;

    if (gSideStatuses[GetBattlerSide(ctx->battlerDef)] & SIDE_STATUS_LUCKY_CHANT)
        return CRITICAL_HIT_BLOCKED;

    if (HasCriticalHitImmunityAbility(ctx->abilities[ctx->battlerDef]))
    {
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);
        critChance = CRITICAL_HIT_BLOCKED;
    }
    else if (gBattleMons[ctx->battlerAtk].volatiles.laserFocusTimer > 0
          || MoveAlwaysCrits(ctx->move)
          || (ctx->move == MOVE_DOOM_DESIRE && IsBattlerAtMaxHp(ctx->battlerDef))
          || ctx->abilities[ctx->battlerAtk] == ABILITY_QUANTUM_THOUGHT
          || ctx->abilities[ctx->battlerAtk] == ABILITY_LEEK_MASTER
          || HasConditionalApexCrit(ctx)
          || (ctx->abilities[ctx->battlerAtk] == ABILITY_FULLY_CHARGED && (gBattleMons[ctx->battlerDef].status1 & STATUS1_PARALYSIS))
          || ((ctx->abilities[ctx->battlerAtk] == ABILITY_MERCILESS || ctx->abilities[ctx->battlerAtk] == ABILITY_VICIOUS_STINGS || ctx->abilities[ctx->battlerAtk] == ABILITY_SADISTIC_STREAK) && gBattleMons[ctx->battlerDef].status1 & STATUS1_PSN_ANY))
    {
        critChance = CRITICAL_HIT_ALWAYS;
    }

    return critChance;
}

static bool32 IsCriticalHit(struct DamageContext *ctx)
{

    if ((gBattleTypeFlags & (BATTLE_TYPE_CATCH_TUTORIAL | BATTLE_TYPE_POKEDUDE))
    || ((gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE) && !IS_FRLG))
        return FALSE;
    if (ctx->isSelfInflicted)
        return FALSE;
    if (gSideStatuses[GetBattlerSide(ctx->battlerDef)] & SIDE_STATUS_LUCKY_CHANT)
        return FALSE;

    bool32 isCrit = FALSE;
    s32 critChance = 0;

    if (GetConfig(B_CRIT_CHANCE) == GEN_1)
        critChance = CalcCritChanceStageGen1(ctx);
    else
        critChance = CalcCritChanceStage(ctx);

    if (critChance == CRITICAL_HIT_BLOCKED)
        isCrit = FALSE;
    else if (critChance == CRITICAL_HIT_ALWAYS)
        isCrit = TRUE;
    else if (GetConfig(B_CRIT_CHANCE) == GEN_1)
        isCrit = RandomChance(RNG_CRITICAL_HIT, critChance, 256);
    else if (GetConfig(B_CRIT_CHANCE) == GEN_2)
        isCrit = RandomChance(RNG_CRITICAL_HIT, GetCriticalHitOdds(critChance), 256);
    else
        isCrit = RandomChance(RNG_CRITICAL_HIT, 1, GetCriticalHitOdds(critChance));

    // Counter for IF_CRITICAL_HITS_GE evolution condition.
    if (isCrit && IsOnPlayerSide(ctx->battlerAtk)
     && !HasAnyBattleFlags(BATTLE_TYPE_MULTI) && GetBattlerPosition(ctx->battlerAtk) == B_POSITION_PLAYER_LEFT)
        gPartyCriticalHits[gBattlerPartyIndexes[ctx->battlerAtk]]++;

    gSpecialStatuses[ctx->battlerDef].criticalHit = isCrit;
    return isCrit;
}

enum Move GetFrostfeltHatredTargetMove(enum BattlerId target)
{
    if (gChosenActionByBattler[target] != B_ACTION_USE_MOVE
     || gBattleStruct->battlerState[target].isFirstTurn >= 2
     || gBattleStruct->chosenMovePositions[target] >= MAX_MON_MOVES
     || GetBattlerChosenMove(target) == MOVE_STRUGGLE)
        return MOVE_NONE;
    enum Move move = GetBattlerChosenMove(target);
    if (move == MOVE_NONE || move == MOVE_UNAVAILABLE || move == MOVE_STRUGGLE)
        return MOVE_NONE;
    return move;
}

bool32 CanGloriousManeLimitDamage(struct DamageContext *ctx)
{
    return ctx->abilities[ctx->battlerDef] == ABILITY_GLORIOUS_MANE
        && !ctx->isSelfInflicted
        && !IsBattlerAlly(ctx->battlerAtk, ctx->battlerDef)
        && IsBattlerAtMaxHp(ctx->battlerDef)
        && !IsSubstituteProtected(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->move);
}

s32 GetAdjustedDamage(struct DamageContext *ctx, s32 damage)
{
    if (DoesSubstituteBlockMove(ctx->battlerAtk, ctx->battlerDef, ctx->move)
     || DoesDisguiseBlockMove(ctx->battlerDef, ctx->move)
     || DoesIceFaceBlockMove(ctx->battlerDef, ctx->move))
        return damage; // No damage will be dealt

    if (damage > 0 && CanGloriousManeLimitDamage(ctx))
    {
        damage = 1;
        if (ctx->updateFlags)
        {
            RecordAbilityBattle(ctx->battlerDef, ABILITY_GLORIOUS_MANE);
        }
    }

    if (gBattleMons[ctx->battlerDef].hp > damage)
        return damage;

    bool32 enduredHit = FALSE;
    u32 rand = Random() % 100;

    if (gBattleMons[ctx->battlerDef].volatiles.endured)
    {
        enduredHit = TRUE;
        AddBattlerMoveResultFlag(ctx->battlerDef, MOVE_RESULT_FOE_ENDURED);
    }
    else if (GetMoveEffect(ctx->move) == EFFECT_FALSE_SWIPE)
    {
        enduredHit = TRUE;
    }
    else if (GetConfig(B_STURDY) >= GEN_5 && ctx->abilities[ctx->battlerDef] == ABILITY_STURDY && IsBattlerAtMaxHp(ctx->battlerDef))
    {
        enduredHit = TRUE;
        RecordAbilityBattle(ctx->battlerDef, ABILITY_STURDY);
        gLastUsedAbility = ABILITY_STURDY;
        AddBattlerMoveResultFlag(ctx->battlerDef, MOVE_RESULT_STURDIED);
    }
    else if (ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_FOCUS_BAND && rand < GetBattlerHoldEffectParam(ctx->battlerDef))
    {
        enduredHit = TRUE;
        RecordItemEffectBattle(ctx->battlerDef, ctx->holdEffects[ctx->battlerDef]);
        gLastUsedItem = gBattleMons[ctx->battlerDef].item;
        AddBattlerMoveResultFlag(ctx->battlerDef, MOVE_RESULT_FOE_HUNG_ON);
    }
    else if (ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_FOCUS_SASH && IsBattlerAtMaxHp(ctx->battlerDef))
    {
        enduredHit = TRUE;
        RecordItemEffectBattle(ctx->battlerDef, ctx->holdEffects[ctx->battlerDef]);
        gLastUsedItem = gBattleMons[ctx->battlerDef].item;
        AddBattlerMoveResultFlag(ctx->battlerDef, MOVE_RESULT_FOE_HUNG_ON);
    }
    else ;

    if (enduredHit)
    {
        damage = gBattleMons[ctx->battlerDef].hp - 1; // Reduce damage to 1 hp.
        gProtectStructs[ctx->battlerDef].assuranceDoubled = TRUE;
    }

    return damage;
}

bool32 IsPureBlissActive(void)
{
    if (gAiLogicData != NULL && gAiLogicData->pureBlissCached)
        return gAiLogicData->pureBlissActive;

    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        // Delayed attacks can mark an active slot as attacking from the party.
        // The aura belongs to the Pokémon occupying that slot on the field.
        enum Ability ability = gBattleMons[battler].item == ITEM_APEX_METEORITE
            ? GetBattlerApexAbility(battler) : gBattleMons[battler].ability;
        if (ability == ABILITY_PURE_BLISS && IsBattlerPresent(battler))
            return TRUE;
    }
    return FALSE;
}

s32 CalculateMoveDamage(struct DamageContext *ctx)
{
    if (ctx->isSelfInflicted && ctx->abilities[ctx->battlerAtk] == ABILITY_FORTIFICATION)
    {
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ABILITY_FORTIFICATION);
        return 0;
    }

    if (ctx->move == MOVE_HIDDEN_POWER)
        ResolveHiddenPowerType(ctx);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_TECHNICOLOR)
    {
        ResolveTechnicolorMoveType(ctx);
        if (!ctx->aiCalc)
            SetTechnicolorTargetType(ctx->battlerDef);
    }
    s32 damage = 0;

    if (gSpecialStatuses[ctx->battlerAtk].attackerInParty)
        damage = DoFutureSightAttackDamageCalc(ctx);
    else
        damage = DoMoveDamageCalc(ctx);

    if (damage > 0 && !ctx->aiCalc && !ctx->isSelfInflicted && !gSpecialStatuses[ctx->battlerAtk].attackerInParty
     && gProtectStructs[ctx->battlerAtk].frostfeltHatredMove == ctx->move)
        damage = max(1, damage / 2);
    if (damage > 0 && !ctx->aiCalc && !ctx->isSelfInflicted && ctx->move == gCurrentMove
     && gSpecialStatuses[ctx->battlerAtk].greatMindsActive && gSpecialStatuses[ctx->battlerAtk].multiHitTargets)
        damage = max(1, damage / 4);
    if (damage > 0 && ctx->abilities[ctx->battlerDef] == ABILITY_AQUATIC_FORM)
        damage *= GetAquaticFormDamageFactor(ctx);
    damage = ApplyToxicDustDamage(ctx, damage);
    if (damage > 0 && !ctx->isSelfInflicted && IsPureBlissActive())
        damage = max(1, damage / 2);
    damage = ApplyApexHitDamageModifiers(ctx, damage);
    return GetAdjustedDamage(ctx, damage);
}

// for AI so that typeEffectivenessModifier, weather, abilities and holdEffects are calculated only once
s32 CalculateMoveDamageVars(struct DamageContext *ctx)
{
    return DoMoveDamageCalcVars(ctx);
}

static inline void MulByTypeEffectiveness(struct DamageContext *ctx, uq4_12_t *modifier, enum Type defType)
{
    uq4_12_t mod = GetTypeModifier(ctx->moveType, defType);

    if (ctx->abilities[ctx->battlerAtk] == ABILITY_CORROSION && ctx->moveType == TYPE_POISON && defType == TYPE_STEEL)
    {
        mod = UQ_4_12(1.0);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ABILITY_CORROSION);
    }

    if (!ctx->isSelfInflicted
     && ((ctx->abilities[ctx->battlerAtk] == ABILITY_VOLCANISM && ctx->moveType == TYPE_FIRE && defType == TYPE_ROCK)
      || (ctx->abilities[ctx->battlerAtk] == ABILITY_SOULSCORCHER && ctx->moveType == TYPE_GHOST && defType == TYPE_NORMAL)))
    {
        mod = defType == TYPE_ROCK ? UQ_4_12(2.0) : UQ_4_12(1.0);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk]);
    }

    if (ctx->abilities[ctx->battlerAtk] == ABILITY_GIGA_DRILL_BREAK && ctx->moveType == TYPE_NORMAL && defType == TYPE_GHOST)
    {
        mod = UQ_4_12(2.0);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ABILITY_GIGA_DRILL_BREAK);
    }

    if (mod == UQ_4_12(0.0) && ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_RING_TARGET)
    {
        mod = UQ_4_12(1.0);
        if (ctx->updateFlags)
            RecordItemEffectBattle(ctx->battlerDef, HOLD_EFFECT_RING_TARGET);
    }
    else if ((ctx->moveType == TYPE_FIGHTING || ctx->moveType == TYPE_NORMAL) && defType == TYPE_GHOST && gBattleMons[ctx->battlerDef].volatiles.foresight && mod == UQ_4_12(0.0))
    {
        mod = UQ_4_12(1.0);
    }
    else if ((ctx->moveType == TYPE_FIGHTING || ctx->moveType == TYPE_NORMAL) && defType == TYPE_GHOST
        && (HasScrappyAbility(ctx->abilities[ctx->battlerAtk]) || HasMindsEyeAbility(ctx->abilities[ctx->battlerAtk]))
        && mod == UQ_4_12(0.0))
    {
        mod = UQ_4_12(1.0);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk]);
    }

    if (ctx->moveType == TYPE_PSYCHIC && defType == TYPE_DARK && mod == UQ_4_12(0.0))
    {
        if (gBattleMons[ctx->battlerDef].volatiles.miracleEye)
            mod = UQ_4_12(1.0);
        else if (ctx->abilities[ctx->battlerAtk] == ABILITY_UNKNOWN_ORIGIN)
        {
            mod = UQ_4_12(1.0);
            if (ctx->updateFlags)
                RecordAbilityBattle(ctx->battlerAtk, ABILITY_UNKNOWN_ORIGIN);
        }
    }
    if (GetMoveEffect(ctx->move) == EFFECT_SUPER_EFFECTIVE_ON_ARG && defType == GetMoveArgType(ctx->move) && !ctx->isAnticipation)
        mod = UQ_4_12(2.0);
    if (ctx->moveType == TYPE_GROUND && defType == TYPE_FLYING
     && (ctx->abilities[ctx->battlerAtk] == ABILITY_SONIC_SANDRIDER || IsBattlerGrounded(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]))
     && mod == UQ_4_12(0.0))
        mod = UQ_4_12(1.0);
    if (ctx->moveType == TYPE_STELLAR && GetActiveGimmick(ctx->battlerDef) == GIMMICK_TERA)
        mod = UQ_4_12(2.0);

    // B_WEATHER_STRONG_WINDS weakens Super Effective moves against Flying-type Pokémon
    if (ctx->weather & B_WEATHER_STRONG_WINDS && !ctx->isAnticipation)
    {
        if (defType == TYPE_FLYING && mod >= UQ_4_12(2.0))
            mod = UQ_4_12(1.0);
    }

    bool32 deferTeraShell = (ctx->abilities[ctx->battlerAtk] == ABILITY_OMNIPOTENCE
        || (ctx->abilities[ctx->battlerAtk] == ABILITY_GAZE_BEYOND && ctx->move == MOVE_FUTURE_SIGHT) || ctx->scorchingBlast) && !ctx->isSelfInflicted;
    if ((mod > UQ_4_12(0.0) || deferTeraShell) && ShouldTeraShellDistortTypeMatchups(ctx))
    {
        if (deferTeraShell)
            ctx->deferredTeraShellFactors++;
        else
            mod = UQ_4_12(0.5);
        if (ctx->updateFlags)
        {
            gSpecialStatuses[ctx->battlerDef].teraShellAbilityDone = TRUE;
            RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);
        }
    }

    *modifier = uq4_12_multiply(*modifier, mod);
}

static inline void TryNoticeIllusionInTypeEffectiveness(struct DamageContext *ctx, uq4_12_t resultingModifier, enum Species illusionSpecies)
{
    // Check if the type effectiveness would've been different if the Pokémon really had the types as the disguise.
    uq4_12_t presumedModifier = UQ_4_12(1.0);

    struct DamageContext illusionContext = *ctx;

    illusionContext.abilities[illusionContext.battlerDef] = ABILITY_ILLUSION;
    illusionContext.typeEffectivenessModifier = presumedModifier;

    MulByTypeEffectiveness(&illusionContext, &presumedModifier, GetSpeciesType(illusionSpecies, 0));
    if (GetSpeciesType(illusionSpecies, 1) != GetSpeciesType(illusionSpecies, 0))
        MulByTypeEffectiveness(&illusionContext, &presumedModifier, GetSpeciesType(illusionSpecies, 1));

    if (presumedModifier != resultingModifier)
        RecordAbilityBattle(illusionContext.battlerDef, ABILITY_ILLUSION);
}

void UpdateMoveResultFlags(uq4_12_t modifier, u32 *resultFlags)
{
    if (modifier == UQ_4_12(0.0))
    {
        *resultFlags |= MOVE_RESULT_DOESNT_AFFECT_FOE;
        *resultFlags &= ~(MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_EXTREMELY_EFFECTIVE | MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE);
        gBattleStruct->blunderPolicy = FALSE; // Don't activate if missed
    }
    else if (modifier == UQ_4_12(1.0))
    {
        *resultFlags &= ~(MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE | MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_EXTREMELY_EFFECTIVE | MOVE_RESULT_DOESNT_AFFECT_FOE);
    }
    else if (modifier > UQ_4_12(2.0))
    {
        *resultFlags |= MOVE_RESULT_EXTREMELY_EFFECTIVE;
        *resultFlags &= ~(MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE | MOVE_RESULT_DOESNT_AFFECT_FOE);
    }
    else if (modifier > UQ_4_12(1.0))
    {
        *resultFlags |= MOVE_RESULT_SUPER_EFFECTIVE;
        *resultFlags &= ~(MOVE_RESULT_EXTREMELY_EFFECTIVE | MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE | MOVE_RESULT_DOESNT_AFFECT_FOE);
    }
    else if (modifier < UQ_4_12(0.5))
    {
        *resultFlags |= MOVE_RESULT_MOSTLY_INEFFECTIVE;
        *resultFlags &= ~(MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_EXTREMELY_EFFECTIVE | MOVE_RESULT_NOT_VERY_EFFECTIVE | MOVE_RESULT_DOESNT_AFFECT_FOE);
    }
    else
    {
        *resultFlags |= MOVE_RESULT_NOT_VERY_EFFECTIVE;
        *resultFlags &= ~(MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_EXTREMELY_EFFECTIVE | MOVE_RESULT_MOSTLY_INEFFECTIVE | MOVE_RESULT_DOESNT_AFFECT_FOE);
    }
}

static inline uq4_12_t CalcTypeEffectivenessMultiplierInternal(struct DamageContext *ctx, uq4_12_t modifier)
{
    enum Species illusionSpecies;
    enum Type types[3];
    GetBattlerTypes(ctx->battlerDef, FALSE, types);

    MulByTypeEffectiveness(ctx, &modifier, types[0]);
    if (types[1] != types[0])
        MulByTypeEffectiveness(ctx, &modifier, types[1]);
    if (types[2] != TYPE_MYSTERY && types[2] != types[1] && types[2] != types[0])
        MulByTypeEffectiveness(ctx, &modifier, types[2]);
    if (ctx->moveType == TYPE_FIRE && gBattleMons[ctx->battlerDef].volatiles.tarShot)
        modifier = uq4_12_multiply(modifier, UQ_4_12(2.0));

    if (ctx->updateFlags && (illusionSpecies = GetIllusionMonSpecies(ctx->battlerDef)))
        TryNoticeIllusionInTypeEffectiveness(ctx, modifier, illusionSpecies);

    bool32 isPresentHealing = GetMoveEffect(ctx->move) == EFFECT_PRESENT && gBattleStruct->presentBasePower == 0;
    bool32 ignoreTypeCalc = isPresentHealing || IsBattleMoveStatus(ctx->move);
    if (ignoreTypeCalc && ctx->move != MOVE_THUNDER_WAVE)
    {
        modifier = UQ_4_12(1.0);
        if (B_GLARE_GHOST < GEN_4 && ctx->move == MOVE_GLARE && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_GHOST))
            modifier = UQ_4_12(0.0);
    }
    else if (ctx->moveType == TYPE_GROUND
        && ctx->abilities[ctx->battlerAtk] != ABILITY_SONIC_SANDRIDER
        && !IsBattlerGroundedInverseCheck(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef], INVERSE_BATTLE, ctx->isAnticipation)
        && !(MoveIgnoresTypeIfFlyingAndUngrounded(ctx->move))
        && !(ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_RING_TARGET && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_FLYING) && !IsBattlerUngroundedByAbilityItemOrEffect(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef])))
    {
        modifier = UQ_4_12(0.0);
        if (ctx->updateFlags && HasLevitateAbility(ctx->abilities[ctx->battlerDef]))
        {
            gBattleStruct->moveResultFlags[ctx->battlerDef] |= (MOVE_RESULT_MISSED | MOVE_RESULT_DOESNT_AFFECT_FOE);
            gLastUsedAbility = ctx->abilities[ctx->battlerDef];
            ctx->abilityBlocked = TRUE;
            RecordAbilityBattle(ctx->battlerDef, ctx->abilities[ctx->battlerDef]);
        }
        else if (ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_AIR_BALLOON)
        {
            ctx->airBalloonBlocked = TRUE;
        }
    }
    else if (MoveHasNoEffectOnSameType(ctx->move) && IS_BATTLER_OF_TYPE(ctx->battlerDef, GetMoveType(ctx->move)))
    {
        modifier = UQ_4_12(0.0);
    }

    // Thousand Arrows ignores type modifiers for flying mons
    if (MoveIgnoresTypeIfFlyingAndUngrounded(ctx->move)
     && !IsBattlerGrounded(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef])
     && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_FLYING))
    {
        modifier = UQ_4_12(1.0);
    }

    // Iron Ball ignores type modifiers for flying-type mons if it is the only source of grounding
    if (GetConfig(B_IRON_BALL) >= GEN_5
        && ctx->moveType == TYPE_GROUND
        && ctx->holdEffects[ctx->battlerDef] == HOLD_EFFECT_IRON_BALL
        && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_FLYING)
        && !IsBattlerGrounded(ctx->battlerDef, ctx->abilities[ctx->battlerDef], HOLD_EFFECT_NONE) // We want to ignore Iron Ball so skip item check
        && !IsTypeChartInverted())
    {
        modifier = UQ_4_12(1.0);
    }

    u32 defensiveTraits = gAbilityCoreTraits[ctx->abilities[ctx->battlerDef]];
    if ((((defensiveTraits & ABILITY_CORE_WONDER_GUARD) && modifier <= UQ_4_12(1.0) && !isPresentHealing)
        || (ctx->abilities[ctx->battlerDef] == ABILITY_TELEPATHY && ctx->battlerDef == GetPartnerBattler(ctx->battlerAtk))
        || ((defensiveTraits & ABILITY_CORE_CONTACT_IMMUNITY)
         && IsMoveMakingContact(ctx->battlerAtk, ctx->battlerDef, ctx->abilities[ctx->battlerAtk], ctx->holdEffects[ctx->battlerAtk], ctx->move)))
        && !ctx->scorchingBlast && !IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
        && GetMovePower(ctx->move) != 0)
    {
        modifier = UQ_4_12(0.0);
        ctx->abilityBlocked = TRUE;
        if (ctx->updateFlags)
        {
            gLastUsedAbility = ctx->abilities[ctx->battlerDef];
            AddBattlerMoveResultFlag(ctx->battlerDef, MOVE_RESULT_MISSED);
            RecordAbilityBattle(ctx->battlerDef, gBattleMons[ctx->battlerDef].ability);
        }
    }

    if (ctx->updateFlags)
        TryInitializeFirstSTABMoveTrainerSlide(ctx->battlerDef, ctx->battlerAtk, ctx->moveType);

    return modifier;
}

static inline bool32 MoveIgnoresType(struct DamageContext *ctx)
{
    if (ctx->moveType == TYPE_MYSTERY)
        return TRUE;

    switch (GetMoveEffect(ctx->move))
    {
    case EFFECT_FIXED_PERCENT_DAMAGE:
    case EFFECT_FIXED_HP_DAMAGE:
    case EFFECT_LEVEL_DAMAGE:
    case EFFECT_PSYWAVE:
    case EFFECT_BIDE:
    case EFFECT_REFLECT_DAMAGE:
        return GetConfig(B_FIXED_DMG_IGNORES_TYPE) < GEN_2;
    default:
        return FALSE;
    }
}

static bool32 StickySprayBlocksType(enum Ability ability, enum Type moveType)
{
    return ability == ABILITY_STICKY_SPRAY && (moveType == TYPE_POISON || moveType == TYPE_BUG);
}

bool32 CanHighlyAdaptiveChangeType(struct DamageContext *ctx)
{
    return ctx->abilities[ctx->battlerDef] == ABILITY_HIGHLY_ADAPTIVE
        && ctx->battlerAtk != ctx->battlerDef && !IsBattleMoveStatus(ctx->move)
        && IsBattlerPresent(ctx->battlerDef) && GetActiveGimmick(ctx->battlerDef) != GIMMICK_TERA
        && !DoesSubstituteBlockMove(ctx->battlerAtk, ctx->battlerDef, ctx->move);
}

NOINLINE u32 GetHighlyAdaptiveTypeMask(struct DamageContext *ctx)
{
    enum Type original[3];
    memcpy(original, gBattleMons[ctx->battlerDef].types, sizeof(original));
    struct DamageContext sample = *ctx;
    sample.aiCalc = TRUE;
    sample.updateFlags = sample.runScript = FALSE;
    sample.choosingAdaptiveType = TRUE;
    u32 resisted = 0, leastEffective = 0;
    uq4_12_t lowest = (uq4_12_t)-1;
    for (enum Type type = TYPE_NORMAL; type < TYPE_STELLAR; type++)
    {
        if (type == TYPE_MYSTERY)
            continue;
        SET_BATTLER_TYPE(ctx->battlerDef, type);
        sample.abilityBlocked = sample.airBalloonBlocked = FALSE;
        uq4_12_t effectiveness = CalcTypeEffectivenessMultiplier(&sample);
        if (effectiveness < UQ_4_12(1.0))
            resisted |= 1u << type;
        if (effectiveness < lowest)
        {
            lowest = effectiveness;
            leastEffective = 1u << type;
        }
        else if (effectiveness == lowest)
            leastEffective |= 1u << type;
    }
    memcpy(gBattleMons[ctx->battlerDef].types, original, sizeof(original));
    return resisted ? resisted : leastEffective;
}

bool32 IsTechnicolorType(enum Type type)
{
    return type > TYPE_NONE && type < TYPE_STELLAR && type != TYPE_MYSTERY;
}

enum Type *GetTechnicolorTypeHistory(enum BattlerId battler)
{
    return gBattleStruct->technicolorTypes[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
}

u32 GetTechnicolorTypePool(enum BattlerId battler, enum Type *types)
{
    const enum Type *history = GetTechnicolorTypeHistory(battler);
    enum Type previous1 = history[0];
    enum Type previous2 = history[1];
    if (!IsTechnicolorType(previous1))
    {
        previous1 = gBattleMons[battler].types[0];
        previous2 = gBattleMons[battler].types[1];
    }
    u32 count = 0;
    for (enum Type type = TYPE_NORMAL; type < TYPE_STELLAR; type++)
        if (IsTechnicolorType(type) && type != previous1 && type != previous2)
            types[count++] = type;
    return count;
}

bool32 TryTechnicolorTypeChange(enum BattlerId battler)
{
    if (!IsBattlerAlive(battler) || GetActiveGimmick(battler) == GIMMICK_TERA)
        return FALSE;
    enum Type choices[NUMBER_OF_MON_TYPES];
    u32 count = GetTechnicolorTypePool(battler, choices);
    u32 first = RandomUniform(RNG_TECHNICOLOR_PRIMARY, 0, count - 1);
    enum Type type1 = choices[first];
    choices[first] = choices[--count];
    enum Type type2 = choices[RandomUniform(RNG_TECHNICOLOR_SECONDARY, 0, count - 1)];
    gBattleMons[battler].types[0] = type1;
    gBattleMons[battler].types[1] = type2;
    enum Type *history = GetTechnicolorTypeHistory(battler);
    history[0] = type1;
    history[1] = type2;
    gEffectBattler = gBattlerAbility = gBattleScripting.battler = battler;
    PREPARE_TYPE_BUFFER(gBattleTextBuff1, type1);
    PREPARE_TYPE_BUFFER(gBattleTextBuff2, type2);
    return TRUE;
}

bool32 IsTechnicolorMove(enum BattlerId battler, enum Move move, enum Ability ability, enum HoldEffect holdEffect)
{
    if (ability != ABILITY_TECHNICOLOR || GetMoveType(move) != TYPE_NORMAL || IsBattleMoveStatus(move)
     || (gFieldStatuses & STATUS_FIELD_ION_DELUGE) || gBattleMons[battler].volatiles.electrified)
        return FALSE;
    // Weather Ball, Natural Gift and similar moves retain an already resolved
    // non-Normal type. Struggle's typeless damage is also left alone.
    enum Type type = GetDynamicMoveType(GetBattlerMon(battler), move, battler, ability, holdEffect, MON_IN_BATTLE);
    return type == TYPE_NONE || type == TYPE_NORMAL;
}

bool32 IsMovePsysyncAffected(enum BattlerId battler, enum Move move, enum Type type)
{
    return type == TYPE_PSYCHIC && !IsBattleMoveStatus(move) && !IsMultiHitMove(move)
        && GetBattlerMoveStrikeCount(battler, move) < 2
        && GetMoveEffect(move) != EFFECT_BEAT_UP && GetMoveEffect(move) != EFFECT_HAUNTING_SHRIEKS;
}

enum Type GetHiddenPowerMoveType(struct DamageContext *ctx, bool32 randomTie)
{
    if (gBattleMons[ctx->battlerAtk].volatiles.electrified)
        return TYPE_ELECTRIC;
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_NORMALIZE)
        return gFieldStatuses & STATUS_FIELD_ION_DELUGE ? TYPE_ELECTRIC : TYPE_NORMAL;
    enum Type candidates[NUMBER_OF_MON_TYPES];
    u32 count = 0;
    uq4_12_t best = 0;
    for (enum Type type = TYPE_NORMAL; type < TYPE_STELLAR; type++)
    {
        if (!IsTechnicolorType(type) || (type == TYPE_NORMAL && (gFieldStatuses & STATUS_FIELD_ION_DELUGE)))
            continue;
        struct DamageContext choice = *ctx;
        choice.choosingHiddenPower = TRUE;
        choice.moveType = type;
        choice.updateFlags = choice.runScript = FALSE;
        choice.abilityBlocked = choice.airBalloonBlocked = FALSE;
        uq4_12_t effect = CalcTypeEffectivenessMultiplier(&choice);
        s32 passiveHP = gBattleStruct->passiveHpUpdate[choice.battlerDef];
        u8 chooser = gBattleCommunication[MULTISTRING_CHOOSER];
        if (effect && CanAbilityAbsorbMove(&choice))
            effect = 0;
        gBattleStruct->passiveHpUpdate[choice.battlerDef] = passiveHP;
        gBattleCommunication[MULTISTRING_CHOOSER] = chooser;
        if (!count || effect > best)
        {
            best = effect;
            count = 0;
        }
        if (effect == best)
            candidates[count++] = type;
    }
    enum Type type = candidates[randomTie && count > 1 ? RandomUniform(RNG_HIDDEN_POWER_TYPE, 0, count - 1) : 0];
    if (type == TYPE_NORMAL && (gFieldStatuses & STATUS_FIELD_ION_DELUGE))
        type = TYPE_ELECTRIC;
    return type;
}

void ResolveHiddenPowerType(struct DamageContext *ctx)
{
    if (ctx->move != MOVE_HIDDEN_POWER || ctx->choosingHiddenPower || ctx->choosingAdaptiveType || ctx->isSelfInflicted)
        return;
    enum Type type = gBattleStruct->hiddenPowerMoveTypes[ctx->battlerDef];
    if (ctx->aiCalc || gAiLogicData->aiCalcInProgress || !(gBattleStruct->hiddenPowerValidTargets & (1u << ctx->battlerDef))
     || gBattleStruct->hiddenPowerAttacker != ctx->battlerAtk || type == TYPE_NONE)
        type = GetHiddenPowerMoveType(ctx, FALSE);
    ctx->moveType = type;
    if (ctx->updateFlags && !ctx->aiCalc)
        gBattleStruct->dynamicMoveType = type;
}

void SetHiddenPowerType(enum BattlerId attacker, enum BattlerId target, bool32 randomTie)
{
    struct DamageContext ctx = {0};
    ctx.battlerAtk = attacker;
    ctx.battlerDef = target;
    ctx.move = ctx.chosenMove = MOVE_HIDDEN_POWER;
    ctx.aiCalc = gAiLogicData->aiCalcInProgress;
    ctx.weather = ctx.aiCalc ? AI_GetWeather() : GetWeather();
    ctx.terrain = gFieldTimers.terrain;
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        ctx.abilities[battler] = ctx.aiCalc ? gAiLogicData->abilities[battler] : GetBattlerAbility(battler);
        ctx.holdEffects[battler] = ctx.aiCalc ? gAiLogicData->holdEffects[battler] : GetBattlerHoldEffect(battler);
    }
    enum Type type = gBattleStruct->hiddenPowerMoveTypes[target];
    if (randomTie || ctx.aiCalc || !(gBattleStruct->hiddenPowerValidTargets & (1u << target))
     || gBattleStruct->hiddenPowerAttacker != attacker || type == TYPE_NONE)
        type = GetHiddenPowerMoveType(&ctx, randomTie && !ctx.aiCalc);
    gBattleStruct->dynamicMoveType = type;
    if (randomTie && !ctx.aiCalc)
    {
        gBattleStruct->hiddenPowerMoveTypes[target] = type;
        gBattleStruct->hiddenPowerValidTargets |= 1u << target;
        gBattleStruct->hiddenPowerAttacker = attacker;
    }
}

enum Type GetTechnicolorMoveType(struct DamageContext *ctx)
{
    enum Type best = TYPE_NORMAL;
    uq4_12_t bestEffect = 0;
    bool32 bestStab = FALSE, found = FALSE;
    for (enum Type type = TYPE_NORMAL; type < TYPE_STELLAR; type++)
    {
        if (!IsTechnicolorType(type))
            continue;
        struct DamageContext choice = *ctx;
        choice.moveType = type;
        choice.updateFlags = FALSE;
        choice.runScript = FALSE;
        choice.abilityBlocked = choice.airBalloonBlocked = FALSE;
        // Technicolor has no other chart modifier. Removing it here prevents
        // this candidate's chart query from re-entering type selection.
        choice.abilities[choice.battlerAtk] = ABILITY_NONE;
        uq4_12_t effect = CalcTypeEffectivenessMultiplier(&choice);
        // Existing absorption queries prepare healing/message data even when
        // no script runs. A rejected candidate must not change either buffer.
        s32 passiveHP = gBattleStruct->passiveHpUpdate[choice.battlerDef];
        u8 chooser = gBattleCommunication[MULTISTRING_CHOOSER];
        if (effect && CanAbilityAbsorbMove(&choice))
            effect = 0;
        gBattleStruct->passiveHpUpdate[choice.battlerDef] = passiveHP;
        gBattleCommunication[MULTISTRING_CHOOSER] = chooser;
        bool32 stab = IS_BATTLER_OF_TYPE(ctx->battlerAtk, type);
        if (!found || effect > bestEffect || (effect == bestEffect && stab && !bestStab))
        {
            found = TRUE;
            best = type;
            bestEffect = effect;
            bestStab = stab;
        }
    }
    return best;
}

void SetTechnicolorTargetType(enum BattlerId target)
{
    enum Type type = gBattleStruct->technicolorMoveTypes[target];
    if (type == TYPE_NONE)
        return;
    gBattleStruct->dynamicMoveType = type;
    if (IsDistortionActive())
        gBattleStruct->resolvedMoveCategory = gTypesInfo[type].damageCategory;
}

void ResolveTechnicolorMoveType(struct DamageContext *ctx)
{
    if (ctx->abilities[ctx->battlerAtk] != ABILITY_TECHNICOLOR || ctx->isSelfInflicted || ctx->choosingAdaptiveType
     || !IsTechnicolorMove(ctx->battlerAtk, ctx->move, ABILITY_TECHNICOLOR, ctx->holdEffects[ctx->battlerAtk]))
        return;
    ctx->moveType = GetTechnicolorMoveType(ctx);
    if (ctx->updateFlags && !ctx->aiCalc)
    {
        gBattleStruct->technicolorMoveTypes[ctx->battlerDef] = ctx->moveType;
        gBattleStruct->dynamicMoveType = ctx->moveType;
    }
}

uq4_12_t CalcTypeEffectivenessMultiplier(struct DamageContext *ctx)
{
    if (ctx->move == MOVE_HIDDEN_POWER)
        ResolveHiddenPowerType(ctx);
    if (ctx->abilities[ctx->battlerAtk] == ABILITY_TECHNICOLOR)
        ResolveTechnicolorMoveType(ctx);
    uq4_12_t modifier = UQ_4_12(1.0);
    ctx->deferredTeraShellFactors = 0;
    ctx->scorchingBlast = IsScorchingBlastFireMove(ctx->abilities[ctx->battlerAtk], ctx->moveType);

    if (!MoveIgnoresType(ctx))
    {
        modifier = CalcTypeEffectivenessMultiplierInternal(ctx, modifier);
        if (GetMoveEffect(ctx->move) == EFFECT_TWO_TYPED_MOVE && !ctx->isAnticipation)
        {
            enum Type primaryType = ctx->moveType;

            ctx->moveType = GetMoveArgType(ctx->move);
            modifier = CalcTypeEffectivenessMultiplierInternal(ctx, modifier);
            ctx->moveType = primaryType;
        }
    }

    // Field moves such as Toxic Spikes and Sticky Web do not target the holder.
    if (!ctx->isSelfInflicted
     && GetMoveTarget(ctx->move) != TARGET_OPPONENTS_FIELD
     && GetMoveTarget(ctx->move) != TARGET_USER
     && StickySprayBlocksType(ctx->abilities[ctx->battlerDef], ctx->moveType))
    {
        modifier = UQ_4_12(0.0);
        ctx->abilityBlocked = TRUE;
        if (ctx->updateFlags)
        {
            gLastUsedAbility = ABILITY_STICKY_SPRAY;
            RecordAbilityBattle(ctx->battlerDef, ABILITY_STICKY_SPRAY);
        }
    }

    if (ctx->abilities[ctx->battlerAtk] == ABILITY_LAP_OF_LUXURY && ctx->moveType == TYPE_NORMAL
     && !ctx->isSelfInflicted && !IsBattleMoveStatus(ctx->move) && !ctx->abilityBlocked && !ctx->airBalloonBlocked)
        modifier = UQ_4_12(2.0);

    // Clamp the combined chart result, not individual types (including Flying Press).
    // Non-chart immunities and move-specific failures must remain intact.
    if ((ctx->abilities[ctx->battlerAtk] == ABILITY_OMNIPOTENCE
      || (ctx->abilities[ctx->battlerAtk] == ABILITY_GAZE_BEYOND && ctx->move == MOVE_FUTURE_SIGHT)
      || (ctx->abilities[ctx->battlerAtk] == ABILITY_BLADED_WINGS && ctx->isCrit && modifier > UQ_4_12(0.0))
      || (HasCanopyAllyType(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk], TYPE_DARK) && modifier > UQ_4_12(0.0)))
     && !ctx->isSelfInflicted
     && !IsBattleMoveStatus(ctx->move)
     && modifier < UQ_4_12(1.0)
     && !ctx->abilityBlocked
     && !ctx->airBalloonBlocked
     && !(ctx->moveType == TYPE_GROUND
       && !MoveIgnoresTypeIfFlyingAndUngrounded(ctx->move)
       && !IsBattlerGroundedInverseCheck(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef], INVERSE_BATTLE, ctx->isAnticipation)
       && IsBattlerUngroundedByAbilityItemOrEffect(ctx->battlerDef, ctx->abilities[ctx->battlerDef], ctx->holdEffects[ctx->battlerDef]))
     && !(MoveHasNoEffectOnSameType(ctx->move) && IS_BATTLER_OF_TYPE(ctx->battlerDef, GetMoveType(ctx->move))))
    {
        modifier = UQ_4_12(1.0);
        if (ctx->updateFlags)
            if (!gSpecialStatuses[ctx->battlerAtk].attackerInParty)
                RecordAbilityBattle(ctx->battlerAtk, ctx->abilities[ctx->battlerAtk]);
    }

    if (modifier == UQ_4_12(0.0) && IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
     && IS_BATTLER_OF_TYPE(ctx->battlerDef, TYPE_GROUND) && !ctx->abilityBlocked)
        modifier = UQ_4_12(1.0);

    if (ctx->scorchingBlast && modifier > UQ_4_12(0.0) && modifier < UQ_4_12(1.0) && !IsBattleMoveStatus(ctx->move))
        modifier = UQ_4_12(1.0);

    // Restore the separate defensive modifier after applying the type-chart floor.
    for (u32 i = 0; i < ctx->deferredTeraShellFactors; i++)
        modifier = uq4_12_multiply(modifier, UQ_4_12(0.5));

    if (ctx->abilities[ctx->battlerDef] == ABILITY_UNBROKEN_STONE
     && !ctx->isSelfInflicted && !IsBattleMoveStatus(ctx->move) && modifier > UQ_4_12(1.0))
    {
        modifier = UQ_4_12(1.0);
        if (ctx->updateFlags)
            RecordAbilityBattle(ctx->battlerDef, ABILITY_UNBROKEN_STONE);
    }

    if (ctx->abilities[ctx->battlerDef] == ABILITY_ROCKY_CARAPACE && !ctx->scorchingBlast
     && !IsHighVoltageElectricMove(ctx->abilities[ctx->battlerAtk], ctx->moveType)
     && !ctx->isSelfInflicted && !IsBattleMoveStatus(ctx->move) && modifier > UQ_4_12(2.0))
    {
        modifier = UQ_4_12(0.0);
        ctx->abilityBlocked = TRUE;
        if (ctx->updateFlags)
        {
            gLastUsedAbility = ABILITY_ROCKY_CARAPACE;
            RecordAbilityBattle(ctx->battlerDef, gLastUsedAbility);
        }
    }

    if (ctx->abilities[ctx->battlerDef] == ABILITY_FULLY_CHARGED && ctx->moveType == TYPE_ELECTRIC
     && !ctx->isSelfInflicted && !IsBattleMoveStatus(ctx->move))
        modifier = UQ_4_12(1.0);

    if (ctx->updateFlags)
        UpdateMoveResultFlags(modifier, &gBattleStruct->moveResultFlags[ctx->battlerDef]);
    return modifier;
}

uq4_12_t CalcPartyMonTypeEffectivenessMultiplier(enum Move move, enum Species speciesDef, enum Ability abilityDef)
{
    uq4_12_t modifier = UQ_4_12(1.0);
    enum Type moveType = GetBattleMoveType(move);

    if (move != MOVE_STRUGGLE && moveType != TYPE_MYSTERY)
    {
        struct DamageContext ctx = {0};
        ctx.move = ctx.chosenMove = move;
        ctx.moveType = moveType;
        ctx.updateFlags = FALSE;
        ctx.abilities[B_BATTLER_0] = abilityDef;

        MulByTypeEffectiveness(&ctx, &modifier, GetSpeciesType(speciesDef, 0));
        if (GetSpeciesType(speciesDef, 1) != GetSpeciesType(speciesDef, 0))
            MulByTypeEffectiveness(&ctx, &modifier, GetSpeciesType(speciesDef, 1));

        if (ctx.moveType == TYPE_GROUND
         && HasLevitateAbility(abilityDef)
         && !(gFieldStatuses & STATUS_FIELD_GRAVITY))
            modifier = UQ_4_12(0.0);
        if (StickySprayBlocksType(abilityDef, moveType))
            modifier = UQ_4_12(0.0);
        if (abilityDef == ABILITY_FULLY_CHARGED && moveType == TYPE_ELECTRIC && !IsBattleMoveStatus(move))
            modifier = UQ_4_12(1.0);
        if (HasWonderGuardAbility(abilityDef) && modifier <= UQ_4_12(1.0) && GetMovePower(move) != 0)
            modifier = UQ_4_12(0.0);
        if (abilityDef == ABILITY_UNBROKEN_STONE && !IsBattleMoveStatus(move) && modifier > UQ_4_12(1.0))
            modifier = UQ_4_12(1.0);
        if (abilityDef == ABILITY_ROCKY_CARAPACE && !IsBattleMoveStatus(move))
        {
            if (GetMoveEffect(move) == EFFECT_TWO_TYPED_MOVE)
            {
                ctx.moveType = GetMoveArgType(move);
                MulByTypeEffectiveness(&ctx, &modifier, GetSpeciesType(speciesDef, 0));
                if (GetSpeciesType(speciesDef, 1) != GetSpeciesType(speciesDef, 0))
                    MulByTypeEffectiveness(&ctx, &modifier, GetSpeciesType(speciesDef, 1));
            }
            if (modifier > UQ_4_12(2.0))
                modifier = UQ_4_12(0.0);
        }
    }

    return modifier;
}

static uq4_12_t GetInverseTypeMultiplier(uq4_12_t multiplier)
{
    switch (multiplier)
    {
    case UQ_4_12(0.0):
    case UQ_4_12(0.5):
        return UQ_4_12(2.0);
    case UQ_4_12(2.0):
        return UQ_4_12(0.5);
    case UQ_4_12(1.0):
    default:
        return UQ_4_12(1.0);
    }
}

bool32 IsTypeChartInverted(void)
{
    bool32 inverseFlag = B_FLAG_INVERSE_BATTLE != 0 && FlagGet(B_FLAG_INVERSE_BATTLE);
    bool32 inversionMove = (gFieldStatuses & STATUS_FIELD_INVERSION) != 0;

    return inverseFlag != inversionMove;
}

uq4_12_t GetOverworldTypeEffectiveness(struct Pokemon *mon, enum Type moveType)
{
    uq4_12_t modifier = UQ_4_12(1.0);

    if (moveType == TYPE_MYSTERY)
        return modifier;

    struct DamageContext ctx = {0};
    ctx.abilities[B_BATTLER_0] = GetMonAbility(mon);
    ctx.move = ctx.chosenMove = MOVE_POUND;
    ctx.moveType = moveType;
    ctx.updateFlags = FALSE;

    enum Species speciesDef = GetMonData(mon, MON_DATA_SPECIES);
    enum Type type1 = GetSpeciesType(speciesDef, 0);
    enum Type type2 = GetSpeciesType(speciesDef, 1);

    MulByTypeEffectiveness(&ctx, &modifier, type1);
    if (type2 != type1)
        MulByTypeEffectiveness(&ctx, &modifier, type2);

    if ((modifier <= UQ_4_12(1.0) && HasWonderGuardAbility(ctx.abilities[B_BATTLER_0]))
     || CanAbilityAbsorbMove(&ctx)
     || StickySprayBlocksType(ctx.abilities[B_BATTLER_0], moveType))
        modifier = UQ_4_12(0.0);

    return modifier;
}

uq4_12_t GetTypeModifier(enum Type atkType, enum Type defType)
{
    if (IsTypeChartInverted())
        return GetInverseTypeMultiplier(gTypeEffectivenessTable[atkType][defType]);
    return gTypeEffectivenessTable[atkType][defType];
}

s32 GetStealthHazardDamageByTypesAndHP(enum TypeSideHazard hazardType, enum Type type1, enum Type type2, u32 maxHp)
{
    s32 dmg = 0;
    uq4_12_t modifier = UQ_4_12(1.0);

    modifier = uq4_12_multiply(modifier, GetTypeModifier((u8)hazardType, type1));
    if (type2 != type1)
        modifier = uq4_12_multiply(modifier, GetTypeModifier((u8)hazardType, type2));

    switch (modifier)
    {
    case UQ_4_12(0.0):
        dmg = 0;
        break;
    case UQ_4_12(0.25):
        dmg = maxHp / 32;
        if (dmg == 0)
            dmg = 1;
        break;
    case UQ_4_12(0.5):
        dmg = maxHp / 16;
        if (dmg == 0)
            dmg = 1;
        break;
    case UQ_4_12(1.0):
        dmg = maxHp / 8;
        if (dmg == 0)
            dmg = 1;
        break;
    case UQ_4_12(2.0):
        dmg = maxHp / 4;
        if (dmg == 0)
            dmg = 1;
        break;
    case UQ_4_12(4.0):
        dmg = maxHp / 2;
        if (dmg == 0)
            dmg = 1;
        break;
    }

    return dmg;
}

// Only the Poison type chart modifies this retaliation, like Stealth Rock.
u32 GetSerpentsRetortDamage(enum BattlerId battler)
{
    enum Type types[3];
    uq4_12_t modifier = UQ_4_12(1.0);
    GetBattlerTypes(battler, FALSE, types);
    for (u32 i = 0; i < ARRAY_COUNT(types); i++)
    {
        // Include extra Grass/Ghost types without counting duplicated types twice.
        if (types[i] == TYPE_NONE || types[i] == TYPE_MYSTERY
         || (i > 0 && types[i] == types[0]) || (i > 1 && types[i] == types[1]))
            continue;
        modifier = uq4_12_multiply(modifier, GetTypeModifier(TYPE_POISON, types[i]));
    }
    if (modifier == UQ_4_12(0.0))
        return 0;
    return max(1, GetBattlerMaxHP(battler) * modifier / (8 * UQ_4_12(1.0)));
}

u32 GetSnotRocksDamage(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum Hazards hazard)
{
    if (HasMagicGuardAbility(ability) || ability == ABILITY_RAPID_RUNNER || holdEffect == HOLD_EFFECT_HEAVY_DUTY_BOOTS)
        return 0;
    if (hazard == HAZARDS_SPIKES)
        return IsBattlerGrounded(battler, ability, holdEffect) ? max(1, GetBattlerMaxHP(battler) / 8) : 0;
    if (ability == ABILITY_BOULDER_BREAKER || ability == ABILITY_GEM_GREMLIN
     || GetGemGremlinOnSide(GetBattlerSide(battler)) < gBattlersCount)
        return 0;
    enum Type types[3];
    GetBattlerTypes(battler, FALSE, types);
    return GetStealthHazardDamageByTypesAndHP(TYPE_SIDE_HAZARD_POINTED_STONES, types[0], types[1], GetBattlerMaxHP(battler));
}

enum BattlerId GetGemGremlinOnSide(enum BattleSide side)
{
    for (u32 order = 0; order < gBattlersCount; order++)
    {
        enum BattlerId battler = gBattlersBySpeed[order];
        enum Ability ability = gAiLogicData->aiCalcInProgress ? gAiLogicData->abilities[battler] : gBattleMons[battler].ability;
        if (ability == ABILITY_GEM_GREMLIN && GetBattlerSide(battler) == side && IsBattlerPresent(battler)
         && !gBattleStruct->battlerState[battler].commandingDondozo
         && (gAiLogicData->aiCalcInProgress || GetBattlerAbility(battler) == ABILITY_GEM_GREMLIN))
            return battler;
    }
    return MAX_BATTLERS_COUNT;
}

bool32 TryGemGremlin(enum BattlerId battler)
{
    enum BattleSide side = GetBattlerSide(battler);
    if (!IsBattlerPresent(battler) || gBattleStruct->battlerState[battler].commandingDondozo
     || !IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
        return FALSE;
    RemoveHazardFromField(side, HAZARDS_STEALTH_ROCK);
    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
        SetStatChange(battler, stat, 1);
    gEffectBattler = gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_GEM_GREMLIN;
    RecordAbilityBattle(battler, ABILITY_GEM_GREMLIN);
    BattleScriptCall(BattleScript_AbilityStatChange);
    return TRUE;
}

bool32 TryGemGremlinField(void)
{
    for (enum BattleSide side = B_SIDE_PLAYER; side < NUM_BATTLE_SIDES; side++)
    {
        if (!IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
            continue;
        enum BattlerId battler = GetGemGremlinOnSide(side);
        if (battler < gBattlersCount && TryGemGremlin(battler))
            return TRUE;
    }
    return FALSE;
}

s32 GetStealthHazardDamage(enum TypeSideHazard hazardType, enum BattlerId battler)
{
    if (hazardType == TYPE_SIDE_HAZARD_POINTED_STONES
     && (GetBattlerAbility(battler) == ABILITY_BOULDER_BREAKER || GetBattlerAbility(battler) == ABILITY_GEM_GREMLIN))
        return 0;
    enum Type types[3];
    GetBattlerTypes(battler, FALSE, types);
    u32 maxHp = gBattleMons[battler].maxHP;

    return GetStealthHazardDamageByTypesAndHP(hazardType, types[0], types[1], maxHp);
}

bool32 IsPartnerMonFromSameTrainer(enum BattlerId battler)
{
    if (!IsOnPlayerSide(battler))
        return !HasAnyBattleFlags(BATTLE_TYPE_TWO_OPPONENTS);
    else
        return !HasAnyBattleFlags(BATTLE_TYPE_MULTI);
}

bool32 DoesSpeciesUseHoldItemToChangeForm(enum Species species, enum Item heldItemId)
{
    u32 i;
    const struct FormChange *formChanges = GetSpeciesFormChanges(species);

    if (heldItemId == ITEM_NONE)
        return FALSE;

    for (i = 0; formChanges != NULL && formChanges[i].method != FORM_CHANGE_TERMINATOR; i++)
    {
        enum FormChanges method = formChanges[i].method;
        switch (method)
        {
        case FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM:
        case FORM_CHANGE_BATTLE_PRIMAL_REVERSION:
        case FORM_CHANGE_ITEM_HOLD:
        case FORM_CHANGE_BEGIN_BATTLE:
            if (formChanges[i].param1 == heldItemId)
                return TRUE;
            break;
        default:
            break;
        }
    }
    return FALSE;
}

bool32 CanMegaEvolve(enum BattlerId battler)
{
    if (!TESTING && !B_MEGA)
        return FALSE;

    enum BattlerPosition position = GetBattlerPosition(battler);

    // Check if Player has a Mega Ring.
    if (!TESTING
        && (position == B_POSITION_PLAYER_LEFT || (!HasAnyBattleFlags(BATTLE_TYPE_MULTI) && position == B_POSITION_PLAYER_RIGHT))
        && !HasPlayerUnlockedGimmick(GIMMICK_MEGA))
        return FALSE;

    // Check if Trainer has already Mega Evolved.
    if (HasTrainerUsedGimmick(battler, GIMMICK_MEGA))
        return FALSE;

    // Check if battler has another gimmick active.
    if (GetActiveGimmick(battler) != GIMMICK_NONE)
        return FALSE;

    // Check if battler is currently held by Sky Drop.
    if (gBattleMons[battler].volatiles.semiInvulnerable == STATE_SKY_DROP_TARGET)
        return FALSE;

    enum Ability ability = GetBattlerAbility(battler);

    // Check if there is an entry in the form change table for regular Mega Evolution and battler is holding Mega Stone.
    if (GetBattleFormChangeTargetSpecies(battler, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM, ability) != gBattleMons[battler].species)
        return TRUE;

    // Check if there is an entry in the form change table for Wish Mega Evolution.
    if (GetBattleFormChangeTargetSpecies(battler, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_MOVE, ability) != gBattleMons[battler].species)
        return TRUE;

    // No checks passed, the mon CAN'T mega evolve.
    return FALSE;
}


void ActivateMegaEvolution(enum BattlerId battler)
{
    enum Ability ability = GetBattlerAbility(battler);
    gLastUsedItem = gBattleMons[battler].item;
    SetActiveGimmick(battler, GIMMICK_MEGA);
    SetGimmickAsActivated(battler, GIMMICK_MEGA);

    if (TryBattleFormChange(battler, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_MOVE, ability))
    {
        BattleScriptPushCursorAndCallback(BattleScript_WishMegaEvolution);
    }
    else
    {
        TryBattleFormChange(battler, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM, ability);
        BattleScriptPushCursorAndCallback(BattleScript_MegaEvolution);
    }
}


bool32 IsBattlerMegaEvolved(enum BattlerId battler)
{
    // While Transform does copy stats and visuals, it shouldn't be counted as true Mega Evolution.
    if (gBattleMons[battler].volatiles.transformed)
        return FALSE;
    return (gSpeciesInfo[gBattleMons[battler].species].isMegaEvolution);
}

bool32 IsBattlerPrimalReverted(enum BattlerId battler)
{
    // While Transform does copy stats and visuals, it shouldn't be counted as true Primal Revesion.
    if (gBattleMons[battler].volatiles.transformed)
        return FALSE;
    return (gSpeciesInfo[gBattleMons[battler].species].isPrimalReversion);
}


bool32 IsBattlerInTeraForm(enum BattlerId battler)
{
    // While Transform does copy stats and visuals, it shouldn't be counted as a true Tera Form.
    if (gBattleMons[battler].volatiles.transformed)
        return FALSE;
    return (gSpeciesInfo[gBattleMons[battler].species].isTeraForm);
}

enum Species GetBattleFormChangeTargetSpecies(enum BattlerId battler, enum FormChanges method, enum Ability ability)
{
    enum Species species = gBattleMons[battler].species;
    if (method == FORM_CHANGE_BATTLE_TURN_END && ability == ABILITY_COSMIC_ENIGMA
     && IsCosmicEnigmaSpecies(species) && gBattleStruct->cosmicEnigmaTarget[battler] != SPECIES_NONE)
        return gBattleStruct->cosmicEnigmaTarget[battler];
    const struct FormChange *formChanges = GetSpeciesFormChanges(species);

    if (formChanges == NULL)
        return species;

    struct FormChangeContext ctx =
    {
        .method = method,
        .currentSpecies = gBattleMons[battler].species,
        .heldItem = gBattleMons[battler].item,
        .ability = ability,
        .status = gBattleMons[battler].status1,
        .hp = gBattleMons[battler].hp,
        .maxHP = gBattleMons[battler].maxHP,
        .teraType = GetBattlerTeraType(battler),
        .level = gBattleMons[battler].level,
    };

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        ctx.moves[i] = gBattleMons[battler].moves[i];

    return GetFormChangeTargetSpecies_Internal(ctx);
}

static bool32 CanBattlerFormChange(enum BattlerId battler, enum FormChanges method)
{
    // Can't change form if transformed.
    if (gBattleMons[battler].volatiles.transformed
        && GetConfig(B_TRANSFORM_FORM_CHANGES) >= GEN_5)
        return FALSE;

    if (IsCosmicEnigmaSpecies(gBattleMons[battler].species))
    {
        if (method == FORM_CHANGE_BATTLE_TURN_END && GetBattlerAbility(battler) == ABILITY_COSMIC_ENIGMA)
            return TRUE;
        if ((method == FORM_CHANGE_BATTLE_SWITCH_OUT || method == FORM_CHANGE_FAINT || method == FORM_CHANGE_END_BATTLE)
         && GetBattlerPartyState(battler)->changedSpecies != SPECIES_NONE)
            return TRUE;
    }

    switch (method)
    {
    case FORM_CHANGE_END_BATTLE:
        if (IsBattlerPrimalReverted(battler))
            return TRUE;
        [[fallthrough]];
    case FORM_CHANGE_FAINT:
        if (IsBattlerMegaEvolved(battler) || IsBattlerInTeraForm(battler))
            return TRUE;
        break;
    case FORM_CHANGE_BATTLE_SWITCH_OUT:
        if (GetActiveGimmick(battler) == GIMMICK_TERA && DoesSpeciesHaveFormChangeMethod(gBattleMons[battler].species, FORM_CHANGE_BATTLE_TURN_END))
            return FALSE;
        break;
    case FORM_CHANGE_BATTLE_TURN_END:
        if (GetActiveGimmick(battler) == GIMMICK_TERA && GetBattlerAbility(battler) != ABILITY_COSMIC_ENIGMA)
            return FALSE;
        break;
    default:
        break;
    }
    return DoesSpeciesHaveFormChangeMethod(gBattleMons[battler].species, method);
}

bool32 TryRevertPartyMonFormChange(enum PartySlot partyIndex)
{
     bool32 changedForm = FALSE;

    // Appeared in battle and didn't faint
    if (gBattleStruct->partyState[B_SIDE_PLAYER][partyIndex].sentOut && GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_HP) != 0)
        changedForm = TryFormChange(&gParties[B_TRAINER_PLAYER][partyIndex], FORM_CHANGE_END_BATTLE_ENVIRONMENT, B_TRAINER_PLAYER);

    if (!changedForm)
        changedForm = TryFormChange(&gParties[B_TRAINER_PLAYER][partyIndex], FORM_CHANGE_END_BATTLE, B_TRAINER_PLAYER);

    // Clear original species field
    gBattleStruct->partyState[B_SIDE_PLAYER][partyIndex].changedSpecies = SPECIES_NONE;

    return changedForm;
}

bool32 TryBattleFormChange(enum BattlerId battler, enum FormChanges method, enum Ability ability)
{
    struct Pokemon *mon = GetBattlerMon(battler);
    enum Ability oldAbility = gBattleMons[battler].ability;

    if (!CanBattlerFormChange(battler, method))
        return FALSE;

    enum Species currentSpecies = GetMonData(mon, MON_DATA_SPECIES);
    enum Species targetSpecies = GetBattleFormChangeTargetSpecies(battler, method, ability);

    struct PartyState *battlePartyState = GetBattlerPartyState(battler);
    if ((currentSpecies == SPECIES_UNOWN_LEXICON || IsCosmicEnigmaSpecies(currentSpecies)) && battlePartyState != NULL
     && battlePartyState->changedSpecies != SPECIES_NONE
     && (method == FORM_CHANGE_BATTLE_SWITCH_OUT || method == FORM_CHANGE_FAINT || method == FORM_CHANGE_END_BATTLE))
        targetSpecies = battlePartyState->changedSpecies;
    // If the battle ends, and there's not a specified species to change back to,
    // use the species at the start of the battle.
    if (targetSpecies == SPECIES_NONE
        && battlePartyState != NULL && battlePartyState->changedSpecies != SPECIES_NONE
        // This is added to prevent FORM_CHANGE_END_BATTLE_ENVIRONMENT from omitting move changes
        // at the end of the battle, as it was being counting as a successful form change.
        && (method == FORM_CHANGE_END_BATTLE || method == FORM_CHANGE_FAINT))
    {
        targetSpecies = battlePartyState->changedSpecies;
    }

    assertf(targetSpecies != SPECIES_NONE, "form change target returned NONE. cur:%d, method:%d", currentSpecies, method)
    {
        return FALSE;
    }

    if (targetSpecies != currentSpecies)
    {
        // Saves the original species on the first form change.
        if (GetBattlerPartyState(battler)->changedSpecies == SPECIES_NONE)
            GetBattlerPartyState(battler)->changedSpecies = gBattleMons[battler].species;

        u32 oldHP = GetMonData(mon, MON_DATA_HP);
        u32 oldMaxHP = GetMonData(mon, MON_DATA_MAX_HP);
        TryToSetBattleFormChangeMoves(mon, method);
        SetMonData(mon, MON_DATA_SPECIES, &targetSpecies);
        gBattleMons[battler].species = targetSpecies;
        if (GetConfig(B_AUTOTOMIZE_FORM_CHANGE) >= GEN_6)
            gBattleMons[battler].volatiles.autotomizeCount = 0;
        RecalcBattlerStats(battler, mon);
        if ((currentSpecies == SPECIES_UNOWN_LEXICON || targetSpecies == SPECIES_UNOWN_LEXICON) && oldMaxHP)
        {
            u16 hp = oldHP ? max(1, oldHP * GetMonData(mon, MON_DATA_MAX_HP) / oldMaxHP) : 0;
            SetMonData(mon, MON_DATA_HP, &hp);
            gBattleMons[battler].hp = hp;
        }
        UpdateTruantToggleForAbilityChange(battler, oldAbility);
        return TRUE;
    }

    return FALSE;
}

bool32 DoBattlersShareType(enum BattlerId battler1, enum BattlerId battler2)
{
    s32 i;
    s32 j;
    enum Type types1[3], types2[3];
    GetBattlerTypes(battler1, FALSE, types1);
    GetBattlerTypes(battler2, FALSE, types2);

    for (i = 0; i < 3; i++)
    {
        if (types1[i] == TYPE_MYSTERY)
            continue;

        for (j = 0; j < 3; j++)
        {
            if (types2[j] == TYPE_MYSTERY)
                continue;
            if (types1[i] == types2[j])
                return TRUE;
        }
    }

    return FALSE;
}

bool32 CanBattlerGetOrLoseItem(enum BattlerId fromBattler, enum BattlerId battler, enum Item itemId)
{
    if (itemId == ITEM_APEX_METEORITE)
        return FALSE;
    enum Species fromSpecies = gBattleMons[fromBattler].species;
    enum Species otherSpecies = gBattleMons[battler].species;

    enum HoldEffect holdEffect = GetItemHoldEffect(itemId); // Raw hold effect

    if (ItemIsMail(itemId))
        return FALSE;
    else if (DoesSpeciesUseHoldItemToChangeForm(fromSpecies, itemId) || (DoesSpeciesUseHoldItemToChangeForm(otherSpecies, itemId) && GetConfig(B_KNOCK_OFF_REMOVAL) < GEN_CHAMPIONS))
        return FALSE;
    else if (holdEffect == HOLD_EFFECT_BOOSTER_ENERGY
         && (gSpeciesInfo[fromSpecies].isParadox || gSpeciesInfo[otherSpecies].isParadox))
        return FALSE;
    else if (holdEffect == HOLD_EFFECT_OGERPON_MASK && GetBaseSpecies(fromSpecies) == SPECIES_OGERPON)
        return FALSE;
    else
        return TRUE;
}

bool32 CanMonkeyBusinessRemoveItem(enum BattlerId source, enum BattlerId target, enum Ability targetAbility, enum Item item)
{
    return IsBattlerAlive(target) && !IsBattlerAlly(source, target) && item != ITEM_NONE
        && targetAbility != ABILITY_STICKY_HOLD && CanBattlerGetOrLoseItem(target, source, item);
}

enum Species GetBattlerVisualSpecies(enum BattlerId battler)
{
    enum Species illusionSpecies = GetIllusionMonSpecies(battler);
    if (illusionSpecies != SPECIES_NONE)
        return illusionSpecies;
    return gBattleMons[battler].species;
}

bool32 TryClearIllusion(enum BattlerId battler, enum Ability ability)
{
    if (gBattleStruct->illusion[battler].state != ILLUSION_ON)
        return FALSE;
    if (ability == ABILITY_ILLUSION && !IsBattlerTurnDamaged(battler, EXCLUDING_SUBSTITUTES))
        return FALSE;

    gBattleScripting.battler = battler;
    BattleScriptCall(BattleScript_IllusionOff);
    return TRUE;
}

struct Pokemon *GetIllusionMonPtr(enum BattlerId battler)
{
    if (gBattleStruct->illusion[battler].state == ILLUSION_NOT_SET)
        SetIllusionMon(GetBattlerMon(battler), battler);
    if (gBattleStruct->illusion[battler].state != ILLUSION_ON)
        return NULL;

    return gBattleStruct->illusion[battler].mon;
}

void ClearIllusionMon(enum BattlerId battler)
{
    memset(&gBattleStruct->illusion[battler], 0, sizeof(gBattleStruct->illusion[battler]));
}

enum Species GetIllusionMonSpecies(enum BattlerId battler)
{
    struct Pokemon *illusionMon = GetIllusionMonPtr(battler);
    if (illusionMon != NULL)
        return GetMonData(illusionMon, MON_DATA_SPECIES);
    return SPECIES_NONE;
}

enum PartySlot GetIllusionMonPartyId(struct Pokemon *party, struct Pokemon *mon, struct Pokemon *partnerMon, enum BattlerId battler)
{
    // Find last alive non-egg Pokémon.
    for (s32 id = PARTY_SIZE - 1; id >= 0; id--)
    {
        if (GetMonData(&party[id], MON_DATA_SPECIES)
            && GetMonData(&party[id], MON_DATA_HP)
            && !GetMonData(&party[id], MON_DATA_IS_EGG))
        {
            enum Species species = GetMonData(&party[id], MON_DATA_SPECIES);
            if (species == SPECIES_TERAPAGOS_STELLAR || (species >= SPECIES_OGERPON_TEAL_TERA && species <= SPECIES_OGERPON_CORNERSTONE_TERA))
                continue;
            if (&party[id] != mon && &party[id] != partnerMon)
                return (enum PartySlot)id;
            else // If this Pokémon or its partner is last in the party, ignore Illusion.
                return PARTY_SLOT_NONE;
        }
    }
    return PARTY_SLOT_NONE;
}

void SetIllusionMon(struct Pokemon *mon, enum BattlerId battler)
{
    struct Pokemon *party, *partnerMon;
    enum PartySlot id;

    gBattleStruct->illusion[battler].state = ILLUSION_OFF;
    if (GetMonAbility(mon) != ABILITY_ILLUSION)
        return;

    party = GetBattlerParty(battler);

    if (IsBattlerAlive(GetPartnerBattler(battler)))
        partnerMon = GetBattlerMon(GetPartnerBattler(battler));
    else
        partnerMon = mon;

    id = GetIllusionMonPartyId(party, mon, partnerMon, battler);
    if (id != PARTY_SLOT_NONE)
    {
        gBattleStruct->illusion[battler].state = ILLUSION_ON;
        gBattleStruct->illusion[battler].mon = &party[id];
    }
}

enum ImmunityHealStatusOutcome TryImmunityAbilityHealStatus(enum BattlerId battler)
{
    enum ImmunityHealStatusOutcome outcome = IMMUNITY_NO_EFFECT;
    switch (GetBattlerAbilityIgnoreMoldBreaker(battler))
    {
    case ABILITY_IMMUNITY:
    case ABILITY_PASTEL_VEIL:
        if (gBattleMons[battler].status1 & (STATUS1_POISON | STATUS1_TOXIC_POISON | STATUS1_TOXIC_COUNTER))
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_POISON;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        break;
    case ABILITY_OWN_TEMPO:
        if (gBattleMons[battler].volatiles.confusionTimer > 0)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_CONFUSION;
            outcome = IMMUNITY_CONFUSION_CLEARED;
        }
        break;
    case ABILITY_LIMBER:
        if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_PARALYSIS;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        break;
    case ABILITY_HYPERENERGETIC:
    case ABILITY_INSOMNIA:
    case ABILITY_DARKENED_SKIES:
    case ABILITY_BEAR_NECESSITIES:
    case ABILITY_VITAL_SPIRIT:
        if (gBattleMons[battler].status1 & STATUS1_SLEEP)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_SLEEP;
            TryDeactivateSleepClause(battler, gBattlerPartyIndexes[battler]);
            gBattleMons[battler].volatiles.nightmare = FALSE;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        break;
    case ABILITY_WATER_VEIL:
    case ABILITY_WATER_BUBBLE:
    case ABILITY_THERMAL_EXCHANGE:
        if ((gBattleMons[battler].status1 & STATUS1_BURN) && !GetBattlerPartyState(battler)->scorchingBlastBurn)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_BURN;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        break;
    case ABILITY_MAGMA_ARMOR:
        if (gBattleMons[battler].status1 & STATUS1_FREEZE)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_FREEZE;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        else if (gBattleMons[battler].status1 & STATUS1_FROSTBITE)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_FROSTBITE;
            outcome = IMMUNITY_STATUS_CLEARED;
        }
        break;
    case ABILITY_TOTAL_ZEN:
    case ABILITY_OBLIVIOUS:
    case ABILITY_NO_THOUGHTS:
    {
        bool32 infatuationHeal = gBattleMons[battler].volatiles.infatuation;
        bool32 tauntHeal = GetConfig(B_OBLIVIOUS_TAUNT) >= GEN_6 && gBattleMons[battler].volatiles.tauntTimer != 0;

        if (infatuationHeal && tauntHeal)
        {
            outcome = IMMUNITY_INFATUATION_TAUNT_CLEARED;
        }
        else if (infatuationHeal)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_INFATUATION;
            outcome = IMMUNITY_INFATUATION_CLEARED;
        }
        else if (tauntHeal)
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_TAUNT;
            outcome = IMMUNITY_TAUNT_CLEARED;
        }
        break;
    }
    default:
        break;
    }

    switch (outcome)
    {
    case IMMUNITY_STATUS_CLEARED:
        gBattleMons[battler].status1 = 0;
        BattleScriptCall(BattleScript_AbilityCuredStatus);
        break;
    case IMMUNITY_CONFUSION_CLEARED:
        gBattleMons[battler].volatiles.confusionTimer = 0;
        BattleScriptCall(BattleScript_AbilityCuredStatus);
        break;
    case IMMUNITY_INFATUATION_CLEARED:
        gBattleMons[battler].volatiles.infatuation = 0;
        BattleScriptCall(BattleScript_AbilityCuredStatus);
        break;
    case IMMUNITY_TAUNT_CLEARED:
        gBattleMons[battler].volatiles.tauntTimer = 0;
        BattleScriptCall(BattleScript_AbilityCuredStatus);
        break;
    case IMMUNITY_INFATUATION_TAUNT_CLEARED:
        gBattleMons[battler].volatiles.infatuation = 0;
        gBattleMons[battler].volatiles.tauntTimer = 0;
        BattleScriptCall(BattleScript_AbilityCuredInfatuationAndTaunt);
        break;
    case IMMUNITY_NO_EFFECT:
        return IMMUNITY_NO_EFFECT;
    }

    gBattleScripting.battler = gBattlerAbility = battler;
    if (outcome == IMMUNITY_STATUS_CLEARED)
    {
        BtlController_EmitSetMonData(battler, B_COMM_TO_CONTROLLER, REQUEST_STATUS_BATTLE, 0, 4, &gBattleMons[battler].status1);
        MarkBattlerForControllerExec(battler);
    }
    return outcome;
}

uq4_12_t GetBadgeBoostModifier(void)
{
    if (GetConfig(B_BADGE_BOOST) < GEN_3)
        return UQ_4_12(1.125);
    else
        return UQ_4_12(1.1);
}

bool32 ShouldGetStatBadgeBoost(u16 badgeFlag, enum BattlerId battler)
{
    if (GetConfig(B_BADGE_BOOST) <= GEN_3 && badgeFlag != 0)
    {
        if (gBattleTypeFlags & BATTLE_TYPE_LINK)
            return FALSE;
        else if (!IsOnPlayerSide(battler))
            return FALSE;
        else if (FlagGet(badgeFlag))
            return TRUE;
    }
    return FALSE;
}

bool32 IsDistortionActive(void)
{
    if (!gMain.inBattle || gBattleStruct == NULL)
        return FALSE;

    if (gAiLogicData != NULL && gAiLogicData->distortionCached)
        return gAiLogicData->distortionActive;

    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        // Category queries are frequent during AI scoring; avoid full ability
        // and presence checks for battlers that cannot be the aura's source.
        if (gBattleMons[battler].ability != ABILITY_DISTORTION
         && (gBattleMons[battler].item != ITEM_APEX_METEORITE || GetBattlerApexAbility(battler) != ABILITY_DISTORTION))
            continue;
        if (!IsBattlerAlive(battler))
            continue;
        if (GetBattlerAbility(battler) == ABILITY_DISTORTION)
            return TRUE;
    }
    return FALSE;
}

enum DamageCategory GetBattleMoveCategory(enum Move move)
{
    bool32 inBattle = gBattleStruct != NULL;
    enum DamageCategory category;

    if (GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS)
        return DAMAGE_CATEGORY_STATUS;

    // A resolved hit keeps its category for damage tracking and hit reactions,
    // even if that hit KOs the last Distortion holder. AI calcs remain live.
    if (inBattle && gBattleStruct->moveCategoryResolved && move == gCurrentMove
     && !(gAiLogicData != NULL && gAiLogicData->aiCalcInProgress))
        return gBattleStruct->resolvedMoveCategory;

    bool32 hasDynamicCategory = inBattle && gBattleStruct->dynamicMoveCategoryMove == move
        && gBattleStruct->dynamicMoveCategory != DAMAGE_CATEGORY_NONE;
    if (hasDynamicCategory && gBattleStruct->dynamicMoveCategory == DAMAGE_CATEGORY_STATUS)
        return DAMAGE_CATEGORY_STATUS;

    if (IsDistortionActive() || (inBattle && gBattleStruct->dynamicMoveCategoryMove == move && gBattleStruct->trueAncientSplit))
    {
        // A move's resolved type (Weather Ball, conversion abilities, Tera, etc.)
        // determines its category, even for normally stat-adaptive attacks.
        enum Type type = gBattleStruct->dynamicMoveCategoryMove == move
            ? GetBattleMoveType(move) : GetMoveType(move);
        return gTypesInfo[type].damageCategory;
    }

    if (hasDynamicCategory)
        category = gBattleStruct->dynamicMoveCategory;
    else if (B_PHYSICAL_SPECIAL_SPLIT < GEN_4)
    {
        if (inBattle)
            category = gTypesInfo[GetBattleMoveType(move)].damageCategory;
        else
            category = gTypesInfo[GetMoveType(move)].damageCategory;
    }
    else
        category = GetMoveCategory(move);

    return category;
}

void SetDynamicMoveCategory(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move)
{
    gBattleStruct->dynamicMoveCategoryMove = move;
    gBattleStruct->dynamicMoveCategory = DAMAGE_CATEGORY_NONE;

    SetTrueAncientCategoryContext(battlerAtk, battlerDef, gAiLogicData != NULL && gAiLogicData->aiCalcInProgress ? gAiLogicData->abilities : NULL);

    switch (GetMoveEffect(move))
    {
    case EFFECT_PHOTON_GEYSER:
    case EFFECT_TERA_BLAST:
    case EFFECT_TERA_STARSTORM:
        gBattleStruct->dynamicMoveCategory = GetStatAdaptiveMoveCategory(battlerAtk, GetMoveEffect(move));
        break;
    case EFFECT_SHELL_SIDE_ARM:
        gBattleStruct->dynamicMoveCategory = gBattleStruct->shellSideArmCategory[battlerAtk][battlerDef];
        break;
    case EFFECT_PRESENT:
    {
        gBattleStruct->presentBasePower = 0;
        u32 rand = RandomUniform(RNG_PRESENT, 0, 0xFF);
        if (rand < 102)
            gBattleStruct->presentBasePower = 40;
        else if (rand < 178)
            gBattleStruct->presentBasePower = 80;
        else if (rand < 204)
            gBattleStruct->presentBasePower = 120;
        else
            gBattleStruct->dynamicMoveCategory = DAMAGE_CATEGORY_STATUS;
        break;
    }
    case EFFECT_HIT_ENEMY_HEAL_ALLY:
        if (IsBattlerAlly(battlerAtk, battlerDef))
            gBattleStruct->dynamicMoveCategory = DAMAGE_CATEGORY_STATUS;
        break;
    default:
        break;
    }
}

static bool32 TryRemoveScreens(enum BattlerId battler)
{
    bool32 removed = FALSE;
    u32 battlerSide = GetBattlerSide(battler);
    u8 enemySide = GetBattlerSide(GetOppositeBattler(battler));

    // try to remove from battler's side
    if (gSideStatuses[battlerSide] & SIDE_STATUS_SCREEN_ANY)
    {
        gSideStatuses[battlerSide] &= ~SIDE_STATUS_SCREEN_ANY;
        removed = TRUE;
    }

    // try to remove from battler opponent's side
    if (gSideStatuses[enemySide] & SIDE_STATUS_SCREEN_ANY)
    {
        gSideStatuses[enemySide] &= ~SIDE_STATUS_SCREEN_ANY;
        removed = TRUE;
    }

    return removed;
}

// Photon Geyser, Tera Blast
enum DamageCategory GetCategoryBasedOnStats(enum BattlerId battler)
{
    u32 attack = gBattleMons[battler].attack;
    u32 spAttack = gBattleMons[battler].spAttack;

    attack = attack * gStatStageRatios[gBattleMons[battler].statStages[STAT_ATK]][0];
    attack = attack / gStatStageRatios[gBattleMons[battler].statStages[STAT_ATK]][1];
    if (IsBoundByMove(battler, MOVE_CLAMP))
        attack = max(1, attack / 2);

    spAttack = spAttack * gStatStageRatios[gBattleMons[battler].statStages[STAT_SPATK]][0];
    spAttack = spAttack / gStatStageRatios[gBattleMons[battler].statStages[STAT_SPATK]][1];

    if (spAttack >= attack)
        return DAMAGE_CATEGORY_SPECIAL;
    else
        return DAMAGE_CATEGORY_PHYSICAL;
}

static u32 GetFlingPowerFromItemId(enum Item itemId)
{
    if (gItemsInfo[itemId].pocket == POCKET_TM_HM)
    {
        u32 power = GetMovePower(ItemIdToBattleMoveId(itemId));
        if (power > 1)
            return power;
        return 10; // Status moves and moves with variable power always return 10 power.
    }
    else
        return GetItemFlingPower(itemId);
}

bool32 CanFling(enum BattlerId battlerAtk, enum Ability abilityAtk)
{
    enum Item item = gBattleMons[battlerAtk].item;

    if (item == ITEM_NONE
      || (GetConfig(B_KLUTZ_FLING_INTERACTION) >= GEN_5 && abilityAtk == ABILITY_KLUTZ)
      || gFieldStatuses & STATUS_FIELD_MAGIC_ROOM
      || gBattleMons[battlerAtk].volatiles.embargoTimer
      || (GetItemTMHMIndex(item) != 0 && GetItemImportance(item) == 1) // don't fling reusable TMs
      || GetFlingPowerFromItemId(item) == 0
      || !CanBattlerGetOrLoseItem(battlerAtk, battlerAtk, item)) // defender being a paradox mon doesn't matter
        return FALSE;

    return TRUE;
}

void SortBattlersByRawSpeed(enum BattlerId battlers[])
{
    for (u32 i = 0; i < gBattlersCount; i++)
        battlers[i] = (enum BattlerId)i;

    for (u32 i = 0; i < gBattlersCount; i++)
    {
        for (u32 j = 0; j < gBattlersCount; j++)
        {
            if (gBattleMons[battlers[i]].speed >= gBattleMons[battlers[j]].speed)
            {
                enum BattlerId temp = battlers[i];
                battlers[i] = battlers[j];
                battlers[j] = temp;
            }
        }
    }
}

// Sort an array of battlers by speed
// Useful for effects like pickpocket, eject button, red card, dancer
void SortBattlersBySpeed(enum BattlerId *battlers, bool32 slowToFast)
{
    int i, j, currSpeed;
    enum BattlerId currBattler;
    u16 speeds[MAX_BATTLERS_COUNT] = {0};

    for (i = 0; i < gBattlersCount; i++)
    {
        enum BattlerId battler = battlers[i];
        speeds[i] = GetBattlerTotalSpeedStat(battler, GetBattlerAbility(battler), GetBattlerHoldEffect(battler));
    }

    for (i = 1; i < gBattlersCount; i++)
    {
        currBattler = battlers[i];
        currSpeed = speeds[i];
        j = i - 1;

        if (slowToFast)
        {
            while (j >= 0 && speeds[j] > currSpeed)
            {
                battlers[j + 1] = battlers[j];
                speeds[j + 1] = speeds[j];
                j = j - 1;
            }
        }
        else
        {
            while (j >= 0 && speeds[j] < currSpeed)
            {
                battlers[j + 1] = battlers[j];
                speeds[j + 1] = speeds[j];
                j = j - 1;
            }
        }

        battlers[j + 1] = currBattler;
        speeds[j + 1] = currSpeed;
    }
}

struct LostItem *GetLostItemState(enum BattleTrainer trainer, u32 slot)
{
    return &gBattleStruct->itemLost[trainer][slot];
}

void SetItemsToRestoreAfterBattle(enum BattleTrainer trainer, u32 partySlot)
{
    gBattleStruct->partyState[trainer][partySlot].usedHeldItem = ITEM_NONE;

    struct LostItem *lostItem = GetLostItemState(trainer, partySlot);
    lostItem->originalItem = GetMonData(&gParties[trainer][partySlot], MON_DATA_HELD_ITEM);
    lostItem->restoreAfterBattle = B_RESTORE_HELD_BATTLE_ITEMS >= GEN_9 || B_TRAINERS_KNOCK_OFF_ITEMS;
}

void TryRestoreHeldItems(void)
{
    for (enum BattleTrainer trainer = 0; trainer < gBattlersCount; trainer++)
    {
        for (enum PartySlot i = PARTY_SLOT_0; i < gPartiesCount[trainer]; i++)
        {
            struct LostItem *lostItem = GetLostItemState(trainer, i);
            enum Item originaItem = lostItem->originalItem;

            if (lostItem->wildItemPending)
            {
                AddBagItem(originaItem, 1);
                continue;
            }

            if (!lostItem->stolen && !lostItem->restoreAfterBattle)
                continue;

            if (originaItem == ITEM_NONE)
                continue;

            if (GetItemPocket(originaItem) == POCKET_BERRIES)
                continue;

            SetMonData(&gParties[trainer][i], MON_DATA_HELD_ITEM, &originaItem);
        }
    }
}

void RestoreCaughtWildMonHeldItem(struct Pokemon *mon, enum BattlerId battler)
{
    struct LostItem *lostItem = GetLostItemState(GetBattlerTrainer(battler), gBattlerPartyIndexes[battler]);
    enum Item itemToRestore = lostItem->originalItem;

    if (GetMonData(mon, MON_DATA_HELD_ITEM) != itemToRestore)
    {
        enum Item item = ITEM_NONE;
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    }

    bool32 shouldRestoreBattleItem = B_RESTORE_HELD_BATTLE_ITEMS >= GEN_9
                                  && itemToRestore != ITEM_NONE
                                  && GetItemPocket(itemToRestore) != POCKET_BERRIES;

    if (lostItem->wildItemPending || shouldRestoreBattleItem)
    {
        SetMonData(mon, MON_DATA_HELD_ITEM, &itemToRestore);
        lostItem->wildItemPending = FALSE;
    }
}

bool32 CanStealItem(enum BattlerId battlerStealing, enum BattlerId battlerItem, enum Item item)
{
    enum BattleSide stealerSide = GetBattlerSide(battlerStealing);

    // Check if the battler trying to steal should be able to
    if ((stealerSide == B_SIDE_OPPONENT) && !((gBattleTypeFlags & (BATTLE_TYPE_LINK | (B_TRAINERS_KNOCK_OFF_ITEMS == TRUE ? BATTLE_TYPE_TRAINER : 0)))))
    {
        return FALSE;
    }
    else if (!((gBattleTypeFlags & BATTLE_TYPE_LINK)) && (GetBattlerPartyState(battlerStealing)->isKnockedOff))
    {
        return FALSE;
    }

    if (!CanBattlerGetOrLoseItem(battlerItem, battlerStealing, item)  // Battler with item cannot have it stolen
     || !CanBattlerGetOrLoseItem(battlerStealing, battlerItem, item)) // Stealer cannot take the item
        return FALSE;

    return TRUE;
}

void TrySaveExchangedItem(enum BattlerId battler, enum Item stolenItem)
{
    // Because BtlController_EmitSetMonData does SetMonData, we need to save the stolen item only if it matches the battler's original
    // So, if the player steals an item during battle and has it stolen from it, it will not end the battle with it (naturally)
    if (B_TRAINERS_KNOCK_OFF_ITEMS == FALSE)
        return;

    if (!((gBattleTypeFlags & BATTLE_TYPE_TRAINER)))
        return;

    if (GetBattlerTrainer(battler) != B_TRAINER_PLAYER)
        return;

    struct LostItem *lostItem = GetLostItemState(B_TRAINER_PLAYER, gBattlerPartyIndexes[battler]);
    // If regular trainer battle and mon's original item matches what is being stolen, save it to be restored at end of battle
    if (stolenItem == lostItem->originalItem)
        lostItem->stolen = TRUE;
}

bool32 IsBattlerAffectedByHazards(enum BattlerId battler, enum HoldEffect holdEffect, bool32 toxicSpikes)
{
    bool32 ret = TRUE;
    if (!IsBattlerAlive(battler))
    {
        ret = FALSE;
    }
    else if (toxicSpikes && holdEffect == HOLD_EFFECT_HEAVY_DUTY_BOOTS && !IS_BATTLER_OF_TYPE(battler, TYPE_POISON))
    {
        ret = FALSE;
        RecordItemEffectBattle(battler, holdEffect);
    }
    else if (holdEffect == HOLD_EFFECT_HEAVY_DUTY_BOOTS)
    {
        ret = FALSE;
        RecordItemEffectBattle(battler, holdEffect);
    }
    return ret;
}

bool32 IsConductionZoneMove(enum Move move, enum Type type, enum BattleTerrain terrain)
{
    if (terrain != B_TERRAIN_ELECTRIC || type != TYPE_ELECTRIC)
        return FALSE;
    if (!IsBattleMoveStatus(move))
        return TRUE;
    // Only targeted status moves can inflict the extra paralysis, not field or team buffs.
    switch (GetMoveTarget(move))
    {
    case TARGET_SELECTED:
    case TARGET_SMART:
    case TARGET_RANDOM:
    case TARGET_OPPONENT:
    case TARGET_ALLY:
    case TARGET_USER_OR_ALLY:
    case TARGET_BOTH:
    case TARGET_FOES_AND_ALLY:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 IsLullingMelodiesMove(enum Move move)
{
    return IsSoundMove(move) && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS;
}

bool32 CanLullingMelodiesGainPriority(enum BattlerId battler)
{
    for (enum BattlerId foe = 0; foe < gBattlersCount; foe++)
    {
        if (!IsBattlerAlly(battler, foe) && IsBattlerAlive(foe)
         && IsAsleepOrComatose(foe, GetBattlerAbility(foe)))
            return FALSE;
    }
    return TRUE;
}

bool32 CanAuroralHeraldSetVeil(enum BattlerId battler, u32 weather, enum HoldEffect holdEffect)
{
    return IsBattlerAlive(battler)
        && !(gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_AURORA_VEIL)
        && (GetAttackerWeather(holdEffect, ABILITY_AURORAL_HERALD, weather) & B_WEATHER_ICY_ANY);
}

u32 GetAuroralHeraldBattler(enum BattlerId battler, const enum Ability abilities[])
{
    if (!(gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_AURORA_VEIL))
        return MAX_BATTLERS_COUNT;
    if (abilities[battler] == ABILITY_AURORAL_HERALD && IsBattlerAlive(battler))
        return battler;
    enum BattlerId partner = GetPartnerBattler(battler);
    if (IsDoubleBattle() && abilities[partner] == ABILITY_AURORAL_HERALD && IsBattlerAlive(partner))
        return partner;
    return MAX_BATTLERS_COUNT;
}

bool32 TryAuroralHeraldFrostbite(struct BattleCalcValues *cv, enum BattlerId target)
{
    u32 herald = GetAuroralHeraldBattler(cv->battlerAtk, cv->abilities);
    if (herald >= MAX_BATTLERS_COUNT || !IsBattlerAlive(target)
     || !IsBattlerTurnDamaged(target, EXCLUDING_SUBSTITUTES)
     || cv->holdEffects[target] == HOLD_EFFECT_COVERT_CLOAK
     || cv->abilities[target] == ABILITY_SHIELD_DUST
     || !CanSetNonVolatileStatus(cv->battlerAtk, target, cv->abilities[cv->battlerAtk], cv->abilities[target], MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER)
     || !RandomPercentage(RNG_AURORAL_HERALD, 20))
        return FALSE;

    gLastUsedAbility = ABILITY_AURORAL_HERALD;
    gBattleScripting.battler = gBattlerAbility = herald;
    gEffectBattler = target;
    gBattleScripting.moveEffect = MOVE_EFFECT_FROSTBITE;
    PREPARE_ABILITY_BUFFER(gBattleTextBuff1, gLastUsedAbility);
    BattleScriptCall(BattleScript_AbilityStatusEffect);
    return TRUE;
}

bool32 IsNineTailLegendTriggered(enum BattlerId attacker, enum BattlerId holder)
{
    u32 holderBit = 1u << (GetBattlerTrainer(holder) * PARTY_SIZE + gBattlerPartyIndexes[holder]);
    return (gBattleStruct->nineTailLegend[GetBattlerTrainer(attacker)][gBattlerPartyIndexes[attacker]].triggeredHolders & holderBit) != 0;
}

bool32 IsMoveNineTailLegendDisabled(enum BattlerId battler, enum Move move)
{
    if (!gBattleStruct->hasNineTailLegendSeals || move == MOVE_NONE || move == MOVE_STRUGGLE)
        return FALSE;
    struct NineTailLegendState *state = &gBattleStruct->nineTailLegend[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
    for (u32 i = 0; i < state->disabledCount; i++)
        if (state->disabledMoves[i] == move)
            return TRUE;
    return FALSE;
}

u32 GetNineTailLegendCritBoost(enum BattlerId battler, const enum Ability abilities[])
{
    enum BattlerId partner = GetPartnerBattler(battler);
    if ((abilities[battler] == ABILITY_NINE_TAIL_LEGEND && IsBattlerAlive(battler))
     || (IsDoubleBattle() && abilities[partner] == ABILITY_NINE_TAIL_LEGEND && IsBattlerAlive(partner)))
        return 2;
    return 0;
}

bool32 IsMoonAttunedMove(enum Move move)
{
    switch (move)
    {
    case MOVE_BLOOD_MOON:
    case MOVE_LUNAR_BLESSING:
    case MOVE_LUNAR_DANCE:
    case MOVE_MOONBLAST:
    case MOVE_MOONGEIST_BEAM:
    case MOVE_MOONLIGHT:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 IsMoonAttunedActive(enum BattlerId battler, const enum Ability abilities[])
{
    enum BattlerId partner = GetPartnerBattler(battler);
    return (IsBattlerAlive(battler) && abilities[battler] == ABILITY_MOON_ATTUNED)
        || (IsDoubleBattle() && IsBattlerAlive(partner) && abilities[partner] == ABILITY_MOON_ATTUNED);
}

u32 GetMoonAttunedHealing(enum BattlerId user, enum Move move, u32 amount, const enum Ability abilities[])
{
    if (IsMoonAttunedMove(move) && IsMoonAttunedActive(user, abilities))
        return amount * 3 / 2;
    return amount;
}

u32 GetEcocollapseTypeMask(enum BattlerId battler)
{
    u32 mask = 0;
    for (enum BattlerId target = 0; target < gBattlersCount; target++)
    {
        if (!IsBattlerPresent(target))
            continue;
        enum Type types[3];
        GetBattlerTypes(target, FALSE, types);
        for (u32 i = 0; i < ARRAY_COUNT(types); i++)
            if (types[i] < NUMBER_OF_MON_TYPES && types[i] != TYPE_MYSTERY && types[i] != TYPE_STELLAR)
                mask |= 1u << types[i];
    }
    struct PartyState *state = GetBattlerPartyState(battler);
    if (state->ecoTypeChosen && (mask & ~(1u << state->ecoLastType)))
        mask &= ~(1u << state->ecoLastType);
    return mask;
}

bool32 CleaningStationCanHelp(enum BattlerId battler)
{
    if (!IsBattlerAlive(battler))
        return FALSE;
    if (gBattleMons[battler].hp < GetBattlerMaxHP(battler) || gBattleMons[battler].status1
        || gBattleMons[battler].volatiles.confusionTimer
        || gBattleMons[battler].volatiles.flinched
        || gBattleMons[battler].volatiles.torment
        || gBattleMons[battler].volatiles.confuseAfterDrop
        || gBattleMons[battler].volatiles.syrupBombTimer
        || gBattleMons[battler].volatiles.telekinesisTimer
        || gBattleMons[battler].volatiles.tormentTimer
        || gBattleMons[battler].volatiles.tarShot
        || gBattleMons[battler].volatiles.wrapped
        || gBattleMons[battler].volatiles.wrappedBy
        || gBattleMons[battler].volatiles.wrappedMove
        || gBattleMons[battler].volatiles.wrappedBindingBand
        || gBattleMons[battler].volatiles.wrapTurns
        || gBattleMons[battler].volatiles.powder
        || gBattleMons[battler].volatiles.infatuation
        || gBattleMons[battler].volatiles.escapePrevention
        || gBattleMons[battler].volatiles.jawLock
        || gBattleMons[battler].volatiles.nightmare
        || gBattleMons[battler].volatiles.barbStacks
        || gBattleMons[battler].volatiles.lunarRevivalSkip
        || gBattleMons[battler].volatiles.bleedTurns
        || gBattleMons[battler].volatiles.cursed
        || gBattleMons[battler].volatiles.foresight
        || gBattleMons[battler].volatiles.electrified
        || gBattleMons[battler].volatiles.saltCure
        || gBattleMons[battler].volatiles.syrupBomb
        || gBattleMons[battler].volatiles.stickySyrupedBy
        || gBattleMons[battler].volatiles.glaiveRush
        || gBattleMons[battler].volatiles.leechSeed
        || gBattleMons[battler].volatiles.perishSong
        || gBattleMons[battler].volatiles.perishSongTimer
        || gBattleMons[battler].volatiles.yawn
        || gBattleMons[battler].volatiles.gastroAcid
        || gBattleMons[battler].volatiles.smackDown
        || gBattleMons[battler].volatiles.telekinesis
        || gBattleMons[battler].volatiles.miracleEye
        || gBattleMons[battler].volatiles.disabledMove
        || gBattleMons[battler].volatiles.encoredMove
        || gBattleMons[battler].volatiles.encoredMovePos
        || gBattleMons[battler].volatiles.disableTimer
        || gBattleMons[battler].volatiles.encoreTimer
        || gBattleMons[battler].volatiles.rechargeTimer
        || gBattleMons[battler].volatiles.embargoTimer
        || gBattleMons[battler].volatiles.healBlockTimer
        || gBattleMons[battler].volatiles.tauntTimer
        || gBattleMons[battler].volatiles.throatChopTimer
        || gBattleMons[battler].volatiles.octolock
        || gBattleMons[battler].volatiles.octolockedBy
        || gBattleMons[battler].volatiles.abyssalEmbrace
        || gBattleMons[battler].volatiles.spikyGrip
        || gBattleMons[battler].volatiles.scalyScrapper || IsTrapjawActive(battler))
        return TRUE;
    for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
        if (gBattleMons[battler].statStages[stat] < DEFAULT_STAT_STAGE)
            return TRUE;
    return FALSE;
}

// Pure battle-mon cleanup also serves switch forecasts, without touching party history or controllers.
void ApplyCleaningStation(enum BattlerId battler)
{
    gBattleStruct->trapjawSources[battler] = 0;
    gBattleMons[battler].status1 = STATUS1_NONE;
    for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
        if (gBattleMons[battler].statStages[stat] < DEFAULT_STAT_STAGE)
            gBattleMons[battler].statStages[stat] = DEFAULT_STAT_STAGE;
    gBattleMons[battler].volatiles.confusionTimer = 0;
    gBattleMons[battler].volatiles.flinched = 0;
    gBattleMons[battler].volatiles.torment = 0;
    gBattleMons[battler].volatiles.confuseAfterDrop = 0;
    gBattleMons[battler].volatiles.syrupBombTimer = 0;
    gBattleMons[battler].volatiles.telekinesisTimer = 0;
    gBattleMons[battler].volatiles.tormentTimer = 0;
    gBattleMons[battler].volatiles.tarShot = 0;
    gBattleMons[battler].volatiles.wrapped = 0;
    gBattleMons[battler].volatiles.wrappedBy = 0;
    gBattleMons[battler].volatiles.wrappedMove = 0;
    gBattleMons[battler].volatiles.wrappedBindingBand = 0;
    gBattleMons[battler].volatiles.wrapTurns = 0;
    gBattleMons[battler].volatiles.powder = 0;
    gBattleMons[battler].volatiles.infatuation = 0;
    gBattleMons[battler].volatiles.escapePrevention = 0;
    gBattleMons[battler].volatiles.jawLock = 0;
    gBattleMons[battler].volatiles.nightmare = 0;
    gBattleMons[battler].volatiles.barbStacks = 0;
    gBattleMons[battler].volatiles.lunarRevivalSkip = 0;
    gBattleMons[battler].volatiles.bleedTurns = 0;
    gBattleMons[battler].volatiles.cursed = 0;
    gBattleMons[battler].volatiles.foresight = 0;
    gBattleMons[battler].volatiles.electrified = 0;
    gBattleMons[battler].volatiles.saltCure = 0;
    gBattleMons[battler].volatiles.syrupBomb = 0;
    gBattleMons[battler].volatiles.stickySyrupedBy = 0;
    gBattleMons[battler].volatiles.glaiveRush = 0;
    gBattleMons[battler].volatiles.leechSeed = 0;
    gBattleMons[battler].volatiles.perishSong = 0;
    gBattleMons[battler].volatiles.perishSongTimer = 0;
    gBattleMons[battler].volatiles.yawn = 0;
    gBattleMons[battler].volatiles.gastroAcid = 0;
    gBattleMons[battler].volatiles.smackDown = 0;
    gBattleMons[battler].volatiles.telekinesis = 0;
    gBattleMons[battler].volatiles.miracleEye = 0;
    gBattleMons[battler].volatiles.disabledMove = 0;
    gBattleMons[battler].volatiles.encoredMove = 0;
    gBattleMons[battler].volatiles.encoredMovePos = 0;
    gBattleMons[battler].volatiles.disableTimer = 0;
    gBattleMons[battler].volatiles.encoreTimer = 0;
    gBattleMons[battler].volatiles.rechargeTimer = 0;
    gBattleMons[battler].volatiles.embargoTimer = 0;
    gBattleMons[battler].volatiles.healBlockTimer = 0;
    gBattleMons[battler].volatiles.tauntTimer = 0;
    gBattleMons[battler].volatiles.throatChopTimer = 0;
    gBattleMons[battler].volatiles.octolock = 0;
    gBattleMons[battler].volatiles.octolockedBy = 0;
    gBattleMons[battler].volatiles.abyssalEmbrace = 0;
    gBattleMons[battler].volatiles.spikyGrip = 0;
    gBattleMons[battler].volatiles.scalyScrapper = 0;
}

bool32 CanMoonAttunedRestore(enum BattlerId battler)
{
    return IsBattlerAlive(battler)
        && ((gBattleMons[battler].status1 & STATUS1_ANY)
         || (!gBattleMons[battler].volatiles.healBlockTimer && gBattleMons[battler].hp < GetBattlerMaxHP(battler)));
}

bool32 CanAirPurifierCleanse(enum BattlerId battler)
{
    return IsBattlerPresent(battler) && (gBattleMons[battler].status1 & STATUS1_PSN_ANY);
}

bool32 IsSheerForceAffected(enum Move move, enum Ability ability)
{
    return (ability == ABILITY_SHEER_FORCE || ability == ABILITY_BATTLE_KING) && MoveIsAffectedBySheerForce(move);
}

bool32 BlocksPrankster(enum Move move, enum BattlerId battlerPrankster, enum BattlerId battlerDef, bool32 checkTarget)
{
    if (GetConfig(B_PRANKSTER_DARK_TYPES) < GEN_7)
        return FALSE;
    if (!gProtectStructs[battlerPrankster].pranksterElevated)
        return FALSE;
    if (IsBattlerAlly(battlerPrankster, battlerDef))
        return FALSE;
    if (checkTarget && GetBattlerMoveTargetType(battlerPrankster, move) == TARGET_DEPENDS)
        return FALSE;
    if (checkTarget && GetBattlerMoveTargetType(battlerPrankster, move) == TARGET_OPPONENTS_FIELD)
        return FALSE;
    if (!IS_BATTLER_OF_TYPE(battlerDef, TYPE_DARK))
        return FALSE;
    if (IsSemiInvulnerable(battlerDef, CHECK_ALL))
        return FALSE;

    return TRUE;
}

// Not enum BattlerId to allow using it with RandomUniformExcept
bool32 CantPickupItem(u32 _battler)
{
    enum BattlerId battler = _battler;
    // Used by RandomUniformExcept() for RNG_PICKUP
    if (battler == gBattlerAttacker && (GetConfig(B_PICKUP_WILD) < GEN_9 || HasAnyBattleFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK)))
        return TRUE;
    return !(IsBattlerAlive(battler) && GetBattlerPartyState(battler)->usedHeldItem && gBattleStruct->battlerState[battler].canPickupItem);
}

bool32 PickupHasValidTarget(enum BattlerId battler)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (!CantPickupItem(i))
            return TRUE;
    }
    return FALSE;
}

u32 GetWeather(void)
{
    if (gBattleWeather == B_WEATHER_NONE || !HasWeatherEffect())
        return B_WEATHER_NONE;
    return gBattleWeather;
}

enum Type GetAmpedBloomFollowUpType(enum Type moveType, u32 weather)
{
    if (moveType == TYPE_GRASS && (weather & B_WEATHER_SUN))
        return TYPE_ELECTRIC;
    if (moveType == TYPE_ELECTRIC && (weather & B_WEATHER_RAIN))
        return TYPE_GRASS;
    return TYPE_NONE;
}

u32 GetRiverEsperStatMask(enum Type moveType, u32 weather)
{
    if (moveType != TYPE_PSYCHIC && moveType != TYPE_WATER)
        return 0;
    if (weather & B_WEATHER_RAIN)
        return (1u << STAT_SPATK) | (1u << STAT_SPEED);
    return 1u << (moveType == TYPE_WATER ? STAT_SPATK : STAT_SPEED);
}

u32 GetAttackerWeather(enum HoldEffect holdEffect, enum Ability ability, u32 weather)
{
    if (ability == ABILITY_MEGA_SOL)
        return B_WEATHER_SUN;

    if (holdEffect == HOLD_EFFECT_UTILITY_UMBRELLA)
        return weather & ~(B_WEATHER_SUN | B_WEATHER_RAIN); // This was assumed not to block mega sol, like cloud nine doesn't.

    return weather;
}

bool32 IsBattlerWeatherAffected(enum HoldEffect holdEffect, u32 weather, u32 weatherFlags)
{
    if (weather & (B_WEATHER_SUN | B_WEATHER_RAIN) && holdEffect == HOLD_EFFECT_UTILITY_UMBRELLA)
        return FALSE;

    if (!(weather & weatherFlags))
        return FALSE;

    return TRUE;
}

static u32 CanBattlerHitBothFoesInTerrain(enum BattlerId battler, enum Move move, enum BattleMoveEffects effect)
{
    return effect == EFFECT_TERRAIN_BOOST
        && GetMoveTerrainBoost_HitsBothFoes(move)
        && IsBattlerTerrainAffected(battler, GetBattlerAbility(battler), GetBattlerHoldEffect(battler), GetMoveTerrainBoost_Terrain(move), gFieldTimers.terrain);
}

enum MoveTarget GetMindlessRampageMoveTarget(enum Move move, enum MoveTarget target)
{
    if (IsDoubleBattle() && !IsBattleMoveStatus(move))
    {
        switch (target)
        {
        case TARGET_SELECTED:
        case TARGET_RANDOM:
        case TARGET_SMART:
        case TARGET_OPPONENT:
        case TARGET_FOES_AND_ALLY:
            return TARGET_BOTH;
        default:
            break;
        }
    }
    return target;
}

enum MoveTarget GetBattlerMoveSelectionTargetType(enum BattlerId battler, enum Move move)
{
    enum BattleMoveEffects effect = GetMoveEffect(move);
    if (move == MOVE_WEATHER_BALL && GetBattlerAbility(battler) == ABILITY_FICKLE_FORECASTS)
        return TARGET_BOTH;
    if (move == MOVE_HARSH_ZEPHYR && IsBattlerInTailwind(battler, GetBattlerAbility(battler)))
        return TARGET_BOTH;
    if (effect == EFFECT_CURSE && !IS_BATTLER_OF_TYPE(battler, TYPE_GHOST))
        return TARGET_USER;
    if (effect == EFFECT_TERA_STARSTORM && gBattleMons[battler].species == SPECIES_TERAPAGOS_STELLAR)
        return TARGET_BOTH;

    enum MoveTarget target = GetMoveTarget(move);
    // Ordinary moves do not need to resolve the attacker's active ability.
    if ((gBattleMons[battler].item == ITEM_APEX_METEORITE || gBattleMons[battler].ability == ABILITY_MINDLESS_RAMPAGE)
     && GetBattlerAbility(battler) == ABILITY_MINDLESS_RAMPAGE)
        return GetMindlessRampageMoveTarget(move, target);
    return target;
}

enum MoveTarget GetBattlerMoveTargetType(enum BattlerId battler, enum Move move)
{
    // A Guardian counter retaliates against its trigger even for spread blades.
    if (IsImmediateAbilityCounter(battler) && GetBattlerAbility(battler) == ABILITY_GALLANT_GUARDIAN)
        return TARGET_SELECTED;

    if (CanBattlerHitBothFoesInTerrain(battler, move, GetMoveEffect(move)))
        return TARGET_BOTH;

    return GetBattlerMoveSelectionTargetType(battler, move);
}

bool32 IsMoveAfterimageSlashAffected(enum BattlerId battler, enum Ability ability, enum Move move)
{
    return ability == ABILITY_AFTERIMAGE_SLASH && IsSlicingMove(move)
        && !IsBattleMoveStatus(move) && !IsMultiHitMove(move)
        && GetBattlerMoveStrikeCount(battler, move) < 2
        && !IsMoveParentalBondBanned(move);
}

bool32 IsMoveGnashingTeethAffected(enum BattlerId battler, enum Move move)
{
    return IsBitingMove(move)
        && !IsBattleMoveStatus(move)
        && !IsMoveParentalBondBanned(move)
        && !IsMultiHitMove(move)
        && GetBattlerMoveStrikeCount(battler, move) < 2
        && !gBattleMoveEffects[GetMoveEffect(move)].twoTurnEffect;
}

bool32 IsMoveSoundEchoAffected(enum BattlerId battler, enum Move move)
{
    return IsSoundMove(move)
        && !IsMoveSoundEchoBanned(move)
        && !IsMultiHitMove(move)
        && GetBattlerMoveStrikeCount(battler, move) < 2
        && !gBattleMoveEffects[GetMoveEffect(move)].twoTurnEffect;
}

bool32 IsMoveGreatMindsAffected(enum BattlerId battler, enum Move move)
{
    enum BattleMoveEffects effect = GetMoveEffect(move);
    return !IsBattleMoveStatus(move)
        && !IsMultiHitMove(move)
        && GetBattlerMoveStrikeCount(battler, move) < 2
        && effect != EFFECT_HAUNTING_SHRIEKS
        && effect != EFFECT_BEAT_UP;
}

u32 GetBattlerMoveStrikeCount(enum BattlerId battler, enum Move move)
{
    if (move == MOVE_GEMSHOT && IsHazardOnSide(GetBattlerSide(GetOppositeBattler(battler)), HAZARDS_STEALTH_ROCK))
        return 2;
    return GetMoveStrikeCount(move);
}

bool32 CanTargetBattler(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move)
{
    if (GetMoveEffect(move) == EFFECT_HIT_ENEMY_HEAL_ALLY
    &&  IsBattlerAlly(battlerAtk, battlerDef)
    &&  gBattleMons[battlerAtk].volatiles.healBlockTimer)
        return FALSE;   // Pokémon affected by Heal Block cannot target allies with Pollen Puff
    if (!IsBattlerAlive(battlerDef))
        return FALSE;
    return TRUE;
}

void CopyMonLevelAndBaseStatsToBattleMon(enum BattlerId battler, struct Pokemon *mon, bool32 updateSpeedStat)
{
    gBattleMons[battler].level = GetMonData(mon, MON_DATA_LEVEL);
    gBattleMons[battler].hp = GetMonData(mon, MON_DATA_HP);
    gBattleMons[battler].maxHP = GetMonData(mon, MON_DATA_MAX_HP);
    gBattleMons[battler].attack = GetMonData(mon, MON_DATA_ATK);
    gBattleMons[battler].defense = GetMonData(mon, MON_DATA_DEF);
    if (updateSpeedStat)
        gBattleMons[battler].speed = GetMonData(mon, MON_DATA_SPEED);
    gBattleMons[battler].spAttack = GetMonData(mon, MON_DATA_SPATK);
    gBattleMons[battler].spDefense = GetMonData(mon, MON_DATA_SPDEF);
}

void CopyMonAbilityAndTypesToBattleMon(enum BattlerId battler, struct Pokemon *mon)
{
    gBattleMons[battler].ability = GetMonAbility(mon);
    #if TESTING
    if (gTestRunnerEnabled)
    {
        enum BattleTrainer trainer = GetBattlerTrainer(battler);
        enum PartySlot partyIndex = gBattlerPartyIndexes[battler];
        if (TestRunner_Battle_GetForcedAbility(trainer, partyIndex))
            gBattleMons[battler].ability = TestRunner_Battle_GetForcedAbility(trainer, partyIndex);
    }
    #endif
    gBattleMons[battler].types[0] = GetSpeciesType(gBattleMons[battler].species, 0);
    gBattleMons[battler].types[1] = GetSpeciesType(gBattleMons[battler].species, 1);
    gBattleMons[battler].types[2] = TYPE_MYSTERY;
}

void RecalcBattlerStats(enum BattlerId battler, struct Pokemon *mon)
{
    if (gBattleMons[battler].volatiles.speedSwapped && GetConfig(B_MEGA_EVO_SPEED_SWAP) >= GEN_CHAMPIONS)
        CalculateMonStatsCont(mon, FALSE);
    else
        CalculateMonStats(mon);
    if (gBattleMons[battler].volatiles.speedSwapped && GetConfig(B_MEGA_EVO_SPEED_SWAP) >= GEN_CHAMPIONS)
        CopyMonLevelAndBaseStatsToBattleMon(battler, mon, FALSE);
    else
        CopyMonLevelAndBaseStatsToBattleMon(battler, mon, TRUE);
    CopyMonAbilityAndTypesToBattleMon(battler, mon);
}

u32 GetBattlerGender(enum BattlerId battler)
{
    return GetGenderFromSpeciesAndPersonality(gBattleMons[battler].species,
                                              gBattleMons[battler].personality);
}

bool32 AreBattlersOfOppositeGender(enum BattlerId battler1, enum BattlerId battler2)
{
    u32 gender1 = GetBattlerGender(battler1);
    u32 gender2 = GetBattlerGender(battler2);

    return (gender1 != MON_GENDERLESS && gender2 != MON_GENDERLESS && gender1 != gender2);
}

bool32 AreBattlersOfSameGender(enum BattlerId battler1, enum BattlerId battler2)
{
    u32 gender1 = GetBattlerGender(battler1);
    u32 gender2 = GetBattlerGender(battler2);

    return (gender1 != MON_GENDERLESS && gender2 != MON_GENDERLESS && gender1 == gender2);
}

u32 CalcSecondaryEffectChance(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move)
{
    if (battlerAbility == ABILITY_LUCKY_LIL_EGG && additionalEffect->chance != 0)
        return 100;

    bool32 ferociousBite = battlerAbility == ABILITY_FEROCIOUS_FANGS && IsBitingMove(move);
    if (ferociousBite && additionalEffect->chance != 0 && additionalEffect->moveEffect != MOVE_EFFECT_FLINCH)
        return 100;

    // Biting flinch chances follow Serene Grace's existing rainbow interaction;
    // non-biting moves and item-added flinching retain their ordinary chances.
    bool32 hasSereneGrace = HasSereneGraceAbility(battlerAbility) || ferociousBite;
    bool8 hasRainbow = (gSideStatuses[GetBattlerSide(battler)] & SIDE_STATUS_RAINBOW) != 0;
    u16 secondaryEffectChance = additionalEffect->chance;

    if (hasRainbow && hasSereneGrace && additionalEffect->moveEffect == MOVE_EFFECT_FLINCH)
        return secondaryEffectChance * 2;

    if (hasSereneGrace)
        secondaryEffectChance *= 2;
    if (hasRainbow)
        secondaryEffectChance *= 2;

    return secondaryEffectChance;
}

bool32 MoveEffectIsGuaranteed(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move)
{
    return additionalEffect->chance == 0 || CalcSecondaryEffectChance(battler, battlerAbility, additionalEffect, move) >= 100;
}

bool32 IsGen6ExpShareEnabled(void)
{
    if (I_EXP_SHARE_FLAG <= TEMP_FLAGS_END)
        return FALSE;

    return FlagGet(I_EXP_SHARE_FLAG);
}

bool32 MoveHasAdditionalEffect(enum Move move, enum MoveEffect moveEffect)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        const struct AdditionalEffect *additionalEffect = GetMoveAdditionalEffectById(move, i);
        if (additionalEffect->moveEffect == moveEffect && additionalEffect->self == FALSE)
            return TRUE;
    }
    return FALSE;
}

bool32 MoveHasAdditionalEffectOnSide(enum Move move, enum MoveEffect moveEffect)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        const struct AdditionalEffect *additionalEffect = GetMoveAdditionalEffectById(move, i);
        if (additionalEffect->onSide && additionalEffect->moveEffect == moveEffect)
            return TRUE;
    }
    return FALSE;
}

bool32 MoveHasAdditionalEffectWithChance(enum Move move, enum MoveEffect moveEffect, u32 chance)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        const struct AdditionalEffect *additionalEffect = GetMoveAdditionalEffectById(move, i);
        if (additionalEffect->moveEffect == moveEffect && additionalEffect->chance == chance)
            return TRUE;
    }
    return FALSE;
}

bool32 MoveHasAdditionalEffectSelf(enum Move move, enum MoveEffect moveEffect)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        const struct AdditionalEffect *additionalEffect = GetMoveAdditionalEffectById(move, i);
        if (additionalEffect->moveEffect == moveEffect && additionalEffect->self == TRUE)
            return TRUE;
    }
    return FALSE;
}

bool32 IsMoveEffectRemoveSpeciesType(enum Move move, enum MoveEffect moveEffect, enum Type type)
{
    return (MoveHasAdditionalEffectSelf(move, moveEffect) && GetMoveArgType(move) == type);
}

bool32 MoveHasChargeTurnAdditionalEffect(enum Move move)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        if (GetMoveAdditionalEffectById(move, i)->timing == TIMING_EFFECT_CHARGE_TURN)
            return TRUE;
    }
    return FALSE;
}

bool32 MoveIsAffectedBySheerForce(enum Move move)
{
    u32 i;
    u32 numAdditionalEffects = GetMoveAdditionalEffectCount(move);
    for (i = 0; i < numAdditionalEffects; i++)
    {
        const struct AdditionalEffect *additionalEffect = GetMoveAdditionalEffectById(move, i);
        if ((additionalEffect->chance > 0) != additionalEffect->sheerForceOverride)
            return TRUE;
    }
    return FALSE;
}

bool32 CanMonParticipateInSkyBattle(struct Pokemon *mon)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    enum Ability ability = GetMonAbility(mon);

    bool32 hasLevitateAbility = HasLevitateAbility(ability);
    bool32 isFlyingType = GetSpeciesType(species, 0) == TYPE_FLYING || GetSpeciesType(species, 1) == TYPE_FLYING;
    bool32 monIsValidAndNotEgg = GetMonData(mon, MON_DATA_SPECIES) && !GetMonData(mon, MON_DATA_IS_EGG);

    if (monIsValidAndNotEgg)
    {
        if ((hasLevitateAbility || isFlyingType) && !gSpeciesInfo[species].isSkyBattleBanned)
            return TRUE;
    }
    return FALSE;
}

void GetBattlerTypes(enum BattlerId battler, bool32 ignoreTera, enum Type types[static 3])
{
    // Terastallization.
    bool32 isTera = GetActiveGimmick(battler) == GIMMICK_TERA;
    if (!ignoreTera && isTera)
    {
        enum Type teraType = GetBattlerTeraType(battler);
        if (teraType != TYPE_STELLAR)
        {
            types[0] = types[1] = types[2] = teraType;
            return;
        }
    }

    types[0] = gBattleMons[battler].types[0];
    types[1] = gBattleMons[battler].types[1];
    types[2] = gBattleMons[battler].types[2];

    // Roost.
    if (!isTera && gBattleMons[battler].volatiles.roostActive)
    {
        if (types[0] == TYPE_FLYING && types[1] == TYPE_FLYING)
            types[0] = types[1] = B_ROOST_PURE_FLYING >= GEN_5 ? TYPE_NORMAL : TYPE_MYSTERY;
        else if (types[0] == TYPE_FLYING)
            types[0] = TYPE_MYSTERY;
        else if (types[1] == TYPE_FLYING)
            types[1] = TYPE_MYSTERY;
    }
}

void RemoveBattlerType(enum BattlerId battler, enum Type type)
{
    u32 i;
    if (GetActiveGimmick(battler) == GIMMICK_TERA) // don't remove type if Terastallized
        return;
    for (i = 0; i < 3; i++)
    {
        if (*(u8 *)(&gBattleMons[battler].types[0] + i) == type)
            *(u8 *)(&gBattleMons[battler].types[0] + i) = TYPE_MYSTERY;
    }
}

void SetShellSideArmCategory(void)
{
    enum BattlerId battlerAtk, battlerDef;
    u32 attackerAtkStat;
    u32 targetDefStat;
    u32 attackerSpAtkStat;
    u32 targetSpDefStat;
    u8 statStage;
    u32 physical;
    u32 special;
    u32 power = GetMovePower(MOVE_SHELL_SIDE_ARM);

    // Don't run this check for Safari Battles. Because player's stats are zeroed out, this performs division by zero which previously would crash on certain emulators in Safari Zone.
    if (HasAnyBattleFlags(BATTLE_TYPE_SAFARI))
        return;

    for (battlerAtk = 0; battlerAtk < gBattlersCount; battlerAtk++)
    {
        attackerAtkStat = gBattleMons[battlerAtk].attack;
        statStage = gBattleMons[battlerAtk].statStages[STAT_ATK];
        attackerAtkStat *= gStatStageRatios[statStage][0];
        attackerAtkStat /= gStatStageRatios[statStage][1];

        attackerSpAtkStat = gBattleMons[battlerAtk].spAttack;
        statStage = gBattleMons[battlerAtk].statStages[STAT_SPATK];
        attackerSpAtkStat *= gStatStageRatios[statStage][0];
        attackerSpAtkStat /= gStatStageRatios[statStage][1];

        for (battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
        {
            if (battlerAtk == battlerDef)
                continue;

            targetDefStat = gBattleMons[battlerDef].defense;
            statStage = gBattleMons[battlerDef].statStages[STAT_DEF];
            targetDefStat *= gStatStageRatios[statStage][0];
            targetDefStat /= gStatStageRatios[statStage][1];
            if (targetDefStat == 0)
                targetDefStat = 1;

            physical = ((((2 * gBattleMons[battlerAtk].level / 5 + 2) * power * attackerAtkStat) / targetDefStat) / 50);

            targetSpDefStat = gBattleMons[battlerDef].spDefense;
            statStage = gBattleMons[battlerDef].statStages[STAT_SPDEF];
            targetSpDefStat *= gStatStageRatios[statStage][0];
            targetSpDefStat /= gStatStageRatios[statStage][1];
            if (targetSpDefStat == 0)
                targetSpDefStat = 1;

            special = ((((2 * gBattleMons[battlerAtk].level / 5 + 2) * power * attackerSpAtkStat) / targetSpDefStat) / 50);

            if ((physical > special) || (physical == special && RandomPercentage(RNG_SHELL_SIDE_ARM, 50)))
                gBattleStruct->shellSideArmCategory[battlerAtk][battlerDef] = DAMAGE_CATEGORY_PHYSICAL;
            else
                gBattleStruct->shellSideArmCategory[battlerAtk][battlerDef] = DAMAGE_CATEGORY_SPECIAL;
        }
    }
}

bool32 CanTargetPartner(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    return (IsDoubleBattle()
         && IsBattlerAlive(GetPartnerBattler(battlerDef))
         && battlerDef != GetPartnerBattler(battlerAtk));
}

bool32 IsBattlerUnaffectedByMove(enum BattlerId battler)
{
    return gBattleStruct->moveResultFlags[battler] & MOVE_RESULT_NO_EFFECT;
}

bool32 IsBattlerMoveResultSet(enum BattlerId battler, enum MoveResultFlags flag)
{
    return gBattleStruct->moveResultFlags[battler] & flag;
}

void AddBattlerMoveResultFlag(enum BattlerId battler, enum MoveResultFlags flag)
{
    gBattleStruct->moveResultFlags[battler] |= flag;
}

enum Type GetBattleMoveType(enum Move move)
{
    if (gMain.inBattle)
    {
        if (gBattleStruct->dynamicMoveType != TYPE_NONE)
            return gBattleStruct->dynamicMoveType;

        enum BattleMoveEffects effect = GetMoveEffect(move);
        if ((effect == EFFECT_BEAT_UP || effect == EFFECT_FUTURE_SIGHT)
         && GetConfig(B_UPDATED_MOVE_TYPES) < GEN_5)
            return TYPE_MYSTERY;
    }
    return GetMoveType(move);
}

void TryActivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty)
{
    if (gBattleStruct->battlerState[battler].sleepClauseEffectExempt)
    {
        gBattleStruct->battlerState[battler].sleepClauseEffectExempt = FALSE;
        return;
    }

    if (IsSleepClauseEnabled())
    {
        enum BattleSide side = GetBattlerSide(battler);
        struct SleepClause *monCausingSleepClause = &gBattleStruct->monCausingSleepClause[side];
        monCausingSleepClause->partyIndex = indexInParty;
        monCausingSleepClause->trainer = GetBattlerTrainer(battler);
    }
}

void TryDeactivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty)
{
    enum BattleSide side = GetBattlerSide(battler);
    struct SleepClause *monCausingSleepClause = &gBattleStruct->monCausingSleepClause[side];
    // If the Pokémon on the given side and trainer party at the given index in the party is the one causing Sleep Clause to be
    // active, set monCausingSleepClause->partyIndex = PARTY_SLOT_NONE, which means Sleep Clause is not active for the given side
    if (IsSleepClauseEnabled()
     && monCausingSleepClause->partyIndex == indexInParty
     && monCausingSleepClause->trainer == GetBattlerTrainer(battler))
    {
        monCausingSleepClause->partyIndex = PARTY_SLOT_NONE;
        monCausingSleepClause->trainer = MAX_BATTLE_TRAINERS;
    }
}

bool32 IsSleepClauseActiveForSide(enum BattleSide battlerSide)
{
    // If monCausingSleepClause[battlerSide].partyIndex == PARTY_SLOT_NONE, Sleep Clause is not active for the given side.
    // If monCausingSleepClause[battlerSide].partyIndex < PARTY_SIZE, it means it is storing the index of the mon that is causing Sleep Clause to be active,
    // from which it follows that Sleep Clause is active.
    return (IsSleepClauseEnabled() && (gBattleStruct->monCausingSleepClause[battlerSide].partyIndex < PARTY_SIZE));
}

bool32 IsSleepClauseEnabled(void)
{
    if (B_SLEEP_CLAUSE)
        return TRUE;
    if (FlagGet(B_FLAG_SLEEP_CLAUSE))
        return TRUE;
    return FALSE;
}

bool32 PlayerAndPartnerSharePartyMenu(void)
{
    if (AreMultiPartiesHalfTeams())
        return TRUE;

    if (gPartiesCount[B_TRAINER_PLAYER] <= MULTI_PARTY_SIZE
        && gPartiesCount[B_TRAINER_PARTNER] <= MULTI_PARTY_SIZE)
    {
        return TRUE;
    }

    return FALSE;
}

bool32 AreMultiPartiesHalfTeams(void)
{
    // Draft House always has one trainer per side and uses a temporary trainer ID.
    if (HasAnyBattleFlags(BATTLE_TYPE_DRAFT_HOUSE))
    {
        gSpecialVar_Result = FALSE;
        return FALSE;
    }

#if TESTING
    u8 *partySizes = gBattleTestRunnerState->data.partySizes;
    bool32 halfTeam = TRUE;

    if ((partySizes[B_TRAINER_PLAYER] && partySizes[B_TRAINER_PARTNER]
        && (partySizes[B_TRAINER_PLAYER] > MULTI_PARTY_SIZE || partySizes[B_TRAINER_PARTNER] > MULTI_PARTY_SIZE)))
    {
        halfTeam = FALSE;
    }
    if (partySizes[B_TRAINER_OPPONENT_A] && partySizes[B_TRAINER_OPPONENT_B]
        && (partySizes[B_TRAINER_OPPONENT_A] > MULTI_PARTY_SIZE || partySizes[B_TRAINER_OPPONENT_B] > MULTI_PARTY_SIZE))
    {
        halfTeam = FALSE;
    }

    if (halfTeam)
    {
        gSpecialVar_Result = TRUE;
        return TRUE;
    }
#else
    enum DifficultyLevel difficulty = GetCurrentDifficultyLevel();

    if (B_MULTI_HALF_TEAMS)
    {
        gSpecialVar_Result = TRUE;
        return TRUE;
    }

    if (!IsTrainerBattle())
    {
        gSpecialVar_Result = FALSE;
        return FALSE;
    }

    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_LINK_OPPONENT
     || (gTrainers[difficulty][TRAINER_BATTLE_PARAM.opponentA].multiTeamSize == MULTI_TEAM_SIZE_HALF)
     || (gTrainers[difficulty][TRAINER_BATTLE_PARAM.opponentB].multiTeamSize == MULTI_TEAM_SIZE_HALF))
    {
        gSpecialVar_Result = TRUE;
        return TRUE;
    }
#endif

    gSpecialVar_Result = FALSE;
    return FALSE;
}

bool32 IsPlayerMultiPartyFullTeam(void)
{
#if TESTING
    return (gBattleTestRunnerState->data.partySizes[B_TRAINER_PLAYER] == PARTY_SIZE);
#else
    u32 selectedCount = 0;
    for (enum PartySlot slot = PARTY_SLOT_0; slot < PARTY_SIZE; slot++)
    {
        if (gSelectedOrderFromParty[slot])
        {
            selectedCount++;
        }
    }

    if (selectedCount == 0)
    {
        gSpecialVar_Result = TRUE;
        return TRUE;
    }

    gSpecialVar_Result = gPartiesCount[B_TRAINER_PLAYER] <= selectedCount;
    return gSpecialVar_Result;
#endif
}

bool32 AreMultiPartiesFullTeams(void)
{
    bool32 result = !AreMultiPartiesHalfTeams();
    gSpecialVar_Result = result;
    return result;
}

void ClearDamageCalcResults(void)
{
    gBattleStruct->moveCategoryResolved = FALSE;
    gBattleStruct->trueAncientSplit = FALSE;
    memset(gBattleStruct->resolvedTargetCategories, DAMAGE_CATEGORY_NONE, sizeof(gBattleStruct->resolvedTargetCategories));
    for (enum BattlerId battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
    {
        gBattleStruct->moveDamage[battler] = 0;
        gBattleStruct->rubberBlubberHpLost[battler] = 0;
        gBattleStruct->innardsOutHpLost[battler] = 0;
        gBattleStruct->moveResultFlags[battler] = 0;
        gBattleStruct->passiveHpUpdate[battler] = 0;
        gSpecialStatuses[battler].criticalHit = FALSE;
        gSpecialStatuses[battler].damagedByAttack = FALSE;
        gBattleStruct->battlerState[battler].substituteBlocked = FALSE;
        gSpecialStatuses[battler].resultMessagePrinted = FALSE;
        gSpecialStatuses[battler].critMessagePrinted = FALSE;
        gSpecialStatuses[battler].protectMessagePrinted = FALSE;
        gSpecialStatuses[battler].mimeBoxActivated = FALSE;
        gSpecialStatuses[battler].berryReducedMessagePrinted = FALSE;
    }

    gBattleStruct->accumulatedDamage = 0;
    gBattleStruct->statusMoveFailed = FALSE;
    gBattleStruct->messagePrinted = FALSE;
    gBattleStruct->numSpreadTargets = 0;
    gBattleStruct->unableToUseMove = FALSE;
    gBattleStruct->attackAnimPlayed = FALSE;
    for (u32 battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
        gSpecialStatuses[battler].afterimageCritTargets = 0;
    gBattleStruct->accumulatedDamage = 0;
    gBattleStruct->maglevPolarityDamage = 0;
    gBattleStruct->noblesseObligeTargets = 0;
    gBattleStruct->overwhelmTargets = 0;
    if (gCurrentMove != MOVE_NONE)
        gBattleStruct->moldBreakerActive = IsMoldBreakerTypeAbility(gBattlerAttacker, GetBattlerAbility(gBattlerAttacker), gCurrentMove) || MoveIgnoresTargetAbility(gCurrentMove);
    else
        gBattleStruct->moldBreakerActive = FALSE;
}

bool32 DoesDestinyBondFail(enum BattlerId battler)
{
    return GetConfig(B_DESTINY_BOND_FAIL) >= GEN_7 && gBattleMons[battler].volatiles.destinyBond;
}

// This check has always to be the last in a condtion statement because of the recording of AI data.
bool32 IsMoveEffectBlockedByTarget(enum Ability ability)
{
    if (ability == ABILITY_SHIELD_DUST)
    {
        RecordAbilityBattle(gBattlerTarget, ability);
        return TRUE;
    }
    else if (GetBattlerHoldEffect(gBattlerTarget) == HOLD_EFFECT_COVERT_CLOAK)
    {
        RecordItemEffectBattle(gBattlerTarget, HOLD_EFFECT_COVERT_CLOAK);
        return TRUE;
    }

    return FALSE;
}

bool32 IsPursuitMove(enum BattlerId battler, enum Move move, enum Ability ability)
{
    if (GetMoveEffect(move) == EFFECT_PURSUIT)
        return TRUE;
    if (ability != ABILITY_RELENTLESS_CHASE)
        return FALSE;
    switch (GetBattlerMoveTargetType(battler, move))
    {
    case TARGET_SELECTED:
    case TARGET_SMART:
    case TARGET_DEPENDS:
    case TARGET_OPPONENT:
    case TARGET_RANDOM:
    case TARGET_BOTH:
    case TARGET_FOES_AND_ALLY:
    case TARGET_ALL_BATTLERS:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 SetTargetToNextPursuiter(enum BattlerId battlerDef)
{
    u32 i;
    for (i = gCurrentTurnActionNumber + 1; i < gBattlersCount; i++)
    {
        enum BattlerId battler = gBattlerByTurnOrder[i];
        if (gChosenActionByBattler[battler] == B_ACTION_USE_MOVE && IsPursuitMove(battler, GetBattlerChosenMove(battler), GetBattlerAbility(battler)) && IsBattlerAlive(battlerDef) && IsBattlerAlive(battler) && !IsBattlerAlly(battler, battlerDef) && ((B_PURSUIT_TARGET >= GEN_4 || gBattleStruct->moveTarget[battler] == battlerDef)))
        {
            gBattlerTarget = battler;
            return TRUE;
        }
    }
    return FALSE;
}

bool32 IsPursuitTargetSet(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (gBattleStruct->battlerState[battler].pursuitTarget)
            return TRUE;
    }
    return FALSE;
}

void ClearPursuitValues(void)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
        gBattleStruct->battlerState[i].pursuitTarget = FALSE;
    gBattleStruct->pursuitStoredSwitch = PARTY_SLOT_NONE;
}

void ClearPursuitValuesIfSet(enum BattlerId battler)
{
    if (gBattleStruct->battlerState[battler].pursuitTarget)
        ClearPursuitValues();
}

bool32 HasWeatherEffect(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        enum Ability ability = GetBattlerAbility(battler);
        switch (ability)
        {
        case ABILITY_CLOUD_NINE:
        case ABILITY_AIR_LOCK:
            return FALSE;
        default:
            break;
        }
    }

    return TRUE;
}

bool32 TrySwitchInEjectPack(enum EjectPackTiming timing)
{
    // Because sorting the battlers by speed takes lots of cycles, it's better to just check if any of the battlers has the Eject items.
    u32 ejectPackBattlers = 0;
    u32 numEjectPackBattlers = 0;

    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        if (gBattleMons[i].volatiles.tryEjectPack
         && IsBattlerAlive(i)
         && CanBattlerSwitch(i)
         && !IsBattlerInvolvedInSkyDrop(i)
         && GetBattlerHoldEffect(i) == HOLD_EFFECT_EJECT_PACK
         && gBattleMons[i].volatiles.semiInvulnerable != STATE_COMMANDER)
        {
            ejectPackBattlers |= 1u << i;
            numEjectPackBattlers++;
        }
    }

    if (numEjectPackBattlers == 0)
        return FALSE;

    enum BattlerId battlers[MAX_BATTLERS_COUNT] = {0, 1, 2, 3};
    if (numEjectPackBattlers > 1)
        SortBattlersBySpeed(battlers, FALSE);

    for (enum BattlerId i = 0; i < gBattlersCount; i++)
        gBattleMons[i].volatiles.tryEjectPack = FALSE;

    for (u32 i = 0; i < gBattlersCount; i++)
    {
        enum BattlerId battler = battlers[i];

        if (!(ejectPackBattlers & 1u << battler))
            continue;

        gBattleScripting.battler = battler;
        gLastUsedItem = gBattleMons[battler].item;
        if (timing != END_TURN)
        {
            BattleScriptCall(BattleScript_EjectPackActivates_SendReplacement);
        }
        else
        {
            gSpecialStatuses[battler].queuedSwitch = QUEUED_SWITCH_OPEN_PARTY_SCREEN;
            BattleScriptCall(BattleScript_EjectItemActivates);
        }
        gAiLogicData->ejectPackSwitch = TRUE;
        return TRUE;
    }

    return FALSE;
}

bool32 TryScaredyMawSwitch(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (!gBattleMons[battler].volatiles.scaredyMawPending)
            continue;
        gBattleMons[battler].volatiles.scaredyMawPending = FALSE;
        if (!IsBattlerAlive(battler) || GetBattlerAbility(battler) != ABILITY_SCAREDY_MAW || !CanBattlerSwitch(battler))
            continue;
        gBattleScripting.battler = gBattlerAbility = battler;
        gLastUsedAbility = ABILITY_SCAREDY_MAW;
        gBattleStruct->battlerState[battler].forcedSwitch = FALSE;
        gBattleStruct->eventState.switchIn = 0;
        BattleScriptCall(BattleScript_EmergencyExitSendReplacement);
        return TRUE;
    }
    return FALSE;
}

bool32 EmergencyExitCanBeTriggered(enum BattlerId battler, enum Ability ability)
{
    if (ability != ABILITY_EMERGENCY_EXIT && ability != ABILITY_WIMP_OUT)
        return FALSE;

    bool32 crossedThreshold = gBattleStruct->battlerState[battler].wasAboveQuarterHp
        && gBattleMons[battler].hp <= gBattleMons[battler].maxHP / 4;
    return IsBattlerAlive(battler)
        && !IsPursuitTargetSet()
        && (CanBattlerSwitch(battler) || !IsTrainerBattle())
        && (crossedThreshold || gSpecialStatuses[battler].shellBellEmergencyExit)
        && gBattleMons[battler].volatiles.semiInvulnerable != STATE_SKY_DROP_TARGET;
}

bool32 TryTriggerSymbiosis(enum BattlerId battler, u32 ally)
{
    return GetBattlerAbility(ally) == ABILITY_SYMBIOSIS
        && gBattleMons[battler].item == ITEM_NONE
        && gBattleMons[ally].item != ITEM_NONE
        && CanBattlerGetOrLoseItem(battler, ally, gBattleMons[ally].item)
        && CanBattlerGetOrLoseItem(ally, battler, gBattleMons[ally].item)
        && IsBattlerAlive(battler)
        && IsBattlerAlive(ally);
}

// itemId represents the item that was removed, not the item being given.
bool32 TrySymbiosis(enum BattlerId battler, enum Item itemId, const u8 *nextInstr)
{
    if (GetItemHoldEffect(itemId) != HOLD_EFFECT_EJECT_BUTTON
     && GetItemHoldEffect(itemId) != HOLD_EFFECT_EJECT_PACK
     && (GetConfig(B_SYMBIOSIS_GEMS) < GEN_7 || !(gSpecialStatuses[battler].gemBoost))
     && !gSpecialStatuses[battler].berryReduced //Fling and damage-reducing berries are handled separately.
     && TryTriggerSymbiosis(battler, GetPartnerBattler(battler)))
    {
        BestowItem(GetPartnerBattler(battler), battler);
        gLastUsedAbility = gBattleMons[GetPartnerBattler(battler)].ability;
        gEffectBattler = battler;
        gBattleScripting.battler = gBattlerAbility = GetPartnerBattler(battler);
        if (nextInstr == NULL)
            BattleScriptPushCursor();
        else
            BattleScriptPush(nextInstr);
        gBattlescriptCurrInstr = BattleScript_SymbiosisActivates;
        return TRUE;
    }
    return FALSE;
}

// Used by Bestow and Symbiosis to take an item from one battler and give to another.
void BestowItem(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    gLastUsedItem = gBattleMons[battlerAtk].item;

    gBattleMons[battlerAtk].item = ITEM_NONE;
    BtlController_EmitSetMonData(battlerAtk, B_COMM_TO_CONTROLLER, REQUEST_HELDITEM_BATTLE, 0, sizeof(gBattleMons[battlerAtk].item), &gBattleMons[battlerAtk].item);
    MarkBattlerForControllerExec(battlerAtk);
    CheckSetUnburden(battlerAtk);

    gBattleMons[battlerDef].item = gLastUsedItem;
    BtlController_EmitSetMonData(battlerDef, B_COMM_TO_CONTROLLER, REQUEST_HELDITEM_BATTLE, 0, sizeof(gBattleMons[battlerDef].item), &gBattleMons[battlerDef].item);
    MarkBattlerForControllerExec(battlerDef);
    gBattleMons[battlerDef].volatiles.unburdenActive = FALSE;
}

#define UNPACK_VOLATILE_GETTERS(_enum, _fieldName, _typeMaxValue, ...) case _enum: return gBattleMons[battler].volatiles._fieldName;

// Gets the value of a volatile status flag for a certain battler
// Primarily used for the debug menu and scripts. Outside of it explicit references are preferred
// Uses Arm because there is a compiler bug when it tries to compile in thumb
ARM_FUNC u32 GetBattlerVolatile(enum BattlerId battler, enum Volatile _volatile)
{
    switch (_volatile)
    {
    VOLATILE_DEFINITIONS(UNPACK_VOLATILE_GETTERS)
    /* Expands to:
    case VOLATILE_CONFUSION:
        return gBattleMons[battler].volatiles.confusionTimer;
    */
    default: // Invalid volatile status
        return 0;
    }
}

#define UNPACK_VOLATILE_SETTERS(_enum, _fieldName, _typeMaxValue, ...) case _enum: gBattleMons[battler].volatiles._fieldName = min(GET_VOLATILE_MAXIMUM(_typeMaxValue), newValue); break;

// Sets the value of a volatile status flag for a certain battler
// Primarily used for the debug menu and scripts. Outside of it explicit references are preferred
void SetMonVolatile(enum BattlerId battler, enum Volatile _volatile, u32 newValue)
{
    switch (_volatile)
    {
        VOLATILE_DEFINITIONS(UNPACK_VOLATILE_SETTERS)
        /* Expands to:
    case VOLATILE_CONFUSION:
            gBattleMons[battler].volatiles.confusionTimer = min(MAX_BITS(3), newValue);
            break;
        */
    default: // Invalid volatile status
            return;
    }
}

bool32 ItemHealMonVolatile(enum BattlerId battler, enum Item itemId)
{
    bool32 statusChanged = FALSE;
    const u8 *effect = GetItemEffect(itemId);
    if (effect[3] & ITEM3_STATUS_ALL)
    {
        statusChanged = (gBattleMons[battler].volatiles.infatuation || gBattleMons[battler].volatiles.confusionTimer > 0);
        gBattleMons[battler].volatiles.infatuation = 0;
        gBattleMons[battler].volatiles.confusionTimer = 0;
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_CONFUSION;
    }
    else if (effect[0] & ITEM0_INFATUATION)
    {
        statusChanged = !!gBattleMons[battler].volatiles.infatuation;
        gBattleMons[battler].volatiles.infatuation = 0;
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_INFATUATION;
    }
    else if (effect[3] & ITEM3_CONFUSION)
    {
        statusChanged = (gBattleMons[battler].volatiles.confusionTimer > 0);
        gBattleMons[battler].volatiles.confusionTimer = 0;
        gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_CURED_CONFUSION;
    }

    return statusChanged;
}

// Hazards are added to a queue and applied based in order (FIFO)
void PushHazardTypeToQueue(enum BattleSide side, enum Hazards hazardType)
{
    if (!IsHazardOnSide(side, hazardType))
        gBattleStruct->hazardsQueue[side][gBattleStruct->numHazards[side]++] = hazardType;
}

void SetSpikesLayer(enum BattleSide side, u32 amount)
{
    if (!IsHazardOnSide(side, HAZARDS_SPIKES)) // Add only once to the queue
        PushHazardTypeToQueue(side, HAZARDS_SPIKES);
    gSideTimers[side].spikesAmount += amount;
}

void SetToxicSpikesLayer(enum BattleSide side, u32 amount)
{
    if (gSideTimers[side].toxicSpikesAmount == 0) // Add only once to the queue
        PushHazardTypeToQueue(side, HAZARDS_TOXIC_SPIKES);
    gSideTimers[side].toxicSpikesAmount += amount;
}

bool32 IsHazardOnSide(enum BattleSide side, enum Hazards hazardType)
{
    if (gBattleStruct->numHazards[side] == 0)
        return FALSE;
    for (u32 i = 0; i < HAZARDS_MAX_COUNT; i++)
    {
        if (gBattleStruct->hazardsQueue[side][i] == hazardType
         || (hazardType == HAZARDS_STICKY_WEB && gBattleStruct->hazardsQueue[side][i] == HAZARDS_MALIGNED_WEB))
            return TRUE;
    }
    return FALSE;
}

bool32 AreAnyHazardsOnSide(enum BattleSide side)
{
    return gBattleStruct->numHazards[side] > 0;
}

bool32 IsHazardOnSideAndClear(enum BattleSide side, enum Hazards hazardType)
{
    for (u32 i = 0; i < HAZARDS_MAX_COUNT; i++)
    {
        if (gBattleStruct->hazardsQueue[side][i] == hazardType)
        {
            gBattleStruct->hazardsQueue[side][i] = HAZARDS_NONE;
            if (hazardType == HAZARDS_SPIKES)
                gSideTimers[side].spikesAmount = 0;
            else if (hazardType == HAZARDS_TOXIC_SPIKES)
                gSideTimers[side].toxicSpikesAmount = 0;
            else if (hazardType == HAZARDS_FRIGID_SPIKES)
                gSideTimers[side].frigidSpikesAmount = 0;
            return TRUE;
        }
    }
    return FALSE;
}

void RemoveHazardFromField(enum BattleSide side, enum Hazards hazardType)
{
    u32 i;
    for (i = 0; i < HAZARDS_MAX_COUNT; i++)
    {
        if (gBattleStruct->hazardsQueue[side][i] == hazardType)
        {
            gBattleStruct->hazardsQueue[side][i] = HAZARDS_NONE;
            gBattleStruct->numHazards[side]--;
            if (hazardType == HAZARDS_SPIKES)
                gSideTimers[side].spikesAmount = 0;
            else if (hazardType == HAZARDS_TOXIC_SPIKES)
                gSideTimers[side].toxicSpikesAmount = 0;
            else if (hazardType == HAZARDS_FRIGID_SPIKES)
                gSideTimers[side].frigidSpikesAmount = 0;
            break;
        }
    }
    while (i < HAZARDS_MAX_COUNT)
    {
        if (i + 1 == HAZARDS_MAX_COUNT)
        {
            gBattleStruct->hazardsQueue[side][i] = HAZARDS_NONE;
            break;
        }
        gBattleStruct->hazardsQueue[side][i] = gBattleStruct->hazardsQueue[side][i+1];
        i++;
    }
}

static bool32 IsBattlerWeatherAffectedTemp(enum HoldEffect holdEffect, u32 weather, enum BattleWeather moveAffectedByWeather)
{
    if (weather & (B_WEATHER_SUN | B_WEATHER_RAIN) && holdEffect == HOLD_EFFECT_UTILITY_UMBRELLA)
        return FALSE;

    if (weather == B_WEATHER_NONE || !(GetBattleWeather(gBattleWeather) == moveAffectedByWeather))
        return FALSE;

    return TRUE;
}

enum TwoTurnMoveActivation GetTwoTurnMoveActivation(struct BattleCalcValues *cv, u32 weather)
{
    if (cv->abilities[cv->battlerAtk] == ABILITY_TIME_DOMINUS)
        return ACTIVATION_TIME_DOMINUS;
    u32 attackerWeather = GetAttackerWeather(cv->holdEffects[cv->battlerAtk], cv->abilities[cv->battlerAtk], weather);

    if (cv->moveEffect == EFFECT_SKY_DROP)
        return ACTIVATION_NEXT_TURN;

    if (attackerWeather != B_WEATHER_NONE)
    {
        enum BattleWeather moveAffectedByWeather = GetTwoTurnMoveWeather(cv->move);
        enum BattleWeather weatherType = gBattleWeatherInfo[GetBattleWeather(weather)].type;
        enum BattleWeather attackerWeatherType = gBattleWeatherInfo[GetBattleWeather(attackerWeather)].type;

        if (attackerWeatherType == weatherType && weatherType == moveAffectedByWeather && IsBattlerWeatherAffectedTemp(cv->holdEffects[cv->battlerAtk], weather, moveAffectedByWeather))
            return ACTIVATION_WEATHER;

        if (attackerWeatherType == moveAffectedByWeather)
            return ACTIVATION_MEGA_SOL;
    }

    if (cv->holdEffects[cv->battlerAtk] == HOLD_EFFECT_POWER_HERB)
    {
        return ACTIVATION_POWER_HERB;
    }

    return ACTIVATION_NEXT_TURN;
}

static bool32 CanMoveSkipAccuracyCheck(enum BattlerId battlerAtk, enum Move move)
{
    return MoveAlwaysHitsOnSameType(move) && IS_BATTLER_OF_TYPE(battlerAtk, GetMoveType(move));
}

bool32 CanMoveSkipAccuracyCalc(struct BattleCalcValues *cv, u32 weather, enum ResultOption option)
{
    bool32 effect = FALSE;
    enum BattlerId battlerAtk = cv->battlerAtk;
    enum BattlerId battlerDef = cv->battlerDef;
    enum Ability ability = ABILITY_NONE;
    enum BattlerId abilityBattler = battlerAtk;
    enum BattleMoveEffects moveEffect = GetMoveEffect(cv->move);
    bool32 shouldAvoidSkyDropBattlers = (moveEffect != EFFECT_SKY_DROP && IsBattlerInvolvedInSkyDrop(battlerDef));

    if (gBattleMons[battlerAtk].volatiles.battlerWithSureHit == battlerDef + 1
     || CanMoveSkipAccuracyCheck(battlerAtk, cv->move)
     || gBattleMons[battlerDef].volatiles.glaiveRush)
    {
        effect = TRUE;
    }
    else if (((cv->abilities[battlerAtk] == ABILITY_MENTAL_MASTER)
           || (cv->abilities[battlerAtk] == ABILITY_QUANTUM_THOUGHT && !IsBattleMoveStatus(cv->move))
           || (cv->abilities[battlerAtk] == ABILITY_FISTS_OF_FURY && IsPunchingMove(cv->move)))
          && IsBattlerAlive(battlerDef)
          && !IsSemiInvulnerable(battlerDef, CHECK_ALL))
    {
        effect = TRUE;
        ability = cv->abilities[battlerAtk];
    }
    else if ((HasCanopyAllyType(battlerAtk, cv->abilities[battlerAtk], TYPE_DARK) && !IsBattleMoveStatus(cv->move))
          || (cv->abilities[battlerAtk] == ABILITY_OTHERWORDLY && gBattleMons[battlerDef].volatiles.infatuation)
          || cv->abilities[battlerAtk] == ABILITY_HYPNOTIST
          || IsPiercingHornMove(cv->abilities[battlerAtk], cv->move)
          || (cv->abilities[battlerAtk] == ABILITY_SNOW_SIREN && (weather & B_WEATHER_SNOW) && IsSoundMove(cv->move))
          || (cv->abilities[battlerAtk] == ABILITY_SPACE_DOMINUS && !IsBattleMoveStatus(cv->move)))
    {
        effect = TRUE;
        ability = cv->abilities[battlerAtk];
    }
    else if (cv->abilities[battlerAtk] == ABILITY_NO_GUARD
          && gBattleMons[battlerDef].volatiles.semiInvulnerable != STATE_COMMANDER
          && !shouldAvoidSkyDropBattlers)
    {
        effect = TRUE;
        ability = ABILITY_NO_GUARD;
        abilityBattler = battlerAtk;
    }
    else if (cv->abilities[battlerDef] == ABILITY_NO_GUARD && !shouldAvoidSkyDropBattlers)
    {
        effect = TRUE;
        ability = ABILITY_NO_GUARD;
        abilityBattler = battlerDef;
    }
    // If the target is under the effects of Telekinesis, and the move isn't a OH-KO move, move hits.
    else if (gBattleMons[battlerDef].volatiles.telekinesis
          && !IsSemiInvulnerable(battlerDef, CHECK_ALL)
          && moveEffect != EFFECT_OHKO)
    {
        effect = TRUE;
    }
    else if (gBattleStruct->battlerState[battlerDef].pursuitTarget)
    {
        effect = TRUE;
    }
    else if (B_MINIMIZE_DMG_ACC >= GEN_6
     && gBattleMons[battlerDef].volatiles.minimize
     && MoveIncreasesPowerToMinimizedTargets(cv->move))
    {
        effect = TRUE;
    }
    else if (!cv->skipFieldAccuracyAbilities
          && (cv->abilities[battlerAtk] == ABILITY_ABYSSAL_SHOCK
           || cv->abilities[GetPartnerBattler(battlerAtk)] == ABILITY_ABYSSAL_SHOCK)
          && (gBattleMons[battlerDef].status1 & STATUS1_PARALYSIS)
          && !IsBattlerAlly(battlerAtk, battlerDef)
          && !IsSemiInvulnerable(battlerDef, CHECK_ALL)
          && GetAbyssalShockBattler(battlerAtk, cv->abilities) < MAX_BATTLERS_COUNT)
    {
        effect = TRUE;
        ability = ABILITY_ABYSSAL_SHOCK;
        abilityBattler = GetAbyssalShockBattler(battlerAtk, cv->abilities);
    }
    else if (GetMoveAccuracy(cv->move) == 0)
    {
        effect = TRUE;
    }
    else if (GetBattleMoveType(cv->move) == TYPE_WATER && IsBattlerAlive(battlerDef)
          && !IsSemiInvulnerable(battlerDef, CHECK_ALL)
          && GetSeaHeraldBattler(battlerAtk, TYPE_WATER, cv->abilities) < MAX_BATTLERS_COUNT)
    {
        effect = TRUE;
        ability = ABILITY_SEA_HERALD;
        abilityBattler = GetSeaHeraldBattler(battlerAtk, TYPE_WATER, cv->abilities);
    }
    else
    {
        u32 attackerWeather = GetAttackerWeather(cv->holdEffects[battlerAtk], cv->abilities[battlerAtk], weather);

        if ((attackerWeather & B_WEATHER_RAIN) && cv->abilities[battlerAtk] == ABILITY_TIDAL_RULER && GetBattleMoveType(cv->move) == TYPE_WATER)
        {
            effect = TRUE;
            ability = ABILITY_TIDAL_RULER;
        }
        else if ((attackerWeather & B_WEATHER_RAIN) && MoveAlwaysHitsInRain(cv->move))
            effect = TRUE;
        else if ((attackerWeather & B_WEATHER_ICY_ANY) && MoveAlwaysHitsInHailSnow(cv->move))
            effect = TRUE;
    }

    if (ability != ABILITY_NONE && option == RUN_SCRIPT)
        RecordAbilityBattle(abilityBattler, ability);

    return effect;
}

u32 GetAbyssalShockBattler(enum BattlerId battler, const enum Ability *abilities)
{
    if (abilities[battler] == ABILITY_ABYSSAL_SHOCK && IsBattlerPresent(battler))
        return battler;
    enum BattlerId partner = GetPartnerBattler(battler);
    if (abilities[partner] == ABILITY_ABYSSAL_SHOCK && IsBattlerPresent(partner))
        return partner;
    return MAX_BATTLERS_COUNT;
}

static __attribute__((noinline)) u32 ApplyFieldAccuracyAbilities(struct BattleCalcValues *cv, u32 calc)
{
    enum BattlerId battlerAtk = cv->battlerAtk;
    enum BattlerId battlerDef = cv->battlerDef;
    // Skip field scans entirely when the move's ability context has no holder.
    // This path also serves the AI's repeated damage and accuracy forecasts.
    if ((cv->abilities[B_BATTLER_0] == ABILITY_DARKENED_SKIES
      || cv->abilities[B_BATTLER_1] == ABILITY_DARKENED_SKIES
      || cv->abilities[B_BATTLER_2] == ABILITY_DARKENED_SKIES
      || cv->abilities[B_BATTLER_3] == ABILITY_DARKENED_SKIES)
     && !IS_BATTLER_OF_TYPE(battlerAtk, TYPE_GHOST)
     && !IS_BATTLER_OF_TYPE(battlerAtk, TYPE_DARK)
     && !IS_BATTLER_OF_TYPE(battlerAtk, TYPE_FLYING))
    {
        for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
        {
            if (battler != battlerAtk && cv->abilities[battler] == ABILITY_DARKENED_SKIES && IsBattlerPresent(battler))
            {
                calc = calc * 3 / 4;
                break;
            }
        }
    }
    if ((cv->abilities[battlerAtk] == ABILITY_ABYSSAL_SHOCK
      || cv->abilities[GetPartnerBattler(battlerAtk)] == ABILITY_ABYSSAL_SHOCK)
     && !IsBattlerAlly(battlerAtk, battlerDef)
     && GetAbyssalShockBattler(battlerAtk, cv->abilities) < MAX_BATTLERS_COUNT)
        calc = calc * 3 / 2;

    return calc;
}

u32 ApplySwiftSkitterAccuracy(enum BattlerId attacker, enum BattlerId defender, u32 accuracy)
{
    u32 attackerHeight = max(1, GetSpeciesHeight(gBattleMons[attacker].species));
    u32 height = GetSpeciesHeight(gBattleMons[defender].species);
    if (height >= attackerHeight)
        return accuracy;
    u32 bonus = min(attackerHeight, 2 * (attackerHeight - height));
    return accuracy * (2 * attackerHeight) / (2 * attackerHeight + bonus);
}

u32 GetTotalAccuracy(struct BattleCalcValues *cv, u32 weather)
{
    s32 buff, accStage, evasionStage;

    enum BattlerId battlerAtk = cv->battlerAtk;
    enum BattlerId battlerDef = cv->battlerDef;

    gPotentialItemEffectBattler = battlerDef;

    accStage = gBattleMons[battlerAtk].statStages[STAT_ACC];
    evasionStage = gBattleMons[battlerDef].statStages[STAT_EVASION];
    if (cv->abilities[battlerDef] == ABILITY_TANGLED_FEET
     && (gBattleMons[battlerDef].volatiles.confusionTimer || (gBattleMons[battlerDef].status1 & STATUS1_ANY)))
        evasionStage = min(evasionStage + 1, MAX_STAT_STAGE);

    if (evasionStage != DEFAULT_STAT_STAGE
     && (HasUnawareAbility(cv->abilities[battlerAtk])
      || cv->abilities[battlerAtk] == ABILITY_KEEN_EYE
      || HasMindsEyeAbility(cv->abilities[battlerAtk])
      || (GetConfig(B_ILLUMINATE_EFFECT) >= GEN_9 && cv->abilities[battlerAtk] == ABILITY_ILLUMINATE)))
        evasionStage = DEFAULT_STAT_STAGE;
    if (evasionStage != DEFAULT_STAT_STAGE && MoveIgnoresDefenseEvasionStages(cv->move))
        evasionStage = DEFAULT_STAT_STAGE;
    if (accStage != DEFAULT_STAT_STAGE && HasUnawareAbility(cv->abilities[battlerDef]))
        accStage = DEFAULT_STAT_STAGE;

    if (gBattleMons[battlerDef].volatiles.foresight || gBattleMons[battlerDef].volatiles.miracleEye)
        buff = accStage;
    else
        buff = accStage + DEFAULT_STAT_STAGE - evasionStage;

    if (buff < MIN_STAT_STAGE)
        buff = MIN_STAT_STAGE;
    if (buff > MAX_STAT_STAGE)
        buff = MAX_STAT_STAGE;

    u32 moveAcc = GetMoveAccuracy(cv->move);
    u32 attackerWeather = GetAttackerWeather(cv->holdEffects[battlerAtk], cv->abilities[battlerAtk], weather);

    // Check Thunder and Hurricane on sunny weather.
    if ((attackerWeather & B_WEATHER_SUN) && MoveHas50AccuracyInSun(cv->move))
        moveAcc = 50;
    // Check Wonder Skin.
    if (cv->abilities[battlerDef] == ABILITY_WONDER_SKIN && IsBattleMoveStatus(cv->move) && moveAcc > 50)
        moveAcc = 50;

    if (cv->abilities[battlerAtk] == ABILITY_BIG_PECKS
     && GetBattleMoveType(cv->move) == TYPE_FLYING && IsBattleMovePhysical(cv->move))
        moveAcc = moveAcc * 3 / 2;

    u32 calc = gAccuracyStageRatios[buff].dividend * moveAcc;
    calc /= gAccuracyStageRatios[buff].divisor;

    // Attacker's ability
    switch (cv->abilities[battlerAtk])
    {
    case ABILITY_DIZZYING_DANCE:
        if (HasApexRawStatBoost(battlerAtk, ABILITY_DIZZYING_DANCE, STAT_ACC))
            calc *= 2;
        break;
    case ABILITY_COMPOUND_EYES:
    case ABILITY_PSISIGHT:
        calc = (calc * 130) / 100; // 1.3 compound eyes boost
        break;
    case ABILITY_VICTORY_STAR:
        calc = (calc * 110) / 100; // 1.1 victory star boost
        break;
    case ABILITY_HUSTLE:
        if (IsBattleMovePhysical(cv->move))
            calc = (calc * 80) / 100; // 1.2 hustle loss
        break;
    default:
        break;
    }

    // Target's ability
    switch (cv->abilities[battlerDef])
    {
    case ABILITY_DIZZYING_DANCE:
        if (HasApexRawStatBoost(battlerDef, ABILITY_DIZZYING_DANCE, STAT_EVASION))
            calc /= 2;
        break;
    case ABILITY_SWIFT_SKITTER:
        calc = ApplySwiftSkitterAccuracy(battlerAtk, battlerDef, calc);
        break;
    case ABILITY_CANOPYS_SHADOW:
        if (HasCanopyAllyType(battlerDef, cv->abilities[battlerDef], TYPE_GRASS))
            calc /= 2;
        break;
    case ABILITY_SLIPSTREAM:
        if (gSideStatuses[GetBattlerSide(battlerDef)] & SIDE_STATUS_TAILWIND)
            calc = calc * 100 / 133;
        break;
    case ABILITY_OMNIMOVEMENT:
        if (!IsMoveMakingContact(battlerAtk, battlerDef, cv->abilities[battlerAtk], cv->holdEffects[battlerAtk], cv->move))
            calc = calc * 80 / 100;
        break;
    case ABILITY_SAND_VEIL:
        if (attackerWeather & B_WEATHER_SANDSTORM)
            calc = (calc * 80) / 100; // 1.2 sand veil loss
        break;
    case ABILITY_FROSTED_FUR:
        if (weather & B_WEATHER_SNOW)
            calc = (calc * 80) / 100;
        break;
    case ABILITY_SNOW_CLOAK:
    case ABILITY_SNOW_SIREN:
        if (attackerWeather & B_WEATHER_ICY_ANY)
            calc = (calc * 80) / 100; // 1.2 snow cloak loss
        break;
    case ABILITY_MIMICRY:
        if (gFieldTimers.terrain != B_TERRAIN_NONE)
            calc = calc * 2 / 3;
        break;
    default:
        break;
    }

    // Attacker's ally's ability
    enum BattlerId atkAlly = GetPartnerBattler(battlerAtk);
    switch (cv->abilities[atkAlly])
    {
    case ABILITY_VICTORY_STAR:
        if (IsBattlerAlive(atkAlly))
            calc = (calc * 110) / 100; // 1.1 ally's victory star boost
        break;
    default:
        break;
    }

    if (MoveDecreasesAccIfUserNotSameType(cv->move) && !IS_BATTLER_OF_TYPE(battlerAtk, GetBattleMoveType(cv->move)))
        calc = (calc * 90) / 100;

    if (!cv->skipFieldAccuracyAbilities)
        calc = ApplyFieldAccuracyAbilities(cv, calc);

    // Attacker's hold effect
    switch (cv->holdEffects[battlerAtk])
    {
    case HOLD_EFFECT_WIDE_LENS:
        calc = (calc * (100 + GetBattlerHoldEffectParam(battlerAtk))) / 100;
        break;
    case HOLD_EFFECT_ZOOM_LENS:
        if (HasBattlerActedThisTurn(battlerDef) && !BattlerJustSwitchedIn(battlerDef))
            calc = (calc * (100 + GetBattlerHoldEffectParam(battlerAtk))) / 100;
        break;
    default:
        break;
    }

    // Target's hold effect
    switch (cv->holdEffects[battlerDef])
    {
    case HOLD_EFFECT_EVASION_UP:
        calc = (calc * (100 - GetBattlerHoldEffectParam(battlerDef))) / 100;
        break;
    default:
        break;
    }

    if (gBattleStruct->battlerState[battlerAtk].usedMicleBerry)
        calc = (calc * 120) / 100;  // 20% acc boost

    if (gFieldStatuses & STATUS_FIELD_GRAVITY)
        calc = (calc * 5) / 3; // 1.66 Gravity acc boost

    if (weather & B_WEATHER_FOG)
        calc = (calc * 60) / 100; // modified by 3/5

    if (cv->abilities[battlerDef] == ABILITY_DREAMS_OF_BEAUTY && (gBattleMons[battlerDef].status1 & STATUS1_SLEEP))
        calc /= 2;
    return calc;
}

bool32 DoesOHKOMoveMissTarget(struct BattleCalcValues *cv)
{
    enum OHKOResult {
        NO_HIT,
        CALC_ACC,
        SURE_HIT,
    };

    if (gBattleMons[cv->battlerDef].level > gBattleMons[cv->battlerAtk].level)
    {
        AddBattlerMoveResultFlag(cv->battlerDef, MOVE_RESULT_ONE_HIT_KO_NO_AFFECT);
        return TRUE;
    }

    if (cv->abilities[cv->battlerDef] == ABILITY_STURDY)
    {
        AddBattlerMoveResultFlag(cv->battlerDef, MOVE_RESULT_ONE_HIT_KO_STURDY);
        return TRUE;
    }

    enum OHKOResult lands = NO_HIT;

    if (gBattleMons[cv->battlerDef].volatiles.glaiveRush
     || gBattleMons[cv->battlerAtk].volatiles.battlerWithSureHit == cv->battlerDef + 1
     || IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_NO_GUARD)
     || IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_SPACE_DOMINUS)
     || HasCanopyAllyType(cv->battlerAtk, cv->abilities[cv->battlerAtk], TYPE_DARK)
     || (IsPiercingHornMove(cv->abilities[cv->battlerAtk], cv->move)
      && IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_PIERCING_HORN))
     || IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_HYPNOTIST)
     || (cv->abilities[cv->battlerAtk] == ABILITY_OTHERWORDLY && gBattleMons[cv->battlerDef].volatiles.infatuation
      && IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_OTHERWORDLY))
     || (IsBattlerAlive(cv->battlerDef) && !IsSemiInvulnerable(cv->battlerDef, CHECK_ALL)
      && (IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_QUANTUM_THOUGHT)
       || IsAbilityAndRecord(cv->battlerAtk, cv->abilities[cv->battlerAtk], ABILITY_MENTAL_MASTER)))
     || IsAbilityAndRecord(cv->battlerDef, cv->abilities[cv->battlerDef], ABILITY_NO_GUARD))
    {
        lands = SURE_HIT;
    }
    else
    {
        lands = CALC_ACC;
    }

    if (lands == CALC_ACC)
    {
        u32 odds = GetMoveAccuracy(cv->move) + (gBattleMons[cv->battlerAtk].level - gBattleMons[cv->battlerDef].level);
        if (MoveDecreasesAccIfUserNotSameType(cv->move) && !IS_BATTLER_OF_TYPE(cv->battlerAtk, GetBattleMoveType(cv->move)))
            odds -= 10;
        if (RandomPercentage(RNG_ACCURACY, odds) && gBattleMons[cv->battlerAtk].level >= gBattleMons[cv->battlerDef].level)
            lands = SURE_HIT;
    }

    if (lands == SURE_HIT)
    {
        AddBattlerMoveResultFlag(cv->battlerDef, MOVE_RESULT_ONE_HIT_KO_NO_AFFECT);
        return FALSE;
    }

    return TRUE;
}

bool32 DoesMoveMissTarget(struct BattleCalcValues *cv)
{
    if (GetMoveEffect(cv->move) == EFFECT_OHKO)
        return DoesOHKOMoveMissTarget(cv);

    u32 weather = GetWeather();

    if (CanMoveSkipAccuracyCalc(cv, weather, RUN_SCRIPT))
        return FALSE;

    u32 accuracy = GetTotalAccuracy(cv, weather);

    return !RandomPercentage(RNG_ACCURACY, accuracy);
}

bool32 IsSemiInvulnerable(enum BattlerId battler, enum SemiInvulnerableExclusion excludeCommander)
{
    if (gBattleMons[battler].volatiles.semiInvulnerable == STATE_COMMANDER)
        return excludeCommander != EXCLUDE_COMMANDER;
    return gBattleMons[battler].volatiles.semiInvulnerable != STATE_NONE;
}

static bool32 CanBreakThroughSemiInvulnerablityInternal(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move, enum SemiInvulnerableState state)
{
    if (state != STATE_COMMANDER)
    {
        if (CanMoveSkipAccuracyCheck(battlerAtk, move))
            return TRUE;
        if (abilityAtk == ABILITY_NO_GUARD || abilityDef == ABILITY_NO_GUARD)
            return TRUE;
        if (gBattleMons[battlerAtk].volatiles.battlerWithSureHit == battlerDef + 1)
            return TRUE;
    }

    switch (state)
    {
    case STATE_UNDERGROUND:
        return MoveDamagesUnderground(move);
    case STATE_UNDERWATER:
        return MoveDamagesUnderWater(move);
    case STATE_ON_AIR:
    case STATE_SKY_DROP_ATTACKER:
    case STATE_SKY_DROP_TARGET:
        return MoveDamagesAirborne(move) || MoveDamagesAirborneDoubleDamage(move);
    case STATE_PHANTOM_FORCE:
        return FALSE;
    case STATE_COMMANDER:
        return GetMoveEffect(move) == EFFECT_TRANSFORM;
    case STATE_NONE:
    case SEMI_INVULNERABLE_COUNT:
        return TRUE;
    }

    return FALSE;
}

bool32 CanBreakThroughSemiInvulnerablity(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move)
{
    return CanBreakThroughSemiInvulnerablityInternal(battlerAtk, battlerDef, abilityAtk, abilityDef, move, gBattleMons[battlerDef].volatiles.semiInvulnerable);
}

bool32 BreaksThroughSemiInvulnerableState(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move, enum SemiInvulnerableState state)
{
    return CanBreakThroughSemiInvulnerablityInternal(battlerAtk, battlerDef, abilityAtk, abilityDef, move, state);
}

bool32 IsBattlerOnAir(enum BattlerId battler)
{
    switch (gBattleMons[battler].volatiles.semiInvulnerable)
    {
    case STATE_ON_AIR:
    case STATE_SKY_DROP_ATTACKER:
    case STATE_SKY_DROP_TARGET:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 HasPartnerTrainer(enum BattlerId battler)
{
    if ((GetBattlerSide(battler) == B_SIDE_PLAYER && IsMultiBattle())
     || (GetBattlerSide(battler) == B_SIDE_OPPONENT && HasAnyBattleFlags(BATTLE_TYPE_TWO_OPPONENTS)))
        return TRUE;
    else
        return FALSE;
}

static bool32 IsOpposingSideEmpty(enum BattlerId battler)
{
    enum BattlerId oppositeBattler = GetOppositeBattler(battler);

    if (IsBattlerAlive(oppositeBattler))
        return FALSE;

    if (!IsDoubleBattle())
        return TRUE;

    if (IsBattlerAlive(GetPartnerBattler(oppositeBattler)))
        return FALSE;
    return TRUE;
}

bool32 IsAffectedByPowderMove(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect)
{
    if (GetConfig(B_POWDER_OVERCOAT) >= GEN_6 && ability == ABILITY_OVERCOAT)
        return FALSE;
    if (GetConfig(B_POWDER_GRASS) >= GEN_6 && IS_BATTLER_OF_TYPE(battler, TYPE_GRASS))
        return FALSE;
    if (holdEffect == HOLD_EFFECT_SAFETY_GOGGLES)
        return FALSE;
    return TRUE;
}

void RemoveAbilityFlags(enum BattlerId battler)
{
    gBattleMons[battler].volatiles.unburdenActive = FALSE;
    gBattleMons[battler].volatiles.traceActivated = FALSE;

    switch (GetBattlerAbility(battler))
    {
    case ABILITY_NEUTRALIZING_GAS:
        gSpecialStatuses[battler].neutralizingGasRemoved = TRUE;
        break;
    case ABILITY_FLASH_FIRE:
        gBattleMons[battler].volatiles.flashFireBoosted = FALSE;
        break;
    case ABILITY_VESSEL_OF_RUIN:
        gBattleMons[battler].volatiles.vesselOfRuin = FALSE;
        break;
    case ABILITY_TABLETS_OF_RUIN:
        gBattleMons[battler].volatiles.tabletsOfRuin = FALSE;
        break;
    case ABILITY_SWORD_OF_RUIN:
        gBattleMons[battler].volatiles.swordOfRuin = FALSE;
        break;
    case ABILITY_BEADS_OF_RUIN:
        gBattleMons[battler].volatiles.beadsOfRuin = FALSE;
        break;
    default:
       break;
    }
}

void RemoveRuinAbilityFlags(enum BattlerId battler)
{
    switch (GetBattlerAbility(battler))
    {
    case ABILITY_VESSEL_OF_RUIN:
        gBattleMons[battler].volatiles.vesselOfRuin = FALSE;
        break;
    case ABILITY_TABLETS_OF_RUIN:
        gBattleMons[battler].volatiles.tabletsOfRuin = FALSE;
        break;
    case ABILITY_SWORD_OF_RUIN:
        gBattleMons[battler].volatiles.swordOfRuin = FALSE;
        break;
    case ABILITY_BEADS_OF_RUIN:
        gBattleMons[battler].volatiles.beadsOfRuin = FALSE;
        break;
    default:
       break;
    }
}

void CheckSetUnburden(enum BattlerId battler)
{
    if (!(gFieldStatuses & STATUS_FIELD_MAGIC_ROOM)
        && !gBattleMons[battler].volatiles.embargoTimer
        && IsAbilityAndRecord(battler, GetBattlerAbility(battler), ABILITY_UNBURDEN))
    {
        gBattleMons[battler].volatiles.unburdenActive = TRUE;
    }
}

bool32 IsTunnelTroubleMove(enum Ability ability, enum Move move, enum Type moveType)
{
    return ability == ABILITY_TUNNEL_TROUBLE
        && move != MOVE_NONE && move != MOVE_UNAVAILABLE
        && moveType == TYPE_GROUND
        && !gBattleMoveEffects[GetMoveEffect(move)].twoTurnEffect;
}

bool32 IsAnyTargetTurnDamaged(enum BattlerId battlerAtk, enum SubCheck subCheck)
{
    for (enum BattlerId battlerDef = 0; battlerDef < gBattlersCount; battlerDef++)
    {
        if (battlerDef == battlerAtk)
            continue;
        if (IsBattlerTurnDamaged(battlerDef, subCheck))
            return TRUE;
    }
    return FALSE;
}

bool32 IsAnyTargetAffected(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; battler++)
    {
        if (IsBattlerMoveResultSet(battler, MOVE_RESULT_NOT_TARGETED))
            continue;

        if (!IsBattlerUnaffectedByMove(battler))
            return TRUE;
    }

    return FALSE;
}

bool32 IsDoubleSpreadMove(void)
{
    return gBattleStruct->numSpreadTargets > 1
        && !gBattleStruct->unableToUseMove
        && IsSpreadMove(GetBattlerMoveTargetType(gBattlerAttacker, gCurrentMove));
}

bool32 IsBattlerInvalidForSpreadMove(enum BattlerId battlerAtk, enum BattlerId battlerDef)
{
    return battlerDef == battlerAtk
        || !IsBattlerAlive(battlerDef)
        || IsBattlerUnaffectedByMove(battlerDef);
}

bool32 IsAllowedToUseBag(void)
{
    switch (VarGet(B_VAR_NO_BAG_USE))
    {
    case NO_BAG_RESTRICTION:
        return TRUE;
    case NO_BAG_AGAINST_TRAINER: //True in wild battle; False in trainer battle
        return (!IsTrainerBattle());
    case NO_BAG_IN_BATTLE:
        return FALSE;
    default:
        return TRUE; // Undefined Behavior
    }
}

bool32 IsMimikyuDisguised(enum BattlerId battler)
{
    return gBattleMons[battler].species == SPECIES_MIMIKYU_DISGUISED
        || gBattleMons[battler].species == SPECIES_MIMIKYU_TOTEM_DISGUISED;
}

#define UNPACK_STARTING_STATUS_TO_EWRAM(_enum, _fieldName, ...) case _enum: gStartingStatuses._fieldName = TRUE; break;

void SetStartingStatus(enum StartingStatus status)
{
    switch (status)
    {
    STARTING_STATUS_DEFINITIONS(UNPACK_STARTING_STATUS_TO_EWRAM);
    }
}

#define UNPACK_STARTING_STATUS_RESET(_enum, _fieldName, ...) gStartingStatuses._fieldName = FALSE;

void ResetStartingStatuses(void)
{
    STARTING_STATUS_DEFINITIONS(UNPACK_STARTING_STATUS_RESET);
}

bool32 IsUsableWhileAsleepEffect(enum BattleMoveEffects effect)
{
    // All moves usable while asleep like Snore, Sleep Talk, etc.
    switch (effect)
    {
    case EFFECT_SNORE:
    case EFFECT_SLEEP_TALK:
        return TRUE;
    default:
        return FALSE;
    }
}

// Return True if the order was changed, and false if the order was not changed(for example because the target would move after the attacker anyway).
bool32 ChangeOrderTargetAfterAttacker(enum BattlerId battlerDef)
{
    u8 data[MAX_BATTLERS_COUNT];
    u8 actionsData[MAX_BATTLERS_COUNT];
    u32 attackerTurnOrderNum = GetBattlerTurnOrderNum(gBattlerAttacker);
    u32 targetTurnOrderNum = GetBattlerTurnOrderNum(battlerDef);

    if (attackerTurnOrderNum > targetTurnOrderNum)
        return FALSE;
    if (attackerTurnOrderNum + 1 == targetTurnOrderNum)
        return GetConfig(B_AFTER_YOU_TURN_ORDER) >= GEN_8;

    for (u32 turnOrderIndex = 0; turnOrderIndex < MAX_BATTLERS_COUNT; turnOrderIndex++)
    {
        data[turnOrderIndex] = gBattlerByTurnOrder[turnOrderIndex];
        actionsData[turnOrderIndex] = gActionsByTurnOrder[turnOrderIndex];
    }
    if (attackerTurnOrderNum == 0 && targetTurnOrderNum == 2)
    {
        gBattlerByTurnOrder[1] = battlerDef;
        gActionsByTurnOrder[1] = actionsData[2];
        gBattlerByTurnOrder[2] = data[1];
        gActionsByTurnOrder[2] = actionsData[1];
    }
    else if (attackerTurnOrderNum == 0 && targetTurnOrderNum == 3)
    {
        gBattlerByTurnOrder[1] = battlerDef;
        gActionsByTurnOrder[1] = actionsData[3];
        gBattlerByTurnOrder[2] = data[1];
        gActionsByTurnOrder[2] = actionsData[1];
        gBattlerByTurnOrder[3] = data[2];
        gActionsByTurnOrder[3] = actionsData[2];
    }
    else // attackerTurnOrderNum == 1, targetTurnOrderNum == 3
    {
        gBattlerByTurnOrder[2] = battlerDef;
        gActionsByTurnOrder[2] = actionsData[3];
        gBattlerByTurnOrder[3] = data[2];
        gActionsByTurnOrder[3] = actionsData[2];
    }
    return TRUE;
}

void TryUpdateEvolutionTracker(enum EvolutionConditions evolutionCondition, u32 upAmount, enum Move usedMove)
{
    u32 i, j;

    if (IsOnPlayerSide(gBattlerAttacker) && ((TESTING && IsDoubleBattle()) || !((gBattleTypeFlags & BATTLE_TYPE_LINK))))
    {
        const struct Evolution *evolutions = GetSpeciesEvolutions(gBattleMons[gBattlerAttacker].species);
        if (evolutions == NULL)
            return;

        for (i = 0; evolutions[i].method != EVOLUTIONS_END; i++)
        {
            if (SanitizeSpeciesId(evolutions[i].targetSpecies) == SPECIES_NONE)
                continue;
            if (evolutions[i].params == NULL)
                continue;

            for (j = 0; evolutions[i].params[j].condition != CONDITIONS_END; j++)
            {
                if (evolutions[i].params[j].condition != evolutionCondition)
                    continue;

                struct Pokemon *monAtk = GetBattlerMon(gBattlerAttacker);
                struct Pokemon *monFainted = GetBattlerMon(gBattlerFainted);
                // We only have 10 bits to use
                u16 val = min(1023, GetMonData(monAtk, MON_DATA_EVOLUTION_TRACKER) + upAmount);
                // Reset progress if you faint for the recoil method.
                switch (evolutionCondition)
                {
                case IF_USED_MOVE_X_TIMES:
                    if (evolutions[i].params[j].arg1 == usedMove)
                        SetMonData(monAtk, MON_DATA_EVOLUTION_TRACKER, &val);
                    break;
                case IF_RECOIL_DAMAGE_GE:
                    if (gBattleMons[gBattlerAttacker].hp == 0)
                        val = 0;
                    SetMonData(monAtk, MON_DATA_EVOLUTION_TRACKER, &val);
                    break;
                case IF_DEFEAT_X_WITH_ITEMS:
                    if (gBattlerAttacker != gBattlerFainted
                     && IsBattlerTurnDamaged(gBattlerFainted, EXCLUDING_SUBSTITUTES)
                     && GetMonData(monFainted, MON_DATA_SPECIES) == evolutions[i].params[j].arg1
                     && GetMonData(monFainted, MON_DATA_HELD_ITEM) == evolutions[i].params[j].arg2)
                        SetMonData(monAtk, MON_DATA_EVOLUTION_TRACKER, &val);
                    break;
                default:
                    assertf(FALSE, "evolution condition %d is not handled within TryUpdateEvolutionTracker", evolutionCondition) {}
                    break;
                }
                return;
            }
        }
    }
}

static const u16 sProtectFailChances[] =
{
    1,
    2,
    4,
    8
};

static const u16 sGen5ProtectFailChances[] =
{
    1,
    3,
    9,
    27
};

bool32 CanUseMoveConsecutively(enum BattlerId battler)
{
    u32 moveUses = gBattleMons[battler].volatiles.consecutiveMoveUses;
    if (moveUses >= ARRAY_COUNT(sProtectFailChances))
        moveUses = ARRAY_COUNT(sProtectFailChances) - 1;

    u32 failChances;

    if (B_PROTECT_FAILURE_RATE < GEN_5)
        failChances = sProtectFailChances[moveUses];
    else
        failChances = sGen5ProtectFailChances[moveUses];

    if (failChances == 1)
        return TRUE;

    return RandomUniform(RNG_PROTECT_FAIL, 1, failChances) == 1;
}

// Used for Protect, Endure and Ally switch
void TryResetConsecutiveUseCounter(enum BattlerId battler)
{
    enum Move lastMove = gLastResultingMoves[battler];
    if (lastMove == MOVE_UNAVAILABLE)
    {
        gBattleMons[battler].volatiles.consecutiveMoveUses = 0;
        return;
    }

    enum BattleMoveEffects lastEffect = GetMoveEffect(lastMove);
    if (!gBattleMoveEffects[lastEffect].usesProtectCounter)
    {
        if (GetConfig(B_ALLY_SWITCH_FAIL_CHANCE) < GEN_9 || lastEffect != EFFECT_ALLY_SWITCH)
            gBattleMons[battler].volatiles.consecutiveMoveUses = 0;
    }
}

void SetOrClearRageVolatile(void)
{
    if (GetConfig(B_RAGE_BUILDS) <= GEN_3 && MoveHasAdditionalEffectSelf(gCurrentMove, MOVE_EFFECT_RAGE))
        gBattleMons[gBattlerAttacker].volatiles.rage = TRUE;
    else
        gBattleMons[gBattlerAttacker].volatiles.rage = FALSE;
}

enum BattlerId GetTargetBySlot(enum BattlerId battlerAtk, u32 slot)
{
    if (IsDoubleBattle())
    {
        switch (slot)
        {
        case 0:
            return battlerAtk;
        case 1:
            return GetPartnerBattler(battlerAtk);
        case 2:
            return GetBattlerLeftFoe(battlerAtk);
        case 3:
            return GetBattlerRightFoe(battlerAtk);
        default:
            errorf("Illegal slot");
            return B_BATTLER_0;
        }
    }
    else
    {
        switch (slot)
        {
        case 0:
            return battlerAtk;
        case 1:
            return GetBattlerLeftFoe(battlerAtk);
        default:
            return B_BATTLER_0;
        }
    }
}

bool32 IsNaturalEnemy(enum Species speciesAttacker, enum Species speciesTarget)
{
    if (WE_WILD_NATURAL_ENEMIES != TRUE)
        return FALSE;

    switch (speciesAttacker)
    {
    case SPECIES_ZANGOOSE:
        return (speciesTarget == SPECIES_SEVIPER);
    case SPECIES_SEVIPER:
        return (speciesTarget == SPECIES_ZANGOOSE);
    case SPECIES_HEATMOR:
        return (speciesTarget == SPECIES_DURANT);
    case SPECIES_DURANT:
        return (speciesTarget == SPECIES_HEATMOR);
    case SPECIES_SABLEYE:
        return (speciesTarget == SPECIES_CARBINK);
    case SPECIES_MAREANIE:
        return (speciesTarget == SPECIES_CORSOLA);
    default:
        return FALSE;
    }
    return FALSE;
}

enum Stat GetDownloadStat(enum BattlerId battler)
{
    enum BattlerId opposingBattler;
    u32 opposingDef = 0, opposingSpDef = 0;

    opposingBattler = GetOppositeBattler(battler);
    for (u32 i = 0; i < 2; opposingBattler ^= BIT_FLANK, i++)
    {
        if (IsBattlerAlive(opposingBattler))
        {
            opposingDef += gBattleMons[opposingBattler].defense
                        * gStatStageRatios[gBattleMons[opposingBattler].statStages[STAT_DEF]][0]
                        / gStatStageRatios[gBattleMons[opposingBattler].statStages[STAT_DEF]][1];
            opposingSpDef += gBattleMons[opposingBattler].spDefense
                            * gStatStageRatios[gBattleMons[opposingBattler].statStages[STAT_SPDEF]][0]
                            / gStatStageRatios[gBattleMons[opposingBattler].statStages[STAT_SPDEF]][1];
        }
    }

    if (opposingDef < opposingSpDef)
        return STAT_ATK;
    else
        return STAT_SPATK;
}

bool32 BattlerJustSwitchedIn(enum BattlerId battler)
{
    return gBattleStruct->battlerState[battler].isFirstTurn == 2;
}

bool32 IsBattlersFirstTurn(enum BattlerId battler)
{
    return gBattleStruct->battlerState[battler].isFirstTurn == 1
        || gBattleStruct->battlerState[battler].isFirstTurn == 2;
}

u32 CountHealthyTrainerMons(enum BattlerId battler)
{
    struct Pokemon *party = GetBattlerParty(battler);
    u32 slots = BattleSideHasTwoTrainers(GetBattlerSide(battler)) && AreMultiPartiesHalfTeams() ? MULTI_PARTY_SIZE : PARTY_SIZE;
    u32 count = 0;
    for (u32 slot = 0; slot < slots; slot++)
    {
        if (!IsMonValidForBattle(&party[slot]))
            continue;
        u32 hp = GetMonData(&party[slot], MON_DATA_HP);
        // The field is authoritative during damage updates and switch forecasts.
        for (enum BattlerId active = 0; active < gBattlersCount; active++)
            if (!gBattleStruct->battlerState[active].notOnField && !(gAbsentBattlerFlags & (1u << active))
             && BattlersShareParty(battler, active) && gBattlerPartyIndexes[active] == slot)
            {
                hp = gBattleMons[active].hp;
                break;
            }
        if (hp != 0)
            count++;
    }
    return count;
}

bool32 IsProtectivePowerOutnumbered(enum BattlerId battler)
{
    return CountHealthyTrainerMons(battler) < CountHealthyTrainerMons(GetOppositeBattler(battler));
}

enum BattlerId GetCopyrightFraudTarget(enum BattlerId battler)
{
    enum BattlerId ally = GetPartnerBattler(battler);
    if (IsDoubleBattle() && IsBattlerPresent(ally))
        return ally;
    enum BattlerId foe = GetOppositeBattler(battler);
    if (IsBattlerPresent(foe))
        return foe;
    foe = GetPartnerBattler(foe);
    return IsDoubleBattle() && IsBattlerPresent(foe) ? foe : MAX_BATTLERS_COUNT;
}

bool32 ApplyCopyrightFraud(enum BattlerId battler, bool32 recordHistory)
{
    enum BattlerId target = GetCopyrightFraudTarget(battler);
    if (target >= gBattlersCount)
        return FALSE;
    struct BattlePokemon *mon = &gBattleMons[battler];
    const struct BattlePokemon *source = &gBattleMons[target];
    u32 hp = mon->hp, maxHP = mon->maxHP;
    mon->attack = source->attack;
    mon->defense = source->defense;
    mon->spAttack = source->spAttack;
    mon->spDefense = source->spDefense;
    mon->speed = source->speed;
    struct PartyState *state = GetBattlerPartyState(battler);
    // Keep the exact previous ratio when persistent HP still matches its
    // projection. Repeated entries must not gain or lose HP through rounding.
    if (state->multivolveMaxHp != 0
     && ScaleTemporaryBattleHp(state->multivolveHp, state->multivolveMaxHp, maxHP) == hp)
    {
        hp = state->multivolveHp;
        maxHP = state->multivolveMaxHp;
    }
    else if (recordHistory)
    {
        state->multivolveHp = hp;
        state->multivolveMaxHp = maxHP;
    }
    mon->maxHP = source->maxHP;
    mon->hp = ScaleTemporaryBattleHp(hp, maxHP, mon->maxHP);
    mon->volatiles.copyrightFraud = TRUE;
    return TRUE;
}

enum BattlerId GetLonLonBredTarget(enum BattlerId battler)
{
    enum BattlerId ally = GetPartnerBattler(battler);
    return IsDoubleBattle() && IsBattlerPresent(ally) ? ally : battler;
}

bool32 PurifyingNomadCanCureParty(enum BattlerId battler)
{
    for (u32 team = 0; team < (IsDoubleBattle() && HasPartnerTrainer(battler) ? 2u : 1u); team++)
    {
        struct Pokemon *party = GetBattlerParty(team ? GetPartnerBattler(battler) : battler);
        for (enum PartySlot slot = 0; slot < PARTY_SIZE; slot++)
        {
            enum Species species = GetMonData(&party[slot], MON_DATA_SPECIES_OR_EGG);
            if (species != SPECIES_NONE && species != SPECIES_EGG && GetMonData(&party[slot], MON_DATA_STATUS))
                return TRUE;
        }
    }
    return FALSE;
}

u32 GetGoldenRainbowRevivalMask(enum BattlerId battler)
{
    if (GetBattlerPartyState(battler)->goldenRainbowUsed)
        return 0;
    struct Pokemon *party = GetBattlerParty(battler);
    u32 choices = 0;
    for (enum PartySlot slot = 0; slot < PARTY_SIZE; slot++)
    {
        enum Species species = GetMonData(&party[slot], MON_DATA_SPECIES_OR_EGG);
        if (slot != gBattlerPartyIndexes[battler] && species != SPECIES_NONE && species != SPECIES_EGG
         && GetMonData(&party[slot], MON_DATA_HP) == 0)
            choices |= 1u << slot;
    }
    return choices;
}

bool32 TryTallyMeBananaSwitchOut(enum BattlerId battler)
{
    u32 count = gBattleStruct->bananaCount[battler];
    gBattleStruct->bananaCount[battler] = 0;
    if (!count || !IsBattlerAlive(battler))
        return FALSE;
    struct Pokemon *party = GetBattlerParty(battler);
    u32 excluded = 1u << gBattlerPartyIndexes[battler];
    for (enum BattlerId other = 0; other < gBattlersCount; other++)
        if (IsBattlerPresent(other) && BattlersShareParty(battler, other))
            excluded |= 1u << gBattlerPartyIndexes[other];
    u8 *buffers[] = {gBattleTextBuff1, gBattleTextBuff2, gBattleTextBuff3};
    u32 healed = 0;
    for (; healed < count; healed++)
    {
        enum PartySlot best = PARTY_SLOT_NONE;
        u32 bestHp = 0, bestMaxHp = 1;
        for (enum PartySlot slot = 0; slot < PARTY_SIZE; slot++)
        {
            enum Species species = GetMonData(&party[slot], MON_DATA_SPECIES_OR_EGG);
            u32 hp = GetMonData(&party[slot], MON_DATA_HP), maxHP = GetMonData(&party[slot], MON_DATA_MAX_HP);
            if ((excluded & (1u << slot)) || species == SPECIES_NONE || species == SPECIES_EGG || !hp || hp >= maxHP)
                continue;
            if (best == PARTY_SLOT_NONE || hp * bestMaxHp < bestHp * maxHP)
            {
                best = slot;
                bestHp = hp;
                bestMaxHp = maxHP;
            }
        }
        if (best == PARTY_SLOT_NONE)
            break;
        excluded |= 1u << best;
        u32 hp = min(bestMaxHp, bestHp + max(1, bestMaxHp / 2));
        SetMonData(&party[best], MON_DATA_HP, &hp);
        PREPARE_MON_NICK_BUFFER(buffers[healed], battler, best);
    }
    if (!healed)
        return FALSE;
    gBattleCommunication[MULTISTRING_CHOOSER] = healed - 1;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_TALLY_ME_BANANA;
    BattleScriptPush(gBattlescriptCurrInstr);
    gBattlescriptCurrInstr = BattleScript_TallyMeBananaHeals;
    return TRUE;
}

struct PartyState *GetBattlerPartyState(enum BattlerId battler)
{
    return &gBattleStruct->partyState[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
}

bool32 TryLunarRevival(enum BattlerId battler)
{
    if (battler >= gBattlersCount || gBattleMons[battler].hp || gBattleStruct->battlerState[battler].notOnField
     || GetBattlerAbility(battler) != ABILITY_LUNAR_REVIVAL || GetBattlerPartyState(battler)->lunarRevivalUsed)
        return FALSE;
    GetBattlerPartyState(battler)->lunarRevivalUsed = TRUE;
    if (GetBattlerChosenMove(battler) != MOVE_NONE && !HasBattlerActedThisTurn(battler) && gActionsByTurnOrder[GetBattlerTurnOrderNum(battler)] == B_ACTION_USE_MOVE)
        gBattleMons[battler].volatiles.lunarRevivalSkip = TRUE;
    gBattleScripting.battler = gBattlerAbility = battler;
    gLastUsedAbility = ABILITY_LUNAR_REVIVAL;
    SetHealAmount(battler, max(1, GetBattlerMaxHP(battler) / 4));
    BattleScriptCall(BattleScript_LunarRevival);
    return TRUE;
}

void SetValuesOnFaint(enum BattlerId battler)
{
    gHitMarker |= HITMARKER_FAINTED(battler);
    gBattleStruct->eventState.faintedAction = 0;
    gBattlerFainted = battler;
    TryDeactivateSleepClause(battler, gBattlerPartyIndexes[battler]);

    if (gBattleStruct->faintCounter[GetBattlerTrainer(battler)] < 255)
        gBattleStruct->faintCounter[GetBattlerTrainer(battler)]++;

    if (IsOnPlayerSide(battler))
    {
        gHitMarker |= HITMARKER_PLAYER_FAINTED;
        if (gBattleResults.playerFaintCounter < 255)
            gBattleResults.playerFaintCounter++;
        gSideTimers[B_SIDE_PLAYER].retaliateTimer = 2;
    }
    else
    {
        if (gBattleResults.opponentFaintCounter < 255)
            gBattleResults.opponentFaintCounter++;
        gBattleResults.lastOpponentSpecies = GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES);
        gSideTimers[B_SIDE_OPPONENT].retaliateTimer = 2;
    }
}

bool32 IsVictoryCatch(void)
{
    return HasAnyBattleFlags(BATTLE_TYPE_RAID)
        || FlagGet(B_FLAG_VICTORY_CATCH_RANDOM)
        || FlagGet(B_FLAG_VICTORY_CATCH_GUARANTEED);
}

bool32 IsVictoryCatchGuaranteed(void)
{
    return HasAnyBattleFlags(BATTLE_TYPE_RAID)
        || FlagGet(B_FLAG_VICTORY_CATCH_GUARANTEED);
}

bool32 IsBattlerInvolvedInSkyDrop(enum BattlerId battler)
{
    return gBattleMons[battler].volatiles.semiInvulnerable == STATE_SKY_DROP_ATTACKER
        || gBattleMons[battler].volatiles.semiInvulnerable == STATE_SKY_DROP_TARGET;
}

const u8 *GetRestFailureScript(enum BattlerId battler, enum Ability ability)
{
    if (IsAsleepOrComatose(battler, ability))
    {
        if (ability == ABILITY_COMATOSE)
        {
            gBattlerAbility = battler;
            gLastUsedAbility = ability;
        }
        return BattleScript_RestIsAlreadyAsleep;
    }

    if (gBattleMons[battler].hp == gBattleMons[battler].maxHP)
        return BattleScript_AlreadyAtFullHp;
    if (HasInsomniaAbility(ability)
     || (ability == ABILITY_VITAL_SPIRIT || ability == ABILITY_BEAR_NECESSITIES)
     || ability == ABILITY_PURIFYING_SALT
     || ability == ABILITY_FURIOUS_CHARGE || ability == ABILITY_INNER_FURNACE)
    {
        gBattlerAbility = battler;
        gLastUsedAbility = ability;
        return BattleScript_InsomniaProtects;
    }
    return NULL;
}

bool32 IsAsleepOrComatose(enum BattlerId battler, enum Ability ability)
{
    return (gBattleMons[battler].status1 & STATUS1_SLEEP) || HasComatoseAbility(battler, ability);
}

u32 GetWeatherFromOverworldWeather(u32 owWeather)
{
    switch (owWeather)
    {
    case WEATHER_NONE:                  return B_WEATHER_NONE;
    case WEATHER_SUNNY_CLOUDS:          return B_WEATHER_NONE;
    case WEATHER_SUNNY:                 return B_WEATHER_NONE;
    case WEATHER_RAIN:                  return B_WEATHER_RAIN_NORMAL;
    case WEATHER_SNOW:                  return B_OVERWORLD_SNOW >= GEN_9 ? B_WEATHER_SNOW : B_WEATHER_HAIL;
    case WEATHER_RAIN_THUNDERSTORM:     return B_WEATHER_RAIN_NORMAL;
    case WEATHER_FOG_HORIZONTAL:        return B_OVERWORLD_FOG == GEN_4 ? B_WEATHER_FOG : B_WEATHER_NONE;
    case WEATHER_VOLCANIC_ASH:          return B_WEATHER_NONE;
    case WEATHER_SANDSTORM:             return B_WEATHER_SANDSTORM;
    case WEATHER_FOG_DIAGONAL:          return B_OVERWORLD_FOG == GEN_4 ? B_WEATHER_FOG : B_WEATHER_NONE;
    case WEATHER_UNDERWATER:            return B_WEATHER_NONE;
    case WEATHER_SHADE:                 return B_WEATHER_NONE;
    case WEATHER_DROUGHT:               return B_WEATHER_SUN_NORMAL;
    case WEATHER_DOWNPOUR:              return B_WEATHER_RAIN_NORMAL;
    case WEATHER_UNDERWATER_BUBBLES:    return B_WEATHER_NONE;
    case WEATHER_ABNORMAL:              return B_WEATHER_NONE;
    case WEATHER_ROUTE119_CYCLE:        return B_WEATHER_NONE;
    case WEATHER_ROUTE123_CYCLE:        return B_WEATHER_NONE;
    case WEATHER_FOG:                   return B_WEATHER_NONE;
    }
    return B_WEATHER_NONE;
}

enum BattleTerrain GetBattleTerrainFromOverworldWeather(u32 owWeather)
{
    switch (owWeather)
    {
    case WEATHER_NONE:                  return B_TERRAIN_NONE;
    case WEATHER_SUNNY_CLOUDS:          return B_TERRAIN_NONE;
    case WEATHER_SUNNY:                 return B_TERRAIN_NONE;
    case WEATHER_RAIN:                  return B_TERRAIN_NONE;
    case WEATHER_SNOW:                  return B_TERRAIN_NONE;
    case WEATHER_RAIN_THUNDERSTORM:     return B_THUNDERSTORM_TERRAIN ? B_TERRAIN_ELECTRIC : B_TERRAIN_NONE;
    case WEATHER_FOG_HORIZONTAL:        return B_OVERWORLD_FOG >= GEN_8 ? B_TERRAIN_MISTY : B_TERRAIN_NONE;
    case WEATHER_VOLCANIC_ASH:          return B_TERRAIN_NONE;
    case WEATHER_SANDSTORM:             return B_TERRAIN_NONE;
    case WEATHER_FOG_DIAGONAL:          return B_OVERWORLD_FOG >= GEN_8 ? B_TERRAIN_MISTY : B_TERRAIN_NONE;
    case WEATHER_UNDERWATER:            return B_TERRAIN_NONE;
    case WEATHER_SHADE:                 return B_TERRAIN_NONE;
    case WEATHER_DROUGHT:               return B_TERRAIN_NONE;
    case WEATHER_DOWNPOUR:              return B_TERRAIN_NONE;
    case WEATHER_UNDERWATER_BUBBLES:    return B_TERRAIN_NONE;
    case WEATHER_ABNORMAL:              return B_TERRAIN_NONE;
    case WEATHER_ROUTE119_CYCLE:        return B_TERRAIN_NONE;
    case WEATHER_ROUTE123_CYCLE:        return B_TERRAIN_NONE;
    case WEATHER_FOG:                   return B_TERRAIN_NONE;
    }
    return B_TERRAIN_NONE;
}

bool32 IsCommanderActive(enum BattlerId battler)
{
    return gBattleStruct->battlerState[battler].commanderSpecies != SPECIES_NONE
        || gBattleMons[battler].volatiles.semiInvulnerable == STATE_COMMANDER;
}

bool32 IsWholeSideAlive(enum BattlerId sideBattler)
{
    for (enum BattlerId battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        if (!IsBattlerAlly(sideBattler, battler))
            continue;
        if (!IsBattlerAlive(battler))
            return FALSE;
    }
    return TRUE;
}

bool32 IsBattlerJawLocked(enum BattlerId battler)
{
    if (gBattleMons[battler].volatiles.jawLock != 0)
        return TRUE;

    for (enum BattlerId lockedWithBattler = 0; lockedWithBattler < gBattlersCount; lockedWithBattler++)
    {
        if (gBattleMons[lockedWithBattler].volatiles.jawLock & 1u << battler)
            return TRUE;
    }

    return FALSE;
}

u32 GetAccumulatedDamage(void)
{
    return gBattleStruct->accumulatedDamage;
}
