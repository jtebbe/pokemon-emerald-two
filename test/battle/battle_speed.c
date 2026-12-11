#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_gfx_sfx_util.h"
#include "battle_main.h"
#include "new_game.h"
#include "palette.h"
#include "sprite.h"
#include "task.h"
#include "test/test.h"

static u32 sBattleSpeedTaskTicks;
static u32 sBattleSpeedControllerTicks;

static void CountBattleSpeedTaskTick(u8 taskId)
{
    (void)taskId;
    sBattleSpeedTaskTicks++;
}

static void CountBattleSpeedControllerTick(enum BattlerId battler)
{
    (void)battler;
    sBattleSpeedControllerTicks++;
}

TEST("Battle speed doubles presentation tasks only when enabled outside link and capture sequences")
{
    bool32 speedUp, captureSuccess;
    u32 battleTypeFlags, expectedTicks;
    PARAMETRIZE { speedUp = FALSE; battleTypeFlags = 0; captureSuccess = FALSE; expectedTicks = 1; }
    PARAMETRIZE { speedUp = TRUE; battleTypeFlags = 0; captureSuccess = FALSE; expectedTicks = 2; }
    PARAMETRIZE { speedUp = TRUE; battleTypeFlags = BATTLE_TYPE_LINK; captureSuccess = FALSE; expectedTicks = 1; }
    PARAMETRIZE { speedUp = TRUE; battleTypeFlags = 0; captureSuccess = TRUE; expectedTicks = 1; }

    bool32 previousSpeed = gSaveData.optionsBattleSpeed;
    u32 previousFlags = gBattleTypeFlags;
    u32 previousCount = gBattlersCount;
    bool32 previousCapture = gBattleCaptureSuccessActive;
    struct PaletteFadeControl previousFade = gPaletteFade;

    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    gSaveData.optionsBattleSpeed = speedUp;
    gBattleTypeFlags = battleTypeFlags;
    gBattlersCount = 0;
    gBattleCaptureSuccessActive = captureSuccess;
    sBattleSpeedTaskTicks = 0;
    CreateTask(CountBattleSpeedTaskTick, 0);

    BattleMainCB2();
    EXPECT_EQ(sBattleSpeedTaskTicks, expectedTicks);

    ResetTasks();
    gSaveData.optionsBattleSpeed = previousSpeed;
    gBattleTypeFlags = previousFlags;
    gBattlersCount = previousCount;
    gBattleCaptureSuccessActive = previousCapture;
    gPaletteFade = previousFade;
}

TEST("Battle speed does not advance controllers twice during ball animations or cries")
{
    bool32 ballActive, waitForCry;
    PARAMETRIZE { ballActive = FALSE; waitForCry = FALSE; }
    PARAMETRIZE { ballActive = TRUE; waitForCry = FALSE; }
    PARAMETRIZE { ballActive = FALSE; waitForCry = TRUE; }

    bool32 previousSpeed = gSaveData.optionsBattleSpeed;
    u32 previousFlags = gBattleTypeFlags;
    u32 previousCount = gBattlersCount;
    bool32 previousCapture = gBattleCaptureSuccessActive;
    BattleControllerFunc previousController = gBattlerControllerFuncs[B_BATTLER_0];
    void (*previousMainFunc)(void) = gBattleMainFunc;
    struct PaletteFadeControl previousFade = gPaletteFade;

    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    AllocateBattleSpritesData();
    gSaveData.optionsBattleSpeed = TRUE;
    gBattleTypeFlags = 0;
    gBattlersCount = 1;
    gBattleCaptureSuccessActive = FALSE;
    gBattleMainFunc = NULL;
    gBattlerControllerFuncs[B_BATTLER_0] = CountBattleSpeedControllerTick;
    gBattleSpritesDataPtr->healthBoxesData[B_BATTLER_0].ballAnimActive = ballActive;
    gBattleSpritesDataPtr->healthBoxesData[B_BATTLER_0].waitForCry = waitForCry;
    sBattleSpeedControllerTicks = 0;

    BattleMainCB2();
    EXPECT_EQ(sBattleSpeedControllerTicks, !ballActive && !waitForCry);

    FreeBattleSpritesData();
    gSaveData.optionsBattleSpeed = previousSpeed;
    gBattleTypeFlags = previousFlags;
    gBattlersCount = previousCount;
    gBattleCaptureSuccessActive = previousCapture;
    gBattlerControllerFuncs[B_BATTLER_0] = previousController;
    gBattleMainFunc = previousMainFunc;
    gPaletteFade = previousFade;
}

TEST("Battle speed defaults to on for a new game")
{
    gSaveData.optionsBattleSpeed = FALSE;
    ResetSaveDataAndOptions();
    EXPECT(gSaveData.optionsBattleSpeed);
}
