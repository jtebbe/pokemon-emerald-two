#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "item.h"
#include "main.h"
#include "new_game.h"
#include "nuzlocke.h"
#include "overworld.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "string_util.h"
#include "constants/flags.h"
#include "constants/global.h"
#include "constants/item_effects.h"
#include "constants/region_map_sections.h"
#include "constants/species.h"
#include "constants/vars.h"

#define NUZLOCKE_MODE_ENABLED (1 << 0)
#define NUZLOCKE_MODE_STARTED (1 << 1)
#define NUZLOCKE_MAPSEC_FLAGS_COUNT ((MAPSEC_COUNT + 7) / 8)
#define NUZLOCKE_TEXT_EOS 0xFF

EWRAM_DATA static bool8 sNuzlockeBattleConsumesEncounter = FALSE;
EWRAM_DATA static bool8 sNuzlockeCaughtInBattle = FALSE;
EWRAM_DATA static u16 sNuzlockeBattleMapSec;
EWRAM_DATA static u16 sNuzlockeAllowedFamilies[2] = {SPECIES_NONE, SPECIES_NONE};

static u16 GetNuzlockeFamilyRoot(u16 species)
{
    u16 preEvo;

    if (species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return SPECIES_NONE;

    species = GetFormSpeciesId(species, 0);
    while ((preEvo = GetSpeciesPreEvolution(species)) != SPECIES_NONE)
        species = GetFormSpeciesId(preEvo, 0);

    return species;
}

static bool32 IsSameNuzlockeFamily(u16 speciesA, u16 speciesB)
{
    speciesA = GetNuzlockeFamilyRoot(speciesA);
    speciesB = GetNuzlockeFamilyRoot(speciesB);

    return speciesA != SPECIES_NONE && speciesA == speciesB;
}

static bool32 IsNuzlockeFamilyRegistered(u16 species)
{
    u16 family = GetNuzlockeFamilyRoot(species);

    if (family == SPECIES_NONE)
        return FALSE;

    return (gSaveBlock3Ptr->nuzlockeFamilySpecies[family / 8] & (1 << (family % 8))) != 0;
}

static void RegisterNuzlockeFamily(u16 species)
{
    u16 family = GetNuzlockeFamilyRoot(species);

    if (family != SPECIES_NONE)
        gSaveBlock3Ptr->nuzlockeFamilySpecies[family / 8] |= 1 << (family % 8);
}

static bool32 IsOwnedPartyFamily(u16 species)
{
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        u16 owned = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);

        if (owned != SPECIES_NONE && owned != SPECIES_EGG && IsSameNuzlockeFamily(species, owned))
            return TRUE;
    }

    return FALSE;
}

static bool32 IsOwnedStorageFamily(u16 species)
{
    u32 box, pos;

    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(box, pos);
            u16 owned = GetBoxMonData(boxMon, MON_DATA_SPECIES_OR_EGG);

            if (owned != SPECIES_NONE && owned != SPECIES_EGG && IsSameNuzlockeFamily(species, owned))
                return TRUE;
        }
    }

    return FALSE;
}

static bool32 ShouldAutoStartHardcoreNuzlocke(void)
{
    return FlagGet(FLAG_ADVENTURE_STARTED) || VarGet(VAR_BIRCH_LAB_STATE) >= 5;
}

bool32 IsHardcoreNuzlockeEnabled(void)
{
    return (gSaveBlock3Ptr->nuzlockeMode & NUZLOCKE_MODE_ENABLED) != 0
        || IsNewGameIntroHardcoreNuzlockeSelected();
}

bool32 IsHardcoreNuzlockeStarted(void)
{
    if (IsHardcoreNuzlockeEnabled()
     && !(gSaveBlock3Ptr->nuzlockeMode & NUZLOCKE_MODE_STARTED)
     && ShouldAutoStartHardcoreNuzlocke())
        gSaveBlock3Ptr->nuzlockeMode |= NUZLOCKE_MODE_STARTED;

    return (gSaveBlock3Ptr->nuzlockeMode & NUZLOCKE_MODE_STARTED) != 0;
}

void SetHardcoreNuzlockeEnabled(bool32 enabled)
{
    if (enabled)
    {
        gSaveBlock3Ptr->nuzlockeMode |= NUZLOCKE_MODE_ENABLED;
        gSaveBlock2Ptr->optionsBattleStyle = OPTIONS_BATTLE_STYLE_SET;
    }
}

void StartHardcoreNuzlocke(void)
{
    if (IsHardcoreNuzlockeEnabled())
        gSaveBlock3Ptr->nuzlockeMode |= NUZLOCKE_MODE_STARTED;
}

