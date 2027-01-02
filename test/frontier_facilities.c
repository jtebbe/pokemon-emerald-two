#include "global.h"
#include "battle.h"
#include "battle_gimmick.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "battle_script_commands.h"
#include "constants/battle_script_commands.h"
#include "constants/opponents.h"
#include "battle_tower.h"
#include "battle_dome.h"
#include "constants/battle_dome.h"
#include "battle_pyramid.h"
#include "constants/battle_pyramid.h"
#include "event_object_movement.h"
#include "frontier_pics.h"
#include "item.h"
#include "wild_encounter.h"
#include "constants/battle_frontier_trainers.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/pokedex.h"
#include "pokemon_storage_system.h"
#include "swsh_utils.h"
#include "bxpy.h"
#include "bxpy_ai.h"
#include "random.h"
#include "data.h"
#include "daycare.h"
#include "draft_house.h"
#include "constants/draft_house.h"
#include "malloc.h"
#include "event_data.h"
#include "frontier_facility.h"
#include "frontier_util.h"
#include "constants/frontier_util.h"
#include "constants/easy_chat.h"
#include "string_util.h"
#include "text.h"
#include "../src/data/frontiertrainers_data.h"
#include "../src/data/battle_frontier/frontier_wild_mons.h"
#include "grand_casino.h"
#include "move.h"
#include "party_menu.h"
#include "pokemon.h"
#include "trainer_pools.h"
#include "trainer_moves.h"
#include "test/test.h"

TEST("BXPY keeps clear winners in order and clears unused slots")
{
    struct BXPYAiPartyData data = {
        .scores = {12, 36, 18, 6, 24, 30}, .trainer = B_TRAINER_OPPONENT_A,
        .size = 6, .count = 4, .profile = GetFrontierFacilityTrainerCount(),
    };
    u8 picked[PARTY_SIZE];
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreateMon(&gEnemyParty[i], SPECIES_TREECKO, 50, 31, TRUE, 42, OT_ID_PRESET, 1);
    BXPY_ChooseParty(&data, picked, NULL, NULL);
    gBattleTypeFlags = flags;
    EXPECT_EQ(picked[0], 1);
    EXPECT_EQ(picked[1], 5);
    EXPECT_EQ(picked[2], 4);
    EXPECT_EQ(picked[3], 2);
    EXPECT_EQ(picked[4], PARTY_SIZE);
    EXPECT_EQ(picked[5], PARTY_SIZE);
}

TEST("BXPY varies close choices and Frontier Brains favor the best option")
{
    SeedRng(42);
    for (u32 brain = 0; brain <= 1; brain++)
    {
        u32 picks[4] = {0};
        struct BXPYOption options[] = {{-1, 0}, {-2, 1}, {-3, 2}, {-4, 3}};
        for (u32 i = 0; i < 1000; i++)
            picks[BXPY_ChooseOption(options, ARRAY_COUNT(options), brain).first]++;
        EXPECT_EQ(picks[3], 0);
        EXPECT(picks[0] >= (brain ? 850 : 540) && picks[0] <= (brain ? 950 : 660));
        EXPECT(picks[1] >= (brain ? 45 : 240) && picks[1] <= (brain ? 115 : 360));
        EXPECT(picks[2] >= (brain ? 1 : 60) && picks[2] <= (brain ? 40 : 140));
    }

    struct BXPYOption close[] = {{10, 0}, {7, 1}, {5, 2}};
    u32 seen = 0;
    for (u32 i = 0; i < 48; i++)
    {
        seen |= 1u << BXPY_ChooseOption(close, ARRAY_COUNT(close), FALSE).first;
        EXPECT_EQ(BXPY_ChooseOption(close, ARRAY_COUNT(close), TRUE).first, 0);
    }
    EXPECT_EQ(seen, 3);
}

static void CreatePreviewMon(u32 slot, u16 species, enum Ability ability)
{
    struct Pokemon *mon = &gEnemyParty[slot];
    CreateMon(mon, species, 50, 31, TRUE, 42, OT_ID_PRESET, 1);
    for (u32 i = 0; i < 3; i++)
        if (GetAbilityBySpecies(species, i) == ability)
            mon->box.abilityNum = i;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, i == 0 ? MOVE_PROTECT : MOVE_NONE, i);
}

TEST("BXPY scores rain leads together and respects each Multi trainer's slots")
{
    u32 flags = gBattleTypeFlags;
    struct BXPYAiPartyData a = {
        .trainer = B_TRAINER_OPPONENT_A, .size = 3, .count = 2,
        .profile = GetFrontierFacilityTrainerCount(), .scores = {20, 18, 17},
    };
    u8 left[PARTY_SIZE], right[PARTY_SIZE];
    CreatePreviewMon(0, SPECIES_TORKOAL, ABILITY_DROUGHT);
    CreatePreviewMon(1, SPECIES_PELIPPER, ABILITY_DRIZZLE);
    CreatePreviewMon(2, SPECIES_KINGDRA, ABILITY_SWIFT_SWIM);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
    BXPY_ChooseParty(&a, left, NULL, NULL);
    EXPECT_EQ(left[0], 1);
    EXPECT_EQ(left[1], 2);
    EXPECT_EQ(left[2], PARTY_SIZE);

    a.size = 2;
    struct BXPYAiPartyData b = a;
    b.trainer = B_TRAINER_OPPONENT_B;
    CreatePreviewMon(3, SPECIES_TORKOAL, ABILITY_DROUGHT);
    CreatePreviewMon(4, SPECIES_KINGDRA, ABILITY_SWIFT_SWIM);
    gBattleTypeFlags |= BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_MULTI;
    BXPY_ChooseParty(&a, left, &b, right);
    gBattleTypeFlags = flags;
    EXPECT_EQ(left[0], 1);
    EXPECT_EQ(right[0], 1);
    EXPECT_EQ(left[1], 0);
    EXPECT_EQ(right[1], 0);
    EXPECT_EQ(left[2], PARTY_SIZE);
    EXPECT_EQ(right[2], PARTY_SIZE);
}

TEST("BXPY varies both leads and reserves across a tied preview without duplicates")
{
    struct BXPYAiPartyData data = {
        .trainer = B_TRAINER_OPPONENT_A, .size = 6, .count = 4,
        .profile = GetFrontierFacilityTrainerCount(), .scores = {12, 12, 12, 12, 12, 12},
    };
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    SeedRng(42);
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreatePreviewMon(i, SPECIES_KINGDRA, ABILITY_SWIFT_SWIM);
    u32 leads = 0, reserves = 0;
    for (u32 trial = 0; trial < 24; trial++)
    {
        u8 order[PARTY_SIZE];
        BXPY_ChooseParty(&data, order, NULL, NULL);
        u32 seen = 0;
        for (u32 i = 0; i < data.count; i++)
        {
            EXPECT(order[i] < data.size);
            EXPECT(!(seen & (1u << order[i])));
            seen |= 1u << order[i];
            if (i < 2)
                leads |= 1u << order[i];
            else
                reserves |= 1u << order[i];
        }
        EXPECT_EQ(order[4], PARTY_SIZE);
        EXPECT_EQ(order[5], PARTY_SIZE);
    }
    gBattleTypeFlags = flags;
    EXPECT_EQ(leads, 0x3F);
    EXPECT_EQ(reserves, 0x3F);
}

TEST("Frontier trainers all resolve to draft profiles and choose sets by preference")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u16 sample[2] = {0};
    u32 sun = GetFrontierFacilityTrainerCount();
    u32 rain = GetFrontierFacilityTrainerCount();

    for (u32 i = 0; i < GetFrontierOpponentCount(FRONTIER_FACILITY_TOWER); i++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, i);
        u32 profile = GetFrontierTrainerProfileId(id);
        EXPECT(profile < GetFrontierFacilityTrainerCount());
        EXPECT(GetFrontierFacilityTrainer(profile) == GetFrontierOpponent(id));
        if (GetFrontierTrainerFacilityClass(id) == FACILITY_CLASS_KINDLER)
            sun = profile;
        if (GetFrontierTrainerFacilityClass(id) == FACILITY_CLASS_PARASOL_LADY)
            rain = profile;
    }
    EXPECT(sun < GetFrontierFacilityTrainerCount());
    EXPECT(rain < GetFrontierFacilityTrainerCount());
    for (u32 i = 0; i < count; i++)
    {
        if (sets[i].species == SPECIES_TORKOAL && sets[i].ability == ABILITY_DROUGHT)
            sample[0] = i;
        if (sets[i].species == SPECIES_PELIPPER && sets[i].ability == ABILITY_DRIZZLE)
            sample[1] = i;
    }
    EXPECT(sample[0] != sample[1]);
    EXPECT_EQ(ChooseFrontierSetFromSample(sun, NULL, 0, sample, 2), sample[0]);
    EXPECT_EQ(ChooseFrontierSetFromSample(rain, NULL, 0, sample, 2), sample[1]);

    struct BXPYAiPartyData data = {
        .trainer = B_TRAINER_OPPONENT_A, .size = 2, .count = 1, .profile = sun, .scores = {12, 12},
    };
    u8 order[PARTY_SIZE];
    SetFrontierPreviewSet(0, sample[0]);
    SetFrontierPreviewSet(1, sample[1]);
    BXPY_ChooseParty(&data, order, NULL, NULL);
    EXPECT_EQ(order[0], 0);
    EXPECT_EQ(order[1], PARTY_SIZE);
    data.profile = rain;
    data.count = 2;
    BXPY_ChooseParty(&data, order, NULL, NULL);
    EXPECT_EQ(order[0], 1);
    EXPECT_EQ(order[1], 0);
    EXPECT_EQ(GetFrontierTrainerProfileId(TRAINER_FRONTIER_BRAIN), GetFrontierFacilityTrainerCount());

    // A lone sun setter cannot form a weather pair in the last preview slot.
    data.count = 1;
    data.profile = sun;
    data.scores[0] = 0;
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_DRAFT_HOUSE | BATTLE_TYPE_DOUBLE;
    BXPY_ChooseParty(&data, order, NULL, NULL);
    data.scores[0] = 12;
    gBattleTypeFlags = flags;
    EXPECT_EQ(order[0], 1);

    // The Casino exchanged the teams after the original preview IDs were
    // recorded. With equal matchup scores the setters now occupy opposite slots.
    gBattleTypeFlags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_DOUBLE;
    GrandCasinoTestSetRules(CASINO_RULE_SWAP_TEAMS);
    CreateFacilityMon(&sets[sample[1]], 50, 31, 1, 0, &gEnemyParty[0]);
    CreateFacilityMon(&sets[sample[0]], 50, 31, 1, 0, &gEnemyParty[1]);
    data.profile = sun;
    BXPY_ChooseParty(&data, order, NULL, NULL);
    EXPECT_EQ(order[0], 1);
    data.profile = rain;
    BXPY_ChooseParty(&data, order, NULL, NULL);
    EXPECT_EQ(order[0], 0);
    GrandCasinoTestSetRules(0);
    gBattleTypeFlags = flags;
}

TEST("Frontier catalog uses legal abilities and learnable, distinct moves")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    for (u32 i = 0; i < count; i++)
    {
        const struct TrainerMon *set = &sets[i];
        u32 species = set->species;
        if (i >= CUSTOM_FRONTIER_MON_COSMOG_RESTRICTED_1 && i <= CUSTOM_FRONTIER_MON_COSMOEM_RESTRICTED_2)
        {
            EXPECT_EQ(species, SPECIES_NONE);
            EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_DOUBLES, species));
            continue;
        }
        EXPECT(species > SPECIES_NONE && species < NUM_SPECIES);
        u32 slot;
        for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
            if (gSpeciesInfo[species].abilities[slot] == set->ability)
                break;
        if (slot == NUM_ABILITY_SLOTS || set->ability == ABILITY_NONE)
            Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Frontier set %d: species %d lacks ability %d", i, species, set->ability);

        if (!TrainerHasMegaSynergy(set))
            Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Frontier set %d does not support Mega Stone %d", i, set->heldItem);
        u32 required = MAX_MON_MOVES;
        if (species == SPECIES_DITTO || species == SPECIES_UNOWN)
            required = 1;
        for (slot = 0; slot < MAX_MON_MOVES; slot++)
        {
            u32 move = set->moves[slot];
            if (slot >= required)
            {
                EXPECT_EQ(move, MOVE_NONE);
                continue;
            }
            if (move == MOVE_NONE || move >= MOVES_COUNT || !TrainerCanLearnMove(species, move))
                Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Frontier set %d: species %d cannot learn move %d", i, species, move);
            for (u32 previous = 0; previous < slot; previous++)
                EXPECT_NE(move, set->moves[previous]);

            if ((set->heldItem == ITEM_ASSAULT_VEST && set->ability != ABILITY_KLUTZ)
             || set->ability == ABILITY_HEAVY_ARMOR || set->ability == ABILITY_RAGEBAITER)
                EXPECT(!IsBattleMoveStatus(move) || GetMoveEffect(move) == EFFECT_ME_FIRST);
        }
    }
}

