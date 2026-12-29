#include "global.h"
#include "constants/battle_frontier.h"
#include "grand_casino.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "battle_tower.h"
#include "data.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "frontier_facility.h"
#include "frontier_rest.h"
#include "frontier_util.h"
#include "constants/frontier_util.h"
#include "trainer_pools.h"
#include "main.h"
#include "overworld.h"
#include "pokemon.h"
#include "random.h"
#include "sound.h"
#include "string_util.h"
#include "constants/heal_locations.h"
#include "constants/map_event_ids.h"
#include "constants/maps.h"
#include "constants/characters.h"
#include "constants/items.h"

#define CASINO_LEVEL 50

static const struct
{
    u16 rule;
    const u8 *name;
} sRules[] =
{
    {CASINO_RULE_TRICK_ROOM, COMPOUND_STRING("Infinite Trick Room")},
    {CASINO_RULE_INVERSE, COMPOUND_STRING("Inverse Battle")},
    {CASINO_RULE_CLASSIC, COMPOUND_STRING("Pre-Gen 4 Physical Special Split")},
    {CASINO_RULE_SUN, COMPOUND_STRING("Permanent Sun")},
    {CASINO_RULE_RAIN, COMPOUND_STRING("Permanent Rain")},
    {CASINO_RULE_SWAP_TEAMS, COMPOUND_STRING("Swap Teams")},
    {CASINO_RULE_SWAP_HALF, COMPOUND_STRING("Swap Half of Each Team")},
    {CASINO_RULE_SEA_OF_FIRE, COMPOUND_STRING("Permanent Sea of Fire")},
    {CASINO_RULE_NO_GIMMICKS, COMPOUND_STRING("No Gimmicks")},
    {CASINO_RULE_SNOW, COMPOUND_STRING("Permanent Snow")},
    {CASINO_RULE_SAND, COMPOUND_STRING("Permanent Sand")},
    {CASINO_RULE_GRAVITY, COMPOUND_STRING("Permanent Gravity")},
    {CASINO_RULE_INVERT_STATS, COMPOUND_STRING("Inverted Stat Changes")},
    {CASINO_RULE_SHUFFLE_ITEMS, COMPOUND_STRING("Shuffle Held Items")},
    {CASINO_RULE_ALWAYS_CRIT, COMPOUND_STRING("Guaranteed Critical Hits")},
};
STATIC_ASSERT(ARRAY_COUNT(sRules) == CASINO_RULE_COUNT, GrandCasinoRuleCountMatchesReelSize);

struct CasinoSwap
{
    u8 playerSlots;
    u8 opponentSlots;
};

static EWRAM_DATA struct
{
    struct Pokemon originalParty[PARTY_SIZE];
    struct Pokemon opponentParty[PARTY_SIZE];
    u16 opponents[GRAND_CASINO_ROUNDS];
    u8 brainStatus;
    u8 regulation;
    u8 round;
    u16 rules;
    u8 order[3];
    struct CasinoSwap halfSwap;
    struct CasinoSwap restrictedSlots;
    u8 originalPartyCount;
    u16 previousOpponentGfx;
    bool8 active;
    bool8 partyReplaced;
} sCasino = {0};

static bool32 CanAddCasinoSpecies(u16 species, u32 regulation, const u16 roster[], u32 count)
{
    if (species == SPECIES_NONE || species == SPECIES_EGG || !IsSpeciesEnabled(species))
        return FALSE;

    if (!FrontierSpeciesAllowed(FRONTIER_FACILITY_ARENA, regulation, species))
        return FALSE;

    u32 restricted = FrontierIsRestricted(species);
    for (u32 i = 0; i < count; i++)
    {
        if (SpeciesToNationalPokedexNum(roster[i]) == SpeciesToNationalPokedexNum(species))
            return FALSE;
        restricted += FrontierIsRestricted(roster[i]);
    }
    return restricted <= FrontierRestrictedLimit(FRONTIER_FACILITY_ARENA, regulation);
}

static bool32 IsCasinoRosterLegal(const u16 roster[PARTY_SIZE], u32 regulation)
{
    if (regulation >= CASINO_REG_COUNT)
        return FALSE;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (!CanAddCasinoSpecies(roster[i], regulation, roster, i))
            return FALSE;
    }
    return TRUE;
}

