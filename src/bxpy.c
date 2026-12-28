#include "global.h"
#include "constants/battle_frontier.h"
#include "battle.h"
#include "battle_main.h"
#include "constants/battle_partner.h"
#include "tv.h"
#include "data.h"
#include "battle_tower.h"
#include "pokemon_storage_system.h"
#include "frontier_facility.h"
#include "battle_setup.h"
#include "bxpy.h"
#include "bxpy_ai.h"
#include "event_data.h"
#include "item.h"
#include "load_save.h"
#include "malloc.h"
#include "pokemon.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "script_pokemon_util.h"
#include "string_util.h"
#include "task.h"
#include "constants/battle.h"

static enum BXPYHealModes BXPY_GetHealMode(void);
static bool8 BXPY_ShouldHealBeforeBattle(void);
static bool8 BXPY_ShouldHealAfterBattle(void);
static void BXPY_ErrorCheck_BringSizeTooLarge(void);
static void BXPY_ErrorCheck_BringSizeNotEnough(void);
static void BXPY_FormatProblemList(u32 *ids, u32 count, const u8 *(*getName)(u16));
static u32 BXPY_GetUniqueDuplicates(u32 *inputList, u32 inputCount, u32 *uniqueDuplicates);
static void BXPY_ErrorCheck_ClauseSpecies(void);
static void BXPY_ErrorCheck_ClauseItem(void);
static void BXPY_ErrorCheck_ClauseSpecialPokemon(void);
static void BXPY_InitTrainerBattleParams(u32 trainerA, const u8 *loseTextA, u32 trainerB, const u8* loseTextB, u32 partnerId);
static void BXPY_PrepareEnemyParty(u32 bringSize, u32 battleFlags);
static void BXPY_PrepareParty(void);
static u32 BXPY_ConvertBattleTypeToFlags(enum BXPYBattleTypes battleType);

static void (*const sBXPYErrorCheckFuncs[])(void) =
{
    [BXPY_ERROR_BRING_SIZE_TOO_LARGE] = BXPY_ErrorCheck_BringSizeTooLarge,
    [BXPY_ERROR_BRING_SIZE_NOT_ENOUGH] = BXPY_ErrorCheck_BringSizeNotEnough,
    [BXPY_ERROR_CLAUSE_SPECIES] = BXPY_ErrorCheck_ClauseSpecies,
    [BXPY_ERROR_CLAUSE_ITEM] = BXPY_ErrorCheck_ClauseItem,
    [BXPY_ERROR_CLAUSE_SPECIAL_POKEMON] = BXPY_ErrorCheck_ClauseSpecialPokemon,
};

void BXPY_OverworldRun_ErrorCheck_BringSizeTooLarge(void)
{
    sBXPYErrorCheckFuncs[BXPY_ERROR_BRING_SIZE_TOO_LARGE]();
}

void BXPY_OverworldRun_ErrorCheck_BringSizeNotEnough(void)
{
    sBXPYErrorCheckFuncs[BXPY_ERROR_BRING_SIZE_NOT_ENOUGH]();
}

void BXPY_OverworldRun_ErrorCheck_ClauseSpecies(void)
{
    sBXPYErrorCheckFuncs[BXPY_ERROR_CLAUSE_SPECIES]();
}

void BXPY_OverworldRun_ErrorCheck_ClauseItem(void)
{
    sBXPYErrorCheckFuncs[BXPY_ERROR_CLAUSE_ITEM]();
}

void BXPY_OverworldRun_ErrorCheck_ClauseSpecialPokemon(void)
{
    sBXPYErrorCheckFuncs[BXPY_ERROR_CLAUSE_SPECIAL_POKEMON]();
}

static enum BXPYHealModes BXPY_GetHealMode(void)
{
    return BXPY_HEAL;
}

static bool8 BXPY_ShouldHealBeforeBattle(void)
{
    enum BXPYHealModes mode = BXPY_GetHealMode();
    return (mode == BXPY_HEAL_BEFORE_BATTLE || mode == BXPY_HEAL_ALWAYS);
}

