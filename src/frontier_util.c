#include "global.h"
#include "frontier_facility.h"
#include "frontier_util.h"
#include "event_data.h"
#include "battle_setup.h"
#include "overworld.h"
#include "random.h"
#include "battle_tower.h"
#include "constants/battle_tower.h"
#include "field_specials.h"
#include "battle.h"
#include "script_pokemon_util.h"
#include "main.h"
#include "window.h"
#include "menu.h"
#include "text.h"
#include "battle_records.h"
#include "international_string_util.h"
#include "string_util.h"
#include "new_game.h"
#include "link.h"
#include "tv.h"
#include "apprentice.h"
#include "pokedex.h"
#include "recorded_battle.h"
#include "data.h"
#include "record_mixing.h"
#include "strings.h"
#include "malloc.h"
#include "save.h"
#include "load_save.h"
#include "battle_dome.h"
#include "constants/battle_frontier.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_pike.h"
#include "constants/frontier_util.h"
#include "constants/trainers.h"
#include "constants/game_stat.h"
#include "constants/moves.h"
#include "constants/items.h"
#include "constants/event_objects.h"
#include "party_menu.h"
#include "list_menu.h"

#include "constants/grand_casino.h"
#include "data/frontiertrainers_data.h"

struct FrontierBrain
{
    u16 trainerId;
    u8 objEventGfx;
    u8 isFemale;
    const u8 *lostTexts[2];
    const u8 *wonTexts[2];
    u16 battledBit[2];
    u8 silverClear; // Gold is earned at twice this many consecutive clears.
};

// This file's functions.
static void GetChallengeStatus(void);
static void GetFrontierData(void);
static void SetFrontierData(void);
static void SetSelectedPartyOrder(void);
static void DoSoftReset_(void);
static void SaveSelectedParty(void);
static void ShowFacilityResultsWindow(void);
static void CheckPutFrontierTVShowOnAir(void);
static void Script_GetFrontierBrainStatus(void);
static void IsTrainerFrontierBrain(void);
static void GiveBattlePoints(void);
static void GetFacilitySymbolCount(void);
static void GiveFacilitySymbol(void);
static void CheckBattleTypeFlag(void);
static void CheckPartyIneligibility(void);
static void ValidateVisitingTrainer(void);
static void IncrementWinStreak(void);
static void RestoreHeldItems(void);
static void BufferFrontierTrainerName(void);
static void ResetSketchedMoves(void);
static void SetFacilityBrainObjectEvent(void);
static void ShowTowerResultsWindow(u8);
static void ShowDomeResultsWindow(u8);
static void ShowPikeResultsWindow(void);
static void ShowFactoryResultsWindow(u8);
static void ShowPyramidResultsWindow(void);
static void ShowLinkContestResultsWindow(void);
static void CopyFrontierBrainText(bool8 playerWonText);
static u16 *MakeCaughtBannesSpeciesList(u32 totalBannedSpecies);
static void PrintBannedSpeciesName(u8 windowId, u32 itemId, u8 y);
static void Task_BannedSpeciesWindowInput(u8 taskId);

// battledBit: Flags to change the conversation when the Frontier Brain is encountered for a battle
// First bit is has battled them before and not won yet, second bit is has battled them and won (obtained a Symbol)
const struct FrontierBrain gFrontierBrainInfo[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER] =
    {
        .trainerId = TRAINER_ANABEL,
        .objEventGfx = OBJ_EVENT_GFX_ANABEL,
        .isFemale = TRUE,
        .lostTexts = {
            COMPOUND_STRING("Okay, I understand…"), //Silver
            COMPOUND_STRING("Thank you…")           //Gold
        },
        .wonTexts = {
            COMPOUND_STRING("It's very disappointing…"), //Silver
            COMPOUND_STRING("I'm terribly sorry…")       //Gold
        },
        .battledBit = {1 << 0, 1 << 1},
        .silverClear = 2,
    },
    [FRONTIER_FACILITY_DOME] =
    {
        .trainerId = TRAINER_TUCKER,
        .objEventGfx = OBJ_EVENT_GFX_TUCKER,
        .isFemale = FALSE,
        .lostTexts = {
            COMPOUND_STRING(
                "Grr…\n"
                "What the…"),        //Silver
            COMPOUND_STRING(
                "Ahahaha!\n"
                "You're inspiring!") //Gold
        },
        .wonTexts = {
            COMPOUND_STRING(
                "Ahahaha! Aren't you embarrassed?\n"
                "Everyone's watching!"),                              //Silver
            COMPOUND_STRING("My Dome Ace title isn't just for show!") //Gold
        },
        .battledBit = {1 << 2, 1 << 3},
        .silverClear = 2,
    },
    [FRONTIER_FACILITY_PALACE] =
    {
        .trainerId = TRAINER_SPENSER,
        .objEventGfx = OBJ_EVENT_GFX_SPENSER,
        .isFemale = FALSE,
        .lostTexts = {
            COMPOUND_STRING(
                "Ah…\n"
                "Now this is something else…"), //Silver
            COMPOUND_STRING(
                "Gwah!\n"
                "Hahahaha!")                    //Gold
        },
        .wonTexts = {
            COMPOUND_STRING(
                "Your Pokémon are wimpy because\n"
                "you're wimpy as a Trainer!"),           //Silver
            COMPOUND_STRING(
                "Gwahahaha!\n"
                "My brethren, we have nothing to fear!") //Gold
        },
        .battledBit = {1 << 4, 1 << 5},
        .silverClear = 2,
    },
    [FRONTIER_FACILITY_ARENA] =
    {
        .trainerId = TRAINER_GRETA,
        .objEventGfx = OBJ_EVENT_GFX_GRETA,
        .isFemale = TRUE,
        .lostTexts = {
            COMPOUND_STRING(
                "No way!\n"
                "Good job!"),        //Silver
            COMPOUND_STRING(
                "Huh?\n"
                "Are you serious?!") //Gold
        },
        .wonTexts = {
            COMPOUND_STRING(
                "Oh, come on!\n"
                "You have to try harder than that!"), //Silver
            COMPOUND_STRING(
                "Heheh!\n"
                "What did you expect?")               //Gold
        },
        .battledBit = {1 << 6, 1 << 7},
        .silverClear = 3,
    },
    [FRONTIER_FACILITY_FACTORY] =
    {
        .trainerId = TRAINER_NOLAND,
        .objEventGfx = OBJ_EVENT_GFX_NOLAND,
        .isFemale = FALSE,
        .lostTexts = {
            COMPOUND_STRING(
                "Good job!\n"
                "You know what you're doing!"),    //Silver
            COMPOUND_STRING("What happened here?") //Gold
        },
        .wonTexts = {
            COMPOUND_STRING(
                "Way to work!\n"
                "That was a good lesson, eh?"), //Silver
            COMPOUND_STRING(
                "Hey, hey, hey!\n"
                "You're finished already?")     //Gold
        },
        .battledBit = {1 << 8, 1 << 9},
        .silverClear = 5,
    },
    [FRONTIER_FACILITY_PIKE] =
    {
        .trainerId = TRAINER_LUCY,
        .objEventGfx = OBJ_EVENT_GFX_LUCY,
        .isFemale = TRUE,
        .lostTexts = {
            COMPOUND_STRING("Urk…"), //Silver
            COMPOUND_STRING("Darn!") //Gold
        },
        .wonTexts = {
            COMPOUND_STRING("Humph…"), //Silver
            COMPOUND_STRING("Hah!")    //Gold
        },
        .battledBit = {1 << 10, 1 << 11},
        .silverClear = 7,
    },
    [FRONTIER_FACILITY_PYRAMID] =
    {
        .trainerId = TRAINER_BRANDON,
        .objEventGfx = OBJ_EVENT_GFX_BRANDON,
        .isFemale = FALSE,
        .lostTexts = {
            COMPOUND_STRING(
                "That's it! You've done great!\n"
                "You've worked hard for this!"), //Silver
            COMPOUND_STRING(
                "That's it! You've done it!\n"
                "You kept working for this!")    //Gold
        },
        .wonTexts = {
            COMPOUND_STRING(
                "Hey! What's wrong with you!\n"
                "Let's see some effort! Get up!"),       //Silver
            COMPOUND_STRING(
                "Hey! Don't you give up now!\n"
                "Get up! Don't lose faith in yourself!") //Gold
        },
        .battledBit = {1 << 12, 1 << 13},
        .silverClear = 3,
    },
};

#include "data/battle_frontier/frontierbrains.h"