// Report every member of a conflicting group. The player chooses which
// duplicate or excess restricted Pokémon to replace, regardless of party order.
bool16 ValidateGrandCasinoParty(void)
{
    u32 regulation = gSpecialVar_0x8004;
    u32 invalid = 0, repeatedItems = 0, restricted = 0;
    u16 species[PARTY_SIZE];
    gStringVar1[0] = EOS;
    gSpecialVar_0x8005 = FALSE; // A roster conflict
    gSpecialVar_0x8006 = FALSE; // Item clause
    gSpecialVar_0x8007 = FALSE; // Incomplete party
    if (regulation >= CASINO_REG_COUNT)
        return FALSE;

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        species[i] = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);
        if (species[i] == SPECIES_NONE)
        {
            gSpecialVar_0x8007 = TRUE;
            continue;
        }
        if (species[i] == SPECIES_EGG || !IsSpeciesEnabled(species[i]))
        {
            invalid |= 1u << i;
            continue;
        }
        if (FrontierIsRestricted(species[i]))
            restricted |= 1u << i;
        else if (!FrontierSpeciesAllowed(FRONTIER_FACILITY_ARENA, regulation, species[i]))
            invalid |= 1u << i;
        u16 item = gPlayerParty[i].box.heldItem;
        for (u32 j = 0; j < i; j++)
        {
            if (species[j] == SPECIES_NONE || species[j] == SPECIES_EGG)
                continue;
            if (SpeciesToNationalPokedexNum(species[i]) == SpeciesToNationalPokedexNum(species[j]))
                invalid |= (1u << i) | (1u << j);
            if (item != ITEM_NONE && item == gPlayerParty[j].box.heldItem)
                repeatedItems |= (1u << i) | (1u << j);
        }
    }
    if (__builtin_popcount(restricted) > FrontierRestrictedLimit(FRONTIER_FACILITY_ARENA, regulation))
        invalid |= restricted;
    gSpecialVar_0x8005 = invalid != 0;
    gSpecialVar_0x8006 = repeatedItems != 0;
    u32 printed = 0;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (!((invalid | repeatedItems) & (1u << i)))
            continue;
        // Two species per line, with scrolling for a third line.
        if (printed)
            StringAppend(gStringVar1, printed & 1 ? COMPOUND_STRING(", ")
                : printed == 2 ? COMPOUND_STRING(",\n") : COMPOUND_STRING(",\l"));
        StringAppend(gStringVar1, species[i] == SPECIES_EGG ? COMPOUND_STRING("Egg") : GetSpeciesName(species[i]));
        printed++;
    }
    return printed == 0 && !gSpecialVar_0x8007;
}

static void PickCasinoOpponents(void)
{
    for (u32 round = 0; round < ARRAY_COUNT(sCasino.opponents); round++)
        sCasino.opponents[round] = DrawFrontierOpponent(FRONTIER_FACILITY_ARENA, sCasino.opponents, round);
}

void StartGrandCasino(void)
{
    memset(&sCasino, 0, sizeof(sCasino));
    sCasino.regulation = gSpecialVar_0x8004;
    sCasino.originalPartyCount = gPlayerPartyCount;
    sCasino.previousOpponentGfx = VarGet(VAR_OBJ_GFX_ID_F);
    sCasino.active = TRUE;
    sCasino.brainStatus = GetPreparedFrontierBrainStatus(FRONTIER_FACILITY_ARENA);
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_ARENA].stage = 0;
    memcpy(sCasino.originalParty, gPlayerParty, sizeof(sCasino.originalParty));
    PickCasinoOpponents();
}

bool16 IsGrandCasinoActive(void)
{
    return sCasino.active;
}

bool32 StoreCasinoRest(struct FrontierRest *rest)
{
    if (!sCasino.active || sCasino.partyReplaced || gPlayerPartyCount != PARTY_SIZE)
        return FALSE;

    rest->previousOpponentGfx = sCasino.previousOpponentGfx;
    rest->brainStatus = sCasino.brainStatus;
    rest->casino.round = sCasino.round;
    rest->casino.regulation = sCasino.regulation;
    memcpy(rest->casino.opponents, sCasino.opponents, sizeof(sCasino.opponents));
    return TRUE;
}