void BXPY_TryHealBeforeBattle(void)
{
    if (BXPY_ShouldHealBeforeBattle())
        HealPlayerParty();
}

static bool8 BXPY_ShouldHealAfterBattle(void)
{
    enum BXPYHealModes mode = BXPY_GetHealMode();
    return (mode == BXPY_HEAL_AFTER_BATTLE || mode == BXPY_HEAL_ALWAYS);
}

void BXPY_TryHealAfterBattle(void)
{
    if (!FlagGet(B_FLAG_BXPY))
        return;

    if (!BXPY_ShouldHealAfterBattle())
        return;

    HealPlayerParty();
}

static void BXPY_ErrorCheck_BringSizeTooLarge(void)
{
    gSpecialVar_Result = FALSE;

    u32 bringSize = VarGet(VAR_BXPY_BRING_SIZE);
    u32 maxSize = ((VarGet(VAR_BXPY_PARTNER) != PARTNER_NONE)) ? (bringSize / 2) : bringSize;
    u32 partyCount = CountPartyAliveNonEggMonsExcept(PARTY_SIZE);

    if (partyCount <= maxSize)
        return;

    gSpecialVar_Result = TRUE;

    ConvertIntToDecimalStringN(gStringVar1, maxSize, STR_CONV_MODE_LEFT_ALIGN, CountDigits(maxSize));
}

static void BXPY_ErrorCheck_BringSizeNotEnough(void)
{
    gSpecialVar_Result = FALSE;

    u32 bringSize = VarGet(VAR_BXPY_BRING_SIZE);
    u32 maxSize = ((VarGet(VAR_BXPY_PARTNER) != PARTNER_NONE)) ? (bringSize / 2) : bringSize;

    u32 partyCount = CountPartyAliveNonEggMonsExcept(PARTY_SIZE);

    if (!BXPY_FORCE_MINIMUM_MONS)
        maxSize = VarGet(VAR_BXPY_PICK_SIZE) / (VarGet(VAR_BXPY_PARTNER) != PARTNER_NONE ? 2 : 1);
    if (partyCount >= maxSize)
        return;

    gSpecialVar_Result = TRUE;

    ConvertIntToDecimalStringN(gStringVar1, maxSize, STR_CONV_MODE_LEFT_ALIGN, CountDigits(maxSize));
}

static void BXPY_FormatProblemList(u32 *ids, u32 count, const u8 *(*getName)(u16))
{
    StringCopy(gStringVar1, COMPOUND_STRING(""));

    for (u32 i = 0; i < count; i++)
    {
        if (i > 0)
        {
            if (i == count - 1)
                StringAppend(gStringVar1, COMPOUND_STRING(" & "));
            else
                StringAppend(gStringVar1, COMPOUND_STRING(",\l"));
        }

        StringAppend(gStringVar1, getName(ids[i]));
    }
}

static u32 BXPY_GetUniqueDuplicates(u32 *inputList, u32 inputCount, u32 *uniqueDuplicates)
{
    u32 duplicateCount = 0;

    for (u32 i = 0; i < inputCount; i++)
    {
        for (u32 j = i + 1; j < inputCount; j++)
        {
            if (inputList[i] == inputList[j])
            {
                bool32 alreadyFlagged = FALSE;
                for (u32 k = 0; k < duplicateCount; k++)
                {
                    if (uniqueDuplicates[k] == inputList[i])
                        alreadyFlagged = TRUE;
                }

                if (!alreadyFlagged)
                    uniqueDuplicates[duplicateCount++] = inputList[i];

                break;
            }
        }
    }
    return duplicateCount;
}