// Keep both tiers tied to the same regulation and check the generated sizes.
#define BRAIN_PAIR(name, size) \
    STATIC_ASSERT(ARRAY_COUNT(sBrain_##name##_SILVER) == size, name##_SilverSize); \
    STATIC_ASSERT(ARRAY_COUNT(sBrain_##name##_GOLD) == size, name##_GoldSize); \
    static const struct TrainerMon *const sParty_##name[] = {sBrain_##name##_SILVER, sBrain_##name##_GOLD}

BRAIN_PAIR(ANABEL_STANDARD, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(ANABEL_DOUBLE, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(ANABEL_MULTI, MULTI_PARTY_SIZE);
BRAIN_PAIR(ANABEL_MULTI_RESTRICTED, MULTI_PARTY_SIZE);
BRAIN_PAIR(TUCKER_SINGLE, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(TUCKER_DOUBLE, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(LUCY, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(BRANDON, FRONTIER_DOUBLES_PARTY_SIZE);
BRAIN_PAIR(GRETA_SINGLE, PARTY_SIZE);
BRAIN_PAIR(GRETA_DOUBLE, PARTY_SIZE);
BRAIN_PAIR(GRETA_STANDARD, PARTY_SIZE);
BRAIN_PAIR(GRETA_NONLEGENDARY, PARTY_SIZE);
#undef BRAIN_PAIR

// Tower and Dome use their desk IDs. The Casino has its own four regulations.
const struct TrainerMon *GetFrontierBrainRoster(u32 facility, u32 mode, bool32 gold)
{
    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        switch (mode)
        {
        case FRONTIER_MODE_SINGLES: return sParty_ANABEL_STANDARD[gold];
        case FRONTIER_MODE_DOUBLES: return sParty_ANABEL_DOUBLE[gold];
        case FRONTIER_MODE_MULTIS: return sParty_ANABEL_MULTI[gold];
        case FRONTIER_MULTI_RESTRICTED: return sParty_ANABEL_MULTI_RESTRICTED[gold];
        }
        break;
    case FRONTIER_FACILITY_DOME:
        return mode == FRONTIER_MODE_DOUBLES ? sParty_TUCKER_DOUBLE[gold] : sParty_TUCKER_SINGLE[gold];
    case FRONTIER_FACILITY_PIKE:
        return sParty_LUCY[gold];
    case FRONTIER_FACILITY_PYRAMID:
        return sParty_BRANDON[gold];
    case FRONTIER_FACILITY_ARENA:
        switch (mode)
        {
        case CASINO_REG_RESTRICTED: return sParty_GRETA_SINGLE[gold];
        case CASINO_REG_DOUBLE_RESTRICTED: return sParty_GRETA_DOUBLE[gold];
        case CASINO_REG_NO_LEGENDARIES: return sParty_GRETA_STANDARD[gold];
        case CASINO_REG_NO_SUBLEGENDARIES: return sParty_GRETA_NONLEGENDARY[gold];
        }
        break;
    }
    return NULL; // Noland and Spenser build from the live pool.
}

const enum FrontierTeamPreference *GetFrontierBrainPreferences(u32 facility, u32 mode, bool32 gold)
{
    if (facility == FRONTIER_FACILITY_PALACE)
        return gold ? sBrain_SPENSER_GOLD : sBrain_SPENSER_SILVER;
    if (mode == FRONTIER_MODE_DOUBLES)
        return gold ? sBrain_NOLAND_STANDARD_GOLD : sBrain_NOLAND_STANDARD_SILVER;
    return gold ? sBrain_NOLAND_NONLEGENDARY_GOLD : sBrain_NOLAND_NONLEGENDARY_SILVER;
}

static const u8 sBattlePointAwards[NUM_FRONTIER_FACILITIES][FRONTIER_MODE_COUNT][30] =
{
    /* facility, mode, tier */
    [FRONTIER_FACILITY_TOWER] = /* Tier: 1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30 */
    {
        [FRONTIER_MODE_SINGLES]     = {  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
        [FRONTIER_MODE_DOUBLES]     = {  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
        [FRONTIER_MODE_MULTIS]      = {  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
        [FRONTIER_MODE_LINK_MULTIS] = {  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    },
    [FRONTIER_FACILITY_DOME] =
    {
        [FRONTIER_MODE_SINGLES]     = {  5,  5,  6,  6,  7,  7,  8,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
        [FRONTIER_MODE_DOUBLES]     = {  5,  5,  6,  6,  7,  7,  8,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    },
    [FRONTIER_FACILITY_FACTORY] =
    {
        [FRONTIER_MODE_SINGLES]     = {  3,  3,  4,  4,  5,  5,  6,  6,  7,  7,  8,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15, 15 },
        [FRONTIER_MODE_DOUBLES]     = {  4,  4,  5,  5,  6,  6,  7,  7,  8,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15 },
    },
    [FRONTIER_FACILITY_PIKE] =
    {
        [FRONTIER_MODE_SINGLES]     = {  1,  1,  2,  2,  2,  4,  4,  4,  8,  8,  8,  8, 10, 10, 10, 10, 12, 12, 12, 12, 12, 14, 14, 14, 14, 15, 15, 15, 15, 15 },
    },
    [FRONTIER_FACILITY_PYRAMID] =
    {
        [FRONTIER_MODE_SINGLES]     = {  5,  5,  6,  6,  7,  7,  8,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 },
    },
};

static void (*const sFrontierUtilFuncs[])(void) =
{
    [FRONTIER_UTIL_FUNC_GET_STATUS]            = GetChallengeStatus,
    [FRONTIER_UTIL_FUNC_GET_DATA]              = GetFrontierData,
    [FRONTIER_UTIL_FUNC_SET_DATA]              = SetFrontierData,
    [FRONTIER_UTIL_FUNC_SET_PARTY_ORDER]       = SetSelectedPartyOrder,
    [FRONTIER_UTIL_FUNC_SOFT_RESET]            = DoSoftReset_,
    [FRONTIER_UTIL_FUNC_SAVE_PARTY]            = SaveSelectedParty,
    [FRONTIER_UTIL_FUNC_RESULTS_WINDOW]        = ShowFacilityResultsWindow,
    [FRONTIER_UTIL_FUNC_CHECK_AIR_TV_SHOW]     = CheckPutFrontierTVShowOnAir,
    [FRONTIER_UTIL_FUNC_GET_BRAIN_STATUS]      = Script_GetFrontierBrainStatus,
    [FRONTIER_UTIL_FUNC_IS_BRAIN]              = IsTrainerFrontierBrain,
    [FRONTIER_UTIL_FUNC_GIVE_BATTLE_POINTS]    = GiveBattlePoints,
    [FRONTIER_UTIL_FUNC_GET_FACILITY_SYMBOLS]  = GetFacilitySymbolCount,
    [FRONTIER_UTIL_FUNC_GIVE_FACILITY_SYMBOL]  = GiveFacilitySymbol,
    [FRONTIER_UTIL_FUNC_CHECK_BATTLE_TYPE]     = CheckBattleTypeFlag,
    [FRONTIER_UTIL_FUNC_CHECK_INELIGIBLE]      = CheckPartyIneligibility,
    [FRONTIER_UTIL_FUNC_CHECK_VISIT_TRAINER]   = ValidateVisitingTrainer,
    [FRONTIER_UTIL_FUNC_INCREMENT_STREAK]      = IncrementWinStreak,
    [FRONTIER_UTIL_FUNC_RESTORE_HELD_ITEMS]    = RestoreHeldItems,
    [FRONTIER_UTIL_FUNC_BUFFER_TRAINER_NAME]   = BufferFrontierTrainerName,
    [FRONTIER_UTIL_FUNC_RESET_SKETCH_MOVES]    = ResetSketchedMoves,
    [FRONTIER_UTIL_FUNC_SET_BRAIN_OBJECT]      = SetFacilityBrainObjectEvent,
};

static const struct WindowTemplate sFrontierResultsWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 4,
    .width = 28,
    .height = 12,
    .paletteNum = 15,
    .baseBlock = 1
};

static const struct WindowTemplate sLinkContestResultsWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 2,
    .tilemapTop = 2,
    .width = 26,
    .height = 15,
    .paletteNum = 15,
    .baseBlock = 1
};

static const struct WindowTemplate sRankingHallRecordsWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 2,
    .tilemapTop = 1,
    .width = 26,
    .height = 17,
    .paletteNum = 15,
    .baseBlock = 1
};

static const u8 *const sRecordsWindowChallengeTexts[][2] =
{
    [RANKING_HALL_TOWER_SINGLES] = {gText_BattleTower2,  gText_FacilitySingle},
    [RANKING_HALL_TOWER_DOUBLES] = {gText_BattleTower2,  gText_FacilityDouble},
    [RANKING_HALL_TOWER_MULTIS]  = {gText_BattleTower2,  gText_FacilityMulti},
    [RANKING_HALL_DOME]          = {gText_BattleDome,    gText_Facility},
    [RANKING_HALL_PALACE]        = {gText_BattlePalace,  gText_Facility},
    [RANKING_HALL_ARENA]         = {gText_BattleArena,   gText_Facility},
    [RANKING_HALL_FACTORY]       = {gText_BattleFactory, gText_Facility},
    [RANKING_HALL_PIKE]          = {gText_BattlePike,    gText_Facility},
    [RANKING_HALL_PYRAMID]       = {gText_BattlePyramid, gText_Facility},
    [RANKING_HALL_TOWER_LINK]    = {gText_BattleTower2,  gText_FacilityLink},
};

static const u8 *const sLevelModeText[] =
{
    [FRONTIER_LVL_50]   = gText_RecordsLv50,
    [FRONTIER_LVL_OPEN] = gText_RecordsOpenLevel,
};

static const u8 *const sHallFacilityToRecordsText[] =
{
    [RANKING_HALL_TOWER_SINGLES] = gText_FrontierFacilityWinStreak,
    [RANKING_HALL_TOWER_DOUBLES] = gText_FrontierFacilityWinStreak,
    [RANKING_HALL_TOWER_MULTIS]  = gText_FrontierFacilityWinStreak,
    [RANKING_HALL_DOME]          = gText_FrontierFacilityClearStreak,
    [RANKING_HALL_PALACE]        = gText_FrontierFacilityClearStreak,
    [RANKING_HALL_ARENA]         = gText_FrontierFacilityClearStreak,
    [RANKING_HALL_FACTORY]       = gText_FrontierFacilityWinStreak,
    [RANKING_HALL_PIKE]          = gText_FrontierFacilityRoomsCleared,
    [RANKING_HALL_PYRAMID]       = gText_FrontierFacilityFloorsCleared,
    [RANKING_HALL_TOWER_LINK]    = gText_FrontierFacilityWinStreak,
};


#define BANNED_SPECIES_SHOWN 6

static const struct ListMenuTemplate sCaughtBannedSpeciesListTemplate =
{
    .items = NULL,
    .isDynamic = TRUE,
    .moveCursorFunc = ListMenuDefaultCursorMoveFunc,
    .itemPrintFunc = PrintBannedSpeciesName,
    .maxShowed = BANNED_SPECIES_SHOWN,
    .header_X = 0,
    .item_X = 8,
    .cursor_X = 0,
    .upText_Y = 1,
    .cursorPal = 2,
    .fillValue = 1,
    .cursorShadowPal = 3,
    .lettersSpacing = 1,
    .itemVerticalPadding = 0,
    .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
    .fontId = FONT_NORMAL,
    .cursorKind = 0
};

static const struct WindowTemplate sBannedSpeciesWindowTemplateMain =
{
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 1,
    .width = 12,
    .height = 2 * BANNED_SPECIES_SHOWN,
    .paletteNum = 15,
    .baseBlock = 1,
};

#define TAG_LIST_ARROWS 5425

static const struct ScrollArrowsTemplate sCaughtBannedSpeciesScrollArrowsTemplate =
{
    .firstArrowType = SCROLL_ARROW_UP,
    .firstX = 56,
    .firstY = 8,
    .secondArrowType = SCROLL_ARROW_DOWN,
    .secondX = 56,
    .secondY = 104,
    .fullyUpThreshold = 0,
    .fullyDownThreshold = 0,
    .tileTag = TAG_LIST_ARROWS,
    .palTag = TAG_LIST_ARROWS,
    .palNum = 0,
};

// code
void CallFrontierUtilFunc(void)
{
    sFrontierUtilFuncs[gSpecialVar_0x8004]();
}

// VAR_TEMP_CHALLENGE_STATUS is used to react to the status in OnFrame map scripts
static void GetChallengeStatus(void)
{
    VarSet(VAR_TEMP_CHALLENGE_STATUS, 0xFF);
    switch (gSaveBlock2Ptr->frontier.challengeStatus)
    {
    case 0:
        break;
    case CHALLENGE_STATUS_SAVING:
    case CHALLENGE_STATUS_LOST:
    case CHALLENGE_STATUS_WON:
        ResolveFrontierWager(VarGet(VAR_FRONTIER_FACILITY), VarGet(VAR_FRONTIER_BATTLE_MODE),
                             gSaveBlock2Ptr->frontier.challengeStatus == CHALLENGE_STATUS_WON);
        VarSet(VAR_TEMP_CHALLENGE_STATUS, gSaveBlock2Ptr->frontier.challengeStatus);
        break;
    case CHALLENGE_STATUS_PAUSED:
        VarSet(VAR_TEMP_CHALLENGE_STATUS, gSaveBlock2Ptr->frontier.challengeStatus);
        break;
    }
}

static void GetFrontierData(void)
{
    u8 facility = VarGet(VAR_FRONTIER_FACILITY);
    u8 hasSymbol = GetPlayerSymbolCountForFacility(facility);
    if (hasSymbol == 2)
        hasSymbol = 1;

    if (gSpecialVar_0x8005 == FRONTIER_DATA_DIFFICULTY || gSpecialVar_0x8005 >= FRONTIER_DATA_STAGE)
    {
        gSpecialVar_Result = 0;
        if (facility < NUM_FRONTIER_FACILITIES)
        {
            const struct FrontierProgress *progress = &gSaveBlock2Ptr->frontier.progress[facility];
            // Script variables have 16 bits. Saturate lifetime counters.
            switch (gSpecialVar_0x8005)
            {
            case FRONTIER_DATA_DIFFICULTY:   gSpecialVar_Result = progress->difficulty; break;
            case FRONTIER_DATA_STAGE:        gSpecialVar_Result = progress->stage; break;
            case FRONTIER_DATA_BEST_STAGE:   gSpecialVar_Result = progress->bestStage; break;
            case FRONTIER_DATA_BRAIN_WINS:   gSpecialVar_Result = progress->brainWins; break;
            case FRONTIER_DATA_BRAIN_LOSSES: gSpecialVar_Result = progress->brainLosses; break;
            case FRONTIER_DATA_CLEARS:       gSpecialVar_Result = progress->clears; break;
            case FRONTIER_DATA_REWARDS:      gSpecialVar_Result = progress->rewardFlags; break;
            case FRONTIER_DATA_MATCH_WINS:   gSpecialVar_Result = min(progress->matchesWon, UINT16_MAX); break;
            case FRONTIER_DATA_MATCH_LOSSES: gSpecialVar_Result = min(progress->matchesLost, UINT16_MAX); break;
            case FRONTIER_DATA_BP_EARNED:    gSpecialVar_Result = min(progress->bpEarned, UINT16_MAX); break;
            }
        }
        return;
    }
    switch (gSpecialVar_0x8005)
    {
    case FRONTIER_DATA_CHALLENGE_STATUS:
        gSpecialVar_Result = gSaveBlock2Ptr->frontier.challengeStatus;
        break;
    case FRONTIER_DATA_LVL_MODE:
        gSpecialVar_Result = gSaveBlock2Ptr->frontier.lvlMode;
        break;
    case FRONTIER_DATA_BATTLE_NUM:
        gSpecialVar_Result = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
        break;
    case FRONTIER_DATA_BATTLE_OUTCOME:
        gSpecialVar_Result = gBattleOutcome;
        gBattleOutcome = 0;
        break;
    case FRONTIER_DATA_HEARD_BRAIN_SPEECH:
        gSpecialVar_Result = gSaveBlock2Ptr->frontier.battledBrainFlags & gFrontierBrainInfo[facility].battledBit[hasSymbol];
        break;
    }
}

static void SetFrontierData(void)
{
    s32 i;
    u8 facility = VarGet(VAR_FRONTIER_FACILITY);
    u8 hasSymbol = GetPlayerSymbolCountForFacility(facility);
    if (hasSymbol == 2)
        hasSymbol = 1;

    switch (gSpecialVar_0x8005)
    {
    case FRONTIER_DATA_CHALLENGE_STATUS:
        gSaveBlock2Ptr->frontier.challengeStatus = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_LVL_MODE:
        gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
        break;
    case FRONTIER_DATA_BATTLE_NUM:
        gSaveBlock2Ptr->frontier.curChallengeBattleNum = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_DIFFICULTY:
        if (facility < NUM_FRONTIER_FACILITIES && gSpecialVar_0x8006 <= FRONTIER_DIFFICULTY_HELL)
            gSaveBlock2Ptr->frontier.progress[facility].difficulty = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_SELECTED_MON_ORDER:
        for (i = 0; i < FRONTIER_ROSTER_SIZE; i++)
            gSaveBlock2Ptr->frontier.selectedPartyMons[i] = gSelectedOrderFromParty[i];
        break;
    case FRONTIER_DATA_HEARD_BRAIN_SPEECH:
        gSaveBlock2Ptr->frontier.battledBrainFlags |= gFrontierBrainInfo[facility].battledBit[hasSymbol];
        break;
    }
}

bool32 FrontierIsRestricted(u16 species)
{
    if (!species || species >= NUM_SPECIES)
        return FALSE;
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    const struct SpeciesInfo *base = &gSpeciesInfo[GET_BASE_SPECIES_ID(species)];
    return info->isRestrictedLegendary || info->isMythical || base->isRestrictedLegendary || base->isMythical;
}

bool32 FrontierIsSublegendary(u16 species)
{
    if (!species || species >= NUM_SPECIES || FrontierIsRestricted(species))
        return FALSE;
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    const struct SpeciesInfo *base = &gSpeciesInfo[GET_BASE_SPECIES_ID(species)];
    return info->isSubLegendary || info->isUltraBeast || info->isParadox
        || base->isSubLegendary || base->isUltraBeast || base->isParadox;
}

u32 FrontierRestrictedLimit(u32 facility, u32 mode)
{
    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        if (mode == FRONTIER_MULTI_RESTRICTED)
            return 1;
        return mode == FRONTIER_MODE_DOUBLES ? 2 : 0;
    case FRONTIER_FACILITY_DOME:
        return mode == FRONTIER_MODE_DOUBLES ? 2 : 1;
    case FRONTIER_FACILITY_PALACE:
        return mode == FRONTIER_MODE_DOUBLES ? PARTY_SIZE : 0;
    case FRONTIER_FACILITY_ARENA:
        return mode == CASINO_REG_DOUBLE_RESTRICTED ? 2 : mode == CASINO_REG_RESTRICTED ? 1 : 0;
    case FRONTIER_FACILITY_PIKE:
    case FRONTIER_FACILITY_PYRAMID:
        return 1;
    default:
        return 0;
    }
}

bool32 FrontierSpeciesAllowed(u32 facility, u32 mode, u16 species)
{
    if (!species || species >= NUM_SPECIES)
        return FALSE;
    if (FrontierIsRestricted(species))
        return FrontierRestrictedLimit(facility, mode) > 0;
    if (FrontierIsSublegendary(species))
        return !(facility == FRONTIER_FACILITY_ARENA && mode == CASINO_REG_NO_SUBLEGENDARIES)
            && !(facility == FRONTIER_FACILITY_FACTORY && mode == FRONTIER_MODE_SINGLES);
    return !gSpeciesInfo[species].isFrontierBanned;
}

bool32 FrontierRosterAllowed(u32 facility, u32 mode, const u8 *order, u32 count)
{
    u32 restricted = 0;
    if (count > PARTY_SIZE)
        return FALSE;
    for (u32 i = 0; i < count; i++)
    {
        if (order[i] < 1 || order[i] > PARTY_SIZE)
            return FALSE;
        u16 species = GetMonData(&gPlayerParty[order[i] - 1], MON_DATA_SPECIES_OR_EGG);
        if (!FrontierSpeciesAllowed(facility, mode, species))
            return FALSE;
        u16 item = gPlayerParty[order[i] - 1].box.heldItem;
        for (u32 j = 0; j < i; j++)
        {
            const struct BoxPokemon *other = &gPlayerParty[order[j] - 1].box;
            if (species == other->species || (facility != FRONTIER_FACILITY_PYRAMID
                && item != ITEM_NONE && item == other->heldItem))
                return FALSE;
        }
        restricted += FrontierIsRestricted(species);
    }
    return restricted <= FrontierRestrictedLimit(facility, mode);
}

// Change the challenge copy only. Preserve fainting and relative HP across
// Pike and Pyramid rests, including when the original level was below 50.
static void SetFrontierExperience(struct Pokemon *mon, u32 exp)
{
    u32 hp = mon->hp;
    u32 maxHP = mon->maxHP;
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
    if (maxHP)
        mon->hp = (hp * mon->maxHP + maxHP - 1) / maxHP;
}

void FrontierNormalizeMon(struct Pokemon *mon)
{
    if (mon->box.species != SPECIES_NONE && !mon->box.isEgg)
        SetFrontierExperience(mon, gExperienceTables[gSpeciesInfo[mon->box.species].growthRate][FRONTIER_MAX_LEVEL_50]);
}

void FrontierNormalizeParty(void)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
        FrontierNormalizeMon(&gPlayerParty[i]);
}

void FrontierSaveOriginalLevel(u32 slot, const struct Pokemon *mon)
{
    struct Pokemon saved = *mon;
    SetFrontierExperience(&saved, GetSavedPlayerPartyMon(slot)->box.experience);
    SavePlayerPartyMon(slot, &saved);
}

static void SetSelectedPartyOrder(void)
{
    s32 i;

    ClearSelectedPartyOrder();
    for (i = 0; i < min(gSpecialVar_0x8005, PARTY_SIZE); i++)
        gSelectedOrderFromParty[i] = gSaveBlock2Ptr->frontier.selectedPartyMons[i];
    ReducePlayerPartyToSelectedMons();
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    FrontierNormalizeParty();
}

static void DoSoftReset_(void)
{
    DoSoftReset();
}

static void SaveSelectedParty(void)
{
    u8 i;

    for (i = 0; i < FRONTIER_ROSTER_SIZE; i++)
    {
        u16 monId = gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1;
        if (monId < PARTY_SIZE)
            FrontierSaveOriginalLevel(monId, &gPlayerParty[i]);
    }
}

static void ShowFacilityResultsWindow(void)
{
    if (gSpecialVar_0x8006 >= FRONTIER_MODE_COUNT)
        gSpecialVar_0x8006 = 0;
    switch (gSpecialVar_0x8005)
    {
    case FRONTIER_FACILITY_TOWER:
        ShowTowerResultsWindow(gSpecialVar_0x8006);
        break;
    case FRONTIER_FACILITY_DOME:
        ShowDomeResultsWindow(gSpecialVar_0x8006);
        break;
    case FRONTIER_FACILITY_PIKE:
        ShowPikeResultsWindow();
        break;
    case FRONTIER_FACILITY_FACTORY:
        ShowFactoryResultsWindow(gSpecialVar_0x8006);
        break;
    case FRONTIER_FACILITY_PYRAMID:
        ShowPyramidResultsWindow();
        break;
    case FACILITY_LINK_CONTEST:
        ShowLinkContestResultsWindow();
        break;
    }
}

static bool8 IsWinStreakActive(u32 challenge)
{
    if (gSaveBlock2Ptr->frontier.winStreakActiveFlags & challenge)
        return TRUE;
    else
        return FALSE;
}

static void PrintAligned(const u8 *str, s32 y)
{
    s32 x = GetStringCenterAlignXOffset(FONT_NORMAL, str, DISPLAY_WIDTH - 16);
    y = (y * 8) + 1;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x, y, TEXT_SKIP_DRAW, NULL);
}

static void PrintHyphens(s32 y)
{
    s32 i;
    u8 text[37];

    for (i = 0; i < (int)ARRAY_COUNT(text) - 1; i++)
        text[i] = CHAR_HYPHEN;
    text[i] = EOS;

    y = (y * 8) + 1;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, text, 4, y, TEXT_SKIP_DRAW, NULL);
}

// Battle Tower records.
static void TowerPrintStreak(const u8 *str, u16 num, u8 x1, u8 x2, u8 y)
{
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x1, y, TEXT_SKIP_DRAW, NULL);
    if (num > MAX_STREAK)
        num = MAX_STREAK;
    ConvertIntToDecimalStringN(gStringVar1, num, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gText_WinStreak);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x2, y, TEXT_SKIP_DRAW, NULL);
}

static void TowerPrintRecordStreak(u8 battleMode, u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    u16 num = gSaveBlock2Ptr->frontier.towerRecordWinStreaks[battleMode][lvlMode];
    TowerPrintStreak(gText_Record, num, x1, x2, y);
}

static u16 TowerGetWinStreak(u8 battleMode, u8 lvlMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode];
    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}

static void TowerPrintPrevOrCurrentStreak(u8 battleMode, u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    bool8 isCurrent;
    u16 winStreak = TowerGetWinStreak(battleMode, lvlMode);
    switch (battleMode)
    {
    default:
    case FRONTIER_MODE_SINGLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_TOWER_SINGLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_TOWER_SINGLES_50);
        break;
    case FRONTIER_MODE_DOUBLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_TOWER_DOUBLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_TOWER_DOUBLES_50);
        break;
    case FRONTIER_MODE_MULTIS:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_TOWER_MULTIS_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_TOWER_MULTIS_50);
        break;
    case FRONTIER_MODE_LINK_MULTIS:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_TOWER_LINK_MULTIS_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_TOWER_LINK_MULTIS_50);
        break;
    }

    if (isCurrent == TRUE)
        TowerPrintStreak(gText_Current, winStreak, x1, x2, y);
    else
        TowerPrintStreak(gText_Prev, winStreak, x1, x2, y);
}