void RestoreCasinoRest(const struct FrontierRest *rest)
{
    // RecordGrandCasinoGame restores the original party before offering a rest.
    memset(&sCasino, 0, sizeof(sCasino));
    sCasino.active = TRUE;
    sCasino.previousOpponentGfx = rest->previousOpponentGfx;
    sCasino.brainStatus = rest->brainStatus;
    sCasino.round = rest->casino.round;
    sCasino.regulation = rest->casino.regulation;
    memcpy(sCasino.opponents, rest->casino.opponents, sizeof(sCasino.opponents));
    memcpy(sCasino.originalParty, gPlayerParty, sizeof(sCasino.originalParty));
    sCasino.originalPartyCount = gPlayerPartyCount;
}

static bool32 IsGretaRound(void)
{
    return sCasino.round == GRAND_CASINO_ROUNDS - 1 && sCasino.brainStatus != FRONTIER_BRAIN_NOT_READY;
}

const struct Trainer *GetGrandCasinoOpponent(void)
{
    if (IsGretaRound())
        return &gTrainers[GetTrainerDifficultyLevel(TRAINER_GRETA)][TRAINER_GRETA];
    return GetFrontierOpponent(sCasino.opponents[min(sCasino.round, GRAND_CASINO_ROUNDS - 1)]);
}

static bool32 BuildCasinoOpponentParty(u16 roster[PARTY_SIZE])
{
    u16 picks[PARTY_SIZE];
    u32 setCount;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&setCount);
    u32 otId = Random32();

    if (IsGretaRound())
    {
        const struct TrainerMon *team = GetFrontierBrainRoster(FRONTIER_FACILITY_ARENA, sCasino.regulation,
            sCasino.brainStatus == FRONTIER_BRAIN_GOLD || sCasino.brainStatus == FRONTIER_BRAIN_STREAK_LONG);
        if (team == NULL)
            return FALSE;
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            roster[i] = team[i].species;
            CreateFacilityMon(&team[i], CASINO_LEVEL, 31, otId, 0, &sCasino.opponentParty[i]);
        }
        return IsCasinoRosterLegal(roster, sCasino.regulation);
    }

    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        picks[i] = ChooseFrontierSetForMode(FRONTIER_FACILITY_ARENA, sCasino.regulation,
                        sCasino.opponents[sCasino.round], picks, i, FrontierRestrictedLimit(FRONTIER_FACILITY_ARENA, sCasino.regulation));
        if (picks[i] >= setCount)
            return FALSE;
        const struct TrainerMon *set = &sets[picks[i]];
        SetFrontierPreviewSet(i, picks[i]);
        roster[i] = set->species;
        CreateFacilityMon(set, CASINO_LEVEL, 31, otId, 0, &sCasino.opponentParty[i]);
    }
    return TRUE;
}

#if TESTING
bool32 GrandCasinoTestBuildRoster(u32 regulation, u16 *roster)
{
    u32 savedRegulation = sCasino.regulation;
    sCasino.regulation = regulation;
    bool32 result = BuildCasinoOpponentParty(roster);
    sCasino.regulation = savedRegulation;
    return result;
}
#endif

static u32 GetCasinoRestrictedSlots(const u16 roster[PARTY_SIZE])
{
    u32 slots = 0;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (FrontierIsRestricted(roster[i]))
            slots |= 1u << i;
    }
    return slots;
}

static bool32 ChooseCasinoHalfSwap(const u16 player[PARTY_SIZE], const u16 opponent[PARTY_SIZE])
{
    enum NationalDexOrder opponentDex[PARTY_SIZE];
    u8 matchingSlots[PARTY_SIZE] = {0};
    for (u32 i = 0; i < PARTY_SIZE; i++)
        opponentDex[i] = SpeciesToNationalPokedexNum(opponent[i]);
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        enum NationalDexOrder dex = SpeciesToNationalPokedexNum(player[i]);
        for (u32 j = 0; j < PARTY_SIZE; j++)
        {
            u16 item = sCasino.originalParty[i].box.heldItem;
            if (dex == opponentDex[j] || (item != ITEM_NONE && item == sCasino.opponentParty[j].box.heldItem))
                matchingSlots[i] |= 1u << j;
        }
    }

    u8 choices[1 << PARTY_SIZE];
    u32 choiceCount = 0;
    for (u32 slots = 1; slots < (1u << PARTY_SIZE); slots++)
    {
        if (__builtin_popcount(slots) == PARTY_SIZE / 2)
            choices[choiceCount++] = slots;
    }

    u32 eligible = 0;
    for (u32 i = 0; i < choiceCount; i++)
    {
        u32 playerSlots = choices[i];
        u32 mustSwap = 0, mustStay = 0;
        for (u32 slot = 0; slot < PARTY_SIZE; slot++)
        {
            if (playerSlots & (1u << slot))
                mustSwap |= matchingSlots[slot];
            else
                mustStay |= matchingSlots[slot];
        }
        u32 restrictedSent = __builtin_popcount(playerSlots & sCasino.restrictedSlots.playerSlots);
        for (u32 j = 0; j < choiceCount; j++)
        {
            u32 opponentSlots = choices[j];
            // Each shared species or held item must move on both sides or neither.
            if ((opponentSlots & mustSwap) != mustSwap || (opponentSlots & mustStay))
                continue;
            if (restrictedSent != __builtin_popcount(opponentSlots & sCasino.restrictedSlots.opponentSlots))
                continue;
            if (RandomUniform(RNG_NONE, 0, eligible++) == 0)
            {
                sCasino.halfSwap.playerSlots = playerSlots;
                sCasino.halfSwap.opponentSlots = opponentSlots;
            }
        }
    }
    return eligible != 0;
}