static void BXPY_ErrorCheck_ClauseSpecies(void)
{
    gSpecialVar_Result = FALSE;
    if (!BXPY_CLAUSE_SPECIES)
        return;

    u32 speciesList[PARTY_SIZE] = {0};
    u32 uniqueDuplicates[PARTY_SIZE] = {0};
    u32 partyCount = 0;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];

        if (BXPY_IsValid(mon))
            speciesList[partyCount++] = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
    }

    u32 duplicateCount = BXPY_GetUniqueDuplicates(speciesList, partyCount, uniqueDuplicates);

    if (duplicateCount == 0)
        return;

    gSpecialVar_Result = TRUE;
    BXPY_FormatProblemList(uniqueDuplicates, duplicateCount, GetSpeciesName);
}

static void BXPY_ErrorCheck_ClauseItem(void)
{
    gSpecialVar_Result = FALSE;
    if (!BXPY_CLAUSE_ITEMS)
        return;

    u32 itemList[PARTY_SIZE] = {0};
    u32 uniqueDuplicates[PARTY_SIZE] = {0};
    u32 itemCount = 0;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (!BXPY_IsValid(&gPlayerParty[i]))
            continue;
        u16 item = GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM);
        if (item != ITEM_NONE)
            itemList[itemCount++] = item;
    }

    u32 duplicateCount = BXPY_GetUniqueDuplicates(itemList, itemCount, uniqueDuplicates);

    if (duplicateCount == 0)
        return;

    gSpecialVar_Result = TRUE;
    BXPY_FormatProblemList(uniqueDuplicates, duplicateCount, GetItemName);
}

static void BXPY_ErrorCheck_ClauseSpecialPokemon(void)
{
    gSpecialVar_Result = FALSE;
    if (!BXPY_CLAUSE_SPECIAL_POKEMON)
        return;

    u32 bannedMons[PARTY_SIZE];
    u32 bannedCount = 0;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];

        if (!BXPY_IsValid(mon))
            continue;

        u16 species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
        if (!gSpeciesInfo[species].isFrontierBanned)
            continue;

        bool32 alreadyAdded = FALSE;
        for (u32 k = 0; k < bannedCount; k++)
            if (bannedMons[k] == species)
                alreadyAdded = TRUE;

        if (!alreadyAdded)
            bannedMons[bannedCount++] = species;
    }

    if (bannedCount == 0)
        return;

    gSpecialVar_Result = TRUE;
    BXPY_FormatProblemList(bannedMons, bannedCount, GetSpeciesName);
}

static void BXPY_StartSelection(u32 bringSize, u32 pickSize, u32 battleFlags)
{
    u8 playerEnteredMons[PARTY_SIZE];

    for (u32 monsIndex = 0; monsIndex < PARTY_SIZE; monsIndex++)
        playerEnteredMons[monsIndex] = BXPY_EMPTY_MON;

    BXPY_PreparePartiesAndInit(bringSize, pickSize, battleFlags, playerEnteredMons, 0, BXPY_PAGE_OPPONENT_A, TRUE);
}

void BXPY_Init(enum BXPYBattleTypes battleType, u32 bringSize, u32 pickSize, u32 trainerA, const u8 *loseTextA, u32 trainerB, const u8 *loseTextB, u32 partnerId)
{
    BXPY_InitTrainerBattleParams(trainerA, loseTextA, trainerB, loseTextB, partnerId);
    BXPY_StartSelection(bringSize, pickSize, BXPY_ConvertBattleTypeToFlags(battleType));
}

void BXPY_InitFrontier(u32 bringSize, u32 pickSize, u32 flags)
{
    BXPY_StartSelection(bringSize, pickSize, flags);
}

void BXPY_InitPreparedFacility(u16 trainer, u32 facilityFlag)
{
    BXPY_InitTrainerBattleParams(trainer, NULL, TRAINER_NONE, NULL, PARTNER_NONE);
    u32 facility = facilityFlag == BATTLE_TYPE_DRAFT_HOUSE ? FRONTIER_FACILITY_PALACE : FRONTIER_FACILITY_ARENA;
    BXPY_InitFrontier(PARTY_SIZE, FrontierPickSize(facility, FRONTIER_MODE_DOUBLES, PARTY_SIZE, FALSE),
                      BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | facilityFlag);
}