static void ShowTowerResultsWindow(u8 battleMode)
{
    gRecordsWindowId = AddWindow(&sFrontierResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    if (battleMode == FRONTIER_MODE_SINGLES)
        StringExpandPlaceholders(gStringVar4, gText_SingleBattleRoomResults);
    else if (battleMode == FRONTIER_MODE_DOUBLES)
        StringExpandPlaceholders(gStringVar4, gText_DoubleBattleRoomResults);
    else if (battleMode == FRONTIER_MODE_MULTIS)
        StringExpandPlaceholders(gStringVar4, gText_MultiBattleRoomResults);
    else
        StringExpandPlaceholders(gStringVar4, gText_LinkMultiBattleRoomResults);

    PrintAligned(gStringVar4, 2);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Lv502, 16, 49, TEXT_SKIP_DRAW, NULL);
    PrintHyphens(10);
    TowerPrintPrevOrCurrentStreak(battleMode, FRONTIER_LVL_50, 72, 132, 49);
    TowerPrintRecordStreak(battleMode, FRONTIER_LVL_50, 72, 132, 65);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

// Battle Dome records.
static u16 DomeGetWinStreak(u8 battleMode, u8 lvlMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode];
    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}

static void PrintTwoStrings(const u8 *str1, const u8 *str2, u16 num, u8 x1, u8 x2, u8 y)
{
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str1, x1, y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, num, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, str2);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x2, y, TEXT_SKIP_DRAW, NULL);
}