TEST("Frontier covers every enabled Mythical except Meltan and reserves them for restricted formats")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u8 seen[POKEMON_SLOTS_NUMBER] = {0};
    u32 normal = 0, fairy = 0, ground = 0;
    for (u32 i = 0; i < count; i++)
    {
        const struct TrainerMon *set = &sets[i];
        if (!gSpeciesInfo[set->species].isMythical)
            continue;
        u32 dex = SpeciesToNationalPokedexNum(set->species);
        EXPECT(dex > 0 && dex < ARRAY_COUNT(seen));
        seen[dex]++;
        EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_SINGLES, set->species));
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_DOUBLES, set->species));
        if (dex == NATIONAL_DEX_ARCEUS)
        {
            struct Pokemon mon;
            CreateFacilityMonSeeded(set, 50, 31, 1, 42, &mon);
            EXPECT_EQ((u32)set->draftPoints, 48);
            u32 species = GetMonData(&mon, MON_DATA_SPECIES);
            if (species == SPECIES_ARCEUS)
            {
                normal++;
                EXPECT_EQ(GetMonAbility(&mon), ABILITY_OMNIPOTENCE);
            }
            else
            {
                EXPECT_EQ(GetMonAbility(&mon), ABILITY_MULTITYPE);
                EXPECT_EQ(GetMonData(&mon, MON_DATA_MOVE1), MOVE_JUDGMENT);
                if (species == SPECIES_ARCEUS_FAIRY)
                {
                    fairy++;
                    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_PIXIE_PLATE);
                }
                else if (species == SPECIES_ARCEUS_GROUND)
                {
                    ground++;
                    EXPECT_EQ(GetMonData(&mon, MON_DATA_HELD_ITEM), ITEM_EARTH_PLATE);
                }
            }
        }
    }
    EXPECT_EQ(seen[NATIONAL_DEX_ARCEUS], 4);
    EXPECT_EQ(normal, 2);
    EXPECT_EQ(fairy, 1);
    EXPECT_EQ(ground, 1);
    EXPECT_EQ(seen[NATIONAL_DEX_MELTAN], 0);
    for (u32 species = 1; species < NUM_SPECIES; species++)
    {
        if (species == SPECIES_MELTAN || !gSpeciesInfo[species].isMythical || !IsSpeciesEnabled(species))
            continue;
        if (!seen[SpeciesToNationalPokedexNum(species)])
            Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "No Frontier set for Mythical species %d", species);
    }
}

TEST("Frontier speeches use sentence case and keep names and punctuation intact")
{
    static const u16 before[] = {EC_WORD_I_AM, EC_WORD_NEVER, EC_WORD_GOING, EC_WORD_TO, EC_WORD_LOSE, EC_WORD_EXCL};
    static const u16 win[] = {EC_WORD_I_AM, EC_WORD_STRONG, EC_WORD_AREN_T, EC_WORD_I, EC_WORD_QUES, EC_EMPTY_WORD};
    static const u16 lose[] = {EC_WORD_WHAT, EC_WORD_QUES, EC_EMPTY_WORD, EC_WORD_BUT, EC_WORD_HOW, EC_WORD_QUES};
    FrontierSpeechToString(before);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("I am never going to lose!")), 0);
    FrontierSpeechToString(win);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("I am strong aren't I?")), 0);
    FrontierSpeechToString(lose);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("What? But how?")), 0);

    static const u16 words[] = {EC_WORD_MY, EC_POKEMON(PIKACHU), EC_WORD_AND, EC_MOVE(THUNDERBOLT), EC_WORD_EXCL, EC_EMPTY_WORD};
    FrontierSpeechToString(words);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("My Pikachu and Thunderbolt!")), 0);
}

TEST("Frontier catalog preserves authored IVs and tags")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    EXPECT_EQ(count, NUM_CUSTOM_FRONTIER_MONS);

    u32 tags = 0;
    for (u32 i = 0; i < count; i++)
    {
        EXPECT_NE(sets[i].species, SPECIES_COSMOG);
        EXPECT_NE(sets[i].species, SPECIES_COSMOEM);
        if (sets[i].species == SPECIES_NONE)
            continue;
        EXPECT(sets[i].hasFixedIv);
        EXPECT(sets[i].draftPoints >= 1 && sets[i].draftPoints <= 48);
        EXPECT_EQ(!!(sets[i].tags & MON_POOL_TAG_NONRESTRICTED), !gSpeciesInfo[sets[i].species].isRestrictedLegendary);
        EXPECT_NE(sets[i].species, SPECIES_CALYREX);
        switch (sets[i].species)
        {
        case SPECIES_CALYREX_ICE:
            EXPECT_EQ((u32)sets[i].draftPoints, (u32)44);
            EXPECT_EQ(sets[i].ability, ABILITY_AS_ONE_ICE_RIDER);
            EXPECT(sets[i].tags & MON_POOL_TAG_ICE);
            EXPECT(sets[i].draftRolesAdd & DRAFT_ROLE_PHYSICAL);
            break;
        case SPECIES_CALYREX_SHADOW:
            EXPECT_EQ((u32)sets[i].draftPoints, (u32)48);
            EXPECT_EQ(sets[i].ability, ABILITY_AS_ONE_SHADOW_RIDER);
            EXPECT(sets[i].tags & MON_POOL_TAG_GHOST);
            EXPECT(sets[i].draftRolesAdd & DRAFT_ROLE_SPECIAL);
            break;
        case SPECIES_XERNEAS:
        case SPECIES_INCINEROAR:
        case SPECIES_WHIMSICOTT:
            EXPECT_EQ((u32)sets[i].draftPoints, (u32)48);
            break;
        }
        tags |= sets[i].tags;
        const struct SpeciesInfo *info = &gSpeciesInfo[sets[i].species];
        EXPECT_EQ(!!(sets[i].tags & MON_POOL_TAG_SUBLEGENDARY), info->isSubLegendary);
        EXPECT_EQ(!!(sets[i].tags & MON_POOL_TAG_RESTRICTED), info->isRestrictedLegendary);
        EXPECT_EQ(!!(sets[i].tags & MON_POOL_TAG_MYTHICAL), info->isMythical);
        if (info->isMythical)
            EXPECT(sets[i].draftPoints > 2);
        u64 roles = sets[i].draftRolesAdd;
        EXPECT(roles && (roles & (roles - 1)));
        EXPECT(!(roles & sets[i].draftRolesRemove));
        EXPECT(sets[i].teraType && sets[i].teraDefense && sets[i].teraFlex);
        EXPECT(sets[i].teraType != sets[i].teraDefense && sets[i].teraType != sets[i].teraFlex && sets[i].teraDefense != sets[i].teraFlex);
    }
    EXPECT(tags & MON_POOL_TAG_LEAD);
    EXPECT(tags & MON_POOL_TAG_SUPPORT);
    EXPECT(tags & MON_POOL_TAG_WEATHER_SETTER);
    EXPECT(tags & MON_POOL_TAG_WEATHER_ABUSER);
    EXPECT(sets[0].draftRolesAdd & DRAFT_ROLE_SPECIAL);
    EXPECT(sets[0].draftRolesAdd & DRAFT_ROLE_SUN_SETTER);
    EXPECT(sets[0].draftRolesAdd & DRAFT_ROLE_SUN_PAYOFF);
    EXPECT_EQ(sets[0].draftRolesRemove, DRAFT_ROLE_PHYSICAL);

    struct TrainerMon set = sets[0];
    struct Pokemon mon;
    CreateFacilityMonSeeded(&set, 50, 31, 1, 42, &mon);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_IVS), set.iv);
    u32 seen = 0;
    for (u32 seed = 1; seed <= 3; seed++)
    {
        SET_RNG(RNG_FRONTIER_TERA, seed - 1);
        CreateFacilityMonSeeded(&set, 50, 31, 1, seed, &mon);
        u32 tera = GetMonData(&mon, MON_DATA_TERA_TYPE);
        seen |= 1u << tera;
        CreateFacilityMonSeeded(&set, 50, 31, 1, seed, &mon);
        EXPECT_EQ(GetMonData(&mon, MON_DATA_TERA_TYPE), tera);
    }
    EXPECT_EQ(seen, (1u << set.teraType) | (1u << set.teraDefense) | (1u << set.teraFlex));
    set.iv = 0;
    CreateFacilityMonSeeded(&set, 50, 31, 1, 42, &mon);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_IVS), 0);
    set.hasFixedIv = FALSE;
    CreateFacilityMonSeeded(&set, 50, 31, 1, 42, &mon);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_IVS), TRAINER_PARTY_IVS(31, 31, 31, 31, 31, 31));
}

TEST("Frontier Tera rolls cover Ogerpon masks and Terapagos without changing ordinary form locks")
{
    u32 count, masks = 0, terapagos = 0;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    struct Pokemon mon;
    for (u32 i = 0; i < count; ++i)
    {
        const struct TrainerMon *set = &sets[i];
        enum Type locked = gSpeciesInfo[set->species].forceTeraType;
        if (!locked)
            continue;
        if (set->species == SPECIES_TERAPAGOS)
            ++terapagos;
        else if (SpeciesToNationalPokedexNum(set->species) == NATIONAL_DEX_OGERPON)
            ++masks;
        enum Type types[] = {set->teraType, set->teraDefense, set->teraFlex};
        for (u32 slot = 0; slot < ARRAY_COUNT(types); ++slot)
        {
            SET_RNG(RNG_FRONTIER_TERA, slot);
            CreateFacilityMonSeeded(set, 50, 31, 1, 42, &mon);
            EXPECT_EQ(GetMonData(&mon, MON_DATA_TERA_TYPE), types[slot]);
            mon.box.frontierTera = FALSE;
            EXPECT_EQ(GetMonData(&mon, MON_DATA_TERA_TYPE), locked);
        }
    }
    EXPECT_EQ(masks, 12);
    EXPECT_EQ(terapagos, 4);
}

TEST("Prepared Frontier trainers can use Tera without a trainer party gimmick tag")
{
    u32 oldType = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DRAFT_HOUSE;
    EXPECT(ShouldTrainerBattlerUseGimmick(B_POSITION_OPPONENT_LEFT, GIMMICK_TERA));
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_GRAND_CASINO;
    EXPECT(ShouldTrainerBattlerUseGimmick(B_POSITION_OPPONENT_LEFT, GIMMICK_TERA));
    gBattleTypeFlags = oldType;
}

TEST("Draft House draws species before rolling equally across all their sets and forms")
{
    // One Palkia and 95 single-set species. Append three regular and two
    // Origin sets so Palkia has six choices scattered across the catalog.
    enum { SPECIES_COUNT = 96, PALKIA_SETS = 6, SET_COUNT = SPECIES_COUNT + PALKIA_SETS - 1 };
    struct TrainerMon *sets = AllocZeroed(SET_COUNT * sizeof(*sets));
    EXPECT(sets != NULL);
    sets[0].species = SPECIES_PALKIA;
    for (u32 i = 1; i < SPECIES_COUNT; i++)
        sets[i].species = i;
    for (u32 i = SPECIES_COUNT; i < SET_COUNT; i++)
        sets[i].species = i < SET_COUNT - 2 ? SPECIES_PALKIA : SPECIES_PALKIA_ORIGIN;

    u16 original[DRAFT_HOUSE_BOARD_CAPACITY], expanded[DRAFT_HOUSE_BOARD_CAPACITY];
    rng_value_t previous = PushRandomSeed(42);
    EXPECT(RollDraftHouseBoard(sets, SPECIES_COUNT, FRONTIER_MODE_DOUBLES, original));
    PopRandomSeed(previous);
    previous = PushRandomSeed(42);
    EXPECT(RollDraftHouseBoard(sets, SET_COUNT, FRONTIER_MODE_DOUBLES, expanded));
    for (u32 i = 0; i < ARRAY_COUNT(original); i++)
        EXPECT(FrontierSameSpecies(sets[original[i]].species, sets[expanded[i]].species));

    // 72 of 96 species per board gives Palkia 600 expected appearances,
    // or 100 per set. A separate form roll would favor each Origin set.
    u32 hits[PALKIA_SETS] = {0}, total = 0;
    for (u32 trial = 0; trial < 800; trial++)
    {
        EXPECT(RollDraftHouseBoard(sets, SET_COUNT, FRONTIER_MODE_DOUBLES, expanded));
        bool32 seen = FALSE;
        for (u32 slot = 0; slot < ARRAY_COUNT(expanded); slot++)
        {
            u32 id = expanded[slot];
            if (id == 0 || id >= SPECIES_COUNT)
            {
                EXPECT(!seen);
                EXPECT(id < SET_COUNT);
                seen = TRUE;
                hits[id ? id - SPECIES_COUNT + 1 : 0]++;
                total++;
            }
        }
    }
    PopRandomSeed(previous);
    EXPECT(total > 550 && total < 650);
    for (u32 i = 0; i < ARRAY_COUNT(hits); i++)
        EXPECT(hits[i] > 65 && hits[i] < 135);

    // 71 ordinary species plus two Palkia forms can only fill a restricted board.
    sets[DRAFT_HOUSE_BOARD_CAPACITY].species = SPECIES_PALKIA_ORIGIN;
    EXPECT(!RollDraftHouseBoard(sets, DRAFT_HOUSE_BOARD_CAPACITY + 1, FRONTIER_MODE_SINGLES, expanded));
    EXPECT(RollDraftHouseBoard(sets, DRAFT_HOUSE_BOARD_CAPACITY + 1, FRONTIER_MODE_DOUBLES, expanded));
    sets[DRAFT_HOUSE_BOARD_CAPACITY - 1].species = SPECIES_PALKIA;
    EXPECT(!RollDraftHouseBoard(sets, DRAFT_HOUSE_BOARD_CAPACITY + 1, FRONTIER_MODE_DOUBLES, expanded));
    Free(sets);
}