static EWRAM_DATA u8 sOriginalSlots[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sSelectedSlots[PARTY_SIZE] = {0};

bool32 BXPY_IsValid(struct Pokemon *mon)
{
    return GetMonData(mon, MON_DATA_HP) && !GetMonData(mon, MON_DATA_IS_EGG)
        && GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE;
}

struct Pokemon *BXPY_GetParty(enum BattleTrainer trainer)
{
    struct Pokemon *party = (trainer & 1) ? gEnemyParty : gPlayerParty;
    return trainer < 2 ? party : party + PARTY_SIZE / 2;
}

static u32 BXPY_Capacity(enum BattleTrainer trainer)
{
    bool32 split = (trainer & 1) ? (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)
                                 : (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER);
    if (split)
        return PARTY_SIZE / 2;
    return trainer < 2 ? PARTY_SIZE : 0;
}

u32 BXPY_PartySize(enum BattleTrainer trainer)
{
    struct Pokemon *party = BXPY_GetParty(trainer);
    u32 count = 0;
    while (count < BXPY_Capacity(trainer) && BXPY_IsValid(&party[count]))
        count++;
    return count;
}

void BXPY_PreparePartiesAndInit(u32 bringSize, u32 pickSize, u32 battleFlags, u8* playerEnteredMons, u32 position, enum BXPYPages page, bool32 isFirstTime)
{
    // Prepared facilities supply both rosters and retain them through summaries.
    gBattleTypeFlags = battleFlags;
    if (isFirstTime && !(battleFlags & (BATTLE_TYPE_PREPARED_FACILITY | BATTLE_TYPE_FRONTIER)))
    {
        BXPY_PrepareEnemyParty(bringSize, battleFlags);
        BXPY_PrepareParty();
        if (battleFlags & BATTLE_TYPE_INGAME_PARTNER)
            for (u32 i = bringSize / 2; i < PARTY_SIZE / 2; ++i)
                ZeroMonData(&gPlayerParty[PARTY_SIZE / 2 + i]);
        u32 enemyMin = (battleFlags & BATTLE_TYPE_DOUBLE) && !(battleFlags & BATTLE_TYPE_TWO_OPPONENTS) ? 2 : 1;
        if (BXPY_PartySize(B_TRAINER_OPPONENT_A) < enemyMin
         || ((battleFlags & BATTLE_TYPE_TWO_OPPONENTS) && !BXPY_PartySize(B_TRAINER_OPPONENT_B))
         || ((battleFlags & BATTLE_TYPE_INGAME_PARTNER) && !BXPY_PartySize(B_TRAINER_PARTNER)))
        {
            BXPY_Exit(battleFlags, FALSE);
            return;
        }
    }

    if (isFirstTime && (battleFlags & BATTLE_TYPE_INGAME_PARTNER) && !(battleFlags & BATTLE_TYPE_FRONTIER))
        pickSize /= 2;
    BXPY_InitializeAndSaveCallback(bringSize, pickSize, battleFlags, playerEnteredMons, position, page, isFirstTime);
}

static void BXPY_InitTrainerBattleParams(u32 trainerA, const u8 *loseTextA, u32 trainerB, const u8* loseTextB, u32 partnerId)
{
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    gPartnerTrainerId = PARTNER_NONE;

    TRAINER_BATTLE_PARAM.opponentA = trainerA;
    TRAINER_BATTLE_PARAM.defeatTextA = (u8*)loseTextA;

    if (partnerId != PARTNER_NONE)
        gPartnerTrainerId = TRAINER_PARTNER(partnerId);

    if (trainerB == TRAINER_NONE)
    {
        if (partnerId != PARTNER_NONE)
            TRAINER_BATTLE_PARAM.opponentB = 0xFFFF; // BATTLE_TWO_VS_ONE_OPPONENT
        return;
    }

    TRAINER_BATTLE_PARAM.opponentB = trainerB;
    TRAINER_BATTLE_PARAM.defeatTextB = (u8*)loseTextB;
}

static void BXPY_PrepareEnemyParty(u32 bringSize, u32 battleFlags)
{
    CreateNPCTrainerParty(gEnemyParty, TRAINER_BATTLE_PARAM.opponentA, TRUE);
    if (battleFlags & BATTLE_TYPE_TWO_OPPONENTS)
        CreateNPCTrainerParty(gEnemyParty + PARTY_SIZE / 2, TRAINER_BATTLE_PARAM.opponentB, FALSE);
    u32 trainers = (battleFlags & BATTLE_TYPE_TWO_OPPONENTS) ? 2 : 1;
    for (u32 i = 0; i < trainers; ++i)
        for (u32 j = bringSize / trainers; j < PARTY_SIZE / trainers; ++j)
            ZeroMonData(&gEnemyParty[i * (PARTY_SIZE / 2) + j]);
}

void BXPY_GetEnemyEnterMons(enum BattlerId battler, u8 *enteredMons, u32 pickSize)
{
    struct BXPYAiPartyData data = {0};
    u32 order[PARTY_SIZE];
    BXPY_ScorePartyMons(battler, &data);
    u32 size = BXPY_PartySize((enum BattleTrainer)battler);
    u32 count = min(pickSize, size);
    bool32 selected = FALSE;
    if (gBattleTypeFlags & BATTLE_TYPE_PREPARED_FACILITY)
    {
        const struct Trainer *trainer = GetPreparedFrontierTrainer();
        for (u32 profile = 0; profile < GetFrontierFacilityTrainerCount(); profile++)
        {
            if (trainer == GetFrontierFacilityTrainer(profile))
            {
                selected = ChooseFrontierPreviewParty(profile, 0, size, count, data.scores, order);
                break;
            }
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER)
    {
        enum BattleTrainer trainer = (enum BattleTrainer)battler;
        bool32 partner = trainer == B_TRAINER_PARTNER;
        bool32 second = trainer == B_TRAINER_OPPONENT_B;
        u32 id = partner ? gPartnerTrainerId : second ? TRAINER_BATTLE_PARAM.opponentB : TRAINER_BATTLE_PARAM.opponentA;
        u32 offset = partner ? PARTY_SIZE : second ? MULTI_PARTY_SIZE : 0;
        selected = ChooseFrontierPreviewParty(GetFrontierTrainerProfileId(id), offset, size, count, data.scores, order);
    }
    // Frontier Brains and ordinary story trainers keep matchup-only scoring.
    if (!selected)
        BXPY_GetChosenPartyMons(&data, order, count);
    for (u32 i = 0; i < PARTY_SIZE; i++)
        enteredMons[i] = order[i];
}

static void BXPY_PrepareParty(void)
{
    SavePlayerParty();
    u32 count = 0;
    for (u32 i = 0; i < PARTY_SIZE; ++i)
    {
        if (!BXPY_IsValid(&gPlayerParty[i]))
            continue;
        sOriginalSlots[count] = i;
        gPlayerParty[count++] = gPlayerParty[i];
    }
    while (count < PARTY_SIZE)
        ZeroMonData(&gPlayerParty[count++]);
    if (gPartnerTrainerId != PARTNER_NONE)
        FillPartnerParty(gPartnerTrainerId);
}

void BXPY_SelectPartyMembers(struct Pokemon *party, u8 *enteredMons, enum BattleTrainer trainer)
{
    struct Pokemon tempParty[PARTY_SIZE] = {0};
    u32 capacity = BXPY_Capacity(trainer);
    if (trainer == B_TRAINER_PLAYER && (gBattleTypeFlags & BATTLE_TYPE_FRONTIER))
        FrontierTrackSelection(enteredMons);
    if ((trainer == B_TRAINER_OPPONENT_A || trainer == B_TRAINER_OPPONENT_B)
     && !(gBattleTypeFlags & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_PREPARED_FACILITY)))
        ReorderTrainerGimmicks(trainer == B_TRAINER_OPPONENT_B ? PARTY_SIZE / 2 : 0, enteredMons, capacity);
    for (u32 i = 0; i < capacity; i++)
    {
        u8 slot = enteredMons[i];
        if (slot < capacity)
            tempParty[i] = party[slot];
        if (trainer == B_TRAINER_PLAYER)
            sSelectedSlots[i] = slot < capacity ? sOriginalSlots[slot] : PARTY_SIZE;
    }
    memcpy(party, tempParty, capacity * sizeof(*party));
}

void BXPY_RestoreParty(void)
{
    if (BXPY_RETAIN_CHANGES && FlagGet(B_FLAG_BXPY))
        for (u32 i = 0; i < BXPY_Capacity(B_TRAINER_PLAYER); ++i)
            if (sSelectedSlots[i] < PARTY_SIZE)
                SavePlayerPartyMon(sSelectedSlots[i], &gPlayerParty[i]);
    // This is a same-session snapshot. LoadPlayerParty also migrates old HP/status
    // fields on disk and can change the contents of unused party slots.
    gPlayerPartyCount = *GetSavedPlayerPartyCount();
    for (u32 i = 0; i < PARTY_SIZE; ++i)
        gPlayerParty[i] = *GetSavedPlayerPartyMon(i);
    BXPY_TryHealAfterBattle();
    FlagClear(B_FLAG_BXPY);
    gPartnerTrainerId = PARTNER_NONE;
}

bool8 BXPY_ShouldHideEnemyIndividualValues(enum PokemonSummaryScreenMode mode, enum PokemonSummarySkillsMode stats)
{
    return BXPY_IsSummaryScreenForEnemy(mode) && stats == SUMMARY_SKILLS_MODE_IVS && !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_IV;
}

static u32 BXPY_ConvertBattleTypeToFlags(enum BXPYBattleTypes battleType)
{
    bool32 hasSecondEnemy = TRAINER_BATTLE_PARAM.opponentB != TRAINER_NONE && TRAINER_BATTLE_PARAM.opponentB != 0xFFFF;
    bool32 hasPartner = (gPartnerTrainerId != PARTNER_NONE);

    u32 flags = BATTLE_TYPE_TRAINER;
    if (battleType == BXPY_BATTLE_SINGLE)
        return flags;

    flags |= BATTLE_TYPE_DOUBLE;
    if (hasSecondEnemy)
        flags |= BATTLE_TYPE_TWO_OPPONENTS;
    if (hasPartner)
        flags |= (BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER);

    return flags;
}

bool8 BXPY_IsSummaryScreenForEnemy(enum PokemonSummaryScreenMode mode)
{
    return (mode == SUMMARY_MODE_BXPY);
}

bool8 BXPY_ShouldHideEnemyAbility(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_ABILITY;
}

bool8 BXPY_ShouldHideEnemyNature(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_NATURE;
}

bool8 BXPY_ShouldHideEnemyEffortValues(enum PokemonSummaryScreenMode mode, enum PokemonSummarySkillsMode stats)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    if (stats != SUMMARY_SKILLS_MODE_EVS)
        return FALSE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_EV;
}