void ResetHardcoreNuzlocke(void)
{
    gSaveBlock3Ptr->nuzlockeMode = 0;
    memset(gSaveBlock3Ptr->nuzlockeMapSecs, 0, sizeof(gSaveBlock3Ptr->nuzlockeMapSecs));
    memset(gSaveBlock3Ptr->nuzlockeFamilySpecies, 0, sizeof(gSaveBlock3Ptr->nuzlockeFamilySpecies));
    HardcoreNuzlockeClearBattleState();
}

void Script_StartHardcoreNuzlocke(void)
{
    StartHardcoreNuzlocke();
}

u16 Script_IsHardcoreNuzlockeEnabled(void)
{
    gSpecialVar_Result = IsHardcoreNuzlockeEnabled();
    return gSpecialVar_Result;
}

bool32 IsNuzlockeNicknameValid(u16 species, const u8 *nickname)
{
    u8 cleanNickname[POKEMON_NAME_LENGTH + 1];

    if (species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return TRUE;

    StringCopy(cleanNickname, nickname);
    StringGet_Nickname(cleanNickname);

    return cleanNickname[0] != NUZLOCKE_TEXT_EOS && StringCompare(cleanNickname, GetSpeciesName(species)) != 0;
}

bool32 ShouldForceNuzlockeNickname(u16 species, const u8 *nickname)
{
    return IsHardcoreNuzlockeEnabled() && !IsNuzlockeNicknameValid(species, nickname);
}

u16 Script_IsNuzlockeSelectedPartyNicknameValid(void)
{
    u16 species;
    u8 nickname[POKEMON_NAME_LENGTH + 1];

    if (gSpecialVar_0x8004 >= PARTY_SIZE)
    {
        gSpecialVar_Result = FALSE;
        return gSpecialVar_Result;
    }

    species = GetMonData(&gPlayerParty[gSpecialVar_0x8004], MON_DATA_SPECIES);
    GetMonData(&gPlayerParty[gSpecialVar_0x8004], MON_DATA_NICKNAME, nickname);
    gSpecialVar_Result = IsNuzlockeNicknameValid(species, nickname);
    return gSpecialVar_Result;
}

u16 Script_IsNuzlockeSelectedBoxNicknameValid(void)
{
    struct BoxPokemon *boxMon;
    u16 species;
    u8 nickname[POKEMON_NAME_LENGTH + 1];

    if (gSpecialVar_MonBoxId >= TOTAL_BOXES_COUNT || gSpecialVar_MonBoxPos >= IN_BOX_COUNT)
    {
        gSpecialVar_Result = FALSE;
        return gSpecialVar_Result;
    }

    boxMon = GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos);
    species = GetBoxMonData(boxMon, MON_DATA_SPECIES);
    GetBoxMonData(boxMon, MON_DATA_NICKNAME, nickname);
    gSpecialVar_Result = IsNuzlockeNicknameValid(species, nickname);
    return gSpecialVar_Result;
}

void Script_RegisterSelectedPartyNuzlockeFamily(void)
{
    u16 species;

    if (gSpecialVar_0x8004 >= PARTY_SIZE)
        return;

    species = GetMonData(&gPlayerParty[gSpecialVar_0x8004], MON_DATA_SPECIES);
    HardcoreNuzlockeRegisterOwnedSpecies(species);
}

void Script_RegisterSelectedBoxNuzlockeFamily(void)
{
    struct BoxPokemon *boxMon;
    u16 species;

    if (gSpecialVar_MonBoxId >= TOTAL_BOXES_COUNT || gSpecialVar_MonBoxPos >= IN_BOX_COUNT)
        return;

    boxMon = GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos);
    species = GetBoxMonData(boxMon, MON_DATA_SPECIES);
    HardcoreNuzlockeRegisterOwnedSpecies(species);
}

bool32 IsHardcoreNuzlockeBattleItemAllowed(u16 itemId)
{
    return !IsHardcoreNuzlockeStarted() || GetItemBattleUsage(itemId) == EFFECT_ITEM_THROW_BALL;
}

bool32 HardcoreNuzlockeIsSpeciesClauseDupe(u16 species)
{
    if (!IsHardcoreNuzlockeEnabled() || species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return FALSE;

    return IsNuzlockeFamilyRegistered(species) || IsOwnedPartyFamily(species) || IsOwnedStorageFamily(species);
}

bool32 HardcoreNuzlockeHasMapSecEncounter(u16 mapSec)
{
    if (mapSec >= MAPSEC_COUNT)
        return TRUE;

    return (gSaveBlock3Ptr->nuzlockeMapSecs[mapSec / 8] & (1 << (mapSec % 8))) != 0;
}

void HardcoreNuzlockeSetMapSecEncounter(u16 mapSec)
{
    if (mapSec < MAPSEC_COUNT)
        gSaveBlock3Ptr->nuzlockeMapSecs[mapSec / 8] |= 1 << (mapSec % 8);
}

void HardcoreNuzlockeClearBattleState(void)
{
    sNuzlockeBattleConsumesEncounter = FALSE;
    sNuzlockeCaughtInBattle = FALSE;
    sNuzlockeBattleMapSec = MAPSEC_NONE;
    sNuzlockeAllowedFamilies[0] = SPECIES_NONE;
    sNuzlockeAllowedFamilies[1] = SPECIES_NONE;
}

// Frontier battles use temporary parties and their own loss conditions.
// Wild rooms also share a map section with ordinary outdoor encounters.
static bool32 IsFrontierChallengeBattle(void)
{
    return (gBattleTypeFlags & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_PREPARED_FACILITY | BATTLE_TYPE_TOWER_LINK_MULTI)) != 0;
}