static void DomePrintPrevOrCurrentStreak(u8 battleMode, u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    bool8 isCurrent;
    u16 winStreak = DomeGetWinStreak(battleMode, lvlMode);
    switch (battleMode)
    {
    default:
    case FRONTIER_MODE_SINGLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_DOME_SINGLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_DOME_SINGLES_50);
        break;
    case FRONTIER_MODE_DOUBLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_DOME_DOUBLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_DOME_DOUBLES_50);
        break;
    }

    if (isCurrent == TRUE)
        PrintTwoStrings(gText_Current, gText_ClearStreak, winStreak, x1, x2, y);
    else
        PrintTwoStrings(gText_Prev, gText_ClearStreak, winStreak, x1, x2, y);
}

static void ShowDomeResultsWindow(u8 battleMode)
{
    gRecordsWindowId = AddWindow(&sFrontierResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    if (battleMode == FRONTIER_MODE_SINGLES)
        StringExpandPlaceholders(gStringVar4, gText_SingleBattleTourneyResults);
    else
        StringExpandPlaceholders(gStringVar4, gText_DoubleBattleTourneyResults);

    PrintAligned(gStringVar4, 0);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Lv502, 8, 33, TEXT_SKIP_DRAW, NULL);
    PrintHyphens(10);
    DomePrintPrevOrCurrentStreak(battleMode, FRONTIER_LVL_50, 64, 121, 33);
    PrintTwoStrings(gText_Record, gText_ClearStreak, gSaveBlock2Ptr->frontier.domeRecordWinStreaks[battleMode][FRONTIER_LVL_50], 64, 121, 49);
    PrintTwoStrings(gText_Total, gText_Championships, gSaveBlock2Ptr->frontier.domeTotalChampionships[battleMode][FRONTIER_LVL_50], 64, 112, 65);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

// Battle Palace records.
// Battle Pike records.
static u16 PikeGetWinStreak(u8 lvlMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode];
    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}

static void PikePrintCleared(const u8 *str1, const u8 *str2, u16 num, u8 x1, u8 x2, u8 y)
{
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str1, x1, y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, num, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, str2);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x2, y, TEXT_SKIP_DRAW, NULL);
}

static void PikePrintPrevOrCurrentStreak(u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    bool8 isCurrent;
    u16 winStreak = PikeGetWinStreak(lvlMode);

    if (lvlMode != FRONTIER_LVL_50)
        isCurrent = IsWinStreakActive(STREAK_PIKE_OPEN);
    else
        isCurrent = IsWinStreakActive(STREAK_PIKE_50);

    if (isCurrent == TRUE)
        PrintTwoStrings(gText_Current, gText_RoomsCleared, winStreak, x1, x2, y);
    else
        PrintTwoStrings(gText_Prev, gText_RoomsCleared, winStreak, x1, x2, y);
}

static void ShowPikeResultsWindow(void)
{
    gRecordsWindowId = AddWindow(&sFrontierResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    StringExpandPlaceholders(gStringVar4, gText_BattleChoiceResults);
    PrintAligned(gStringVar4, 0);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Lv502, 8, 33, TEXT_SKIP_DRAW, NULL);
    PrintHyphens(10);
    PikePrintPrevOrCurrentStreak(FRONTIER_LVL_50, 64, 114, 33);
    PikePrintCleared(gText_Record, gText_RoomsCleared, gSaveBlock2Ptr->frontier.pikeRecordStreaks[FRONTIER_LVL_50], 64, 114, 49);
    PikePrintCleared(gText_Total, gText_TimesCleared, gSaveBlock2Ptr->frontier.pikeTotalStreaks[FRONTIER_LVL_50], 64, 114, 65);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

// Battle Arena records.
// Battle Factory records.
static void FactoryPrintStreak(const u8 *str, u16 num1, u16 num2, u8 x1, u8 x2, u8 x3, u8 y)
{
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x1, y, TEXT_SKIP_DRAW, NULL);
    if (num1 > MAX_STREAK)
        num1 = MAX_STREAK;
    ConvertIntToDecimalStringN(gStringVar1, num1, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gText_WinStreak);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x2, y, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, num2, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gText_TimesVar1);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x3, y, TEXT_SKIP_DRAW, NULL);
}

static void FactoryPrintRecordStreak(u8 battleMode, u8 lvlMode, u8 x1, u8 x2, u8 x3, u8 y)
{
    u16 num1 = gSaveBlock2Ptr->frontier.factoryRecordWinStreaks[battleMode][lvlMode];
    u16 num2 = gSaveBlock2Ptr->frontier.factoryRecordRentsCount[battleMode][lvlMode];
    FactoryPrintStreak(gText_Record, num1, num2, x1, x2, x3, y);
}

static u16 FactoryGetWinStreak(u8 battleMode, u8 lvlMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode];
    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}

static u16 FactoryGetRentsCount(u8 battleMode, u8 lvlMode)
{
    u16 rents = gSaveBlock2Ptr->frontier.factoryRentsCount[battleMode][lvlMode];
    if (rents > MAX_STREAK)
        return MAX_STREAK;
    else
        return rents;
}

static void FactoryPrintPrevOrCurrentStreak(u8 battleMode, u8 lvlMode, u8 x1, u8 x2, u8 x3, u8 y)
{
    bool8 isCurrent;
    u16 winStreak = FactoryGetWinStreak(battleMode, lvlMode);
    u16 rents = FactoryGetRentsCount(battleMode, lvlMode);
    switch (battleMode)
    {
    default:
    case FRONTIER_MODE_SINGLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_FACTORY_SINGLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_FACTORY_SINGLES_50);
        break;
    case FRONTIER_MODE_DOUBLES:
        if (lvlMode != FRONTIER_LVL_50)
            isCurrent = IsWinStreakActive(STREAK_FACTORY_DOUBLES_OPEN);
        else
            isCurrent = IsWinStreakActive(STREAK_FACTORY_DOUBLES_50);
        break;
    }

    if (isCurrent == TRUE)
        FactoryPrintStreak(gText_Current, winStreak, rents, x1, x2, x3, y);
    else
        FactoryPrintStreak(gText_Prev, winStreak, rents, x1, x2, x3, y);
}

static void ShowFactoryResultsWindow(u8 battleMode)
{
    gRecordsWindowId = AddWindow(&sFrontierResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    if (battleMode == FRONTIER_MODE_SINGLES)
        StringExpandPlaceholders(gStringVar4, gText_BattleSwapSingleResults);
    else
        StringExpandPlaceholders(gStringVar4, gText_BattleSwapDoubleResults);

    PrintAligned(gStringVar4, 0);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Lv502, 8, 33, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_RentalSwap, 152, 33, TEXT_SKIP_DRAW, NULL);
    PrintHyphens(10);
    FactoryPrintPrevOrCurrentStreak(battleMode, FRONTIER_LVL_50, 8, 64, 158, 49);
    FactoryPrintRecordStreak(battleMode, FRONTIER_LVL_50, 8, 64, 158, 65);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

// Battle Pyramid records.
static void PyramidPrintStreak(const u8 *str, u16 num, u8 x1, u8 x2, u8 y)
{
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x1, y, TEXT_SKIP_DRAW, NULL);
    if (num > MAX_STREAK)
        num = MAX_STREAK;
    ConvertIntToDecimalStringN(gStringVar1, num, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gText_FloorsCleared);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x2, y, TEXT_SKIP_DRAW, NULL);
}