static u16 RollCasinoRules(u8 order[3], u32 count, u32 unavailableRules)
{
    u16 rules = 0;
    for (u32 spin = 0; spin < count; spin++)
    {
        u8 choices[ARRAY_COUNT(sRules)];
        u32 numChoices = 0;
        for (u32 i = 0; i < ARRAY_COUNT(sRules); i++)
        {
            u32 rule = sRules[i].rule;
            if ((rules & rule) || ((rule & CASINO_RULE_WEATHER) && (rules & CASINO_RULE_WEATHER))
             || ((rule & CASINO_RULE_SWAP) && (rules & CASINO_RULE_SWAP))
             || (rule & unavailableRules))
                continue;
            choices[numChoices++] = i;
        }
        order[spin] = choices[RandomUniform(RNG_GRAND_CASINO_RULE, 0, numChoices - 1)];
        rules |= sRules[order[spin]].rule;
    }
    return rules;
}

static u32 GetUnavailableSwapRules(const u16 opponent[PARTY_SIZE])
{
    u16 player[PARTY_SIZE];
    for (u32 i = 0; i < PARTY_SIZE; i++)
        player[i] = GetMonData(&sCasino.originalParty[i], MON_DATA_SPECIES);
    sCasino.restrictedSlots.playerSlots = GetCasinoRestrictedSlots(player);
    sCasino.restrictedSlots.opponentSlots = GetCasinoRestrictedSlots(opponent);
    u32 unavailableRules = 0;
    if (__builtin_popcount(sCasino.restrictedSlots.playerSlots) != __builtin_popcount(sCasino.restrictedSlots.opponentSlots))
        unavailableRules |= CASINO_RULE_SWAP_TEAMS;
    if (!ChooseCasinoHalfSwap(player, opponent))
        unavailableRules |= CASINO_RULE_SWAP_HALF;
    return unavailableRules;
}

