#include "global.h"
#include "battle.h"
#include "battle_ai_util.h"
#include "bxpy_ai.h"
#include "pokemon.h"
#include "test/test.h"
#include "constants/battle_ai.h"
#include "test/battle.h"

// At 32 HP only Knock Off can KO the apparent Ho-Oh. Against the same
// visible Zoroark only First Impression can KO. Hawlucha resists both.
AI_DOUBLE_BATTLE_TEST("AI Illusion: Spidops avoids First Impression into an apparent Ho-Oh in doubles")
{
    u64 flags;
    PARAMETRIZE { flags = AI_FLAG_FRONTIER; }
    PARAMETRIZE { flags = AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION; }

    GIVEN {
        AI_FLAGS(flags | AI_FLAG_DOUBLE_BATTLE);
        PLAYER(SPECIES_ZOROARK) { Level(50); HP(32); Defense(100); Ability(ABILITY_ILLUSION); Moves(MOVE_DARK_PULSE, MOVE_NASTY_PLOT, MOVE_PROTECT); }
        PLAYER(SPECIES_HAWLUCHA) { Defense(200); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_HO_OH);
        OPPONENT(SPECIES_SPIDOPS) { Level(50); Attack(130); Ability(ABILITY_STAKEOUT); Item(ITEM_CROWBAR); Moves(MOVE_FIRST_IMPRESSION, MOVE_KNOCK_OFF); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_NASTY_PLOT);
            MOVE(playerRight, MOVE_CELEBRATE);
            SCORE_GT(opponentLeft, MOVE_KNOCK_OFF, MOVE_FIRST_IMPRESSION, target:playerLeft);
            EXPECT_MOVE(opponentLeft, MOVE_KNOCK_OFF, target:playerLeft);
            EXPECT_MOVE(opponentRight, MOVE_CELEBRATE);
        }
    }
}

AI_SINGLE_BATTLE_TEST("AI Illusion: Spidops uses Bug attacks only after the Ho-Oh disguise breaks")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_FRONTIER);
        // Isolate the damage matchup. A slower Spidops also has a reason
        // to use Pounce for speed control even against the apparent Ho-Oh.
        PLAYER(SPECIES_ZOROARK) { Speed(100); Ability(ABILITY_ILLUSION); Moves(MOVE_DARK_PULSE, MOVE_NASTY_PLOT, MOVE_PROTECT); }
        PLAYER(SPECIES_HO_OH) { Speed(90); }
        OPPONENT(SPECIES_SPIDOPS) { Speed(110); Ability(ABILITY_STAKEOUT); Moves(MOVE_POUNCE, MOVE_KNOCK_OFF); }
    } WHEN {
        TURN {
            MOVE(player, MOVE_NASTY_PLOT);
            SCORE_GT(opponent, MOVE_KNOCK_OFF, MOVE_POUNCE);
            EXPECT_MOVE(opponent, MOVE_KNOCK_OFF);
        }
        TURN {
            MOVE(player, MOVE_NASTY_PLOT);
            SCORE_GT(opponent, MOVE_POUNCE, MOVE_KNOCK_OFF);
            EXPECT_MOVE(opponent, MOVE_POUNCE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ILLUSION_OFF, player);
    }
}

AI_DOUBLE_BATTLE_TEST("AI Illusion: Spidops still targets a visibly Dark Zoroark with First Impression")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_FRONTIER | AI_FLAG_DOUBLE_BATTLE);
        PLAYER(SPECIES_ZOROARK) { Level(50); HP(32); Defense(100); Ability(ABILITY_ILLUSION); Moves(MOVE_DARK_PULSE, MOVE_NASTY_PLOT, MOVE_PROTECT); }
        PLAYER(SPECIES_HAWLUCHA) { Defense(200); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SPIDOPS) { Level(50); Attack(130); Ability(ABILITY_STAKEOUT); Item(ITEM_CROWBAR); Moves(MOVE_FIRST_IMPRESSION, MOVE_KNOCK_OFF); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_NASTY_PLOT);
            MOVE(playerRight, MOVE_CELEBRATE);
            SCORE_GT(opponentLeft, MOVE_FIRST_IMPRESSION, MOVE_KNOCK_OFF, target:playerLeft);
            EXPECT_MOVE(opponentLeft, MOVE_FIRST_IMPRESSION, target:playerLeft);
            EXPECT_MOVE(opponentRight, MOVE_CELEBRATE);
        }
    }
}

TEST("AI Illusion: only observed moves can contradict an apparent Ho-Oh")
{
    struct Pokemon disguise;
    u32 flags = gBattleTypeFlags;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_DRAFT_HOUSE;
    EXPECT(BXPY_SetupAIData());
    EXPECT_EQ(gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_LEFT], AI_FLAG_FRONTIER);

    CreateMon(&disguise, SPECIES_HO_OH, 50, 31, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gBattleStruct->illusion[0].state = ILLUSION_ON;
    gBattleStruct->illusion[0].mon = &disguise;
    gBattleMons[0].species = SPECIES_ZOROARK;
    gBattleMons[0].ability = ABILITY_ILLUSION;
    gBattleMons[0].moves[0] = MOVE_DARK_PULSE;
    RESTORE_BATTLER_TYPE(0);

    // Reproduce the old shortcut. A predicted STAB move was stored here.
    RecordKnownMove(0, MOVE_DARK_PULSE);
    RecordLastUsedMoveBy(0, MOVE_PROTECT);
    SaveBattlerData(0);
    SetBattlerData(0);
    EXPECT_EQ(gBattleMons[0].species, SPECIES_HO_OH);
    EXPECT_EQ(gBattleMons[0].types[0], TYPE_FIRE);
    EXPECT_EQ(gBattleMons[0].types[1], TYPE_FLYING);
    RestoreBattlerData(0);
    EXPECT_EQ(gBattleMons[0].species, SPECIES_ZOROARK);
    EXPECT_EQ(gBattleMons[0].ability, ABILITY_ILLUSION);
    EXPECT_EQ(gBattleMons[0].types[0], TYPE_DARK);

    RecordLastUsedMoveBy(0, MOVE_DARK_PULSE);
    SaveBattlerData(0);
    SetBattlerData(0);
    EXPECT_EQ(gBattleMons[0].species, SPECIES_ZOROARK);
    EXPECT_EQ(gBattleMons[0].types[0], TYPE_DARK);
    RestoreBattlerData(0);
    BXPY_ClearAIData();
    gBattleTypeFlags = flags;
}