TEST("Draft House skips missing sets without giving the next evolution extra chances")
{
    // Bulbasaur and Ivysaur have no entries. Their empty slots must have
    // exactly the same effect as removing those slots from the catalog.
    enum { COUNT = DRAFT_HOUSE_BOARD_CAPACITY + 12 };
    struct TrainerMon *sets = AllocZeroed(COUNT * sizeof(*sets));
    EXPECT(sets != NULL);
    for (u32 i = 2; i < COUNT; i++)
        sets[i].species = SPECIES_VENUSAUR + i - 2;

    u16 sparse[DRAFT_HOUSE_BOARD_CAPACITY], compact[DRAFT_HOUSE_BOARD_CAPACITY];
    EXPECT(!RollDraftHouseBoard(sets, DRAFT_HOUSE_BOARD_CAPACITY + 1, FRONTIER_MODE_SINGLES, sparse));
    rng_value_t previous = PushRandomSeed(17);
    EXPECT(RollDraftHouseBoard(sets, COUNT, FRONTIER_MODE_SINGLES, sparse));
    PopRandomSeed(previous);
    previous = PushRandomSeed(17);
    EXPECT(RollDraftHouseBoard(sets + 2, COUNT - 2, FRONTIER_MODE_SINGLES, compact));
    PopRandomSeed(previous);
    for (u32 i = 0; i < ARRAY_COUNT(sparse); i++)
        EXPECT_EQ(sparse[i], compact[i] + 2);
    Free(sets);
}

TEST("Draft House promotes a complete backup when either half of the preferred pair is taken")
{
    static const struct TrainerMon board[] =
    {
        {.species = SPECIES_PIKACHU, .draftRolesAdd = DRAFT_ROLE_RAIN_SETTER},
        {.species = SPECIES_PIKACHU, .draftRolesAdd = DRAFT_ROLE_RAIN_PAYOFF},
        {.species = SPECIES_PIKACHU, .draftRolesAdd = DRAFT_ROLE_SUN_SETTER},
        {.species = SPECIES_PIKACHU, .draftRolesAdd = DRAFT_ROLE_SUN_PAYOFF},
    };
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 4, 6, FRONTIER_TEAM_SUN, FRONTIER_TEAM_RAIN), 2);
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 3, 6, FRONTIER_TEAM_SUN, FRONTIER_TEAM_RAIN), 0);
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 3, 6, FRONTIER_TEAM_RAIN, FRONTIER_TEAM_SUN), 0);
    // A missing rain setter leaves a payoff and a complete sun pair.
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board + 1, 3, 6, FRONTIER_TEAM_RAIN, FRONTIER_TEAM_SUN), 1);
    // The sun setter is useful again if this trainer already owns the payoff.
    EXPECT_EQ(DraftHouseTestPick(&board[3], 1, board, 3, 5, FRONTIER_TEAM_SUN, FRONTIER_TEAM_RAIN), 2);
}

TEST("Draft House needs a distinct partner and a spare pick to start a pair")
{
    static const struct TrainerMon board[] =
    {
        {.species = SPECIES_PIKACHU, .draftPoints = 10, .moves = {MOVE_FLAMETHROWER}},
        {.species = SPECIES_PIKACHU, .moves = {MOVE_SUNBLOOM}},
        {.species = SPECIES_PIKACHU, .ability = ABILITY_CHLOROPHYLL},
    };
    // Sunbloom supplies both tags, and a generic Fire attack is only a fit.
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 2, 6, FRONTIER_TEAM_SUN, FRONTIER_TEAM_NONE), 0);
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 3, 2, FRONTIER_TEAM_SUN, FRONTIER_TEAM_NONE), 1);
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 3, 1, FRONTIER_TEAM_SUN, FRONTIER_TEAM_NONE), 0);
    static const struct TrainerMon drafted = {.species = SPECIES_TORKOAL, .ability = ABILITY_DROUGHT};
    static const struct TrainerMon lastPick[] =
    {
        {.species = SPECIES_NINETALES, .ability = ABILITY_DROUGHT},
        {.species = SPECIES_VILEPLUME, .ability = ABILITY_CHLOROPHYLL},
    };
    EXPECT_EQ(DraftHouseTestPick(&drafted, 1, lastPick, 2, 1, FRONTIER_TEAM_SUN, FRONTIER_TEAM_NONE), 1);
}

TEST("Draft House falls back to available synergy when all authored plans are missing")
{
    static const struct TrainerMon board[] =
    {
        {.species = SPECIES_PIKACHU, .draftPoints = 4, .draftRolesAdd = DRAFT_ROLE_COMMANDER_PARTNER},
        {.species = SPECIES_PIKACHU, .moves = {MOVE_SANDSTORM}},
        {.species = SPECIES_PIKACHU, .moves = {MOVE_DUST_DEVIL}},
    };
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 3, 3, FRONTIER_TEAM_COMMANDER, FRONTIER_TEAM_PERISH_TRAP), 1);
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 2, 3, FRONTIER_TEAM_COMMANDER, FRONTIER_TEAM_PERISH_TRAP), 0);
}

TEST("Draft House counts terrain and speed partners and respects an authored removal")
{
    struct TrainerMon board[] =
    {
        {.species = SPECIES_PIKACHU, .moves = {MOVE_STORM_SACRIFICE}},
        {.species = SPECIES_PIKACHU, .ability = ABILITY_SURGE_SURFER},
        {.species = SPECIES_PIKACHU, .moves = {MOVE_TAILWIND}},
        {.species = SPECIES_PIKACHU, .moves = {MOVE_HARSH_ZEPHYR}},
    };
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 4, 6, FRONTIER_TEAM_ELECTRIC_TERRAIN, FRONTIER_TEAM_TAILROOM), 0);
    board[1].draftRolesRemove = DRAFT_ROLE_ELECTRIC_TERRAIN_PAYOFF;
    EXPECT_EQ(DraftHouseTestPick(NULL, 0, board, 4, 6, FRONTIER_TEAM_ELECTRIC_TERRAIN, FRONTIER_TEAM_TAILROOM), 2);
}

TEST("Draft House pairs authored rain setters and payoffs and respects suppression")
{
    struct TrainerMon setter = {.species = SPECIES_PIKACHU, .draftRolesAdd = DRAFT_ROLE_RAIN_SETTER};
    struct TrainerMon candidate = {.species = SPECIES_EEVEE, .moves = {MOVE_TACKLE}};
    s32 baseline = DraftHouseTestScoreMon(0, &candidate, &setter, NULL, 0);
    candidate.draftRolesAdd = DRAFT_ROLE_RAIN_PAYOFF;
    EXPECT_GT(DraftHouseTestScoreMon(0, &candidate, &setter, NULL, 0), baseline);
    candidate.draftRolesRemove = DRAFT_ROLE_RAIN_PAYOFF;
    EXPECT_EQ(DraftHouseTestScoreMon(0, &candidate, &setter, NULL, 0), baseline);
}

TEST("Draft House scores an authored lead tag when picking the first teammate")
{
    struct TrainerMon set = {.species = SPECIES_PIKACHU, .moves = {MOVE_THUNDERBOLT}};
    s32 untagged = DraftHouseTestScoreMon(0, &set, NULL, NULL, 0);
    set.tags = MON_POOL_TAG_LEAD;
    EXPECT_GT(DraftHouseTestScoreMon(0, &set, NULL, NULL, 0), untagged);
}

TEST("Draft House scores trainer preferences, weather partners, and conflicting teammates")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    const struct TrainerMon *pelipper = &sets[CUSTOM_FRONTIER_MON_PELIPPER_GENERIC_1];
    const struct TrainerMon *torkoal = &sets[CUSTOM_FRONTIER_MON_TORKOAL_GENERIC_1];
    static const struct TrainerMon ludicolo =
    {
        .species = SPECIES_LUDICOLO,
        .ability = ABILITY_SWIFT_SWIM,
        .moves = {MOVE_HYDRO_PUMP, MOVE_ENERGY_BALL},
    };

    EXPECT_GT(DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_RAIN),
              DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_RAIN));
    EXPECT_GT(DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_SUN),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_SUN));
    EXPECT_GT(DraftHouseTestScoreMon(0, &ludicolo, pelipper, NULL, FRONTIER_TEAM_NONE),
              DraftHouseTestScoreMon(0, &ludicolo, NULL, NULL, FRONTIER_TEAM_NONE));
    EXPECT_LT(DraftHouseTestScoreMon(0, torkoal, pelipper, NULL, FRONTIER_TEAM_NONE), 0);
    EXPECT_EQ(DraftHouseTestScoreMon(-5, pelipper, NULL, NULL, FRONTIER_TEAM_NONE), -5);
}

TEST("Frontier draft tags can add and suppress individual roles")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    const struct TrainerMon *pelipper = &sets[CUSTOM_FRONTIER_MON_PELIPPER_GENERIC_2];
    const struct TrainerMon *torkoal = &sets[CUSTOM_FRONTIER_MON_TORKOAL_GENERIC_1];
    struct TrainerMon extraRain = *torkoal;
    extraRain.draftRolesAdd |= DRAFT_ROLE_RAIN_SETTER;
    struct TrainerMon suppressRain = *pelipper;
    suppressRain.draftRolesRemove |= DRAFT_ROLE_RAIN_SETTER | DRAFT_ROLE_RAIN_PAYOFF;

    EXPECT(pelipper->draftRolesAdd & DRAFT_ROLE_RAIN_SETTER);
    EXPECT(pelipper->draftRolesAdd & DRAFT_ROLE_TAILWIND_SETTER);
    EXPECT(sets[CUSTOM_FRONTIER_MON_DONDOZO_GENERIC_1].draftRolesAdd & DRAFT_ROLE_COMMANDER_PARTNER);
    EXPECT_GT(DraftHouseTestScoreMon(0, &extraRain, NULL, NULL, FRONTIER_TEAM_RAIN),
              DraftHouseTestScoreMon(0, torkoal, NULL, NULL, FRONTIER_TEAM_RAIN));
    EXPECT_LT(DraftHouseTestScoreMon(0, &suppressRain, NULL, NULL, FRONTIER_TEAM_RAIN),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_RAIN));
    EXPECT_EQ(DraftHouseTestScoreMon(0, &suppressRain, NULL, NULL, FRONTIER_TEAM_TAILWIND),
              DraftHouseTestScoreMon(0, pelipper, NULL, NULL, FRONTIER_TEAM_TAILWIND));
}