bool16 PrepareGrandCasinoRound(void)
{
    u16 opponent[PARTY_SIZE];
    if (!sCasino.active || sCasino.round >= GRAND_CASINO_ROUNDS || !BuildCasinoOpponentParty(opponent))
        return FALSE;

    u32 unavailableRules = GetUnavailableSwapRules(opponent);
    sCasino.rules = RollCasinoRules(sCasino.order, sCasino.round + 1 == GRAND_CASINO_ROUNDS ? 3 : 1, unavailableRules);
    const struct Trainer *trainer = GetGrandCasinoOpponent();
    VarSet(VAR_OBJ_GFX_ID_F, GetFrontierFacilityTrainerGraphics(trainer));
    VarSet(VAR_TEMP_5, IsGretaRound() ? sCasino.brainStatus : FRONTIER_BRAIN_NOT_READY);
    VarSet(VAR_TEMP_4, IsGretaRound() ? GetFrontierGuestId(FRONTIER_FACILITY_ARENA) : sCasino.opponents[sCasino.round]);
    StringCopy(gStringVar1, trainer->trainerName);
    ConvertIntToDecimalStringN(gStringVar2, sCasino.round + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
    ConvertIntToDecimalStringN(gStringVar3, GRAND_CASINO_ROUNDS, STR_CONV_MODE_LEFT_ALIGN, 2);
    return TRUE;
}

bool16 BufferGrandCasinoRules(void)
{
    StringCopy(gStringVar1, sRules[sCasino.order[0]].name);
    if (sCasino.round + 1 != GRAND_CASINO_ROUNDS)
        return FALSE;
    StringCopy(gStringVar2, sRules[sCasino.order[1]].name);
    StringCopy(gStringVar3, sRules[sCasino.order[2]].name);
    return TRUE;
}

u32 GetGrandCasinoReelSymbolCount(void)
{
    return ARRAY_COUNT(sRules);
}

u32 GetGrandCasinoReelRule(u32 symbol)
{
    return sRules[symbol].rule;
}

u32 GetGrandCasinoReelResult(u32 reel)
{
    return sCasino.order[sCasino.round + 1 == GRAND_CASINO_ROUNDS ? reel : 0];
}

static void PrepareCasinoMon(struct Pokemon *mon)
{
    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    const u32 exp = gExperienceTables[gSpeciesInfo[species].growthRate][CASINO_LEVEL];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
    HealPokemon(mon);
}

static void ExchangeCasinoPartyMembers(struct Pokemon *player, struct Pokemon *opponent, u32 playerSlots, u32 opponentSlots)
{
    while (playerSlots != 0)
    {
        u32 i = __builtin_ctz(playerSlots);
        u32 j = __builtin_ctz(opponentSlots);
        struct Pokemon temp = player[i];
        player[i] = opponent[j];
        opponent[j] = temp;
        playerSlots &= ~(1u << i);
        opponentSlots &= ~(1u << j);
    }
}

static void ShuffleCasinoHeldItems(struct Pokemon *party)
{
    u8 slots[PARTY_SIZE];
    for (u32 i = 0; i < PARTY_SIZE; i++)
        slots[i] = i;
    Shuffle8(slots, PARTY_SIZE);

    u16 firstItem = GetMonData(&party[slots[0]], MON_DATA_HELD_ITEM);
    for (u32 i = 0; i + 1 < PARTY_SIZE; i++)
    {
        u16 item = GetMonData(&party[slots[i + 1]], MON_DATA_HELD_ITEM);
        SetMonData(&party[slots[i]], MON_DATA_HELD_ITEM, &item);
    }
    SetMonData(&party[slots[PARTY_SIZE - 1]], MON_DATA_HELD_ITEM, &firstItem);
}

static void PrepareCasinoParties(void)
{
    struct Pokemon *player = gPlayerParty;
    struct Pokemon *opponent = gEnemyParty;
    bool32 swapTeams = (sCasino.rules & CASINO_RULE_SWAP_TEAMS) != 0;
    memcpy(player, swapTeams ? sCasino.opponentParty : sCasino.originalParty, sizeof(sCasino.originalParty));
    ZeroEnemyPartyMons();
    memcpy(opponent, swapTeams ? sCasino.originalParty : sCasino.opponentParty, sizeof(sCasino.opponentParty));
    if (sCasino.rules & CASINO_RULE_SWAP_HALF)
    {
        u32 playerRestricted = sCasino.restrictedSlots.playerSlots;
        u32 opponentRestricted = sCasino.restrictedSlots.opponentSlots;
        ExchangeCasinoPartyMembers(player, opponent, sCasino.halfSwap.playerSlots & playerRestricted,
                                   sCasino.halfSwap.opponentSlots & opponentRestricted);
        ExchangeCasinoPartyMembers(player, opponent, sCasino.halfSwap.playerSlots & ~playerRestricted,
                                   sCasino.halfSwap.opponentSlots & ~opponentRestricted);
    }
    if (sCasino.rules & CASINO_RULE_SHUFFLE_ITEMS)
    {
        ShuffleCasinoHeldItems(player);
        ShuffleCasinoHeldItems(opponent);
    }
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        PrepareCasinoMon(&player[i]);
        PrepareCasinoMon(&opponent[i]);
    }

    gPlayerPartyCount = PARTY_SIZE;
    CalculateEnemyPartyCount();
    sCasino.partyReplaced = TRUE;
}

#if TESTING
void GrandCasinoTestSetRules(u32 rules)
{
    sCasino.rules = rules;
    sCasino.partyReplaced = rules != 0;
}

