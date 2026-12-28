#include "global.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "encounter_randomizer.h"
#include "event_data.h"
#include "pokemon.h"
#include "random.h"
#include "constants/pokemon.h"
#include "constants/vars.h"

#define ENCOUNTER_RANDOMIZER_MAX_TRIES 2000
#define GIFT_RANDOMIZER_SLOT_SALT_BASE 0x47465400

static u16 GetTotalBST(u16 species);
static bool32 IsRegionalForm(u16 species);
static bool32 IsBattleOnlyOrInvalidForm(u16 species);
static u16 GetRandomizedSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 slotSalt, bool32 isEggGift);
static bool32 IsValidRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings, bool32 isEggGift);
static u32 EncounterRandomizerHash(u16 originalSpecies, u16 seed, u16 settings, u32 slotSalt, u32 attempt);

void EncounterRandomizer(void)
{
    u16 settings = 0;
    u16 seed;

    if (!VarGet(VAR_0x8004))
    {
        VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, FALSE);
        VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, 0);
        VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, 0);
        return;
    }

    if (VarGet(VAR_0x8005))
        settings |= ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED;
    if (VarGet(VAR_0x8006))
        settings |= ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS;
    if (VarGet(VAR_0x8007))
        settings |= ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS;
    if (VarGet(VAR_0x8008))
        settings |= ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS;

    seed = Random();
    if (seed == 0)
        seed = 1;

    VarSet(VAR_ENCOUNTER_RANDOMIZER_ENABLED, TRUE);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS, settings);
    VarSet(VAR_ENCOUNTER_RANDOMIZER_SEED, seed);
}

bool32 IsEncounterRandomizerEnabled(void)
{
    return VarGet(VAR_ENCOUNTER_RANDOMIZER_ENABLED) != FALSE;
}

bool32 IsEncounterRandomizerAllowedInCurrentMap(void)
{
    return !InBattlePike() && CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE;
}

u16 GetRandomizedWildEncounterSpecies(u16 species)
{
    return GetRandomizedWildEncounterSpeciesForSlot(species, 0);
}

u16 GetRandomizedWildEncounterSpeciesForSlot(u16 species, u32 slotSalt)
{
    if (!IsEncounterRandomizerEnabled() || !IsEncounterRandomizerAllowedInCurrentMap())
        return species;

    return GetRandomizedWildEncounterSpeciesForSeedAndSlot(
        species,
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SEED),
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS),
        slotSalt);
}

u16 GetRandomizedWildEncounterSpeciesForSeed(u16 species, u16 seed, u16 settings)
{
    return GetRandomizedWildEncounterSpeciesForSeedAndSlot(species, seed, settings, 0);
}

u16 GetRandomizedWildEncounterSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 slotSalt)
{
    return GetRandomizedSpeciesForSeedAndSlot(species, seed, settings, slotSalt, FALSE);
}

u16 GetRandomizedGiftSpecies(u16 species, u32 giftSlot)
{
    if (!IsEncounterRandomizerEnabled())
        return species;

    return GetRandomizedGiftSpeciesForSeedAndSlot(
        species,
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SEED),
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS),
        giftSlot);
}

u16 GetRandomizedGiftSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 giftSlot)
{
    return GetRandomizedSpeciesForSeedAndSlot(species, seed, settings, GIFT_RANDOMIZER_SLOT_SALT_BASE ^ giftSlot, FALSE);
}

u16 GetRandomizedGiftEggSpecies(u16 species, u32 giftSlot)
{
    if (!IsEncounterRandomizerEnabled())
        return species;

    return GetRandomizedGiftEggSpeciesForSeedAndSlot(
        species,
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SEED),
        VarGet(VAR_ENCOUNTER_RANDOMIZER_SETTINGS),
        giftSlot);
}

u16 GetRandomizedGiftEggSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 giftSlot)
{
    return GetRandomizedSpeciesForSeedAndSlot(species, seed, settings, GIFT_RANDOMIZER_SLOT_SALT_BASE ^ giftSlot, TRUE);
}

u16 ScriptGetRandomizedGiftSpecies(void)
{
    return GetRandomizedGiftSpecies(gSpecialVar_0x8004, gSpecialVar_0x8005);
}