TEST("Draft House values completed pairs and checks for available partners")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    const struct TrainerMon *dondozo = &sets[CUSTOM_FRONTIER_MON_DONDOZO_GENERIC_1];
    const struct TrainerMon *tatsugiri = &sets[CUSTOM_FRONTIER_MON_TATSUGIRI_GENERIC_1];
    static const struct TrainerMon earthquakeUser = {
        .species = SPECIES_GARCHOMP,
        .moves = {MOVE_EARTHQUAKE, MOVE_DRAGON_CLAW},
    };
    static const struct TrainerMon levitatingPartner = {
        .species = SPECIES_ROTOM_WASH,
        .ability = ABILITY_LEVITATE,
        .moves = {MOVE_HYDRO_PUMP, MOVE_THUNDERBOLT},
    };
    struct TrainerMon groundedPartner = levitatingPartner;
    groundedPartner.ability = ABILITY_PRESSURE;

    s32 noCommander = DraftHouseTestScoreMon(0, dondozo, NULL, NULL, FRONTIER_TEAM_COMMANDER);
    s32 availableCommander = DraftHouseTestScoreMon(0, dondozo, NULL, tatsugiri, FRONTIER_TEAM_COMMANDER);
    s32 draftedCommander = DraftHouseTestScoreMon(0, dondozo, tatsugiri, NULL, FRONTIER_TEAM_COMMANDER);
    EXPECT_GT(availableCommander, noCommander);
    EXPECT_GT(draftedCommander, availableCommander);
    EXPECT_GT(DraftHouseTestScoreMon(0, &earthquakeUser, NULL, &levitatingPartner, FRONTIER_TEAM_SPREAD_OFFENSE),
              DraftHouseTestScoreMon(0, &earthquakeUser, NULL, &groundedPartner, FRONTIER_TEAM_SPREAD_OFFENSE));
}

TEST("Draft House rewards damage variety and complementary support")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    const struct TrainerMon *incineroar = &sets[CUSTOM_FRONTIER_MON_INCINEROAR_GENERIC_1];
    const struct TrainerMon *whimsicott = &sets[CUSTOM_FRONTIER_MON_WHIMSICOTT_GENERIC_1];
    const struct TrainerMon *torkoal = &sets[CUSTOM_FRONTIER_MON_TORKOAL_GENERIC_1];
    static const struct TrainerMon physical = {
        .species = SPECIES_CHARIZARD,
        .moves = {MOVE_FLARE_BLITZ, MOVE_PROTECT},
    };
    struct TrainerMon special = physical;
    special.moves[0] = MOVE_FIRE_BLAST;
    struct TrainerMon speedSupport = special;
    speedSupport.moves[1] = MOVE_TAILWIND;
    struct TrainerMon redundantCoverage = special;
    redundantCoverage.moves[1] = MOVE_HEAT_WAVE;
    struct TrainerMon broaderCoverage = special;
    broaderCoverage.moves[1] = MOVE_DRAGON_PULSE;

    EXPECT_GT(DraftHouseTestScoreMon(0, &special, incineroar, NULL, FRONTIER_TEAM_BALANCE),
              DraftHouseTestScoreMon(0, &physical, incineroar, NULL, FRONTIER_TEAM_BALANCE));
    EXPECT_GT(DraftHouseTestScoreMon(0, &broaderCoverage, incineroar, NULL, FRONTIER_TEAM_BALANCE),
              DraftHouseTestScoreMon(0, &redundantCoverage, incineroar, NULL, FRONTIER_TEAM_BALANCE));
    EXPECT_GT(DraftHouseTestScoreMon(0, &speedSupport, incineroar, NULL, FRONTIER_TEAM_NONE),
              DraftHouseTestScoreMon(0, &special, incineroar, NULL, FRONTIER_TEAM_NONE));
    EXPECT_GT(DraftHouseTestScoreMon(0, incineroar, NULL, NULL, FRONTIER_TEAM_PIVOT_BALANCE),
              DraftHouseTestScoreMon(0, incineroar, NULL, NULL, FRONTIER_TEAM_NONE));
    EXPECT_GT(DraftHouseTestScoreMon(0, whimsicott, torkoal, NULL, FRONTIER_TEAM_TAILROOM),
              DraftHouseTestScoreMon(0, whimsicott, torkoal, NULL, FRONTIER_TEAM_NONE));
}

TEST("Prepared Frontier opponents resolve their own trainer sprite and name")
{
    u32 savedBattleType = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_GRAND_CASINO;
    const struct Trainer *trainer = GetGrandCasinoOpponent();
    u32 sprite = GetTrainerPicFromId(TRAINER_PREPARED_FACILITY);
    const u8 *name = GetTrainerNameFromId(TRAINER_PREPARED_FACILITY);
    gBattleTypeFlags = savedBattleType;
    EXPECT_EQ(sprite, trainer->trainerPic);
    EXPECT_EQ(name, trainer->trainerName);
}

TEST("Grand Casino enforces each regulation and the species clause")
{
    static const struct
    {
        const char *name;
        u16 lastSpecies;
        u16 regulation;
        bool8 eligible;
    } cases[] = {
        {"one restricted is legal", SPECIES_KYOGRE, CASINO_REG_RESTRICTED, TRUE},
        {"two restricted are legal", SPECIES_GROUDON, CASINO_REG_DOUBLE_RESTRICTED, TRUE},
        {"no restricted", SPECIES_KYOGRE, CASINO_REG_NO_LEGENDARIES, FALSE},
        {"no sublegendary", SPECIES_ZAPDOS, CASINO_REG_NO_SUBLEGENDARIES, FALSE},
        {"sublegendary allowed", SPECIES_ZAPDOS, CASINO_REG_NO_LEGENDARIES, TRUE},
        {"mythical counts as restricted", SPECIES_MEW, CASINO_REG_DOUBLE_RESTRICTED, TRUE},
        {"mythical needs a restricted slot", SPECIES_MEW, CASINO_REG_NO_LEGENDARIES, FALSE},
        {"Melmetal can fill the restricted slot", SPECIES_MELMETAL, CASINO_REG_RESTRICTED, TRUE},
        {"Melmetal requires a restricted slot", SPECIES_MELMETAL, CASINO_REG_NO_LEGENDARIES, FALSE},
        {"no paradox", SPECIES_FLUTTER_MANE, CASINO_REG_NO_SUBLEGENDARIES, FALSE},
        {"no Ultra Beast", SPECIES_NIHILEGO, CASINO_REG_NO_SUBLEGENDARIES, FALSE},
        {"no duplicate", SPECIES_PIKACHU, CASINO_REG_RESTRICTED, FALSE},
        {"full party required", SPECIES_NONE, CASINO_REG_RESTRICTED, FALSE},
    };
    u32 selected = 0;
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
        PARAMETRIZE_LABEL("%s", cases[i].name) { selected = i; }

    struct Pokemon savedParty[PARTY_SIZE];
    memcpy(savedParty, gPlayerParty, sizeof(savedParty));
    u16 savedRegulation = gSpecialVar_0x8004;
    u16 regulation = cases[selected].regulation;
    const u16 roster[] = {
        SPECIES_PIKACHU, SPECIES_WAILORD, SPECIES_KINGDRA, SPECIES_ARMALDO,
        regulation == CASINO_REG_DOUBLE_RESTRICTED ? SPECIES_KYOGRE : SPECIES_SWAMPERT,
        cases[selected].lastSpecies,
    };
    for (u32 i = 0; i < ARRAY_COUNT(roster); i++)
    {
        if (roster[i] != SPECIES_NONE)
            CreateMon(&gPlayerParty[i], roster[i], 50, 31, FALSE, 0, OT_ID_PRESET, 1);
        else
            ZeroMonData(&gPlayerParty[i]);
    }
    gSpecialVar_0x8004 = regulation;
    bool32 result = ValidateGrandCasinoParty();
    gSpecialVar_0x8004 = savedRegulation;
    memcpy(gPlayerParty, savedParty, sizeof(savedParty));
    EXPECT_EQ(result, cases[selected].eligible);
}

TEST("Grand Casino fills its restricted quota without duplicates in every regulation")
{
    u32 regulation = 0;
    for (u32 i = 0; i < CASINO_REG_COUNT; i++)
        PARAMETRIZE { regulation = i; }

    u16 roster[PARTY_SIZE];
    EXPECT(GrandCasinoTestBuildRoster(regulation, roster));
    u32 restricted = 0;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        const struct SpeciesInfo *info = &gSpeciesInfo[roster[i]];
        if (regulation == CASINO_REG_NO_SUBLEGENDARIES)
            EXPECT(!FrontierIsSublegendary(roster[i]));
        restricted += info->isRestrictedLegendary || info->isMythical;
        for (u32 j = 0; j < i; j++)
            EXPECT(SpeciesToNationalPokedexNum(roster[i]) != SpeciesToNationalPokedexNum(roster[j]));
    }
    EXPECT_EQ(restricted, regulation == CASINO_REG_DOUBLE_RESTRICTED ? 2 : regulation == CASINO_REG_RESTRICTED ? 1 : 0);
}

TEST("Frontier covers restricted species and coverage additions with distinct doubles sets")
{
    static const struct { u16 species; u8 count; } coverage[] = {
        {SPECIES_DRAPION, 4}, {SPECIES_MAMOSWINE, 4}, {SPECIES_TOGEDEMARU, 4}, {SPECIES_FARIGIRAF, 5},
        {SPECIES_MEWTWO, 6}, {SPECIES_LUGIA, 4}, {SPECIES_HO_OH, 4}, {SPECIES_KYOGRE, 6},
        {SPECIES_GROUDON, 6}, {SPECIES_RAYQUAZA, 4}, {SPECIES_DIALGA, 4}, {SPECIES_DIALGA_ORIGIN, 2},
        {SPECIES_PALKIA, 4}, {SPECIES_PALKIA_ORIGIN, 2}, {SPECIES_GIRATINA, 4}, {SPECIES_GIRATINA_ORIGIN, 2},
        {SPECIES_RESHIRAM, 4}, {SPECIES_ZEKROM, 4}, {SPECIES_KYUREM, 4}, {SPECIES_KYUREM_BLACK, 2},
        {SPECIES_KYUREM_WHITE, 2}, {SPECIES_XERNEAS, 4}, {SPECIES_YVELTAL, 4}, {SPECIES_ZYGARDE, 4},
        {SPECIES_ZYGARDE_10_AURA_BREAK, 1}, {SPECIES_ZYGARDE_10_POWER_CONSTRUCT, 1},
        {SPECIES_ZYGARDE_50_POWER_CONSTRUCT, 2}, {SPECIES_SOLGALEO, 4}, {SPECIES_LUNALA, 4},
        {SPECIES_NECROZMA, 4}, {SPECIES_NECROZMA_DUSK_MANE, 2}, {SPECIES_NECROZMA_DAWN_WINGS, 2},
        {SPECIES_ZACIAN, 6}, {SPECIES_ZAMAZENTA, 6}, {SPECIES_ETERNATUS, 4},
        {SPECIES_CALYREX_ICE, 2}, {SPECIES_CALYREX_SHADOW, 2}, {SPECIES_KORAIDON, 4},
        {SPECIES_MIRAIDON, 4}, {SPECIES_TERAPAGOS, 4},
    };
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    // New sets are appended after the original restricted block to preserve saved IDs.
    u32 restricted = 0;
    for (u32 i = 0; i < count; i++)
        if (sets[i].tags & MON_POOL_TAG_RESTRICTED)
            restricted++;
    u32 expectedRestricted = 0;
    for (u32 i = 0; i < ARRAY_COUNT(coverage); i++)
    {
        u32 expected = coverage[i].count;
        const struct TrainerMon *seen[6];
        u32 found = 0;
        for (u32 j = 0; j < count; j++)
        {
            if (sets[j].species != coverage[i].species)
                continue;
            EXPECT(found < ARRAY_COUNT(seen));
            for (u32 n = 0; n < found; n++)
            {
                EXPECT(seen[n]->heldItem != sets[j].heldItem || memcmp(seen[n]->moves, sets[j].moves, sizeof(seen[n]->moves)));
                EXPECT_EQ((u32)seen[n]->draftPoints, (u32)sets[j].draftPoints);
            }
            seen[found++] = &sets[j];
        }
        EXPECT_EQ(found, expected);
        if (gSpeciesInfo[coverage[i].species].isRestrictedLegendary)
            expectedRestricted += expected;
    }
    EXPECT_EQ(restricted, expectedRestricted);
}

