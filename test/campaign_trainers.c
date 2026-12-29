#include "global.h"
#include "battle.h"
#include "data.h"
#include "malloc.h"
#include "random.h"
#include "trainer_moves.h"
#include "trainer_pools.h"
#include "test/test.h"
#include "constants/items.h"
#include "constants/opponents.h"

// Unused entries in the campaign table and Frontier Brain placeholders.
// Remove an entry when connecting it to a campaign battle.
static const bool8 sOutsideCampaign[TRAINERS_COUNT] =
{
    [TRAINER_AMY_AND_LIV_3] = TRUE,
    [TRAINER_ANABEL] = TRUE,
    [TRAINER_BRANDON] = TRUE,
    [TRAINER_BRENDAN_PLACEHOLDER] = TRUE,
    [TRAINER_CINDY_2] = TRUE,
    [TRAINER_DUDLEY] = TRUE,
    [TRAINER_GINA_AND_MIA_2] = TRUE,
    [TRAINER_GRETA] = TRUE,
    [TRAINER_GRUNT_UNUSED] = TRUE,
    [TRAINER_KAYLEE] = TRUE,
    [TRAINER_LEAF] = TRUE,
    [TRAINER_LUCAS_2] = TRUE,
    [TRAINER_LUCY] = TRUE,
    [TRAINER_MARIA_3] = TRUE,
    [TRAINER_MARIA_4] = TRUE,
    [TRAINER_MARIA_5] = TRUE,
    [TRAINER_MAY_PLACEHOLDER] = TRUE,
    [TRAINER_MIKE_1] = TRUE,
    [TRAINER_NOLAND] = TRUE,
    [TRAINER_RED] = TRUE,
    [TRAINER_SPENSER] = TRUE,
    [TRAINER_TERRY] = TRUE,
    [TRAINER_TUCKER] = TRUE,
};

// Only reviewed substitutions are permitted. Compare against the actual
// player learnset so a balance change to either move also gets checked.
static const struct
{
    u16 species;
    u16 hell;
    u16 player;
} sHellMoves[] =
{
    {SPECIES_BISHARP, MOVE_ZEN_HEADBUTT, MOVE_PSYCHO_CUT},
    {SPECIES_CRYOGONAL, MOVE_BUBBLE_BEAM, MOVE_WATER_PULSE},
    {SPECIES_DUSCLOPS, MOVE_SHADOW_CLAW, MOVE_SHADOW_PUNCH},
    {SPECIES_DUSKNOIR, MOVE_SHADOW_CLAW, MOVE_SHADOW_PUNCH},
    {SPECIES_FROSLASS, MOVE_BUBBLE_BEAM, MOVE_WATER_PULSE},
    {SPECIES_GARCHOMP, MOVE_DRILL_RUN, MOVE_STOMPING_TANTRUM},
    {SPECIES_GLACEON, MOVE_BUBBLE_BEAM, MOVE_WATER_PULSE},
    {SPECIES_LAIRON, MOVE_DRILL_RUN, MOVE_STOMPING_TANTRUM},
    {SPECIES_LINOONE, MOVE_LEAF_BLADE, MOVE_SEED_BOMB},
    {SPECIES_LUNATONE, MOVE_EXTRASENSORY, MOVE_PSYCHIC_NOISE},
    {SPECIES_METAGROSS, MOVE_DRILL_RUN, MOVE_STOMPING_TANTRUM},
    {SPECIES_MIGHTYENA, MOVE_NIGHT_SLASH, MOVE_BITE},
    {SPECIES_NINETALES, MOVE_PSYCHIC, MOVE_EXTRASENSORY},
    {SPECIES_NINJASK, MOVE_CRUNCH, MOVE_NIGHT_SLASH},
    {SPECIES_OVERQWIL, MOVE_IRON_HEAD, MOVE_SMART_STRIKE},
    {SPECIES_PACHIRISU, MOVE_ZING_ZAP, MOVE_THUNDER_PUNCH},
    {SPECIES_PIGNITE, MOVE_DRILL_RUN, MOVE_STOMPING_TANTRUM},
    {SPECIES_RHYDON, MOVE_IRON_HEAD, MOVE_SMART_STRIKE},
    {SPECIES_ROSELIA, MOVE_PSYCHIC, MOVE_EXTRASENSORY},
    {SPECIES_SEVIPER, MOVE_LEAF_BLADE, MOVE_SEED_BOMB},
    {SPECIES_TANGROWTH, MOVE_LEAF_BLADE, MOVE_SEED_BOMB},
    {SPECIES_VANILLUXE, MOVE_BUBBLE_BEAM, MOVE_WATER_PULSE},
    {SPECIES_WATCHOG, MOVE_DRILL_RUN, MOVE_STOMPING_TANTRUM},
    {SPECIES_ZANGOOSE, MOVE_CRUNCH, MOVE_NIGHT_SLASH},
};