static void PyramidPrintRecordStreak(u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    u16 num = gSaveBlock2Ptr->frontier.pyramidRecordStreaks[lvlMode];
    PyramidPrintStreak(gText_Record, num, x1, x2, y);
}

static u16 PyramidGetWinStreak(u8 lvlMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode];
    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}

static void PyramidPrintPrevOrCurrentStreak(u8 lvlMode, u8 x1, u8 x2, u8 y)
{
    bool8 isCurrent;
    u16 winStreak = PyramidGetWinStreak(lvlMode);

    if (lvlMode != FRONTIER_LVL_50)
        isCurrent = IsWinStreakActive(STREAK_PYRAMID_OPEN);
    else
        isCurrent = IsWinStreakActive(STREAK_PYRAMID_50);

    if (isCurrent == TRUE)
        PyramidPrintStreak(gText_Current, winStreak, x1, x2, y);
    else
        PyramidPrintStreak(gText_Prev, winStreak, x1, x2, y);
}

static void ShowPyramidResultsWindow(void)
{
    gRecordsWindowId = AddWindow(&sFrontierResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    StringExpandPlaceholders(gStringVar4, gText_BattleQuestResults);
    PrintAligned(gStringVar4, 2);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Lv502, 8, 49, TEXT_SKIP_DRAW, NULL);
    PrintHyphens(10);
    PyramidPrintPrevOrCurrentStreak(FRONTIER_LVL_50, 64, 111, 49);
    PyramidPrintRecordStreak(FRONTIER_LVL_50, 64, 111, 65);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

// Link contest records. Why is it in this file?
static void ShowLinkContestResultsWindow(void)
{
    const u8 *str;
    s32 i, j;
    s32 x;

    gRecordsWindowId = AddWindow(&sLinkContestResultsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));

    StringExpandPlaceholders(gStringVar4, gText_LinkContestResults);
    x = GetStringCenterAlignXOffset(FONT_NORMAL, gStringVar4, 208);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, x, 1, TEXT_SKIP_DRAW, NULL);

    str = gText_1st;
    x = GetStringRightAlignXOffset(FONT_NORMAL, str, 38) + 50;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x, 25, TEXT_SKIP_DRAW, NULL);

    str = gText_2nd;
    x = GetStringRightAlignXOffset(FONT_NORMAL, str, 38) + 88;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x, 25, TEXT_SKIP_DRAW, NULL);

    str = gText_3rd;
    x = GetStringRightAlignXOffset(FONT_NORMAL, str, 38) + 126;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x, 25, TEXT_SKIP_DRAW, NULL);

    str = gText_4th;
    x = GetStringRightAlignXOffset(FONT_NORMAL, str, 38) + 164;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, str, x, 25, TEXT_SKIP_DRAW, NULL);

    x = 6;
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Cool, x, 41, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Beauty, x, 57, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Cute, x, 73, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Smart, x, 89, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Tough, x, 105, TEXT_SKIP_DRAW, NULL);

    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        for (j = 0; j < CONTESTANT_COUNT; j++)
        {
            ConvertIntToDecimalStringN(gStringVar4, gSaveBlock2Ptr->contestLinkResults[i][j], STR_CONV_MODE_RIGHT_ALIGN, 4);
            AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, (j * 38) + 64, (i * 16) + 41, TEXT_SKIP_DRAW, NULL);
        }
    }

    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

static void CheckPutFrontierTVShowOnAir(void)
{
    u8 name[32];
    s32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);
    s32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        if (gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] > gSaveBlock2Ptr->frontier.towerRecordWinStreaks[battleMode][lvlMode])
        {
            gSaveBlock2Ptr->frontier.towerRecordWinStreaks[battleMode][lvlMode] = gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode];
            if (battleMode == FRONTIER_MODE_LINK_MULTIS)
            {
                u16 partner = gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID];
                GetFrontierTrainerName(name, partner);
                StringCopyN(gSaveBlock2Ptr->frontier.opponentNames[lvlMode], name, PLAYER_NAME_LENGTH);
                gSaveBlock2Ptr->frontier.opponentNames[lvlMode][PLAYER_NAME_LENGTH] = EOS;
                SetTrainerId(partner, gSaveBlock2Ptr->frontier.opponentTrainerIds[lvlMode]);
            }
            if (gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] > 1
                && ShouldAirFrontierTVShow())
            {
                switch (battleMode)
                {
                case FRONTIER_MODE_SINGLES:
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_TOWER_SINGLES);
                    break;
                case FRONTIER_MODE_DOUBLES:
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_TOWER_DOUBLES);
                    break;
                case FRONTIER_MODE_MULTIS:
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_TOWER_MULTIS);
                    break;
                case FRONTIER_MODE_LINK_MULTIS:
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_TOWER_LINK_MULTIS);
                    break;
                }
            }
        }
        break;
    case FRONTIER_FACILITY_DOME:
        if (gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode] > gSaveBlock2Ptr->frontier.domeRecordWinStreaks[battleMode][lvlMode])
        {
            gSaveBlock2Ptr->frontier.domeRecordWinStreaks[battleMode][lvlMode] = gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode];
            if (gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode] > 1
                && ShouldAirFrontierTVShow())
            {
                if (battleMode == FRONTIER_MODE_SINGLES)
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_DOME_SINGLES);
                else
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_DOME_DOUBLES);
            }
        }
        break;
    case FRONTIER_FACILITY_FACTORY:
        if (gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode] > gSaveBlock2Ptr->frontier.factoryRecordWinStreaks[battleMode][lvlMode])
        {
            gSaveBlock2Ptr->frontier.factoryRecordWinStreaks[battleMode][lvlMode] = gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode];
            gSaveBlock2Ptr->frontier.factoryRecordRentsCount[battleMode][lvlMode] = gSaveBlock2Ptr->frontier.factoryRentsCount[battleMode][lvlMode];
            if (gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode] > 1
                && ShouldAirFrontierTVShow())
            {
                if (battleMode == FRONTIER_MODE_SINGLES)
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_FACTORY_SINGLES);
                else
                    TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode], FRONTIER_SHOW_FACTORY_DOUBLES);
            }
        }
        break;
    case FRONTIER_FACILITY_PIKE:
        if (gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode] > gSaveBlock2Ptr->frontier.pikeRecordStreaks[lvlMode])
        {
            gSaveBlock2Ptr->frontier.pikeRecordStreaks[lvlMode] = gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode];
            if (gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode] > 1
                && ShouldAirFrontierTVShow())
            {
                TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode], FRONTIER_SHOW_PIKE);
            }
        }
        break;
    case FRONTIER_FACILITY_PYRAMID:
        if (gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode] > gSaveBlock2Ptr->frontier.pyramidRecordStreaks[lvlMode])
        {
            gSaveBlock2Ptr->frontier.pyramidRecordStreaks[lvlMode] = gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode];
            if (gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode] > 1
                && ShouldAirFrontierTVShow())
            {
                TryPutFrontierTVShowOnAir(gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode], FRONTIER_SHOW_PYRAMID);
            }
        }
        break;
    }
}

static void Script_GetFrontierBrainStatus(void)
{
    gSpecialVar_Result = GetFrontierBrainStatus();
}

// Predict the next appearance from the same milestones used by the battles.
// The initial Silver and Gold encounters are shared across a facility's desks.
u32 GetNextFrontierBrainClear(u32 facility, u32 completed)
{
    if (facility >= NUM_FRONTIER_FACILITIES)
        return 0;
    u32 silver = gFrontierBrainInfo[facility].silverClear;
    u32 symbols = GetPlayerSymbolCountForFacility(facility);
    if (symbols < 2)
        return max(completed + 1, silver * (symbols + 1));
    return (completed / silver + 1) * silver;
}

// The clear being attempted includes the Brain. Only evaluate this at a final.
// A carried-over streak may already have passed a newly shortened milestone.
u8 GetFrontierBrainStatusForClear(u32 facility, u32 clear)
{
    if (facility >= NUM_FRONTIER_FACILITIES || clear == 0)
        return FRONTIER_BRAIN_NOT_READY;
    u32 silver = gFrontierBrainInfo[facility].silverClear;
    u32 symbols = GetPlayerSymbolCountForFacility(facility);
    if (symbols == 0)
        return clear >= silver ? FRONTIER_BRAIN_SILVER : FRONTIER_BRAIN_NOT_READY;
    if (symbols == 1)
        return clear >= 2 * silver ? FRONTIER_BRAIN_GOLD : FRONTIER_BRAIN_NOT_READY;
    if (clear == silver)
        return FRONTIER_BRAIN_STREAK;
    if (clear % silver == 0)
        return FRONTIER_BRAIN_STREAK_LONG;
    return FRONTIER_BRAIN_NOT_READY;
}

u8 GetFrontierBrainStatus(void)
{
    u32 facility = VarGet(VAR_FRONTIER_FACILITY);
    u32 streak = GetCurrentFacilityWinStreak();
    u32 stage = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        if (stage + 1 == TOWER_MATCHES_PER_CHALLENGE)
            return GetFrontierBrainStatusForClear(facility, streak / TOWER_MATCHES_PER_CHALLENGE + 1);
        break;
    case FRONTIER_FACILITY_FACTORY:
        if (stage + 1 == FACTORY_MATCHES_PER_CHALLENGE)
            return GetFrontierBrainStatusForClear(facility, streak / FACTORY_MATCHES_PER_CHALLENGE + 1);
        break;
    case FRONTIER_FACILITY_PIKE:
        if (stage == NUM_PIKE_ROOMS)
            return GetFrontierBrainStatusForClear(facility, streak / NUM_PIKE_ROOMS + 1);
        break;
    case FRONTIER_FACILITY_PYRAMID:
        // The final floor is counted before the summit encounter.
        if (stage == PYRAMID_FLOORS_PER_CHALLENGE)
            return GetFrontierBrainStatusForClear(facility, streak / PYRAMID_FLOORS_PER_CHALLENGE);
        break;
    case FRONTIER_FACILITY_DOME:
    case FRONTIER_FACILITY_PALACE:
    case FRONTIER_FACILITY_ARENA:
        // Seed the bracket or opponent list before the first match.
        return GetFrontierBrainStatusForClear(facility, streak + 1);
    }
    return FRONTIER_BRAIN_NOT_READY;
}