TEST("Frontier restricted forms use their real entry items, abilities and signature moves")
{
    u32 count, flags = gBattleTypeFlags;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u32 primals = 0, origins = 0, crowned = 0, megas = 0, bursts = 0, constructs = 0;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_DOUBLE;
    EXPECT(BXPY_SetupAIData());
    struct Pokemon *mon = &gEnemyParty[0];
    for (u32 i = CUSTOM_FRONTIER_MON_MEWTWO_MEGA_X_STRIKER; i <= CUSTOM_FRONTIER_MON_ZAMAZENTA_CROWNED_PRESS; i++)
    {
        const struct TrainerMon *set = &sets[i];
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_DOUBLES, set->species));
        EXPECT(!FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_SINGLES, set->species));
        GetBattlerPartyState(1)->changedSpecies = SPECIES_NONE;
        CreateFacilityMonSeeded(set, 50, 31, 1, 42, mon);
        EXPECT_EQ(GetMonData(mon, MON_DATA_HELD_ITEM), set->heldItem);
        EXPECT_EQ(GetMonAbility(mon), set->ability);
        PokemonToBattleMon(mon, &gBattleMons[1]);
        // Floor trainers lose held items. Fusions and Power Construct still work.
        EXPECT_EQ(CanUsePyramidFloorSet(set),
                  set->species == SPECIES_KYUREM_BLACK || set->species == SPECIES_KYUREM_WHITE
               || (GET_BASE_SPECIES_ID(set->species) == SPECIES_ZYGARDE && set->heldItem != ITEM_ZYGARDITE)
               || (GET_BASE_SPECIES_ID(set->species) == SPECIES_NECROZMA && set->heldItem != ITEM_ULTRANECROZIUM_Z));
        switch (set->heldItem)
        {
        case ITEM_RUSTED_SWORD:
        case ITEM_RUSTED_SHIELD:
            EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1), MOVE_IRON_HEAD);
            EXPECT(TryFormChange(0, B_SIDE_OPPONENT, FORM_CHANGE_BEGIN_BATTLE));
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), set->heldItem == ITEM_RUSTED_SWORD ? SPECIES_ZACIAN_CROWNED : SPECIES_ZAMAZENTA_CROWNED);
            EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1), set->heldItem == ITEM_RUSTED_SWORD ? MOVE_BEHEMOTH_BLADE : MOVE_BEHEMOTH_BASH);
            EXPECT(TryFormChange(0, B_SIDE_OPPONENT, FORM_CHANGE_END_BATTLE));
            EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1), MOVE_IRON_HEAD);
            crowned++;
            break;
        case ITEM_RED_ORB:
        case ITEM_BLUE_ORB:
            EXPECT_EQ(GetBattlerHoldEffectIgnoreNegation(1), HOLD_EFFECT_PRIMAL_ORB);
            EXPECT(TryBattleFormChange(1, FORM_CHANGE_BATTLE_PRIMAL_REVERSION));
            EXPECT_EQ(gBattleMons[1].species, set->heldItem == ITEM_RED_ORB ? SPECIES_GROUDON_PRIMAL : SPECIES_KYOGRE_PRIMAL);
            EXPECT_EQ(gBattleMons[1].ability, set->heldItem == ITEM_RED_ORB ? ABILITY_DESOLATE_LAND : ABILITY_PRIMORDIAL_SEA);
            primals++;
            break;
        case ITEM_ADAMANT_CRYSTAL:
        case ITEM_LUSTROUS_GLOBE:
        case ITEM_GRISEOUS_CORE:
        {
            u32 base = GET_BASE_SPECIES_ID(set->species);
            EXPECT_NE(base, set->species);
            SetMonData(mon, MON_DATA_SPECIES, &base);
            EXPECT(TryFormChange(0, B_SIDE_OPPONENT, FORM_CHANGE_ITEM_HOLD));
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), set->species);
            EXPECT_EQ(GetMonAbility(mon), set->heldItem == ITEM_ADAMANT_CRYSTAL ? ABILITY_TEMPORAL_ASSERTION
                                          : set->heldItem == ITEM_LUSTROUS_GLOBE ? ABILITY_SPACIAL_DOMINANCE : ABILITY_DISTORTION);
            origins++;
            break;
        }
        case ITEM_ULTRANECROZIUM_Z:
            EXPECT(MonKnowsMove(mon, MOVE_PHOTON_GEYSER));
            EXPECT(CanActivateGimmick(1, GIMMICK_ULTRA_BURST));
            EXPECT(TryBattleFormChange(1, FORM_CHANGE_BATTLE_ULTRA_BURST));
            EXPECT_EQ(gBattleMons[1].species, SPECIES_NECROZMA_ULTRA);
            EXPECT_EQ(gBattleMons[1].ability, ABILITY_NEUROFORCE);
            bursts++;
            break;
        }
        if (set->ability == ABILITY_POWER_CONSTRUCT)
        {
            gBattleMons[1].hp = gBattleMons[1].maxHP / 2;
            EXPECT(TryBattleFormChange(1, FORM_CHANGE_BATTLE_HP_PERCENT));
            EXPECT_EQ(gBattleMons[1].species, SPECIES_ZYGARDE_COMPLETE);
            constructs++;
        }
        if (set->tags & MON_POOL_TAG_MEGA)
        {
            EXPECT(CanActivateGimmick(1, GIMMICK_MEGA));
            EXPECT(TryBattleFormChange(1, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM));
            EXPECT_EQ(gBattleMons[1].species, set->heldItem == ITEM_MEWTWONITE_X ? SPECIES_MEWTWO_MEGA_X
                                            : set->heldItem == ITEM_MEWTWONITE_Y ? SPECIES_MEWTWO_MEGA_Y : SPECIES_ZYGARDE_MEGA);
            megas++;
        }
        if (set->species == SPECIES_KYUREM_BLACK || set->species == SPECIES_KYUREM_WHITE)
        {
            EXPECT_EQ(set->ability, set->species == SPECIES_KYUREM_BLACK ? ABILITY_SHOCKING_AMALGAM : ABILITY_BLAZING_AMALGAM);
            EXPECT(MonKnowsMove(mon, set->species == SPECIES_KYUREM_BLACK ? MOVE_FUSION_BOLT : MOVE_FUSION_FLARE));
        }
        if (set->species == SPECIES_NECROZMA_DUSK_MANE || set->species == SPECIES_NECROZMA_DAWN_WINGS)
            EXPECT(MonKnowsMove(mon, set->species == SPECIES_NECROZMA_DUSK_MANE ? MOVE_SUNSTEEL_STRIKE : MOVE_MOONGEIST_BEAM));
    }
    BXPY_ClearAIData();
    gBattleTypeFlags = flags;
    EXPECT_EQ(primals, 4);
    EXPECT_EQ(origins, 6);
    EXPECT_EQ(crowned, 4);
    EXPECT_EQ(constructs, 3);
    EXPECT_EQ(megas, 3);
    EXPECT_EQ(bursts, 2);
}

TEST("Summary routes a boxed target to the chosen PC slot and a party target to the party")
{
    u16 oldBox = gSpecialVar_MonBoxId;
    u16 oldPos = gSpecialVar_MonBoxPos;
    gSpecialVar_MonBoxId = 1;
    gSpecialVar_MonBoxPos = IN_BOX_COUNT - 1;
    EXPECT(GetSelectedBoxMonFromPcOrParty(PC_MON_CHOSEN) == GetBoxedMonPtr(1, IN_BOX_COUNT - 1));
    EXPECT(GetSelectedBoxMonFromPcOrParty(3) == &gPlayerParty[3].box);
    gSpecialVar_MonBoxId = oldBox;
    gSpecialVar_MonBoxPos = oldPos;
}

TEST("BXPY simulates the configured starting terrain, room or side before scoring")
{
    u32 status = 0;
    PARAMETRIZE { status = STARTING_STATUS_PSYCHIC_TERRAIN; }
    PARAMETRIZE { status = STARTING_STATUS_TRICK_ROOM; }
    PARAMETRIZE { status = STARTING_STATUS_TAILWIND_OPPONENT; }

    u32 saved = VarGet(B_VAR_STARTING_STATUS);
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = 0;
    VarSet(B_VAR_STARTING_STATUS, status);
    EXPECT(BXPY_SetupAIData());
    u32 field = gFieldStatuses;
    u32 opponent = gSideStatuses[B_SIDE_OPPONENT];
    u32 player = gSideStatuses[B_SIDE_PLAYER];
    BXPY_ClearAIData();
    VarSet(B_VAR_STARTING_STATUS, saved);
    gBattleTypeFlags = flags;
    if (status == STARTING_STATUS_PSYCHIC_TERRAIN)
        EXPECT(field & STATUS_FIELD_PSYCHIC_TERRAIN);
    if (status == STARTING_STATUS_TRICK_ROOM)
        EXPECT(field & STATUS_FIELD_TRICK_ROOM);
    if (status == STARTING_STATUS_TAILWIND_OPPONENT)
    {
        EXPECT(opponent & SIDE_STATUS_TAILWIND);
        EXPECT(!(player & SIDE_STATUS_TAILWIND));
    }
}

TEST("Mega Evolution reservations and usage belong to the trainer controlling each slot")
{
    u32 trainer = TRAINER_ROXANNE_1;
    u32 extraFlags = 0;
    bool32 separate = FALSE;
    PARAMETRIZE { trainer = TRAINER_ROXANNE_1; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_1; separate = TRUE; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_2; separate = TRUE; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_3; separate = TRUE; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_4; separate = TRUE; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_5; separate = TRUE; }
    PARAMETRIZE { trainer = TRAINER_TATE_AND_LIZA_1; extraFlags = BATTLE_TYPE_BATTLE_TOWER; }
    PARAMETRIZE { extraFlags = BATTLE_TYPE_MULTI; }
    PARAMETRIZE { extraFlags = BATTLE_TYPE_TWO_OPPONENTS; separate = TRUE; }
    PARAMETRIZE { extraFlags = BATTLE_TYPE_MULTI | BATTLE_TYPE_TWO_OPPONENTS; separate = TRUE; }
    PARAMETRIZE { extraFlags = BATTLE_TYPE_MULTI | BATTLE_TYPE_LINK; separate = TRUE; }

    u32 flags = gBattleTypeFlags;
    u32 savedTrainer = TRAINER_BATTLE_PARAM.opponentA;
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    EXPECT(BXPY_SetupAIData());
    gBattleTypeFlags |= BATTLE_TYPE_TRAINER | extraFlags;
    TRAINER_BATTLE_PARAM.opponentA = trainer;
    gBattleStruct->gimmick.usableGimmick[1] = GIMMICK_MEGA;
    gBattleStruct->gimmick.toActivate = 1u << 1;
    EXPECT_EQ(HasTrainerUsedGimmick(3, GIMMICK_MEGA), !separate);
    gBattleStruct->gimmick.toActivate = 0;
    EXPECT(!HasTrainerUsedGimmick(3, GIMMICK_MEGA));
    SetGimmickAsActivated(1, GIMMICK_MEGA);
    EXPECT(HasTrainerUsedGimmick(1, GIMMICK_MEGA));
    EXPECT_EQ(HasTrainerUsedGimmick(3, GIMMICK_MEGA), !separate);
    EXPECT(!HasTrainerUsedGimmick(0, GIMMICK_MEGA));
    SetGimmickAsActivated(0, GIMMICK_MEGA);
    EXPECT_EQ(HasTrainerUsedGimmick(2, GIMMICK_MEGA), !(extraFlags & BATTLE_TYPE_MULTI));
    if (!extraFlags)
    {
        SetGimmickAsActivated(1, GIMMICK_TERA);
        EXPECT(HasTrainerUsedGimmick(3, GIMMICK_TERA));
    }
    BXPY_ClearAIData();
    TRAINER_BATTLE_PARAM.opponentA = savedTrainer;
    gBattleTypeFlags = flags;
}

TEST("Frontier Mega sets resolve their stones and authored abilities in battle")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    EXPECT(BXPY_SetupAIData());
    u32 stones = 0;
    for (u32 i = CUSTOM_FRONTIER_MON_MEGA_FROSLASS_GENERIC_1; i <= CUSTOM_FRONTIER_MON_MEGA_VICTREEBEL_GENERIC_1; i++)
    {
        struct Pokemon mon;
        CreateFacilityMonSeeded(&sets[i], 50, 31, 1, 42, &mon);
        EXPECT(sets[i].tags & MON_POOL_TAG_MEGA);
        EXPECT_EQ(GetMonAbility(&mon), sets[i].ability);
        gBattleMons[1].species = GetMonData(&mon, MON_DATA_SPECIES);
        gBattleMons[1].item = GetMonData(&mon, MON_DATA_HELD_ITEM);
        EXPECT(CanMegaEvolve(1));
        u32 j;
        for (j = CUSTOM_FRONTIER_MON_MEGA_FROSLASS_GENERIC_1; j < i && sets[j].heldItem != sets[i].heldItem; j++)
            ;
        if (j == i)
            stones++;
    }
    EXPECT_EQ(stones, 41);
    BXPY_ClearAIData();
    gBattleTypeFlags = flags;
}