static bool32 IsMinorHellUpgrade(const struct TrainerMon *mon, u32 move)
{
    for (u32 i = 0; i < ARRAY_COUNT(sHellMoves); i++)
    {
        if (sHellMoves[i].species != mon->species || sHellMoves[i].hell != move)
            continue;
        u32 player = sHellMoves[i].player;
        for (u32 j = 0; j < MAX_MON_MOVES; j++)
            if (mon->moves[j] == player)
                return FALSE;
        return TrainerCanLearnMove(mon->species, player)
            && GetMoveCategory(move) == GetMoveCategory(player)
            && GetMoveType(move) == GetMoveType(player)
            && GetMoveTarget(move) == GetMoveTarget(player)
            && GetMovePriority(move) == GetMovePriority(player)
            && GetMovePower(move) > GetMovePower(player)
            && GetMovePower(move) <= GetMovePower(player) + 10;
    }
    return FALSE;
}

static u32 RosterSize(const struct Trainer *trainer)
{
    return trainer->poolSize ? trainer->poolSize : trainer->partySize;
}

TEST("Campaign moves and abilities are legal with at most one minor Hell upgrade per roster")
{
    enum DifficultyLevel difficulty;
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    for (u32 id = 1; id < TRAINERS_COUNT; id++)
    {
        if (sOutsideCampaign[id])
            continue;
        const struct Trainer *trainer = &gTrainers[difficulty][id];
        bool32 usedUpgrade = FALSE;
        EXPECT(trainer->party != NULL);
        EXPECT(RosterSize(trainer) > 0);
        for (u32 i = 0; i < RosterSize(trainer); i++)
        {
            const struct TrainerMon *mon = &trainer->party[i];
            u32 species = mon->species;
            EXPECT(species > SPECIES_NONE && species < NUM_SPECIES);
            u32 slot;
            for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
                if (gSpeciesInfo[species].abilities[slot] == mon->ability)
                    break;
            if (slot == NUM_ABILITY_SLOTS || mon->ability == ABILITY_NONE)
                Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Trainer %d species %d lacks ability %d", id, species, mon->ability);

            EXPECT(mon->moves[0] != MOVE_NONE);
            for (slot = 0; slot < MAX_MON_MOVES; slot++)
            {
                u32 move = mon->moves[slot];
                if (move == MOVE_NONE)
                    continue;
                EXPECT(move < MOVES_COUNT);
                for (u32 j = 0; j < slot; j++)
                    EXPECT_NE(move, mon->moves[j]);
                if (TrainerCanLearnMove(species, move))
                    continue;
                if (difficulty != DIFFICULTY_HELL || usedUpgrade || !IsMinorHellUpgrade(mon, move))
                    Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Trainer %d species %d has illegal move %d", id, species, move);
                usedUpgrade = TRUE;
            }
        }
    }
}