void CopyFrontierTrainerText(u8 whichText, u16 trainerId)
{
    const struct FrontierDialogue *lines = GetFrontierDialogue(trainerId);
    if (lines != NULL)
    {
        // These fields describe the speaker's result, not the player's.
        StringCopy(gStringVar4, whichText == FRONTIER_BEFORE_TEXT ? lines->greeting
                              : whichText == FRONTIER_PLAYER_WON_TEXT ? lines->defeat : lines->victory);
        return;
    }

    // Only record-mixed trainers, apprentices and the host use other text.
    // A missing profile line must never be interpreted as a record index.
    if (IsFrontierTrainerId(trainerId))
    {
        StringCopy(gStringVar4, COMPOUND_STRING("Good luck!"));
        return;
    }

    switch (whichText)
    {
    case FRONTIER_BEFORE_TEXT:
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        if (trainerId == TRAINER_EREADER)
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.greeting);
        else if (trainerId == TRAINER_FRONTIER_BRAIN)
    #else
        if (trainerId == TRAINER_FRONTIER_BRAIN)
    #endif //FREE_BATTLE_TOWER_E_READER
            CopyFrontierBrainText(FALSE);
        else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].greeting);
        else
            BufferApprenticeChallengeText(trainerId - TRAINER_RECORD_MIXING_APPRENTICE);
        break;
    case FRONTIER_PLAYER_LOST_TEXT:
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        if (trainerId == TRAINER_EREADER)
        {
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerLost);
        }
        else if (trainerId == TRAINER_FRONTIER_BRAIN)
    #else
        if (trainerId == TRAINER_FRONTIER_BRAIN)
    #endif //FREE_BATTLE_TOWER_E_READER
        {
            CopyFrontierBrainText(FALSE);
        }
        else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
        {
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].speechWon);
        }
        else
        {
            FrontierSpeechToString(gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].speechWon);
        }
        break;
    case FRONTIER_PLAYER_WON_TEXT:
        if (trainerId == TRAINER_EREADER)
        {
        #if FREE_BATTLE_TOWER_E_READER == FALSE
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerWon);
        #endif //FREE_BATTLE_TOWER_E_READER
        }
        else if (trainerId == TRAINER_FRONTIER_BRAIN)
        {
            CopyFrontierBrainText(TRUE);
        }
        else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
        {
            FrontierSpeechToString(gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].speechLost);
        }
        else
        {
            trainerId = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id;
            FrontierSpeechToString(gApprentices[trainerId].speechLost);
        }
        break;
    }
}

void ResetWinStreaks(void)
{
    s32 battleMode, lvlMode;

    gSaveBlock2Ptr->frontier.winStreakActiveFlags = 0;
    for (battleMode = 0; battleMode < FRONTIER_MODE_COUNT; battleMode++)
    {
        for (lvlMode = 0; lvlMode < FRONTIER_LVL_MODE_COUNT; lvlMode++)
        {
            gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] = 0;
            if (battleMode < FRONTIER_MODE_MULTIS)
            {
                gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode] = 0;
                gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode] = 0;
            }
            if (battleMode == FRONTIER_MODE_SINGLES)
            {
                gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode] = 0;
                gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode] = 0;
            }
        }
    }
    if (gSaveBlock2Ptr->frontier.challengeStatus != 0)
        gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_SAVING;
}

// Point values in frontiermons.party run from 1 to 48. Use the same
// progression from the opening challenge to Gold in each facility's units.
u32 FrontierPointTarget(u32 facility, u32 streak)
{
    u32 units = 1;
    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:   units = TOWER_MATCHES_PER_CHALLENGE; break;
    case FRONTIER_FACILITY_FACTORY: units = FACTORY_MATCHES_PER_CHALLENGE; break;
    case FRONTIER_FACILITY_PIKE:    units = NUM_PIKE_ROOMS; break;
    case FRONTIER_FACILITY_PYRAMID: units = PYRAMID_FLOORS_PER_CHALLENGE; break;
    case FRONTIER_FACILITY_DOME:
    case FRONTIER_FACILITY_ARENA:
        break;
    default:
        return 0; // The Palace drafts directly from a shared board.
    }

    u32 gold = units * 2 * gFrontierBrainInfo[facility].silverClear;
    return 14 + 22 * min(streak, gold - 1) / (gold - 1);
}

u32 GetCurrentFacilityWinStreak(void)
{
    s32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    s32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);

    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        return gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode];
    case FRONTIER_FACILITY_DOME:
        return gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode];
    case FRONTIER_FACILITY_PALACE:
    case FRONTIER_FACILITY_ARENA:
        return GetPreparedFrontierClearStreak(facility);
    case FRONTIER_FACILITY_FACTORY:
        return gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode];
    case FRONTIER_FACILITY_PIKE:
        return gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode];
    case FRONTIER_FACILITY_PYRAMID:
        return gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode];
    default:
        return 0;
    }
}

void ResetFrontierTrainerIds(void)
{
    s32 i;

    for (i = 0; i < (int)ARRAY_COUNT(gSaveBlock2Ptr->frontier.trainerIds); i++)
        gSaveBlock2Ptr->frontier.trainerIds[i] = 0xFFFF;
}

static void IsTrainerFrontierBrain(void)
{
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN)
        gSpecialVar_Result = TRUE;
    else
        gSpecialVar_Result = FALSE;
}

u8 GetPlayerSymbolCountForFacility(u8 facility)
{
    return FlagGet(FLAG_SYS_TOWER_SILVER + facility * 2)
         + FlagGet(FLAG_SYS_TOWER_GOLD + facility * 2);
}

static void GiveBattlePoints(void)
{
    s32 challengeNum = 0;
    s32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);
    s32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    s32 points;

    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        challengeNum = gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] / TOWER_MATCHES_PER_CHALLENGE;
        break;
    case FRONTIER_FACILITY_DOME:
        challengeNum = gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode];
        break;
    case FRONTIER_FACILITY_PALACE:
    case FRONTIER_FACILITY_ARENA:
        return; // Prepared facilities pay their own clear rewards.
    case FRONTIER_FACILITY_FACTORY:
        challengeNum = gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode] / FACTORY_MATCHES_PER_CHALLENGE;
        break;
    case FRONTIER_FACILITY_PIKE:
        challengeNum = gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode] / NUM_PIKE_ROOMS;
        break;
    case FRONTIER_FACILITY_PYRAMID:
        challengeNum = gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode] / PYRAMID_FLOORS_PER_CHALLENGE;
        break;
    }

    if (challengeNum != 0)
        challengeNum--;
    if (challengeNum >= ARRAY_COUNT(sBattlePointAwards[0][0]))
        challengeNum = ARRAY_COUNT(sBattlePointAwards[0][0]) - 1;

    points = sBattlePointAwards[facility][battleMode][challengeNum];
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN)
        points += 10;
    AwardFrontierClear(facility, points);
    ConvertIntToDecimalStringN(gStringVar1, points, STR_CONV_MODE_LEFT_ALIGN, 2);
}

// Older saves counted prepared clears in facility totals but missed them on
// the Trainer Card. Reconcile the two lifetime totals without paying BP again.
u16 GetFrontierCardBattlePoints(void)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 earned = 0;
    for (u32 i = 0; i < NUM_FRONTIER_FACILITIES; i++)
        earned += min(frontier->progress[i].bpEarned, UINT16_MAX);
    return min(UINT16_MAX, max(earned, frontier->cardBattlePoints));
}

void AwardFrontierClear(u32 facility, u16 points)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u32 lifetime = GetFrontierCardBattlePoints();
    FrontierTrackClear(facility, points);
    frontier->battlePoints = min(MAX_BATTLE_FRONTIER_POINTS, frontier->battlePoints + points);
    frontier->cardBattlePoints = min(UINT16_MAX, lifetime + points);
    IncrementDailyBattlePoints(points);
}

static void GetFacilitySymbolCount(void)
{
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);
    gSpecialVar_Result = GetPlayerSymbolCountForFacility(facility);
}

static void GiveFacilitySymbol(void)
{
    FrontierAwardSymbol(VarGet(VAR_FRONTIER_FACILITY));
}

static void CheckBattleTypeFlag(void)
{
    if (gBattleTypeFlags & gSpecialVar_0x8005)
        gSpecialVar_Result = TRUE;
    else
        gSpecialVar_Result = FALSE;
}



// gSpecialVar_Result is the level mode before and after calls to this function
// gSpecialVar_0x8004 is used to store the return value instead (TRUE if there are insufficient eligible mons)
// The names of ineligible Pokémon that have been caught are also buffered to print
static void CheckPartyIneligibility(void)
{
    u32 facility = VarGet(VAR_FRONTIER_FACILITY);
    u32 mode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    u32 required = FrontierBringSize(facility, mode);
    u8 order[PARTY_SIZE];

    gSpecialVar_Result = FRONTIER_LVL_50;
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    gSpecialVar_0x8005 = 0;
    // Six party slots give at most 20 candidate subsets. A greedy first
    // choice can wrongly reject a legal Multi or Pyramid registration.
    for (u32 mask = 1; mask < (1u << PARTY_SIZE); mask++)
    {
        if (__builtin_popcount(mask) != required)
            continue;
        u32 count = 0;
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            if (!(mask & (1u << i)))
                continue;
            order[count++] = i + 1;
        }
        if (count == required && FrontierRosterAllowed(facility, mode, order, count))
        {
            gSpecialVar_0x8004 = FALSE;
            return;
        }
    }
    gSpecialVar_0x8004 = TRUE;
}

static void ValidateVisitingTrainer(void)
{
    ValidateEReaderTrainer();
}

static void IncrementWinStreak(void)
{
    s32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    s32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);

    switch (facility)
    {
    case FRONTIER_FACILITY_TOWER:
        if (gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] < MAX_STREAK)
        {
            gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode]++;
            if (battleMode == FRONTIER_MODE_SINGLES)
            {
                SetGameStat(GAME_STAT_BATTLE_TOWER_SINGLES_STREAK, gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode]);
            }
        }
        break;
    case FRONTIER_FACILITY_DOME:
        if (gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode] < MAX_STREAK)
            gSaveBlock2Ptr->frontier.domeWinStreaks[battleMode][lvlMode]++;
        if (gSaveBlock2Ptr->frontier.domeTotalChampionships[battleMode][lvlMode] < MAX_STREAK)
            gSaveBlock2Ptr->frontier.domeTotalChampionships[battleMode][lvlMode]++;
        break;
    case FRONTIER_FACILITY_FACTORY:
        if (gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode] < MAX_STREAK)
            gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][lvlMode]++;
        break;
    case FRONTIER_FACILITY_PIKE:
        if (gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode] < MAX_STREAK)
            gSaveBlock2Ptr->frontier.pikeWinStreaks[lvlMode]++;
        break;
    case FRONTIER_FACILITY_PYRAMID:
        if (gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode] < MAX_STREAK)
            gSaveBlock2Ptr->frontier.pyramidWinStreaks[lvlMode]++;
        break;
    }
}

static void RestoreHeldItems(void)
{
    u8 i;

    for (i = 0; i < FRONTIER_ROSTER_SIZE; i++)
    {
        if (gSaveBlock2Ptr->frontier.selectedPartyMons[i] != 0)
        {
            u16 item = GetMonData(GetSavedPlayerPartyMon(gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1), MON_DATA_HELD_ITEM, NULL);
            SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &item);
        }
    }
}


static void BufferFrontierTrainerName(void)
{
    switch (gSpecialVar_0x8005)
    {
    case 0:
        GetFrontierTrainerDisplayName(gStringVar1, TRAINER_BATTLE_PARAM.opponentA);
        break;
    case 1:
        GetFrontierTrainerDisplayName(gStringVar2, TRAINER_BATTLE_PARAM.opponentA);
        break;
    }
}