bool8 BXPY_ShouldHideEnemyTeraType(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_GIMMICK_TERA;
}

enum Type BXPY_TransformPageInfoType(enum PokemonSummaryScreenMode mode, enum Type originalTypeId, u32 spriteArrayId, u32 species)
{
    if (spriteArrayId == SUMMARY_SCREEN_SPRITE_ID_TYPE_TERA)
        return BXPY_ShouldHideEnemyTeraType(mode) ? TYPE_MYSTERY : originalTypeId;

    if (spriteArrayId != SUMMARY_SCREEN_SPRITE_ID_TYPE_1 && spriteArrayId != SUMMARY_SCREEN_SPRITE_ID_TYPE_2)
        return originalTypeId;

    enum BXPYTeamPreviewSpeciesModes speciesMode = BXPY_SummaryScreen_SpeciesVisibility(mode);
    u32 typeIndex = spriteArrayId - SPRITE_ARR_ID_TYPE;

    return BXPY_TransformType(speciesMode, originalTypeId, typeIndex, species);
}

enum Type BXPY_TransformType(enum BXPYTeamPreviewSpeciesModes mode, enum Type originalTypeId, u32 typeIndex, u16 species)
{
    switch (mode)
    {
    case BXPY_SPECIES_HIDE:
        return TYPE_MYSTERY;
    case BXPY_SPECIES_SHOW_BASE:
        return GetSpeciesType(GET_BASE_SPECIES_ID(species), typeIndex);
    default:
    case BXPY_SPECIES_SHOW_TRUE:
        return originalTypeId;
    }
}