static bool32 HasCompatibleMoves(const struct TrainerMon *mon)
{
    bool32 physical = FALSE, slicing = FALSE, sound = FALSE, status = FALSE, punch = FALSE;
    bool32 screens = FALSE, acrobatics = FALSE;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = mon->moves[i];
        if (move == MOVE_NONE)
            continue;
        if ((mon->ability == ABILITY_CONTRARY || mon->ability == ABILITY_CONTRARIAN)
         && (move == MOVE_GROWTH || move == MOVE_CALM_MIND || move == MOVE_SWORDS_DANCE
          || move == MOVE_NASTY_PLOT || move == MOVE_DRAGON_DANCE || move == MOVE_BULK_UP))
            return FALSE;
        status |= GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS;
        physical |= GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL && move != MOVE_FAKE_OUT && move != MOVE_BODY_PRESS && move != MOVE_FOUL_PLAY;
        slicing |= IsSlicingMove(move);
        sound |= IsSoundMove(move);
        punch |= IsPunchingMove(move);
        screens |= move == MOVE_REFLECT || move == MOVE_LIGHT_SCREEN || move == MOVE_AURORA_VEIL;
        acrobatics |= move == MOVE_ACROBATICS;
    }
    if ((mon->ability == ABILITY_HUGE_POWER || mon->ability == ABILITY_PURE_POWER) && !physical)
        return FALSE;
    if ((mon->ability == ABILITY_SHARPNESS || mon->ability == ABILITY_SWIFT_SLICES) && !slicing)
        return FALSE;
    if ((mon->ability == ABILITY_PUNK_ROCK || mon->heldItem == ITEM_THROAT_SPRAY) && !sound)
        return FALSE;
    if ((mon->ability == ABILITY_IRON_FIST || mon->ability == ABILITY_ONE_TWO || mon->heldItem == ITEM_PUNCHING_GLOVE) && !punch)
        return FALSE;
    if (mon->heldItem == ITEM_LIGHT_CLAY && !screens)
        return FALSE;
    if ((mon->ability == ABILITY_CONTRARY || mon->ability == ABILITY_CONTRARIAN) && mon->heldItem == ITEM_ETERNAL_PROMISE)
        return FALSE;
    if (acrobatics && mon->heldItem != ITEM_NONE && mon->heldItem != ITEM_WHITE_HERB && mon->heldItem != ITEM_BOOSTER_ENERGY
        && mon->heldItem != ITEM_FLYING_GEM && mon->heldItem != ITEM_SITRUS_BERRY && mon->heldItem != ITEM_FOCUS_SASH)
        return FALSE;
    if (status && mon->species != SPECIES_DITTO
        && (mon->ability == ABILITY_GORILLA_TACTICS || mon->ability == ABILITY_HEAVY_ARMOR || mon->ability == ABILITY_RAGEBAITER
         || mon->heldItem == ITEM_ASSAULT_VEST || mon->heldItem == ITEM_CHOICE_BAND
         || mon->heldItem == ITEM_CHOICE_SPECS || mon->heldItem == ITEM_CHOICE_SCARF))
        return FALSE;
    return TRUE;
}

TEST("Campaign sets can use their offensive abilities and held items")
{
    for (u32 d = DIFFICULTY_EASY; d <= DIFFICULTY_HELL; d++)
    {
        for (u32 id = 1; id < TRAINERS_COUNT; id++)
        {
            if (sOutsideCampaign[id])
                continue;
            const struct Trainer *trainer = &gTrainers[d][id];
            for (u32 i = 0; i < RosterSize(trainer); i++)
                if (!HasCompatibleMoves(&trainer->party[i]) || !TrainerHasMegaSynergy(&trainer->party[i]))
                    Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Difficulty %d trainer %d incompatible set %d", d, id, i);
        }
    }
}

static bool32 IsMirroredIntro(u32 first, u32 second)
{
    return (first == TRAINER_BRENDAN_ROUTE_103_TREECKO && second == TRAINER_MAY_ROUTE_103_TREECKO)
        || (first == TRAINER_BRENDAN_ROUTE_103_TORCHIC && second == TRAINER_MAY_ROUTE_103_TORCHIC)
        || (first == TRAINER_BRENDAN_ROUTE_103_MUDKIP && second == TRAINER_MAY_ROUTE_103_MUDKIP);
}

static bool32 SameMoves(const struct TrainerMon *a, const struct TrainerMon *b)
{
    // Match each slot once, including empty slots on shorter sets.
    u32 matched = 0;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 j;
        for (j = 0; j < MAX_MON_MOVES; j++)
            if (!(matched & (1u << j)) && a->moves[i] == b->moves[j])
                break;
        if (j == MAX_MON_MOVES)
            return FALSE;
        matched |= 1u << j;
    }
    return TRUE;
}

TEST("Campaign Normal avoids recycling the same species and moves between trainers")
{
    struct SeenSet
    {
        u16 trainer;
        u16 slot;
        struct SeenSet *next;
    };
    const struct Trainer *normal = gTrainers[DIFFICULTY_NORMAL];
    u32 count = 0;
    for (u32 id = 1; id < TRAINERS_COUNT; id++)
        count += RosterSize(&normal[id]);

    struct SeenSet **heads = AllocZeroed(NUM_SPECIES * sizeof(*heads));
    struct SeenSet *seen = Alloc(count * sizeof(*seen));
    EXPECT(heads != NULL && seen != NULL);
    count = 0;
    for (u32 id = 1; id < TRAINERS_COUNT; id++)
    {
        if (sOutsideCampaign[id])
            continue;
        for (u32 i = 0; i < RosterSize(&normal[id]); i++)
        {
            const struct TrainerMon *mon = &normal[id].party[i];
            u32 species = mon->species;
            EXPECT(species < NUM_SPECIES);
            if (species == SPECIES_UNOWN || species == SPECIES_DITTO)
                continue;
            for (struct SeenSet *prev = heads[species]; prev != NULL; prev = prev->next)
            {
                if (!IsMirroredIntro(prev->trainer, id) && SameMoves(mon, &normal[prev->trainer].party[prev->slot]))
                    Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Trainers %d and %d repeat species %d", prev->trainer, id, species);
            }
            seen[count] = (struct SeenSet){id, i, heads[species]};
            heads[species] = &seen[count++];
        }
    }
    Free(seen);
    Free(heads);
}

