#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "bxpy.h"
#include "data.h"
#include "difficulty.h"
#include "event_data.h"
#include "malloc.h"
#include "pokemon.h"
#include "trainer_pools.h"
#include "test/test.h"
#include "constants/battle_ai.h"
#include "constants/battle_frontier.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/trainers.h"
#include "constants/vars.h"

static u64 GetExpectedDifficultyAiFlags(enum DifficultyLevel difficulty)
{
    switch (difficulty)
    {
    case DIFFICULTY_EASY:
        return AI_FLAG_BASIC_TRAINER;
    case DIFFICULTY_HELL:
        return AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION | AI_FLAG_OMNISCIENT;
    case DIFFICULTY_NORMAL:
    default:
        return AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION;
    }
}

static u64 GetOpponentLeftAiFlags(u32 battleTypeFlags, u16 opponentA)
{
    struct AiThinkingStruct *oldAiThinkingStruct = gAiThinkingStruct;
    u32 oldBattleTypeFlags = gBattleTypeFlags;
    TrainerBattleParameter oldTrainerBattleParameter = gTrainerBattleParameter;
    u64 flags;

    gAiThinkingStruct = AllocZeroed(sizeof(*gAiThinkingStruct));
    gBattleTypeFlags = battleTypeFlags;
    memset(&gTrainerBattleParameter, 0, sizeof(gTrainerBattleParameter));
    TRAINER_BATTLE_PARAM.opponentA = opponentA;
    TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;

    BattleAI_SetupFlags();
    flags = gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_LEFT];
    EXPECT_EQ(gAiThinkingStruct->aiFlags[B_POSITION_PLAYER_LEFT], flags);
    EXPECT_EQ(gAiThinkingStruct->aiFlags[B_POSITION_PLAYER_RIGHT], flags);

    Free(gAiThinkingStruct);
    gAiThinkingStruct = oldAiThinkingStruct;
    gBattleTypeFlags = oldBattleTypeFlags;
    gTrainerBattleParameter = oldTrainerBattleParameter;

    return flags;
}

