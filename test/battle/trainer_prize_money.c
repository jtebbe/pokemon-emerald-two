#include "global.h"
#include "battle_script_commands.h"
#include "test/test.h"
#include "constants/trainers.h"

TEST("Trainer prize money starts at $2,000 for less wealthy classes")
{
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_SCHOOL_KID, 1), 2000);
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_LASS, 1), 2000);
}

TEST("Trainer prize money scales with trainer class wealth")
{
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_GENTLEMAN, 1), 8000);
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_LEADER, 1), 10000);
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_ELITE_FOUR, 1), 10000);
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_LADY, 1), 20000);
}

TEST("Trainer prize bonuses are applied after the class payout")
{
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_LADY, 2), 40000);
    EXPECT_EQ(CalculateTrainerPrizeMoney(TRAINER_CLASS_LADY, 4), 80000);
}
