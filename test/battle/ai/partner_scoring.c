#include "global.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "bxpy_ai.h"
#include "pokemon.h"
#include "test/test.h"
#include "constants/battle_ai.h"

TEST("AI partner scoring considers the other slot only for a shared smart trainer")
{
    u32 format = 0;
    u64 flags = AI_FLAG_FRONTIER;
    bool32 joint = TRUE;
    PARAMETRIZE { flags = AI_FLAG_SMART_TRAINER; }
    PARAMETRIZE { flags = AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION; }
    PARAMETRIZE { flags = AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION | AI_FLAG_OMNISCIENT; }
    PARAMETRIZE { format = BATTLE_TYPE_BATTLE_TOWER; }
    PARAMETRIZE { format = BATTLE_TYPE_DRAFT_HOUSE; }
    PARAMETRIZE { format = BATTLE_TYPE_GRAND_CASINO; }
    PARAMETRIZE { flags = AI_FLAG_BASIC_TRAINER; joint = FALSE; }
    PARAMETRIZE { format = BATTLE_TYPE_TWO_OPPONENTS; joint = FALSE; }
    PARAMETRIZE { format = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_MULTI | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_INGAME_PARTNER; joint = FALSE; }

    u32 saved = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | format;
    EXPECT(BXPY_SetupAIData());
    for (u32 i = 0; i < gBattlersCount; i++)
    {
        gAiThinkingStruct->aiFlags[i] = flags | AI_FLAG_DOUBLE_BATTLE;
        gBattleMons[i].species = SPECIES_WOBBUFFET;
        gBattleMons[i].hp = gBattleMons[i].maxHP = 100;
        gBattleMons[i].moves[0] = MOVE_CELEBRATE;
        gBattleMons[i].pp[0] = 10;
        RESTORE_BATTLER_TYPE(i);
    }

    // The right slot hasn't acted yet. Only a joint decision will consider
    // its sole move instead of its (empty) previous move.
    BattleAI_ChooseMoveIndex(B_POSITION_OPPONENT_LEFT);
    EXPECT_EQ(gAiLogicData->partnerMove, joint ? MOVE_CELEBRATE : MOVE_NONE);
    EXPECT_EQ(gAiLogicData->battlerMovesScored, 1u << B_POSITION_OPPONENT_LEFT);
    EXPECT(!gAiLogicData->aiPredictionInProgress);
    BXPY_ClearAIData();
    gBattleTypeFlags = saved;
}

TEST("AI prediction leaves hidden player moves and switch intentions alone")
{
    u32 saved = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_BATTLE_TOWER;
    EXPECT(BXPY_SetupAIData());
    SetAiLogicDataForTurn(gAiLogicData);
    for (u32 i = B_POSITION_PLAYER_LEFT; i < MAX_BATTLERS_COUNT; i += 2)
    {
        gAiBattleData->chosenMoveIndex[i] = 2;
        ComputeBattlerDecisions(i);
        EXPECT_EQ(gAiBattleData->chosenMoveIndex[i], 2);
        EXPECT_EQ(gAiLogicData->mostSuitableMonId[i], PARTY_SIZE);
        EXPECT_EQ(gAiLogicData->predictedMove[i], MOVE_NONE);
    }
    EXPECT(!gAiLogicData->shouldSwitch);
    BXPY_ClearAIData();
    gBattleTypeFlags = saved;
}
