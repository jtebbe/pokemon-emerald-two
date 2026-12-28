#include "global.h"
#include "battle.h"
#include "battle_main.h"
#include "new_game.h"
#include "palette.h"
#include "sprite.h"
#include "task.h"
#include "test/test.h"

static u32 sBattleSpeedTaskTicks;

static void CountBattleSpeedTaskTick(u8 taskId)
{
    (void)taskId;
    sBattleSpeedTaskTicks++;
}

static void RunBattleSpeedTaskTest(bool32 speedUp, u32 battleTypeFlags, bool32 captureSuccess, u32 expectedTicks)
{
    bool8 previousBattleSpeed = gSaveBlock2Ptr->optionsBattleSpeed;
    u32 previousBattleTypeFlags = gBattleTypeFlags;
    u8 previousBattlersCount = gBattlersCount;
    bool8 previousCaptureSuccess = gBattleCaptureSuccessActive;

    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    gSaveBlock2Ptr->optionsBattleSpeed = speedUp;
    gBattleTypeFlags = battleTypeFlags;
    gBattlersCount = 0;
    gBattleCaptureSuccessActive = captureSuccess;
    sBattleSpeedTaskTicks = 0;
    CreateTask(CountBattleSpeedTaskTick, 0);

    BattleMainCB2();

    EXPECT_EQ(sBattleSpeedTaskTicks, expectedTicks);

    ResetTasks();
    gSaveBlock2Ptr->optionsBattleSpeed = previousBattleSpeed;
    gBattleTypeFlags = previousBattleTypeFlags;
    gBattlersCount = previousBattlersCount;
    gBattleCaptureSuccessActive = previousCaptureSuccess;
}

TEST("Battle speed off advances presentation tasks once per frame")
{
    RunBattleSpeedTaskTest(FALSE, 0, FALSE, 1);
}

TEST("Battle speed on advances presentation tasks twice per frame")
{
    RunBattleSpeedTaskTest(TRUE, 0, FALSE, 2);
}

TEST("Battle speed does not double tick link battles")
{
    RunBattleSpeedTaskTest(TRUE, BATTLE_TYPE_LINK, FALSE, 1);
}

TEST("Battle speed does not double tick after a successful capture")
{
    RunBattleSpeedTaskTest(TRUE, 0, TRUE, 1);
}

TEST("Battle speed defaults to on for a new game")
{
    gSaveBlock2Ptr->optionsBattleSpeed = FALSE;

    Sav2_ClearSetDefault();

    EXPECT(gSaveBlock2Ptr->optionsBattleSpeed);
}