TEST("Frontier custom Mega sets cover all 26 stones and evolve into the intended forms")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    EXPECT(BXPY_SetupAIData());
    // The custom Mega species and stones are numbered in the same order.
    u32 seen = 0;
    for (u32 i = 0; i < count; i++)
    {
        u32 stone = sets[i].heldItem;
        if (stone < ITEM_BUTTERFRITE || stone > ITEM_URSHIFUITE_RAPID_STRIKE)
            continue;
        struct Pokemon mon;
        CreateFacilityMonSeeded(&sets[i], 50, 31, 1, 42, &mon);
        EXPECT(sets[i].tags & MON_POOL_TAG_MEGA);
        EXPECT_EQ(GetMonAbility(&mon), sets[i].ability);
        gBattleMons[1].species = GetMonData(&mon, MON_DATA_SPECIES);
        gBattleMons[1].item = GetMonData(&mon, MON_DATA_HELD_ITEM);
        EXPECT(CanMegaEvolve(1));
        EXPECT_EQ(GetBattleFormChangeTargetSpecies(1, FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM),
                  SPECIES_BUTTERFREE_MEGA + (stone - ITEM_BUTTERFRITE));
        seen |= 1u << (stone - ITEM_BUTTERFRITE);
    }
    EXPECT_EQ(seen, (1u << (ITEM_URSHIFUITE_RAPID_STRIKE - ITEM_BUTTERFRITE + 1)) - 1);
    BXPY_ClearAIData();
    gBattleTypeFlags = flags;
}

TEST("Grand Casino locks each weather reel against competing weather")
{
    u32 rule = 0, weather = 0;
    PARAMETRIZE { rule = CASINO_RULE_SUN; weather = B_WEATHER_SUN_NORMAL; }
    PARAMETRIZE { rule = CASINO_RULE_RAIN; weather = B_WEATHER_RAIN_NORMAL; }
    PARAMETRIZE { rule = CASINO_RULE_SNOW; weather = B_WEATHER_SNOW; }
    PARAMETRIZE { rule = CASINO_RULE_SAND; weather = B_WEATHER_SANDSTORM; }

    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_DOUBLE;
    GrandCasinoTestSetRules(rule);
    EXPECT(BXPY_SetupAIData());
    EXPECT_EQ(gBattleWeather, weather);
    EXPECT(!TryChangeBattleWeather(0, rule == CASINO_RULE_RAIN ? BATTLE_WEATHER_SUN : BATTLE_WEATHER_RAIN, ABILITY_NONE));
    EXPECT_EQ(gBattleWeather, weather);
    BXPY_ClearAIData();
    GrandCasinoTestSetRules(0);
    gBattleTypeFlags = flags;
}

TEST("Grand Casino applies each field and battle rule independently")
{
    u32 rule = 0;
    PARAMETRIZE { rule = CASINO_RULE_TRICK_ROOM; }
    PARAMETRIZE { rule = CASINO_RULE_GRAVITY; }
    PARAMETRIZE { rule = CASINO_RULE_SEA_OF_FIRE; }
    PARAMETRIZE { rule = CASINO_RULE_NO_GIMMICKS; }
    PARAMETRIZE { rule = CASINO_RULE_INVERSE; }
    PARAMETRIZE { rule = CASINO_RULE_CLASSIC; }
    PARAMETRIZE { rule = CASINO_RULE_INVERT_STATS; }

    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_DOUBLE;
    GrandCasinoTestSetRules(rule);
    EXPECT(BXPY_SetupAIData());
    gBattleMons[1].species = SPECIES_VENUSAUR;
    gBattleMons[1].item = ITEM_VENUSAURITE;
    gBattleMons[1].statStages[STAT_ATK] = MAX_STAT_STAGE;
    EXPECT_EQ(!!(gFieldStatuses & STATUS_FIELD_TRICK_ROOM), rule == CASINO_RULE_TRICK_ROOM);
    EXPECT_EQ(!!(gFieldStatuses & STATUS_FIELD_GRAVITY), rule == CASINO_RULE_GRAVITY);
    EXPECT_EQ(!!(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_SEA_OF_FIRE), rule == CASINO_RULE_SEA_OF_FIRE);
    EXPECT_EQ(!!(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SEA_OF_FIRE), rule == CASINO_RULE_SEA_OF_FIRE);
    EXPECT_EQ(CanActivateGimmick(1, GIMMICK_MEGA), rule != CASINO_RULE_NO_GIMMICKS);
    EXPECT_EQ(IsTypeChartInverted(), rule == CASINO_RULE_INVERSE);
    EXPECT_EQ(IsBattleMoveSpecial(MOVE_WATERFALL), rule == CASINO_RULE_CLASSIC);
    EXPECT_EQ(CompareStat(1, STAT_ATK, MAX_STAT_STAGE, CMP_LESS_THAN, ABILITY_NONE), rule == CASINO_RULE_INVERT_STATS);
    BXPY_ClearAIData();
    GrandCasinoTestSetRules(0);
    gBattleTypeFlags = flags;
}

TEST("Grand Casino guaranteed crits respect armor and Lucky Chant on both doubles slots")
{
    enum Ability ability = ABILITY_NONE;
    bool32 chant = FALSE;
    PARAMETRIZE { ability = ABILITY_NONE; }
    PARAMETRIZE { ability = ABILITY_SHELL_ARMOR; }
    PARAMETRIZE { ability = ABILITY_BATTLE_ARMOR; }
    PARAMETRIZE { chant = TRUE; }

    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_DOUBLE;
    GrandCasinoTestSetRules(CASINO_RULE_ALWAYS_CRIT);
    EXPECT(BXPY_SetupAIData());
    gBattleMons[0].species = SPECIES_PIKACHU;
    if (chant)
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_LUCKY_CHANT;
    s32 expected = (chant || ability != ABILITY_NONE) ? CRITICAL_HIT_BLOCKED : CRITICAL_HIT_ALWAYS;
    for (u32 target = 1; target < MAX_BATTLERS_COUNT; target += 2)
    {
        EXPECT_EQ(CalcCritChanceStage(0, target, MOVE_TACKLE, FALSE, ABILITY_NONE, ability, HOLD_EFFECT_NONE), expected);
        EXPECT_EQ(CalcCritChanceStageGen1(0, target, MOVE_TACKLE, FALSE, ABILITY_NONE, ability, HOLD_EFFECT_NONE), expected);
    }
    BXPY_ClearAIData();
    GrandCasinoTestSetRules(0);
    gBattleTypeFlags = flags;
}

TEST("Grand Casino swaps teams, trades half or shuffles each side's items and restores the party")
{
    u32 rule = 0, swaps = 0;
    PARAMETRIZE { rule = CASINO_RULE_SWAP_TEAMS; swaps = PARTY_SIZE; }
    PARAMETRIZE { rule = CASINO_RULE_SWAP_HALF; swaps = PARTY_SIZE / 2; }
    PARAMETRIZE { rule = CASINO_RULE_SHUFFLE_ITEMS; }

    static const u16 species[2][PARTY_SIZE] = {
        {SPECIES_MEWTWO, SPECIES_VENUSAUR, SPECIES_BLASTOISE, SPECIES_CHARIZARD, SPECIES_PIKACHU, SPECIES_PIDGEOT},
        {SPECIES_UMBREON, SPECIES_ESPEON, SPECIES_SCIZOR, SPECIES_TYRANITAR, SPECIES_HO_OH, SPECIES_KINGDRA},
    };
    struct Pokemon *parties[2] = {gPlayerParty, gEnemyParty};
    for (u32 side = 0; side < 2; side++)
    {
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            u16 item = ITEM_POTION + side * PARTY_SIZE + i;
            CreateMon(&parties[side][i], species[side][i], 75, 31, TRUE, 42, OT_ID_PRESET, 1);
            SetMonData(&parties[side][i], MON_DATA_HELD_ITEM, &item);
        }
    }
    gPlayerPartyCount = PARTY_SIZE;
    EXPECT(GrandCasinoTestPrepareParties(rule));
    u32 oldFlags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_GRAND_CASINO | BATTLE_TYPE_DOUBLE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        EXPECT_EQ(GrandCasinoOpponentSlotSwapped(i), GetMonData(&gEnemyParty[i], MON_DATA_SPECIES) != species[1][i]);
    gBattleTypeFlags = oldFlags;
    for (u32 side = 0; side < 2; side++)
    {
        u32 exchanged = 0, restricted = 0, items = 0;
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &parties[side][i];
            u32 current = GetMonData(mon, MON_DATA_SPECIES);
            if (current != species[side][i])
                exchanged++;
            if (gSpeciesInfo[current].isRestrictedLegendary)
                restricted++;
            EXPECT_EQ(GetMonData(mon, MON_DATA_LEVEL), 50);
            if (rule == CASINO_RULE_SHUFFLE_ITEMS)
            {
                u32 index = GetMonData(mon, MON_DATA_HELD_ITEM) - ITEM_POTION - side * PARTY_SIZE;
                EXPECT(index < PARTY_SIZE && index != i);
                items |= 1u << index;
            }
        }
        EXPECT_EQ(exchanged, swaps);
        EXPECT_EQ(restricted, 1);
        if (rule == CASINO_RULE_SHUFFLE_ITEMS)
            EXPECT_EQ(items, (1u << PARTY_SIZE) - 1);
    }
    RestoreGrandCasinoPlayerParty();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        EXPECT_EQ(GetMonData(&gPlayerParty[i], MON_DATA_LEVEL), 75);
        EXPECT_EQ(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES), species[0][i]);
        EXPECT_EQ(GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM), ITEM_POTION + i);
    }
}

TEST("Frontier BP tutors retain SV compatibility without unlocking paid moves in the free relearner")
{
    static const struct { u16 species; u16 move; } paid[] = {
        {SPECIES_CLEFAIRY, MOVE_SOFT_BOILED},
        {SPECIES_CHARIZARD, MOVE_SEISMIC_TOSS},
        {SPECIES_ZUBAT, MOVE_QUICK_GUARD},
        {SPECIES_CLEFAIRY, MOVE_AFTER_YOU},
        {SPECIES_CLEFABLE, MOVE_HEAL_BELL},
        {SPECIES_CLEFABLE, MOVE_MAGIC_COAT},
        {SPECIES_JIGGLYPUFF, MOVE_RECYCLE},
        {SPECIES_CHARIZARD, MOVE_DEFOG},
        {SPECIES_NIDOKING, MOVE_SUPERPOWER},
        {SPECIES_PIDGEY, MOVE_ROOST},
        {SPECIES_BUTTERFREE, MOVE_DREAM_EATER},
        {SPECIES_SQUIRTLE, MOVE_MEGA_PUNCH},
        {SPECIES_SQUIRTLE, MOVE_MEGA_KICK},
        {SPECIES_BULBASAUR, MOVE_DEFENSE_CURL},
        {SPECIES_BULBASAUR, MOVE_SNORE},
    };
    for (u32 i = 0; i < ARRAY_COUNT(paid); i++)
    {
        EXPECT(CanLearnTeachableMove(paid[i].species, paid[i].move));
        for (u32 j = 0; gTutorMoves[j] != MOVE_UNAVAILABLE; j++)
            EXPECT_NE(gTutorMoves[j], paid[i].move);
    }
    EXPECT(!CanLearnTeachableMove(SPECIES_CHARIZARD, MOVE_SOFT_BOILED));
}