enum Type BXPY_TransformPageBattleMoves(enum PokemonSummaryScreenMode mode, enum Type originalTypeId, u32 spriteArrayId)
{
    if (spriteArrayId < SUMMARY_SCREEN_SPRITE_ID_TYPE_MOVE_1 || spriteArrayId > SUMMARY_SCREEN_SPRITE_ID_TYPE_MOVE_4)
        return originalTypeId;

    if (BXPY_ShouldHideEnemyMoves(mode))
        return TYPE_MYSTERY;

    return originalTypeId;
}

enum Type BXPY_TransformTypeIfHidden(enum PokemonSummaryScreenMode mode, enum Type originalTypeId, u32 spriteArrayId, u32 species, enum PokemonSummaryScreenPage page)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return originalTypeId;

    switch (page)
    {
    case PSS_PAGE_INFO:
        return BXPY_TransformPageInfoType(mode, originalTypeId, spriteArrayId, species);
    case PSS_PAGE_BATTLE_MOVES:
        return BXPY_TransformPageBattleMoves(mode, originalTypeId, spriteArrayId);
    default:
        return originalTypeId;
    }
}

bool8 BXPY_ShouldHideEnemyMoves(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_MOVE;
}

enum BXPYTeamPreviewItemModes BXPY_GetEnemyItemVisibilityLevel(void)
{
    return BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_ITEM;
}