TEST("Difficulty controls non-Frontier trainer AI flags")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;

    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER, TRAINER_NONE), GetExpectedDifficultyAiFlags(difficulty));
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE, TRAINER_JODY),
              GetExpectedDifficultyAiFlags(difficulty) | AI_FLAG_FORCE_SETUP_FIRST_TURN | AI_FLAG_DOUBLE_BATTLE);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER, TRAINER_CALVIN_1), GetExpectedDifficultyAiFlags(difficulty));
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Campaign partners resolve their own difficulty row and authored AI")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    u16 steven = TRAINER_PARTNER(PARTNER_STEVEN);
    EXPECT(GetTrainerStructFromId(steven) == &gBattlePartners[difficulty][PARTNER_STEVEN]);
    EXPECT_EQ(GetBattlePartnerDifficultyLevel(PARTNER_STEVEN), difficulty);
    EXPECT_EQ(GetBattlePartnerDifficultyLevel(TRAINER_PARTNER(PARTNER_NONE)), GetBattlePartnerDifficultyLevel(PARTNER_NONE));
    EXPECT_EQ(GetBattlePartnerDifficultyLevel(0xFFFF), DIFFICULTY_NORMAL);
    EXPECT_EQ(GetTrainerDifficultyLevel(steven), DIFFICULTY_NORMAL);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE, steven), AI_FLAG_BASIC_TRAINER | AI_FLAG_DOUBLE_BATTLE);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Frontier trainers always use smart AI only")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;

    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_FRONTIER, 0), AI_FLAG_SMART_TRAINER);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Battle Factory brains use smart omniscient AI")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;

    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_FACTORY, TRAINER_FRONTIER_BRAIN), AI_FLAG_SMART_TRAINER | AI_FLAG_OMNISCIENT);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Battle Factory non-brain trainers use smart AI only")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;

    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    EXPECT_EQ(GetOpponentLeftAiFlags(BATTLE_TYPE_TRAINER | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_FACTORY, 0), AI_FLAG_SMART_TRAINER);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Wild Pokemon retain their usual AI across campaign difficulties")
{
    enum DifficultyLevel difficulty = DIFFICULTY_EASY;

    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    EXPECT_EQ(GetOpponentLeftAiFlags(0, 0xFFFF), AI_FLAG_SMART_TRAINER);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Campaign Tera follows the selected slots of two opponents through preview")
{
    static const struct TrainerMon partyA[] = {
        {.species = SPECIES_BULBASAUR, .teraType = TYPE_FIRE, .tags = MON_POOL_TAG_TERA},
        {.species = SPECIES_IVYSAUR, .teraType = TYPE_WATER},
        {.species = SPECIES_VENUSAUR},
    };
    static const struct TrainerMon partyB[] = {
        {.species = SPECIES_SQUIRTLE},
        {.species = SPECIES_WARTORTLE, .teraType = TYPE_GRASS, .tags = MON_POOL_TAG_TERA},
        {.species = SPECIES_BLASTOISE},
    };
    static const struct Trainer a = {.party = TRAINER_PARTY(partyA)};
    static const struct Trainer b = {.party = TRAINER_PARTY(partyB)};
    enum DifficultyLevel difficulty;
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    u32 oldFlags = gBattleTypeFlags;
    struct BattleStruct *saved = gBattleStruct;
    bool32 hadBadge = FlagGet(FLAG_BADGE01_GET);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS;
    SetCurrentDifficultyLevel(difficulty);
    FlagClear(FLAG_BADGE01_GET);
    gBattleStruct = NULL;
    CreateNPCTrainerPartyFromTrainer(gEnemyParty, &a, TRUE, gBattleTypeFlags);
    CreateNPCTrainerPartyFromTrainer(gEnemyParty + 3, &b, FALSE, gBattleTypeFlags);
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    ApplyTrainerGimmicks();
    EXPECT_EQ((u32)gBattleStruct->opponentMonCanTera, difficulty == DIFFICULTY_EASY ? 0x13 : 0x11);

    u8 orderA[] = {2, 0, PARTY_SIZE};
    u8 orderB[] = {1, 2, PARTY_SIZE};
    BXPY_SelectPartyMembers(gEnemyParty, orderA, B_TRAINER_OPPONENT_A);
    BXPY_SelectPartyMembers(gEnemyParty + 3, orderB, B_TRAINER_OPPONENT_B);
    ApplyTrainerGimmicks();
    EXPECT_EQ((u32)gBattleStruct->opponentMonCanTera, (1u << 1) | (1u << 3));
    EXPECT_EQ(GetMonData(&gEnemyParty[1], MON_DATA_TERA_TYPE), TYPE_FIRE);
    EXPECT_EQ(GetMonData(&gEnemyParty[3], MON_DATA_TERA_TYPE), TYPE_GRASS);

    FlagSet(FLAG_BADGE01_GET);
    CreateNPCTrainerPartyFromTrainer(gEnemyParty, &a, TRUE, gBattleTypeFlags);
    CreateNPCTrainerPartyFromTrainer(gEnemyParty + 3, &b, FALSE, gBattleTypeFlags);
    ApplyTrainerGimmicks();
    EXPECT_EQ((u32)gBattleStruct->opponentMonCanTera, difficulty == DIFFICULTY_EASY ? 0x13 : 0x3F);
    EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_TERA_TYPE), TYPE_FIRE);
    EXPECT_NE(GetMonData(&gEnemyParty[5], MON_DATA_TERA_TYPE), TYPE_NONE);

    Free(gBattleStruct);
    gBattleStruct = saved;
    gBattleTypeFlags = oldFlags;
    if (!hadBadge)
        FlagClear(FLAG_BADGE01_GET);
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Campaign party pools keep their draft size and distinguish Tera tags from eligibility")
{
    for (u32 id = 1; id < TRAINERS_COUNT; id++)
    {
        const struct Trainer *normal = &gTrainers[DIFFICULTY_NORMAL][id];
        if (!normal->poolSize)
            continue;
        for (u32 difficulty = DIFFICULTY_EASY; difficulty <= DIFFICULTY_HELL; difficulty++)
        {
            SetCurrentDifficultyLevel(difficulty);
            const struct Trainer *trainer = GetTrainerStructFromId(id);
            if (difficulty != DIFFICULTY_EASY)
            {
                EXPECT(trainer->poolSize >= trainer->partySize);
                EXPECT_EQ(trainer->partySize, normal->partySize);
            }
            for (u32 i = 0; i < trainer->poolSize; i++)
            {
                const struct TrainerMon *mon = &trainer->party[i];
                if (mon->tags & MON_POOL_TAG_TERA)
                    EXPECT_NE((u32)mon->teraType, TYPE_NONE);
                if (mon->tags & MON_POOL_TAG_MEGA && mon->heldItem == ITEM_NONE)
                {
                    EXPECT_EQ(mon->species, SPECIES_RAYQUAZA);
                    EXPECT(mon->moves[0] == MOVE_DRAGON_ASCENT || mon->moves[1] == MOVE_DRAGON_ASCENT
                        || mon->moves[2] == MOVE_DRAGON_ASCENT || mon->moves[3] == MOVE_DRAGON_ASCENT);
                }
            }
        }
    }
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}

TEST("Campaign doubles keep two usable leads and a full post-Roxanne pool")
{
    enum DifficultyLevel difficulty;
    PARAMETRIZE { difficulty = DIFFICULTY_EASY; }
    PARAMETRIZE { difficulty = DIFFICULTY_NORMAL; }
    PARAMETRIZE { difficulty = DIFFICULTY_HELL; }

    SetCurrentDifficultyLevel(difficulty);
    EXPECT_GE(GetTrainerPartySizeFromId(TRAINER_ISABEL_1), 2);
    EXPECT_GE(GetTrainerPartySizeFromId(TRAINER_DUSTY_2), 2);
    const struct Trainer *brawly = GetTrainerStructFromId(TRAINER_BRAWLY_1);
    if (difficulty != DIFFICULTY_EASY)
        EXPECT_GT(brawly->poolSize, brawly->partySize);
    u32 indices[PARTY_SIZE];
    DoTrainerPartyPool(brawly, indices, brawly->partySize, BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE);
    for (u32 i = 0; i < brawly->partySize; i++)
    {
        EXPECT_LT(indices[i], brawly->poolSize ? brawly->poolSize : brawly->partySize);
        if (difficulty != DIFFICULTY_EASY)
            EXPECT_NE((u32)brawly->party[indices[i]].teraType, TYPE_NONE);
        for (u32 j = 0; j < i; j++)
            EXPECT_NE(indices[i], indices[j]);
    }
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
}