TEST("Frontier visitors resolve both sprites and the correct Hoenn rival without occupying record slots")
{
    bool32 seen[TRAINER_PIC_COUNT] = {0};
    u32 rivalIndex = 0;
    u32 total = GetFrontierOpponentCount(FRONTIER_FACILITY_TOWER);
    gSaveBlock2Ptr->playerGender = MALE;
    for (u32 index = 0; index < total; index++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, index);
        EXPECT(IsFrontierTrainerId(id));
        u32 pic = GetFrontierTrainerFrontSpriteId(id);
        if (pic == TRAINER_PIC_MAY)
        {
            rivalIndex = index;
            EXPECT_EQ(id, 596); // Saved May ID before the Kasen profiles.
        }
        EXPECT_EQ(GetFrontierTrainerProfileId(id), index + seen[TRAINER_PIC_MAY]);
        EXPECT(pic < TRAINER_PIC_COUNT);
        if (pic < ARRAY_COUNT(seen))
            seen[pic] = TRUE;
        if (pic >= FRONTIER_PIC_FIRST && pic <= FRONTIER_PIC_LAST)
        {
            u32 gfx = GetBattleFacilityTrainerGfxId(id);
            EXPECT_EQ(gfx, FRONTIER_GFX_FIRST + pic - FRONTIER_PIC_FIRST);
            const struct ObjectEventGraphicsInfo *info = GetObjectEventGraphicsInfo(gfx);
            EXPECT_EQ(info->width, 16);
            EXPECT_EQ(info->height, 32);
            EXPECT_EQ(info->size, 256);
            EXPECT(info->images != NULL);
            EXPECT(gTrainerSprites[pic].frontPic.data != NULL);
            EXPECT(gTrainerSprites[pic].palette.data != NULL);
        }
    }
    for (u32 pic = FRONTIER_PIC_FIRST; pic <= FRONTIER_PIC_LAST; pic++)
        EXPECT(seen[pic]);
    for (u32 pic = TRAINER_PIC_ELITE_FOUR_SIDNEY; pic <= TRAINER_PIC_LEADER_JUAN; pic++)
        EXPECT(seen[pic]);
    EXPECT(seen[TRAINER_PIC_CHAMPION_WALLACE] && seen[TRAINER_PIC_PROF_BIRCH]);
    EXPECT(seen[TRAINER_PIC_AQUA_LEADER_ARCHIE] && seen[TRAINER_PIC_MAGMA_LEADER_MAXIE]);
    EXPECT(seen[TRAINER_PIC_STEVEN] && seen[TRAINER_PIC_WALLY]);
    EXPECT(seen[TRAINER_PIC_MAY] && !seen[TRAINER_PIC_BRENDAN]);
    gSaveBlock2Ptr->playerGender = FEMALE;
    u16 rivalId = GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, rivalIndex);
    EXPECT_EQ(rivalId, 597);
    EXPECT_EQ(GetFrontierTrainerFrontSpriteId(rivalId), TRAINER_PIC_BRENDAN);
    EXPECT_EQ(GetFrontierTrainerFrontSpriteId(GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, rivalIndex + 1)), TRAINER_PIC_KASEN_MINA);
    EXPECT(!IsFrontierTrainerId(TRAINER_EREADER));
    EXPECT(!IsFrontierTrainerId(TRAINER_RECORD_MIXING_APPRENTICE));
}

TEST("Frontier trainers have complete dialogue and use the speaking trainer's result")
{
    // A trainer can be a visitor in another facility even if they host this one.
    u32 checked = 0;
    for (u32 id = 0; id < MAX_TRAINERS_COUNT; id++)
    {
        const struct FrontierDialogue *lines = GetFrontierDialogue(id);
        if (!IsFrontierTrainerId(id))
        {
            EXPECT(lines == NULL);
            continue;
        }
        EXPECT(lines != NULL);
        const u8 *all[] = {lines->greeting, lines->victory, lines->defeat, lines->offer, lines->accept, lines->decline};
        for (u32 j = 0; j < ARRAY_COUNT(all); j++)
        {
            EXPECT(all[j] != NULL && all[j][0] != EOS);
            if (all[j] == lines->offer)
            {
                GetFrontierTrainerDisplayName(gStringVar1, id);
                StringCopy(gStringVar2, lines->offer);
                StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{STR_VAR_1}: {STR_VAR_2}"));
            }
            else
            {
                StringCopy(gStringVar4, all[j]);
            }
            if (GetStringWidth(FONT_NORMAL, gStringVar4, -1) > 204)
                Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Dialogue %d on trainer %d exceeds two-line window", j, id);
        }
        CopyFrontierTrainerText(FRONTIER_BEFORE_TEXT, id);
        EXPECT_EQ(StringCompare(gStringVar4, lines->greeting), 0);
        CopyFrontierTrainerText(FRONTIER_PLAYER_WON_TEXT, id);
        EXPECT_EQ(StringCompare(gStringVar4, lines->defeat), 0);
        CopyFrontierTrainerText(FRONTIER_PLAYER_LOST_TEXT, id);
        EXPECT_EQ(StringCompare(gStringVar4, lines->victory), 0);
        EXPECT(StringCompare(lines->victory, lines->defeat) != 0);
        checked++;
    }
    EXPECT_EQ(checked, GetFrontierFacilityTrainerCount());
    EXPECT(GetFrontierDialogue(TRAINER_FRONTIER_BRAIN) == NULL);
}

TEST("Frontier visitors have one profile per portrait and the correct displayed class")
{
    static const u8 classes[TRAINER_PIC_COUNT] =
    {
        [TRAINER_PIC_DP_ACE_TRAINER_F] = TRAINER_CLASS_ACE_TRAINER,
        [TRAINER_PIC_DP_ACE_TRAINER_M] = TRAINER_CLASS_ACE_TRAINER,
        [TRAINER_PIC_DP_BARRY] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_BEAUTY] = TRAINER_CLASS_INFLUENCER,
        [TRAINER_PIC_DP_BERTHA] = TRAINER_CLASS_ELITE_FOUR,
        [TRAINER_PIC_DP_BYRON] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_DP_CHERYL] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_COWGIRL] = TRAINER_CLASS_COWGIRL,
        [TRAINER_PIC_DP_CRASHER_WAKE] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_DP_CYNTHIA] = TRAINER_CLASS_CHAMPION,
        [TRAINER_PIC_DP_CYRUS] = TRAINER_CLASS_GALACTIC_LEADER,
        [TRAINER_PIC_DP_DAWN] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_FANTINA] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_DP_JUPITER] = TRAINER_CLASS_GALACTIC_ADMIN,
        [TRAINER_PIC_DP_LADY] = TRAINER_CLASS_FOREIGN_BELLE,
        [TRAINER_PIC_DP_LUCAS] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_LUCIAN] = TRAINER_CLASS_ELITE_FOUR,
        [TRAINER_PIC_DP_MARLEY] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_MARS] = TRAINER_CLASS_GALACTIC_ADMIN,
        [TRAINER_PIC_DP_MAYLENE] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_DP_MIRA] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_DP_OFFICER] = TRAINER_CLASS_OFFICER,
        [TRAINER_PIC_DP_PAINTER_ARTIST] = TRAINER_CLASS_ARTISTE,
        [TRAINER_PIC_DP_PALMER] = TRAINER_CLASS_TOWER_KING,
        [TRAINER_PIC_DP_RANCHER] = TRAINER_CLASS_RANCHER,
        [TRAINER_PIC_DP_SATURN] = TRAINER_CLASS_GALACTIC_ADMIN,
        [TRAINER_PIC_DP_SOCIALITE] = TRAINER_CLASS_SOCIALITE,
        [TRAINER_PIC_DP_VOLKNER] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_CHUCK] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_CLAIR] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_FALKNER] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_JASMINE] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_KAREN] = TRAINER_CLASS_ELITE_FOUR,
        [TRAINER_PIC_JOHTO_MORTY] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_PRYCE] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_WHITNEY] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_JOHTO_WILL] = TRAINER_CLASS_ELITE_FOUR,
        [TRAINER_PIC_KASEN_MINA] = TRAINER_CLASS_ELITE_TRAINER,
        [TRAINER_PIC_KASEN_ACEROLA] = TRAINER_CLASS_ELITE_FOUR,
        [TRAINER_PIC_KASEN_DRAYDEN] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_KASEN_IRIS_BW2] = TRAINER_CLASS_CHAMPION,
        [TRAINER_PIC_KASEN_CLAY] = TRAINER_CLASS_GYM_LEADER,
        [TRAINER_PIC_KASEN_KORRINA] = TRAINER_CLASS_GYM_LEADER,
    };
    u8 counts[TRAINER_PIC_COUNT] = {0};
    u32 total = GetFrontierOpponentCount(FRONTIER_FACILITY_DOME);
    for (u32 i = 0; i < total; i++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_DOME, i);
        u32 pic = GetFrontierTrainerFrontSpriteId(id);
        if (pic < FRONTIER_PIC_FIRST || pic > FRONTIER_PIC_LAST)
            continue;
        counts[pic]++;
        if (classes[pic])
            EXPECT_EQ(GetFrontierOpponentClass(id), classes[pic]);
    }
    for (u32 pic = FRONTIER_PIC_FIRST; pic <= FRONTIER_PIC_LAST; pic++)
        EXPECT_EQ(counts[pic], 1);
}

TEST("Frontier specialists prefer their type on a mixed shortlist and can use off-type coverage")
{
    const u16 sample[] = {CUSTOM_FRONTIER_MON_TORKOAL_GENERIC_1, CUSTOM_FRONTIER_MON_PELIPPER_GENERIC_1};
    u32 checks = 0;
    for (u32 i = 0; i < GetFrontierOpponentCount(FRONTIER_FACILITY_DOME); i++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_DOME, i);
        u32 pic = GetFrontierTrainerFrontSpriteId(id);
        bool32 fire = pic == TRAINER_PIC_LEADER_FLANNERY || pic == TRAINER_PIC_DP_MARLEY;
        bool32 waterOrFlying = pic == TRAINER_PIC_CHAMPION_WALLACE || pic == TRAINER_PIC_DP_CRASHER_WAKE
                            || pic == TRAINER_PIC_JOHTO_FALKNER;
        if (!fire && !waterOrFlying)
            continue;
        u32 profile = GetFrontierTrainerProfileId(id);
        EXPECT_EQ(ChooseFrontierSetFromSample(profile, NULL, 0, sample, 2), sample[waterOrFlying]);
        const u16 *offType = &sample[fire];
        EXPECT_EQ(ChooseFrontierSetFromSample(profile, NULL, 0, offType, 1), *offType);
        checks++;
    }
    EXPECT_EQ(checks, 5);
}

TEST("Frontier Cheryl and Kasen visitors favor their specialty without requiring it")
{
    static const struct { u8 pic; u16 preferred; } cases[] =
    {
        {TRAINER_PIC_DP_CHERYL, CUSTOM_FRONTIER_MON_MEGANIUM_GENERIC_1},
        {TRAINER_PIC_KASEN_MINA, CUSTOM_FRONTIER_MON_FLORGES_GENERIC_1},
        {TRAINER_PIC_KASEN_ACEROLA, CUSTOM_FRONTIER_MON_MISMAGIUS_GENERIC_1},
        {TRAINER_PIC_KASEN_DRAYDEN, CUSTOM_FRONTIER_MON_DRUDDIGON_GENERIC_1},
        {TRAINER_PIC_KASEN_IRIS_BW2, CUSTOM_FRONTIER_MON_HAXORUS_GENERIC_1},
        {TRAINER_PIC_KASEN_CLAY, CUSTOM_FRONTIER_MON_DONPHAN_GENERIC_1},
        {TRAINER_PIC_KASEN_KORRINA, CUSTOM_FRONTIER_MON_MACHAMP_GENERIC_1},
    };
    u32 checks = 0;
    u32 total = GetFrontierOpponentCount(FRONTIER_FACILITY_FACTORY);
    for (u32 i = 0; i < total; i++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_FACTORY, i);
        u32 pic = GetFrontierTrainerFrontSpriteId(id);
        for (u32 j = 0; j < ARRAY_COUNT(cases); j++)
        {
            if (pic != cases[j].pic)
                continue;
            u32 profile = GetFrontierTrainerProfileId(id);
            const u16 sample[] = {CUSTOM_FRONTIER_MON_FURRET_GENERIC_1, cases[j].preferred};
            EXPECT_EQ(ChooseFrontierSetFromSample(profile, NULL, 0, sample, 2), sample[1]);
            EXPECT_EQ(ChooseFrontierSetFromSample(profile, NULL, 0, sample, 1), sample[0]);
            checks++;
        }
    }
    EXPECT_EQ(checks, ARRAY_COUNT(cases));
}

TEST("Frontier specialists avoid doubling up on Swift Swim without a rain setter")
{
    const u16 team[] = {CUSTOM_FRONTIER_MON_GOLDUCK_GENERIC_1, CUSTOM_FRONTIER_MON_PELIPPER_GENERIC_1};
    const u16 sample[] = {CUSTOM_FRONTIER_MON_FLOATZEL_GENERIC_1, CUSTOM_FRONTIER_MON_FURRET_GENERIC_1};
    const u16 weather[] = {CUSTOM_FRONTIER_MON_TORKOAL_GENERIC_1, CUSTOM_FRONTIER_MON_FURRET_GENERIC_1};
    u32 count = GetFrontierOpponentCount(FRONTIER_FACILITY_TOWER);
    u32 profile = GetFrontierFacilityTrainerCount();
    for (u32 i = 0; i < count; i++)
    {
        u16 id = GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, i);
        if (GetFrontierTrainerFrontSpriteId(id) == TRAINER_PIC_AQUA_LEADER_ARCHIE)
        {
            profile = GetFrontierTrainerProfileId(id);
            break;
        }
    }
    EXPECT(profile < GetFrontierFacilityTrainerCount());
    EXPECT_EQ(ChooseFrontierSetFromSample(profile, team, 1, sample, 2), sample[1]);
    EXPECT_EQ(ChooseFrontierSetFromSample(profile, team, 2, sample, 2), sample[0]);
    EXPECT_EQ(ChooseFrontierSetFromSample(profile, team, 2, weather, 2), weather[1]);
    EXPECT_EQ(ChooseFrontierSetFromSample(profile, team, 1, sample, 1), sample[0]);
}