void HardcoreNuzlockePrepareWildBattle(bool32 isDouble)
{
    u32 i;
    u32 slots = isDouble ? 2 : 1;

    HardcoreNuzlockeClearBattleState();

    if (IsFrontierChallengeBattle() || !IsHardcoreNuzlockeEnabled() || !IsHardcoreNuzlockeStarted())
        return;

    sNuzlockeBattleMapSec = GetCurrentRegionMapSectionId();
    if (HardcoreNuzlockeHasMapSecEncounter(sNuzlockeBattleMapSec))
        return;

    for (i = 0; i < slots; i++)
    {
        u16 species = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES_OR_EGG);

        if (species == SPECIES_NONE || species == SPECIES_EGG || HardcoreNuzlockeIsSpeciesClauseDupe(species))
            continue;

        sNuzlockeAllowedFamilies[i] = GetNuzlockeFamilyRoot(species);
        sNuzlockeBattleConsumesEncounter = TRUE;
    }

    if (sNuzlockeBattleConsumesEncounter)
        HardcoreNuzlockeSetMapSecEncounter(sNuzlockeBattleMapSec);
}

bool32 HardcoreNuzlockeCanThrowBallAt(u16 species)
{
    u32 i;
    u16 family = GetNuzlockeFamilyRoot(species);

    if (!IsHardcoreNuzlockeEnabled() || !IsHardcoreNuzlockeStarted())
        return TRUE;

    if (sNuzlockeCaughtInBattle || family == SPECIES_NONE)
        return FALSE;

    if (!sNuzlockeBattleConsumesEncounter)
        return FALSE;

    for (i = 0; i < ARRAY_COUNT(sNuzlockeAllowedFamilies); i++)
    {
        if (family == sNuzlockeAllowedFamilies[i])
            return TRUE;
    }

    return FALSE;
}

void HardcoreNuzlockeRegisterOwnedSpecies(u16 species)
{
    if (!IsHardcoreNuzlockeEnabled())
        return;

    if (species != SPECIES_NONE && species < NUM_SPECIES && species != SPECIES_EGG)
    {
        RegisterNuzlockeFamily(species);
        GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_CAUGHT);
    }
}

void HardcoreNuzlockeRegisterCaughtSpecies(u16 species)
{
    HardcoreNuzlockeRegisterOwnedSpecies(species);

    sNuzlockeCaughtInBattle = TRUE;
}

static bool32 ApplyNuzlockeDeathRules(void)
{
    return !IsFrontierChallengeBattle() && IsHardcoreNuzlockeStarted();
}

bool32 HardcoreNuzlockePartyWiped(void)
{
    return ApplyNuzlockeDeathRules() && CountPartyAliveNonEggMonsExcept(PARTY_SIZE) == 0;
}

bool32 HardcoreNuzlockeHandleBattleEnd(void)
{
    if (HardcoreNuzlockePartyWiped())
    {
#if TESTING
        gSpecialVar_Result = TRUE;
#else
        ClearSaveData();
        Save_ResetSaveCounters();
        DoSoftReset();
#endif
        return TRUE;
    }

    HardcoreNuzlockeDeleteFaintedPartyMons();
    return FALSE;
}

void HardcoreNuzlockeDeleteFaintedPartyMons(void)
{
    u32 i;
    u32 noItem = ITEM_NONE;

    if (!ApplyNuzlockeDeathRules())
        return;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);
        u16 hp = GetMonData(&gPlayerParty[i], MON_DATA_HP);
        u16 item = GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM);

        if (species == SPECIES_NONE || species == SPECIES_EGG || hp != 0)
            continue;

        if (item != ITEM_NONE)
        {
            if (!AddBagItem(item, 1))
                AddPCItem(item, 1);
            SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &noItem);
        }

        HardcoreNuzlockeRegisterOwnedSpecies(species);
        ZeroMonData(&gPlayerParty[i]);
    }

    CompactPartySlots();
    CalculatePlayerPartyCount();
}