static void ResetSketchedMoves(void)
{
    u8 i, j, k;

    for (i = 0; i < FRONTIER_ROSTER_SIZE; i++)
    {
        u16 monId = gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1;
        if (monId < PARTY_SIZE)
        {
            for (j = 0; j < MAX_MON_MOVES; j++)
            {
                for (k = 0; k < MAX_MON_MOVES; k++)
                {
                    if (GetMonData(GetSavedPlayerPartyMon(gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1), MON_DATA_MOVE1 + k, NULL)
                        == GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + j, NULL))
                        break;
                }
                if (k == MAX_MON_MOVES)
                    SetMonMoveSlot(&gPlayerParty[i], MOVE_SKETCH, j);
            }
            FrontierSaveOriginalLevel(monId, &gPlayerParty[i]);
        }
    }
}

static void SetFacilityBrainObjectEvent(void)
{
    SetFrontierBrainObjEventGfx(VarGet(VAR_FRONTIER_FACILITY));
}

// Battle Frontier Ranking Hall records.
static void Print1PRecord(s32 position, s32 x, s32 y, struct RankingHall1P *hallRecord, s32 hallFacilityId)
{
    u8 text[32];
    u16 winStreak;

    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_123Dot[position], x * 8, (8 * (y + 5 * position)) + 1, TEXT_SKIP_DRAW, NULL);
    hallRecord->name[PLAYER_NAME_LENGTH] = EOS;
    if (hallRecord->winStreak)
    {
        TVShowConvertInternationalString(text, hallRecord->name, hallRecord->language);
        AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, text, (x + 2) * 8, (8 * (y + 5 * position)) + 1, TEXT_SKIP_DRAW, NULL);
        winStreak = hallRecord->winStreak;
        if (winStreak > MAX_STREAK)
            winStreak = MAX_STREAK;
        ConvertIntToDecimalStringN(gStringVar2, winStreak, STR_CONV_MODE_RIGHT_ALIGN, 4);
        StringExpandPlaceholders(gStringVar4, sHallFacilityToRecordsText[hallFacilityId]);
        AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 0xC8), (8 * (y + 5 * position)) + 1, TEXT_SKIP_DRAW, NULL);
    }
}

static void Print2PRecord(s32 position, s32 x, s32 y, struct RankingHall2P *hallRecord)
{
    u8 text[32];
    u16 winStreak;

    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_123Dot[position], x * 8, (8 * (y + 5 * position)) + 1, TEXT_SKIP_DRAW, NULL);
    if (hallRecord->winStreak)
    {
        hallRecord->name1[PLAYER_NAME_LENGTH] = EOS;
        hallRecord->name2[PLAYER_NAME_LENGTH] = EOS;
        TVShowConvertInternationalString(text, hallRecord->name1, hallRecord->language);
        AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, text, (x + 2) * 8, (8 * (y + 5 * position - 1)) + 1, TEXT_SKIP_DRAW, NULL);
        if (IsStringJapanese(hallRecord->name2))
            TVShowConvertInternationalString(text, hallRecord->name2, LANGUAGE_JAPANESE);
        else
            StringCopy(text, hallRecord->name2);
        AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, text, (x + 4) * 8, (8 * (y + 5 * position + 1)) + 1, TEXT_SKIP_DRAW, NULL);

        winStreak = hallRecord->winStreak;
        if (winStreak > MAX_STREAK)
            winStreak = MAX_STREAK;
        ConvertIntToDecimalStringN(gStringVar2, winStreak, STR_CONV_MODE_RIGHT_ALIGN, 4);
        StringExpandPlaceholders(gStringVar4, sHallFacilityToRecordsText[RANKING_HALL_TOWER_LINK]);
        AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 0xC8), (8 * (y + 5 * position)) + 1, TEXT_SKIP_DRAW, NULL);
    }
}

static void Fill1PRecords(struct RankingHall1P *dst, s32 hallFacilityId, s32 lvlMode)
{
    struct PlayerHallRecords *playerHallRecords = AllocZeroed(sizeof(struct PlayerHallRecords));
    GetPlayerHallRecords(playerHallRecords);
#if FREE_RECORD_MIXING_HALL_RECORDS == FALSE
    s32 i, j;
    struct RankingHall1P record1P[HALL_RECORDS_COUNT + 1];

    for (i = 0; i < HALL_RECORDS_COUNT; i++)
        record1P[i] = gSaveBlock2Ptr->hallRecords1P[hallFacilityId][lvlMode][i];

    record1P[HALL_RECORDS_COUNT] = playerHallRecords->onePlayer[hallFacilityId][lvlMode];

    for (i = 0; i < HALL_RECORDS_COUNT; i++)
    {
        s32 highestWinStreak = 0;
        s32 highestId = 0;
        for (j = 0; j < HALL_RECORDS_COUNT + 1; j++)
        {
            if (record1P[j].winStreak > highestWinStreak)
            {
                highestId = j;
                highestWinStreak = record1P[j].winStreak;
            }
        }
        if (record1P[HALL_RECORDS_COUNT].winStreak >= highestWinStreak)
            highestId = HALL_RECORDS_COUNT;

        dst[i] = record1P[highestId];
        record1P[highestId].winStreak = 0;
    }
#else
    // Without stored visitors only the player's row is populated.
    dst[0] = playerHallRecords->onePlayer[hallFacilityId][lvlMode];
#endif
    Free(playerHallRecords);
}

static void Fill2PRecords(struct RankingHall2P *dst, s32 lvlMode)
{
    struct PlayerHallRecords *playerHallRecords = AllocZeroed(sizeof(struct PlayerHallRecords));
    GetPlayerHallRecords(playerHallRecords);
#if FREE_RECORD_MIXING_HALL_RECORDS == FALSE
    s32 i, j;
    struct RankingHall2P record2P[HALL_RECORDS_COUNT + 1];

    for (i = 0; i < HALL_RECORDS_COUNT; i++)
        record2P[i] = gSaveBlock2Ptr->hallRecords2P[lvlMode][i];

    record2P[HALL_RECORDS_COUNT] = playerHallRecords->twoPlayers[lvlMode];

    for (i = 0; i < HALL_RECORDS_COUNT; i++)
    {
        s32 highestWinStreak = 0;
        s32 highestId = 0;
        for (j = 0; j < HALL_RECORDS_COUNT; j++)
        {
            if (record2P[j].winStreak > highestWinStreak)
            {
                highestId = j;
                highestWinStreak = record2P[j].winStreak;
            }
        }
        if (record2P[HALL_RECORDS_COUNT].winStreak >= highestWinStreak)
            highestId = HALL_RECORDS_COUNT;

        dst[i] = record2P[highestId];
        record2P[highestId].winStreak = 0;
    }
#else
    // Without stored visitors only the player's row is populated.
    dst[0] = playerHallRecords->twoPlayers[lvlMode];
#endif
    Free(playerHallRecords);
}

static void PrintHallRecords(s32 hallFacilityId, s32 lvlMode)
{
    s32 i;
    s32 x;
    struct RankingHall1P records1P[HALL_RECORDS_COUNT] = {0};
    struct RankingHall2P records2P[HALL_RECORDS_COUNT] = {0};

    StringCopy(gStringVar1, sRecordsWindowChallengeTexts[hallFacilityId][0]);
    StringExpandPlaceholders(gStringVar4, sRecordsWindowChallengeTexts[hallFacilityId][1]);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    x = GetStringRightAlignXOffset(FONT_NORMAL, sLevelModeText[lvlMode], DISPLAY_WIDTH - 32);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, sLevelModeText[lvlMode], x, 1, TEXT_SKIP_DRAW, NULL);
    if (hallFacilityId == RANKING_HALL_TOWER_LINK)
    {
        Fill2PRecords(records2P, lvlMode);
        for (i = 0; i < HALL_RECORDS_COUNT; i++)
            Print2PRecord(i, 1, 4, &records2P[i]);
    }
    else
    {
        Fill1PRecords(records1P, hallFacilityId, lvlMode);
        for (i = 0; i < HALL_RECORDS_COUNT; i++)
            Print1PRecord(i, 1, 4, &records1P[i], hallFacilityId);
    }
}

static void PrintPreparedFacilityRecord(s32 hallFacilityId)
{
    bool32 draftHouse = hallFacilityId == RANKING_HALL_PALACE;
    u32 facility = draftHouse ? FRONTIER_FACILITY_PALACE : FRONTIER_FACILITY_ARENA;

    PrintAligned(draftHouse ? gText_BattlePalace : gText_BattleArena, 1);
    PrintAligned(COMPOUND_STRING("Consecutive clears"), 3);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Current, 24, 57, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gText_Record, 24, 81, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, GetPreparedFrontierClearStreak(facility), STR_CONV_MODE_RIGHT_ALIGN, 4);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar1, 160, 57, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, GetPreparedFrontierClearRecord(facility), STR_CONV_MODE_RIGHT_ALIGN, 4);
    AddTextPrinterParameterized(gRecordsWindowId, FONT_NORMAL, gStringVar1, 160, 81, TEXT_SKIP_DRAW, NULL);
}

void ShowRankingHallRecordsWindow(void)
{
    gRecordsWindowId = AddWindow(&sRankingHallRecordsWindowTemplate);
    DrawStdWindowFrame(gRecordsWindowId, FALSE);
    FillWindowPixelBuffer(gRecordsWindowId, PIXEL_FILL(1));
    if (gSpecialVar_0x8005 == RANKING_HALL_ARENA || gSpecialVar_0x8005 == RANKING_HALL_PALACE)
        PrintPreparedFacilityRecord(gSpecialVar_0x8005);
    else
        PrintHallRecords(gSpecialVar_0x8005, FRONTIER_LVL_50);
    PutWindowTilemap(gRecordsWindowId);
    CopyWindowToVram(gRecordsWindowId, COPYWIN_FULL);
}

void ScrollRankingHallRecordsWindow(void)
{
    // Retain the special index for scripts compiled against the old menu.
    PrintHallRecords(gSpecialVar_0x8005, FRONTIER_LVL_50);
}