TEST("Frontier picks value real Neutralizing Gas support for Slow Start")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    const struct TrainerMon *gigas = &sets[CUSTOM_FRONTIER_MON_REGIGIGAS_GENERIC_1];
    const struct TrainerMon *gas = &sets[CUSTOM_FRONTIER_MON_WEEZING_GENERIC_2];
    struct TrainerMon other = *gas;
    other.ability = ABILITY_LEVITATE;
    s32 alone = DraftHouseTestScoreMon(0, gigas, NULL, NULL, FRONTIER_TEAM_BALANCE);
    s32 possible = DraftHouseTestScoreMon(0, gigas, NULL, gas, FRONTIER_TEAM_BALANCE);
    EXPECT_GT(possible, alone);
    EXPECT_GT(DraftHouseTestScoreMon(0, gigas, gas, NULL, FRONTIER_TEAM_BALANCE), possible);
    EXPECT_GT(DraftHouseTestScoreMon(0, gas, gigas, NULL, FRONTIER_TEAM_BALANCE),
              DraftHouseTestScoreMon(0, &other, gigas, NULL, FRONTIER_TEAM_BALANCE));
}

TEST("Frontier Pyramid each floor offers ten reachable rewards and Pickup wraps with the floor pools")
{
    u32 round = 0;
    for (u32 i = 0; i < TOTAL_PYRAMID_ROUNDS; i++)
        PARAMETRIZE { round = i; }
    {
        gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
        for (u32 floor = 0; floor < PYRAMID_FLOORS_PER_CHALLENGE; floor++)
        {
            gSaveBlock2Ptr->frontier.curChallengeBattleNum = floor;
            gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] = round * PYRAMID_FLOORS_PER_CHALLENGE + floor;
            u16 ids[PICKUP_ITEMS_PER_ROUND] = {0};
            u32 count = 0;
            for (u32 roll = 0; roll < 100; roll++)
            {
                u16 item = PyramidTestItemFromRoll(roll);
                if (count == 0 || ids[count - 1] != item)
                {
                    EXPECT(count < ARRAY_COUNT(ids));
                    for (u32 j = 0; j < count; j++)
                        EXPECT_NE(ids[j], item);
                    ids[count++] = item;
                }
            }
            EXPECT_EQ(count, PICKUP_ITEMS_PER_ROUND);
            EXPECT_EQ(ids[0], ITEM_HYPER_POTION);
            EXPECT_EQ(ids[2], ITEM_ETHER);
            EXPECT_EQ(ids[3], ITEM_REVIVE);
            EXPECT(GetItemBattleUsage(ids[4]));
            EXPECT(GetItemHoldEffect(ids[6]));
            EXPECT(GetItemHoldEffect(ids[7]));
            gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] += TOTAL_PYRAMID_ROUNDS * PYRAMID_FLOORS_PER_CHALLENGE;
            u16 item = GetBattlePyramidPickupItemId();
            u32 j;
            for (j = 0; j < count && ids[j] != item; j++);
            EXPECT(j < count);
        }
    }
}

TEST("Frontier Pyramid only Brandon can bring or receive held items on the opposing side")
{
    u32 oldFlags = gBattleTypeFlags;
    u16 oldOpponent = TRAINER_BATTLE_PARAM.opponentA;
    u8 oldPlayer = gBattlerPositions[0], oldEnemy = gBattlerPositions[1];
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattleMons[0].species = SPECIES_PIKACHU;
    gBattleMons[1].species = SPECIES_RATTATA;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PYRAMID);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    gBattleTypeFlags = BATTLE_TYPE_PYRAMID | BATTLE_TYPE_DOUBLE;
    TRAINER_BATTLE_PARAM.opponentA = 0;
    EXPECT(CanBattlerGetOrLoseItem(1, ITEM_SITRUS_BERRY)); // Wild encounter
    gBattleTypeFlags |= BATTLE_TYPE_TRAINER;
    EXPECT(CanBattlerGetOrLoseItem(0, ITEM_SITRUS_BERRY));
    EXPECT(!CanBattlerGetOrLoseItem(1, ITEM_SITRUS_BERRY));
    EXPECT(!CanStealItem(1, 0, ITEM_SITRUS_BERRY));
    EXPECT(!PickupHasValidTarget(1));

    TRAINER_BATTLE_PARAM.opponentA = TRAINER_FRONTIER_BRAIN;
    EXPECT(CanBattlerGetOrLoseItem(1, ITEM_SITRUS_BERRY));
    gSaveBlock2Ptr->frontier.curChallengeBattleNum = PYRAMID_FLOORS_PER_CHALLENGE;
    FlagClear(FLAG_SYS_PYRAMID_SILVER);
    for (u32 gold = 0; gold < 2; gold++)
    {
        if (gold)
            FlagSet(FLAG_SYS_PYRAMID_SILVER);
        gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] = (gold ? 6 : 3) * PYRAMID_FLOORS_PER_CHALLENGE;
        const struct TrainerMon *team = GetFrontierBrainRoster(FRONTIER_FACILITY_PYRAMID, 0, gold);
        FillFrontierTrainerParty(PYRAMID_ROSTER_SIZE);
        for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
        {
            EXPECT_NE(team[i].heldItem, ITEM_NONE);
            EXPECT_EQ(GetMonData(&gEnemyParty[i], MON_DATA_HELD_ITEM), team[i].heldItem);
        }
    }
    gBattlerPositions[0] = oldPlayer;
    gBattlerPositions[1] = oldEnemy;
    TRAINER_BATTLE_PARAM.opponentA = oldOpponent;
    gBattleTypeFlags = oldFlags;
}

TEST("Frontier Pyramid trainer flags follow one floor-local ID even when object slots change")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 oldType = gBattleTypeFlags;
    u8 oldEvent = gSelectedObjectEvent;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_PYRAMID | BATTLE_TYPE_DOUBLE;
    for (u32 i = 0; i < MAX_PYRAMID_TRAINERS; i++)
    {
        frontier->trainerIds[i] = i;
        gObjectEvents[i].localId = MAX_PYRAMID_TRAINERS - i;
    }
    for (u32 i = 0; i < MAX_PYRAMID_TRAINERS; i++)
    {
        frontier->pyramidTrainerFlags = 0;
        gSelectedObjectEvent = i;
        MarkApproachingPyramidTrainersAsBattled();
        EXPECT_EQ(frontier->pyramidTrainerFlags, 1u << (gObjectEvents[i].localId - 1));
        for (u32 j = 0; j < MAX_PYRAMID_TRAINERS; j++)
            EXPECT_EQ(GetBattlePyramidTrainerFlag(j), i == j);
    }
    gBattleTypeFlags = oldType;
    gSelectedObjectEvent = oldEvent;
}

TEST("Frontier Dome sample results use the Dome desk before registration and preserve history")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_FACTORY);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_DOUBLES);
    frontier->domeLvlMode = frontier->domeBattleMode = 0;
    frontier->lvlMode = FRONTIER_LVL_OPEN;
    gSpecialVar_0x8004 = BATTLE_DOME_FUNC_INIT_RESULTS_TREE;
    CallBattleDomeFunction();
    EXPECT_EQ(VarGet(VAR_FRONTIER_FACILITY), FRONTIER_FACILITY_FACTORY);
    EXPECT_EQ(VarGet(VAR_FRONTIER_BATTLE_MODE), FRONTIER_MODE_DOUBLES);
    EXPECT_EQ((u32)frontier->lvlMode, FRONTIER_LVL_OPEN);
    EXPECT_EQ((u32)frontier->domeBattleMode, FRONTIER_MODE_SINGLES + 1);
    u32 winners = 0;
    for (u32 i = 0; i < DOME_TOURNAMENT_TRAINERS_COUNT; i++)
    {
        u16 trainer = frontier->domeTrainers[i].trainerId;
        EXPECT(IsFrontierTrainerId(trainer));
        EXPECT_EQ(TrainerIdToDomeTournamentId(trainer), i);
        winners += !frontier->domeTrainers[i].isEliminated;
        u32 restricted = 0;
        for (u32 j = 0; j < FRONTIER_ROSTER_SIZE; j++)
        {
            u16 id = frontier->domeMonIds[i][j];
            EXPECT(id < count);
            if (id >= count)
                continue;
            restricted += FrontierIsRestricted(sets[id].species);
            for (u32 k = 0; k < j; k++)
            {
                const struct TrainerMon *other = &sets[frontier->domeMonIds[i][k]];
                EXPECT(!FrontierSameSpecies(sets[id].species, other->species));
                EXPECT(!sets[id].heldItem || sets[id].heldItem != other->heldItem);
            }
        }
        EXPECT_EQ(restricted, 1);
    }
    EXPECT_EQ(winners, 1);
    frontier->domeTrainers[0].trainerId = TRAINER_PLAYER;
    frontier->challengeStatus = CHALLENGE_STATUS_SAVING;
    CallBattleDomeFunction();
    EXPECT_EQ((u32)frontier->domeTrainers[0].trainerId, TRAINER_PLAYER);
}

TEST("Frontier wild pools each offer 25 distinct regular species and exclude the lead")
{
    bool32 pike = FALSE;
    PARAMETRIZE { pike = TRUE; }
    PARAMETRIZE { pike = FALSE; }
    const struct FrontierWildSet *sets = pike ? sPikeWildSets : sPyramidWildSets;
    u32 count = pike ? ARRAY_COUNT(sPikeWildSets) : ARRAY_COUNT(sPyramidWildSets);
    EXPECT_EQ(count, 25);
    for (u32 i = 0; i < count; i++)
    {
        u16 species = sets[i].species;
        EXPECT(IsSpeciesEnabled(species));
        EXPECT(!FrontierIsRestricted(species));
        EXPECT(!FrontierIsSublegendary(species));
        for (u32 j = 0; j < i; j++)
            EXPECT_NE(GET_BASE_SPECIES_ID(sets[j].species), GET_BASE_SPECIES_ID(species));
        EXPECT(GetMovePower(sets[i].moves[0]));
        for (u32 j = 0; j < MAX_MON_MOVES; j++)
        {
            EXPECT_NE(sets[i].moves[j], MOVE_NONE);
            for (u32 k = 0; k < j; k++)
                EXPECT_NE(sets[i].moves[j], sets[i].moves[k]);
        }
        EXPECT(TryCreateFrontierWildSet(pike, species, pike ? 46 : 41, 500));
        u16 partner = GetMonData(&gEnemyParty[0], MON_DATA_SPECIES);
        EXPECT_NE(GET_BASE_SPECIES_ID(partner), GET_BASE_SPECIES_ID(species));
        u32 j;
        for (j = 0; j < count && sets[j].species != partner; j++);
        EXPECT(j < count);
        if (j < count)
        {
            for (u32 k = 0; k < MAX_MON_MOVES; k++)
            {
                EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_MOVE1 + k), sets[j].moves[k]);
                EXPECT(GetMonData(&gEnemyParty[0], MON_DATA_PP1 + k));
            }
        }
    }
    if (!pike)
        EXPECT(!TryCreateFrontierWildSet(FALSE, SPECIES_NONE, 41, 0));
}

TEST("Frontier Pyramid generates distinct wild pairs with moves and PP across all ascents")
{
    u32 round = 0;
    for (u32 i = 0; i < TOTAL_PYRAMID_ROUNDS; i++)
        PARAMETRIZE { round = i; }
    {
        gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
        for (u32 floor = 0; floor < PYRAMID_FLOORS_PER_CHALLENGE; floor++)
        {
            gSaveBlock2Ptr->frontier.curChallengeBattleNum = floor;
            gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] = round * PYRAMID_FLOORS_PER_CHALLENGE + floor;
            u16 lead = SPECIES_NONE;
            for (u32 i = 0; i < 2; i++)
            {
                CreateWildMon(1 + floor, 40);
                GenerateBattlePyramidWildMon(lead);
                u16 species = GetMonData(&gEnemyParty[0], MON_DATA_SPECIES);
                EXPECT_NE(species, SPECIES_NONE);
                EXPECT_NE(species, lead);
                EXPECT(!FrontierIsRestricted(species));
                EXPECT(!FrontierIsSublegendary(species));
                EXPECT(GetMonData(&gEnemyParty[0], MON_DATA_LEVEL) <= 45);
                EXPECT(GetMonData(&gEnemyParty[0], MON_DATA_LEVEL) >= 41);
                EXPECT(GetMonData(&gEnemyParty[0], MON_DATA_MOVE1));
                EXPECT(GetMonData(&gEnemyParty[0], MON_DATA_PP1));
                lead = species;
            }
        }
    }
}