static bool32 RedirectsPartnerMove(const struct TrainerMon *mon, const struct TrainerMon *partner)
{
    enum Type type;
    if (mon->ability == ABILITY_LIGHTNING_ROD)
        type = TYPE_ELECTRIC;
    else if (mon->ability == ABILITY_STORM_DRAIN)
        type = TYPE_WATER;
    else
        return FALSE;

    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = partner->moves[i];
        if (move != MOVE_NONE && GetMoveTarget(move) == MOVE_TARGET_SELECTED && GetMoveType(move) == type)
            return TRUE;
    }
    return FALSE;
}

TEST("Campaign doubles leads do not redirect each other's single-target attacks")
{
    for (u32 d = DIFFICULTY_EASY; d <= DIFFICULTY_HELL; d++)
    {
        for (u32 id = 1; id < TRAINERS_COUNT; id++)
        {
            const struct Trainer *trainer = &gTrainers[d][id];
            if (sOutsideCampaign[id] || trainer->partySize < 2 || trainer->battleType != TRAINER_BATTLE_TYPE_DOUBLES)
                continue;
            u32 size = trainer->poolSize ? trainer->poolSize : 2;
            for (u32 i = 0; i < size; i++)
            {
                const struct TrainerMon *mon = &trainer->party[i];
                if (trainer->poolSize && !(mon->tags & MON_POOL_TAG_LEAD))
                    continue;
                for (u32 j = 0; j < size; j++)
                {
                    const struct TrainerMon *other = &trainer->party[j];
                    if (j == i || (trainer->poolSize && !(other->tags & MON_POOL_TAG_LEAD)))
                        continue;
                    if (RedirectsPartnerMove(mon, other))
                        Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Difficulty %d trainer %d slots %d and %d conflict", d, id, i, j);
                }
            }
        }
    }
}

TEST("Campaign pools produce varied legal doubles teams without falling back to fixed parties")
{
    enum DifficultyLevel difficulty;
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    for (u32 id = 1; id < TRAINERS_COUNT; id++)
    {
        const struct Trainer *trainer = &gTrainers[difficulty][id];
        if (!trainer->poolSize || sOutsideCampaign[id])
            continue;
        EXPECT(trainer->partySize <= PARTY_SIZE && trainer->partySize >= 2);
        u32 first[PARTY_SIZE];
        bool32 varied = FALSE;
        for (u32 seed = 0; seed < 32; seed++)
        {
            u32 picks[PARTY_SIZE];
            rng_value_t previous = PushRandomSeed(seed);
            bool32 drafted = DoTrainerPartyPool(trainer, picks, trainer->partySize, BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE);
            PopRandomSeed(previous);
            if (!drafted)
                Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Trainer %d used fallback on seed %d", id, seed);
            u32 uniqueTags = 0;
            for (u32 i = 0; i < trainer->partySize; i++)
            {
                EXPECT(picks[i] < trainer->poolSize);
                const struct TrainerMon *mon = &trainer->party[picks[i]];
                u32 tags = mon->tags & (MON_POOL_TAG_MEGA | MON_POOL_TAG_TERA | MON_POOL_TAG_SUPPORT);
                EXPECT(!(uniqueTags & tags));
                uniqueTags |= tags;
                for (u32 j = 0; j < i; j++)
                {
                    const struct TrainerMon *other = &trainer->party[picks[j]];
                    EXPECT_NE(mon->species, other->species);
                    if (mon->heldItem != ITEM_NONE)
                        EXPECT_NE(mon->heldItem, other->heldItem);
                }
                if (seed == 0)
                    first[i] = picks[i];
                else
                {
                    u32 j;
                    for (j = 0; j < trainer->partySize; j++)
                        if (first[j] == picks[i])
                            break;
                    if (j == trainer->partySize)
                        varied = TRUE;
                }
            }
        }
        if (!varied)
            Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Trainer %d never changes the drafted team", id);
    }
}