void ClearRankingHallRecords(void)
{
#if FREE_RECORD_MIXING_HALL_RECORDS == FALSE
    s32 i, j, k;

    // UB: Passing 0 as a pointer instead of a pointer holding a value of 0.
#ifdef UBFIX
    u8 emptyId[TRAINER_ID_LENGTH] = {0};
    #define ZERO emptyId
#else
    #define ZERO 0
#endif

    for (i = 0; i < HALL_FACILITIES_COUNT; i++)
    {
        for (j = 0; j < FRONTIER_LVL_MODE_COUNT; j++)
        {
            for (k = 0; k < HALL_RECORDS_COUNT; k++)
            {
                CopyTrainerId(gSaveBlock2Ptr->hallRecords1P[i][j][k].id, ZERO);
                gSaveBlock2Ptr->hallRecords1P[i][j][k].name[0] = EOS;
                gSaveBlock2Ptr->hallRecords1P[i][j][k].winStreak = 0;
            }
        }
    }

    for (j = 0; j < FRONTIER_LVL_MODE_COUNT; j++)
    {
        for (k = 0; k < HALL_RECORDS_COUNT; k++)
        {
            CopyTrainerId(gSaveBlock2Ptr->hallRecords2P[j][k].id1, ZERO);
            CopyTrainerId(gSaveBlock2Ptr->hallRecords2P[j][k].id2, ZERO);
            gSaveBlock2Ptr->hallRecords2P[j][k].name1[0] = EOS;
            gSaveBlock2Ptr->hallRecords2P[j][k].name2[0] = EOS;
            gSaveBlock2Ptr->hallRecords2P[j][k].winStreak = 0;
        }
    }
#endif //FREE_RECORD_MIXING_HALL_RECORDS
}

void SaveGameFrontier(void)
{
    s32 i;
    struct Pokemon *monsParty = AllocZeroed(sizeof(struct Pokemon) * PARTY_SIZE);

    for (i = 0; i < PARTY_SIZE; i++)
        monsParty[i] = gPlayerParty[i];

    i = gPlayerPartyCount;
    LoadPlayerParty();
    SetContinueGameWarpStatusToDynamicWarp();
    TrySavingData(SAVE_LINK);
    ClearContinueGameWarpStatus2();
    gPlayerPartyCount = i;

    for (i = 0; i < PARTY_SIZE; i++)
        gPlayerParty[i] = monsParty[i];

    Free(monsParty);
}

// Frontier Brain functions.
u8 GetFrontierBrainTrainerPicIndex(void)
{
    s32 facility;

    facility = VarGet(VAR_FRONTIER_FACILITY);

    return GetTrainerPicFromId(gFrontierBrainInfo[facility].trainerId);
}

enum TrainerClassID GetFrontierBrainTrainerClass(void)
{
    s32 facility;

    facility = VarGet(VAR_FRONTIER_FACILITY);

    return GetTrainerClassFromId(gFrontierBrainInfo[facility].trainerId);
}

void CopyFrontierBrainTrainerName(u8 *dst)
{
    s32 i;
    s32 facility;
    const u8 *trainerName;

    facility = VarGet(VAR_FRONTIER_FACILITY);

    trainerName = GetTrainerNameFromId(gFrontierBrainInfo[facility].trainerId);
    for (i = 0; i < PLAYER_NAME_LENGTH; i++)
        dst[i] = trainerName[i];

    dst[i] = EOS;
}

bool8 IsFrontierBrainFemale(void)
{
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);
    return gFrontierBrainInfo[facility].isFemale;
}

void SetFrontierBrainObjEventGfx_2(void)
{
    s32 facility = VarGet(VAR_FRONTIER_FACILITY);
    VarSet(VAR_OBJ_GFX_ID_0, gFrontierBrainInfo[facility].objEventGfx);
}

#define FRONTIER_BRAIN_OTID 61226

// Once both symbols are held, only the original silver milestone replays
// the silver team. Never use the symbol count (2) as a two-element index.
bool32 IsGoldFrontierBrain(void)
{
    u32 facility = VarGet(VAR_FRONTIER_FACILITY);
    u32 symbols = GetPlayerSymbolCountForFacility(facility);
    if (symbols < 2)
        return symbols == 1;
    return GetFrontierBrainStatus() != FRONTIER_BRAIN_STREAK;
}

const struct TrainerMon *GetCurrentFrontierBrainRoster(void)
{
    return GetFrontierBrainRoster(VarGet(VAR_FRONTIER_FACILITY), VarGet(VAR_FRONTIER_BATTLE_MODE), IsGoldFrontierBrain());
}

void CreateFrontierBrainPokemon(u8 requestedPartySize)
{
    const struct TrainerMon *team = GetCurrentFrontierBrainRoster();
    u32 size = FRONTIER_DOUBLES_PARTY_SIZE;
    if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_TOWER && VarGet(VAR_FRONTIER_BATTLE_MODE) >= FRONTIER_MODE_MULTIS)
        size = MULTI_PARTY_SIZE;
    ZeroEnemyPartyMons();
    if (team == NULL)
        return;
    u32 level = GetFrontierEnemyMonLevel(gSaveBlock2Ptr->frontier.lvlMode);
    for (u32 i = 0; i < min(requestedPartySize, size); i++)
        CreateFacilityMon(&team[i], level, 31, FRONTIER_BRAIN_OTID, 0, &gEnemyParty[i]);
}

void SetFrontierBrainObjEventGfx(u8 facility)
{
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_FRONTIER_BRAIN;
    VarSet(VAR_OBJ_GFX_ID_0, gFrontierBrainInfo[facility].objEventGfx);
}

// Called for intro speech as well despite the fact that its handled in the map scripts files instead
static void CopyFrontierBrainText(bool8 playerWonText)
{
    s32 facility;
    s32 symbol;

    facility = VarGet(VAR_FRONTIER_FACILITY);
    symbol = IsGoldFrontierBrain();

    switch (playerWonText)
    {
    case FALSE:
        StringCopy(gStringVar4, gFrontierBrainInfo[facility].wonTexts[symbol]);
        break;
    case TRUE:
        StringCopy(gStringVar4, gFrontierBrainInfo[facility].lostTexts[symbol]);
        break;
    }
}

void ClearEnemyPartyAfterChallenge()
{
    // We zero out the Enemy's party here when the player either wins or loses the challenge since we
    // can't do it the usual way in FreeResetData_ReturnToOvOrDoEvolutions() in battle_main.c due to the
    // way facilities like the Battle Factory and the Slateport Battle Tent work
    if (gSpecialVar_0x8005 == 0)
    {
        ZeroEnemyPartyMons();
    }
}

#define tWindowId     data[0]
#define tMenuTaskId   data[1]
#define tArrowTaskId  data[2]
#define tScrollOffset data[3]
#define tListPointerElemId 4

static u16 *MakeCaughtBannesSpeciesList(u32 totalBannedSpecies)
{
    u32 count = 0;
    u16 *list = AllocZeroed(sizeof(u16) * totalBannedSpecies);
    for (u32 i = 0; i < NUM_SPECIES; i++)
    {
        u32 baseSpecies = GET_BASE_SPECIES_ID(i);
        if (baseSpecies == i && !FrontierSpeciesAllowed(VarGet(VAR_FRONTIER_FACILITY), VarGet(VAR_FRONTIER_BATTLE_MODE), i))
        {
            if (GetSetPokedexFlag(SpeciesToNationalPokedexNum(baseSpecies), FLAG_GET_CAUGHT))
            {
                list[count] = i;
                count++;
            }
        }
    }
    return list;
}

static void PrintBannedSpeciesName(u8 windowId, u32 itemId, u8 y)
{
    u8 colors[3] = {
        sCaughtBannedSpeciesListTemplate.fillValue,
        sCaughtBannedSpeciesListTemplate.cursorPal,
        sCaughtBannedSpeciesListTemplate.cursorShadowPal
    };
    u16 *list = (u16 *) GetWordTaskArg(gSpecialVar_0x8006, tListPointerElemId);
    AddTextPrinterParameterized4(windowId,
                                 sCaughtBannedSpeciesListTemplate.fontId,
                                 sCaughtBannedSpeciesListTemplate.item_X, y,
                                 sCaughtBannedSpeciesListTemplate.lettersSpacing, 0, colors, TEXT_SKIP_DRAW,
                                 GetSpeciesName(list[itemId]));
}

void ShowBattleFrontierCaughtBannedSpecies(void)
{
    u8 windowId;
    struct ListMenuTemplate listTemplate = sCaughtBannedSpeciesListTemplate;
    u32 totalCaughtBanned = gSpecialVar_0x8005;
    listTemplate.totalItems = totalCaughtBanned;

    // create window
    LoadMessageBoxAndBorderGfx();
    windowId = AddWindow(&sBannedSpeciesWindowTemplateMain);
    DrawStdWindowFrame(windowId, FALSE);
    listTemplate.windowId = windowId;

    u16 *listItems = MakeCaughtBannesSpeciesList(totalCaughtBanned);
    u32 inputTaskId = CreateTask(Task_BannedSpeciesWindowInput, 3);
    gTasks[inputTaskId].tWindowId = windowId;
    gSpecialVar_0x8006 = inputTaskId;
    SetWordTaskArg(inputTaskId, tListPointerElemId, (u32)listItems);
    u32 menuTaskId = ListMenuInit(&listTemplate, 0, 0);
    gTasks[inputTaskId].tMenuTaskId = menuTaskId;
    gTasks[inputTaskId].tArrowTaskId = TASK_NONE;
    if (listTemplate.totalItems > listTemplate.maxShowed)
    {
        gTempScrollArrowTemplate = sCaughtBannedSpeciesScrollArrowsTemplate;
        gTempScrollArrowTemplate.fullyDownThreshold = listTemplate.totalItems - listTemplate.maxShowed;
        gTasks[inputTaskId].tArrowTaskId = AddScrollIndicatorArrowPair(&gTempScrollArrowTemplate, (u16 *)&gTasks[inputTaskId].tScrollOffset);
    }

    // draw everything
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void Task_BannedSpeciesWindowInput(u8 taskId)
{
    ListMenu_ProcessInput(gTasks[taskId].tMenuTaskId);
    ListMenuGetScrollAndRow(gTasks[taskId].tMenuTaskId, (u16 *)&gTasks[taskId].tScrollOffset, NULL);
    if (JOY_NEW(B_BUTTON))
    {
        ScriptContext_Enable();
        if (gTasks[taskId].tArrowTaskId < TASK_NONE)
            RemoveScrollIndicatorArrowPair(gTasks[taskId].tArrowTaskId);
        Free((struct ListItem *)(GetWordTaskArg(taskId, tListPointerElemId)));
        DestroyListMenuTask(gTasks[taskId].tMenuTaskId, NULL, NULL);
        ClearStdWindowAndFrame(gTasks[taskId].tWindowId, TRUE);
        RemoveWindow(gTasks[taskId].tWindowId);
        DestroyTask(taskId);
    }
}

#undef tWindowId
#undef tMenuTaskId
#undef tArrowTaskId
#undef tScrollOffset
#undef tListPointerElemId

// The Casino and Palace advance their rosters before the result message.
// The room keeps the speaking trainer's ID until the next opponent enters.
void BufferPreparedFrontierSpeech(void)
{
    CopyFrontierTrainerText(gSpecialVar_0x8004, VarGet(VAR_TEMP_4));
}

void BufferFacilityOpponentIntro(void)
{
    if (IsFrontierTrainerId(TRAINER_BATTLE_PARAM.opponentA))
        CopyFrontierTrainerText(FRONTIER_BEFORE_TEXT, TRAINER_BATTLE_PARAM.opponentA);
}
