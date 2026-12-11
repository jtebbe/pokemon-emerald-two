#include "global.h"
#include "battle.h"
#include "battle_gimmick.h"
#include "battle_terastal.h"
#include "battle_util.h"
#include "data.h"
#include "item.h"
#include "main.h"
#include "test/battle.h"

TEST("Double Testing bypasses gimmick ownership only during the testing battle")
{
    for (u32 testingBattle = FALSE; testingBattle <= TRUE; testingBattle++)
    {
        ClearBag();
        gMain.inBattle = TRUE;
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | GetTrainerBattleTypeFlags(testingBattle
            ? TRAINER_BATTLE_TYPE_DOUBLE_TESTING : TRAINER_BATTLE_TYPE_DOUBLES);
        EXPECT(HasAnyBattleFlags(BATTLE_TYPE_DOUBLE));
        EXPECT_EQ(HasPlayerUnlockedGimmick(GIMMICK_MEGA), testingBattle);
        EXPECT_EQ(HasPlayerUnlockedGimmick(GIMMICK_TERA), testingBattle);
        EXPECT(!HasPlayerUnlockedGimmick(GIMMICK_NONE));

        // The saved flags are the charge state, even while a battle bypasses the cost.
        bool32 charged = IsTeraOrbCharged();
        gMain.inBattle = FALSE;
        EXPECT(!HasPlayerUnlockedGimmick(GIMMICK_MEGA));
        EXPECT(!HasPlayerUnlockedGimmick(GIMMICK_TERA));
        EXPECT_EQ(IsTeraOrbCharged(), charged);
    }
}

DOUBLE_BATTLE_TEST("Double Testing shares each gimmick's separate battle limit across both player slots")
{
    GIVEN {
        PLAYER(SPECIES_VENUSAUR) { Item(ITEM_VENUSAURITE); }
        PLAYER(SPECIES_CHARIZARD) { Item(ITEM_CHARIZARDITE_X); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE_TESTING;
        SetGimmickAsActivated(B_BATTLER_0, GIMMICK_MEGA);
        EXPECT(HasTrainerUsedGimmick(B_BATTLER_0, GIMMICK_MEGA));
        EXPECT(HasTrainerUsedGimmick(B_BATTLER_2, GIMMICK_MEGA));
        EXPECT(!HasTrainerUsedGimmick(B_BATTLER_2, GIMMICK_TERA));
        EXPECT(!HasTrainerUsedGimmick(B_BATTLER_1, GIMMICK_MEGA));
        EXPECT(!CanMegaEvolve(B_BATTLER_2));

        SetGimmickAsActivated(B_BATTLER_2, GIMMICK_TERA);
        EXPECT(HasTrainerUsedGimmick(B_BATTLER_0, GIMMICK_TERA));
        EXPECT(HasTrainerUsedGimmick(B_BATTLER_2, GIMMICK_TERA));
        EXPECT(!HasTrainerUsedGimmick(B_BATTLER_1, GIMMICK_TERA));
        EXPECT(!CanTerastallize(B_BATTLER_0));
    }
}