bool8 BXPY_SummaryScreen_ItemVisibility(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return BXPY_ITEM_SHOW_ITEM;

    return BXPY_GetEnemyItemVisibilityLevel();
}

bool8 BXPY_SummaryScreen_ShouldHideItem(enum PokemonSummaryScreenMode mode)
{
    return (BXPY_SummaryScreen_ItemVisibility(mode) == BXPY_ITEM_NO_VISIBILITY);
}

bool8 BXPY_SummaryScreen_ShouldShowHiddenItem(enum PokemonSummaryScreenMode mode)
{
    return (BXPY_SummaryScreen_ItemVisibility(mode) == BXPY_ITEM_SHOW_POSSESSION);
}

bool8 BXPY_SummaryScreen_ShouldShowFullItem(enum PokemonSummaryScreenMode mode)
{
    return (BXPY_SummaryScreen_ItemVisibility(mode) == BXPY_ITEM_SHOW_ITEM);
}

const u8 *BXPY_ReturnItemText(u16 item)
{
    static const u8 sText_Unknown[] = _("Unknown");
    static const u8 sText_Question[] = _("???");
    static const u8 sText_None[] = _("None");
    bool32 hasItem = (item != ITEM_NONE);

    switch (BXPY_GetEnemyItemVisibilityLevel())
    {
    default:
    case BXPY_ITEM_SHOW_ITEM:
        if (hasItem)
            return GetItemName(item);
        else
            return sText_None;
    case BXPY_ITEM_NO_VISIBILITY:
        return sText_Unknown;
    case BXPY_ITEM_SHOW_POSSESSION:
        if (hasItem)
            return sText_Question;
        else
            return sText_None;
    }
    return sText_Unknown;
}