u16 ScriptGetRandomizedGiftEggSpecies(void)
{
    return GetRandomizedGiftEggSpecies(gSpecialVar_0x8004, gSpecialVar_0x8005);
}

static u16 GetRandomizedSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 slotSalt, bool32 isEggGift)
{
    u32 i;

    if (species == SPECIES_NONE || species == SPECIES_EGG || !IsSpeciesEnabled(species))
        return species;

    for (i = 0; i < ENCOUNTER_RANDOMIZER_MAX_TRIES; i++)
    {
        u16 candidate = SPECIES_NONE + 1 + (EncounterRandomizerHash(species, seed, settings, slotSalt, i) % (NUM_SPECIES - 1));

        if (candidate == species)
            continue;
        if (IsValidRandomizerSpecies(candidate, species, settings, isEggGift))
            return candidate;
    }

    return species;
}

bool32 IsValidEncounterRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings)
{
    return IsValidRandomizerSpecies(species, originalSpecies, settings, FALSE);
}

bool32 IsValidGiftEggRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings)
{
    return IsValidRandomizerSpecies(species, originalSpecies, settings, TRUE);
}

static bool32 IsValidRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings, bool32 isEggGift)
{
    if (species == SPECIES_NONE || species == SPECIES_EGG || !IsSpeciesEnabled(species))
        return FALSE;
    if (isEggGift && gSpeciesInfo[species].eggGroups[0] == EGG_GROUP_NO_EGGS_DISCOVERED)
        return FALSE;
    if (gSpeciesInfo[species].isWonderTradeBanned)
        return FALSE;
    if (gSpeciesInfo[species].isRestrictedLegendary && !(settings & ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS))
        return FALSE;
    if (gSpeciesInfo[species].isSubLegendary && !(settings & ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS))
        return FALSE;
    if (gSpeciesInfo[species].isMythical && !(settings & ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS))
        return FALSE;
    if (IsBattleOnlyOrInvalidForm(species))
        return FALSE;

    if (settings & ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED)
    {
        s32 originalBst = GetTotalBST(originalSpecies);
        s32 candidateBst = GetTotalBST(species);
        s32 diff = originalBst - candidateBst;
        s32 maxDiff = (originalBst > 540) ? 150 : 100;

        if (diff < 0)
            diff *= -1;
        if (diff > maxDiff)
            return FALSE;
    }

    return TRUE;
}

static bool32 IsBattleOnlyOrInvalidForm(u16 species)
{
    if (gSpeciesInfo[species].isMegaEvolution
        || gSpeciesInfo[species].isGigantamax
        || gSpeciesInfo[species].isTotem
        || gSpeciesInfo[species].isUltraBurst
        || gSpeciesInfo[species].isTeraForm
        || gSpeciesInfo[species].isPrimalReversion
        || gSpeciesInfo[species].cannotBeTraded)
        return TRUE;

    return GetFormIdFromFormSpeciesId(species) != 0 && !IsRegionalForm(species);
}

static bool32 IsRegionalForm(u16 species)
{
    return gSpeciesInfo[species].isAlolanForm
        || gSpeciesInfo[species].isGalarianForm
        || gSpeciesInfo[species].isHisuianForm
        || gSpeciesInfo[species].isPaldeanForm;
}

static u16 GetTotalBST(u16 species)
{
    return GetSpeciesBaseHP(species)
         + GetSpeciesBaseAttack(species)
         + GetSpeciesBaseDefense(species)
         + GetSpeciesBaseSpeed(species)
         + GetSpeciesBaseSpAttack(species)
         + GetSpeciesBaseSpDefense(species);
}

static u32 EncounterRandomizerHash(u16 originalSpecies, u16 seed, u16 settings, u32 slotSalt, u32 attempt)
{
    u32 hash = originalSpecies;

    hash ^= seed << 16;
    hash ^= settings << 8;
    hash ^= slotSalt;
    hash ^= attempt * 0x9E3779B9;
    hash ^= hash >> 16;
    hash *= 0x85EBCA6B;
    hash ^= hash >> 13;
    hash *= 0xC2B2AE35;
    hash ^= hash >> 16;
    return hash;
}