bool32 GrandCasinoTestPrepareParties(u32 rules)
{
    u16 opponent[PARTY_SIZE];
    memcpy(sCasino.originalParty, gPlayerParty, sizeof(sCasino.originalParty));
    memcpy(sCasino.opponentParty, gEnemyParty, sizeof(sCasino.opponentParty));
    sCasino.originalPartyCount = gPlayerPartyCount;
    sCasino.rules = rules;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        opponent[i] = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES);
    if (rules & GetUnavailableSwapRules(opponent))
        return FALSE;
    PrepareCasinoParties();
    return TRUE;
}
#endif

void PrepareGrandCasinoGame(void)
{
    PrepareCasinoParties();
    gBattleOutcome = 0;
    gPartnerTrainerId = TRAINER_PARTNER(PARTNER_NONE);
    gBattleEnvironment = BattleSetup_GetEnvironmentId();
    PrepareFrontierFacilityMatch(BATTLE_TYPE_GRAND_CASINO);
}

void RestoreGrandCasinoPlayerParty(void)
{
    if (!sCasino.partyReplaced)
        return;
    memcpy(gPlayerParty, sCasino.originalParty, sizeof(sCasino.originalParty));
    gPlayerPartyCount = sCasino.originalPartyCount;
    sCasino.partyReplaced = FALSE;
}

bool32 GrandCasinoHasRule(u32 rules)
{
    return (gBattleTypeFlags & BATTLE_TYPE_GRAND_CASINO) && sCasino.partyReplaced && (sCasino.rules & rules) != 0;
}

bool32 GrandCasinoOpponentSlotSwapped(u32 slot)
{
    return slot < PARTY_SIZE && (GrandCasinoHasRule(CASINO_RULE_SWAP_TEAMS)
        || (GrandCasinoHasRule(CASINO_RULE_SWAP_HALF) && (sCasino.halfSwap.opponentSlots & (1u << slot))));
}

bool32 GrandCasinoGimmicksDisabled(void)
{
    return sCasino.partyReplaced && (sCasino.rules & CASINO_RULE_NO_GIMMICKS) != 0;
}

void GrandCasinoApplyStartingRules(void)
{
    if (GrandCasinoHasRule(CASINO_RULE_TRICK_ROOM))
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
    if (GrandCasinoHasRule(CASINO_RULE_GRAVITY))
        gFieldStatuses |= STATUS_FIELD_GRAVITY;
    if (GrandCasinoHasRule(CASINO_RULE_SEA_OF_FIRE))
    {
        gSideStatuses[B_SIDE_PLAYER] |= SIDE_STATUS_SEA_OF_FIRE;
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_SEA_OF_FIRE;
    }
    if (GrandCasinoHasRule(CASINO_RULE_SUN))
        gBattleWeather = B_WEATHER_SUN_NORMAL;
    else if (GrandCasinoHasRule(CASINO_RULE_RAIN))
        gBattleWeather = B_WEATHER_RAIN_NORMAL;
    else if (GrandCasinoHasRule(CASINO_RULE_SNOW))
        gBattleWeather = B_WEATHER_SNOW;
    else if (GrandCasinoHasRule(CASINO_RULE_SAND))
        gBattleWeather = B_WEATHER_SANDSTORM;
}

u16 RecordGrandCasinoGame(void)
{
    RestoreGrandCasinoPlayerParty();
    struct FrontierScore score = {0};
    enum FrontierMatchResult result = FrontierRecordGame(&score, FRONTIER_FACILITY_ARENA, gBattleOutcome);
    FrontierTrackMatch(FRONTIER_FACILITY_ARENA, result, IsGretaRound());
    switch (result)
    {
    case FRONTIER_MATCH_WON:
        sCasino.round++;
        if (sCasino.round == GRAND_CASINO_ROUNDS)
            return CASINO_ROUND_CLEAR;
        return CASINO_ROUND_NEXT;
    case FRONTIER_MATCH_LOST:
        return CASINO_ROUND_LOST;
    default:
        return CASINO_ROUND_STOP;
    }
}

void FinishGrandCasino(void)
{
    RestoreGrandCasinoPlayerParty();
    VarSet(VAR_OBJ_GFX_ID_F, sCasino.previousOpponentGfx);
    if (sCasino.active && sCasino.round < GRAND_CASINO_ROUNDS)
        ResetPreparedFrontierStreak(FRONTIER_FACILITY_ARENA);
    sCasino.active = FALSE;
    sCasino.rules = 0;
    SetWarpDestination(MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY), -1, 7, 8);
    DoWarp();
}