enum BXPYTeamPreviewSpeciesModes BXPY_GetEnemySpeciesVisibilityLevel(void)
{
    return BXPY_TEAM_PREVIEW_SHOW_ENEMY_SPECIES;
}

enum BXPYTeamPreviewSpeciesModes BXPY_SummaryScreen_SpeciesVisibility(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return BXPY_SPECIES_SHOW_TRUE;

    return BXPY_GetEnemySpeciesVisibilityLevel();
}

bool8 BXPY_SummaryScreen_ShowBaseSpecies(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return (BXPY_GetEnemySpeciesVisibilityLevel() == BXPY_SPECIES_SHOW_BASE);
}

bool8 BXPY_SummaryScreen_HideSpecies(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return (BXPY_GetEnemySpeciesVisibilityLevel() == BXPY_SPECIES_HIDE);
}

bool8 BXPY_SummaryScreen_ShowTrueSpecies(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return TRUE;

    return (BXPY_GetEnemySpeciesVisibilityLevel() == BXPY_SPECIES_SHOW_TRUE);
}

bool8 BXPY_ShouldHideEnemyGender(void)
{
    return !BXPY_TEAM_PREVIEW_SHOW_ENEMY_GENDER;
}

bool8 BXPY_TeamPreview_ShouldHideEnemyGender(enum BattleSide side)
{
    if (side == B_SIDE_PLAYER)
        return FALSE;

    return BXPY_ShouldHideEnemyGender();
}

bool8 BXPY_SummaryScreen_ShouldHideEnemyGender(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return BXPY_ShouldHideEnemyGender();
}

u32 BXPY_SummaryScreen_TransformSpeciesId(enum PokemonSummaryScreenMode mode, u32 originalSpeciesId)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return originalSpeciesId;

    return BXPY_TransformSpeciesId(originalSpeciesId);
}

u32 BXPY_TeamPreview_TransformSpeciesId(u32 originalSpeciesId, enum BattleSide side)
{
    if (side == B_SIDE_PLAYER)
        return originalSpeciesId;

    return BXPY_TransformSpeciesId(originalSpeciesId);
}

u32 BXPY_TransformSpeciesId(u32 originalSpeciesId)
{
    switch (BXPY_GetEnemySpeciesVisibilityLevel())
    {
    case BXPY_SPECIES_SHOW_TRUE:
        return originalSpeciesId;
    case BXPY_SPECIES_SHOW_BASE:
        return GET_BASE_SPECIES_ID(originalSpeciesId);
    default:
    case BXPY_SPECIES_HIDE:
        return SPECIES_NONE;
    }
}

bool8 BXPY_ShouldHideEnemyLevel(void)
{
    return !BXPY_TEAM_PREVIEW_SHOW_ENEMY_LEVEL;
}

bool8 BXPY_TeamPreview_ShouldHideEnemyLevel(enum BattleSide side)
{
    if (side == B_SIDE_PLAYER)
        return FALSE;

    return BXPY_ShouldHideEnemyLevel();
}

bool8 BXPY_SummaryScreen_ShouldHideEnemyLevel(enum PokemonSummaryScreenMode mode)
{
    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    return BXPY_ShouldHideEnemyLevel();
}

bool8 BXPY_SummaryScreen_ShouldHideStats(enum PokemonSummaryScreenMode mode, enum PokemonSummarySkillsMode stats)
{
    if (stats != SUMMARY_SKILLS_MODE_STATS)
        return FALSE;

    if (!BXPY_IsSummaryScreenForEnemy(mode))
        return FALSE;

    if (BXPY_SummaryScreen_ShouldHideEnemyLevel(mode))
        return TRUE;

    if (!BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_EV || !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_IV)
        return TRUE;

    return !BXPY_OPEN_TEAM_SHEET_SHOW_ENEMY_STAT_NATURE;
}
