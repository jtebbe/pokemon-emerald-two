#include "global.h"
#include "battle.h"
#include "battle_factory.h"
#include "battle_setup.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "grand_casino.h"
#include "constants/battle_pyramid.h"
#include "constants/battle_tower.h"
#include "constants/items.h"
#include "constants/battle_pike.h"
#include "constants/frontier_util.h"
#include "battle_tower.h"
#include "data.h"
#include "event_data.h"
#include "frontier_facility.h"
#include "frontier_util.h"
#include "field_specials.h"
#include "record_mixing.h"
#include "trainer_card.h"
#include "string_util.h"
#include "strings.h"
#include "trainer_moves.h"
#include "../src/data/frontiertrainers_data.h"
#include "constants/grand_casino.h"
#include "pokemon.h"
#include "test/test.h"
#include "constants/battle_frontier.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "constants/trainers.h"
#include "constants/tv.h"
#include "constants/vars.h"

static void SetUpFrontierBrain(u8 facility)
{
    VarSet(VAR_FRONTIER_FACILITY, facility);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
}

static u32 CountEnemyPartyMons(void)
{
    u32 i;
    u32 count = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gEnemyParty[i], MON_DATA_SPECIES) != SPECIES_NONE)
            count++;
    }

    return count;
}

TEST("Anabel honors a smaller requested roster")
{
    SetUpFrontierBrain(FRONTIER_FACILITY_TOWER);

    CreateFrontierBrainPokemon(FRONTIER_PARTY_SIZE);

    EXPECT_EQ(CountEnemyPartyMons(), FRONTIER_PARTY_SIZE);
    EXPECT_EQ(GetMonData(&gEnemyParty[FRONTIER_PARTY_SIZE], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("Frontier Brain rosters use legal distinct sets for every desk and symbol")
{
    static const struct { u8 facility, mode, size, limit; } cases[] =
    {
        {FRONTIER_FACILITY_TOWER, FRONTIER_MODE_SINGLES, 4, 0},
        {FRONTIER_FACILITY_TOWER, FRONTIER_MODE_DOUBLES, 4, 2},
        {FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, 3, 0},
        {FRONTIER_FACILITY_TOWER, FRONTIER_MULTI_RESTRICTED, 3, 1},
        {FRONTIER_FACILITY_DOME, FRONTIER_MODE_SINGLES, 4, 1},
        {FRONTIER_FACILITY_DOME, FRONTIER_MODE_DOUBLES, 4, 2},
        {FRONTIER_FACILITY_PIKE, 0, 4, 1},
        {FRONTIER_FACILITY_PYRAMID, 0, 4, 1},
        {FRONTIER_FACILITY_ARENA, CASINO_REG_RESTRICTED, 6, 1},
        {FRONTIER_FACILITY_ARENA, CASINO_REG_DOUBLE_RESTRICTED, 6, 2},
        {FRONTIER_FACILITY_ARENA, CASINO_REG_NO_LEGENDARIES, 6, 0},
        {FRONTIER_FACILITY_ARENA, CASINO_REG_NO_SUBLEGENDARIES, 6, 0},
    };
    u32 c = 0, gold = 0;
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
        for (u32 tier = 0; tier < 2; tier++)
            PARAMETRIZE { c = i; gold = tier; }

    u32 facility = cases[c].facility, mode = cases[c].mode;
    const struct TrainerMon *roster = GetFrontierBrainRoster(facility, mode, gold);
    EXPECT(roster != NULL);
    EXPECT(roster != GetFrontierBrainRoster(facility, mode, !gold));
    u32 restricted = 0;
    for (u32 i = 0; i < cases[c].size; i++)
    {
        const struct TrainerMon *set = &roster[i];
        EXPECT(TrainerHasMegaSynergy(set));
        u32 species = set->species;
        EXPECT(species != SPECIES_NONE && species < NUM_SPECIES);
        restricted += FrontierIsRestricted(species);
        if (facility == FRONTIER_FACILITY_ARENA && mode == CASINO_REG_NO_SUBLEGENDARIES)
            EXPECT(!FrontierIsSublegendary(species));
        for (u32 j = 0; j < i; j++)
        {
            EXPECT_NE(SpeciesToNationalPokedexNum(roster[j].species), SpeciesToNationalPokedexNum(species));
            EXPECT_NE(roster[j].heldItem, set->heldItem);
        }
        bool32 ability = FALSE;
        for (u32 slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
            ability |= gSpeciesInfo[species].abilities[slot] == set->ability;
        EXPECT(ability && set->ability != ABILITY_NONE);
        EXPECT(set->hasFixedIv && set->ev != NULL && set->teraType != TYPE_NONE);
        for (u32 move = 0; move < MAX_MON_MOVES; move++)
        {
            EXPECT(TrainerCanLearnMove(species, set->moves[move]));
            for (u32 j = 0; j < move; j++)
                EXPECT_NE(set->moves[move], set->moves[j]);
        }
    }
    EXPECT_EQ(restricted, cases[c].limit);
}

TEST("Frontier Brain rematches and Dome cards resolve the current regulation and tier")
{
    SetUpFrontierBrain(FRONTIER_FACILITY_DOME);
    FlagSet(FLAG_SYS_DOME_SILVER);
    FlagSet(FLAG_SYS_DOME_GOLD);
    for (u32 mode = 0; mode < 2; mode++)
    {
        VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
        for (u32 gold = 0; gold < 2; gold++)
        {
            gSaveBlock2Ptr->frontier.domeWinStreaks[mode][FRONTIER_LVL_50] = 1 + 2 * gold;
            const struct TrainerMon *roster = GetFrontierBrainRoster(FRONTIER_FACILITY_DOME, mode, gold);
            EXPECT(GetCurrentFrontierBrainRoster() == roster);
            CreateFrontierBrainPokemon(PARTY_SIZE);
            EXPECT_EQ(CountEnemyPartyMons(), FRONTIER_DOUBLES_PARTY_SIZE);
            for (u32 i = 0; i < FRONTIER_DOUBLES_PARTY_SIZE; i++)
            {
                EXPECT_EQ(GetNature(&gEnemyParty[i]), roster[i].nature);
                EXPECT_EQ(GetMonData(&gEnemyParty[i], MON_DATA_SPECIES), roster[i].species);
                EXPECT_EQ(GetMonData(&gEnemyParty[i], MON_DATA_HELD_ITEM), roster[i].heldItem);
                for (u32 j = 0; j < MAX_MON_MOVES; j++)
                    EXPECT_EQ(roster[i].moves[j], GetMonData(&gEnemyParty[i], MON_DATA_MOVE1 + j));
            }
        }
    }
}

TEST("Frontier Brain Noland chooses legal rentals using the desk and symbol preferences")
{
    u32 mode = 0, gold = 0;
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 2; j++)
            PARAMETRIZE { mode = i; gold = j; }
    SetUpFrontierBrain(FRONTIER_FACILITY_FACTORY);
    VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
    if (gold)
        FlagSet(FLAG_SYS_FACTORY_SILVER);
    const enum FrontierTeamPreference *prefs = GetFrontierBrainPreferences(FRONTIER_FACILITY_FACTORY, mode, gold);
    EXPECT_NE(prefs[0], GetFrontierBrainPreferences(FRONTIER_FACILITY_FACTORY, !mode, gold)[0]);
    EXPECT_NE(prefs[0], GetFrontierBrainPreferences(FRONTIER_FACILITY_FACTORY, mode, !gold)[0]);
    for (u32 i = 0; i < ARRAY_COUNT(gSaveBlock2Ptr->frontier.rentalMons); i++)
        gSaveBlock2Ptr->frontier.rentalMons[i].monId = i;
    FillFactoryBrainParty();
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        u16 species = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES);
        EXPECT_NE(species, SPECIES_NONE);
        EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, mode, species));
        u32 item = GetMonData(&gEnemyParty[i], MON_DATA_HELD_ITEM);
        for (u32 j = 0; j < i; j++)
        {
            EXPECT_NE(SpeciesToNationalPokedexNum(species), SpeciesToNationalPokedexNum(GetMonData(&gEnemyParty[j], MON_DATA_SPECIES)));
            if (item != ITEM_NONE)
                EXPECT_NE(item, GetMonData(&gEnemyParty[j], MON_DATA_HELD_ITEM));
        }
        for (u32 j = 0; j < ARRAY_COUNT(gSaveBlock2Ptr->frontier.rentalMons); j++)
            EXPECT_NE(SpeciesToNationalPokedexNum(species), SpeciesToNationalPokedexNum(gCustomBattleFrontierMons[j].species));
    }
}

TEST("Anabel has four Pokemon in Battle Tower doubles")
{
    SetUpFrontierBrain(FRONTIER_FACILITY_TOWER);

    CreateFrontierBrainPokemon(FRONTIER_DOUBLES_PARTY_SIZE);

    EXPECT_EQ(CountEnemyPartyMons(), FRONTIER_DOUBLES_PARTY_SIZE);
    EXPECT_NE(GetMonData(&gEnemyParty[FRONTIER_PARTY_SIZE], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("Dome, Pike and Pyramid Brains bring four for doubles")
{
    u32 i;
    static const u8 facilities[] =
    {
        FRONTIER_FACILITY_DOME,
        FRONTIER_FACILITY_PIKE,
        FRONTIER_FACILITY_PYRAMID,
    };
    u8 facility = facilities[0];

    for (i = 0; i < ARRAY_COUNT(facilities); i++)
    {
        PARAMETRIZE
        {
            facility = facilities[i];
        }
    }

    SetUpFrontierBrain(facility);

    CreateFrontierBrainPokemon(FRONTIER_DOUBLES_PARTY_SIZE);

    EXPECT_EQ(CountEnemyPartyMons(), FRONTIER_DOUBLES_PARTY_SIZE);
    EXPECT_EQ(GetMonData(&gEnemyParty[FRONTIER_DOUBLES_PARTY_SIZE], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("Frontier Brain milestones are consecutive clears with silver and gold rematches")
{
    const u8 silver[] = {2, 2, 2, 3, 5, 7, 3};
    for (u32 f = 0; f < NUM_FRONTIER_FACILITIES; f++)
    {
        u32 target = silver[f];
        for (u32 i = 0; i < target; i++)
            EXPECT_EQ(GetFrontierBrainStatusForClear(f, i), FRONTIER_BRAIN_NOT_READY);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target), FRONTIER_BRAIN_SILVER);
        FrontierAwardSymbol(f);
        EXPECT_EQ(GetNextFrontierBrainClear(f, 0), target);
        EXPECT_EQ(GetNextFrontierBrainClear(f, target), target * 2);
        for (u32 i = 0; i < target * 2; i++)
            EXPECT_EQ(GetFrontierBrainStatusForClear(f, i), i == target ? FRONTIER_BRAIN_STREAK : FRONTIER_BRAIN_NOT_READY);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target * 2), FRONTIER_BRAIN_GOLD);
        FrontierAwardSymbol(f);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target), FRONTIER_BRAIN_STREAK);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target * 2), FRONTIER_BRAIN_STREAK_LONG);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target * 2 + 1), FRONTIER_BRAIN_NOT_READY);
        EXPECT_EQ(GetFrontierBrainStatusForClear(f, target * 3), FRONTIER_BRAIN_STREAK_LONG);
    }
}

TEST("Frontier Brain fights use the last match, championship or summit on every desk")
{
    u32 f = 0, mode = 0, length = 0, silver = 0;
    PARAMETRIZE { f = FRONTIER_FACILITY_TOWER; mode = FRONTIER_MODE_SINGLES; length = 4; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_TOWER; mode = FRONTIER_MODE_DOUBLES; length = 4; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_TOWER; mode = FRONTIER_MODE_MULTIS; length = 4; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_TOWER; mode = FRONTIER_MODE_LINK_MULTIS; length = 4; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_DOME; mode = FRONTIER_MODE_SINGLES; length = 1; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_DOME; mode = FRONTIER_MODE_DOUBLES; length = 1; silver = 2; }
    PARAMETRIZE { f = FRONTIER_FACILITY_FACTORY; mode = FRONTIER_MODE_SINGLES; length = 5; silver = 5; }
    PARAMETRIZE { f = FRONTIER_FACILITY_FACTORY; mode = FRONTIER_MODE_DOUBLES; length = 5; silver = 5; }
    PARAMETRIZE { f = FRONTIER_FACILITY_PYRAMID; length = 7; silver = 3; }

    // The desk has its own counter, but symbols persist between parameters.
    FlagClear(FLAG_SYS_TOWER_SILVER + f * 2);
    FlagClear(FLAG_SYS_TOWER_GOLD + f * 2);
    SetUpFrontierBrain(f);
    VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    // Use the same counter specials as the maps. The Dome counts championships,
    // and the Pyramid awards its final floor before checking the summit.
    for (u32 clear = 1; clear <= 3 * silver; clear++)
    {
        frontier->curChallengeBattleNum = 0;
        for (u32 stage = 1; stage <= length; stage++)
        {
            if (f == FRONTIER_FACILITY_PYRAMID)
            {
                gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_INCREMENT_STREAK;
                CallFrontierUtilFunc();
                frontier->curChallengeBattleNum++;
            }
            u32 expected = stage < length ? FRONTIER_BRAIN_NOT_READY
                         : clear == silver ? FRONTIER_BRAIN_SILVER
                         : clear == 2 * silver ? FRONTIER_BRAIN_GOLD
                         : clear == 3 * silver ? FRONTIER_BRAIN_STREAK_LONG : FRONTIER_BRAIN_NOT_READY;
            gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_GET_BRAIN_STATUS;
            CallFrontierUtilFunc();
            EXPECT_EQ(gSpecialVar_Result, expected);
            if (expected)
                EXPECT_EQ(IsGoldFrontierBrain(), clear >= 2 * silver);
            if (f != FRONTIER_FACILITY_PYRAMID)
            {
                gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_INCREMENT_STREAK;
                CallFrontierUtilFunc();
                if (f == FRONTIER_FACILITY_TOWER)
                {
                    gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_SET_BATTLE_WON;
                    CallBattleTowerFunc();
                }
                else if (f == FRONTIER_FACILITY_FACTORY)
                    frontier->curChallengeBattleNum++;
            }
            EXPECT_EQ(GetCurrentFacilityWinStreak(), (clear - 1) * length + stage);
            if (expected == FRONTIER_BRAIN_SILVER || expected == FRONTIER_BRAIN_GOLD)
                FrontierAwardSymbol(f);
        }
        EXPECT_EQ(GetPlayerSymbolCountForFacility(f), min(clear / silver, 2));
    }
}

TEST("Frontier Brain Silver rematches on a fresh Multi desk cannot give Gold")
{
    SetUpFrontierBrain(FRONTIER_FACILITY_TOWER);
    FrontierAwardSymbol(FRONTIER_FACILITY_TOWER);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_LINK_MULTIS);
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    frontier->curChallengeBattleNum = 3;
    frontier->towerWinStreaks[FRONTIER_MODE_LINK_MULTIS][FRONTIER_LVL_50] = 7;
    gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_SET_OPPONENT;
    CallBattleTowerFunc();
    EXPECT_EQ(TRAINER_BATTLE_PARAM.opponentA, TRAINER_FRONTIER_BRAIN);
    EXPECT_EQ(GetFrontierBrainStatus(), FRONTIER_BRAIN_STREAK);
    EXPECT(!IsGoldFrontierBrain());
    EXPECT_EQ(GetPlayerSymbolCountForFacility(FRONTIER_FACILITY_TOWER), 1);
}

TEST("Frontier Brain Pike warning and fight agree in rooms ten and eleven")
{
    u32 gold = 0;
    PARAMETRIZE { gold = 0; }
    PARAMETRIZE { gold = 1; }
    SetUpFrontierBrain(FRONTIER_FACILITY_PIKE);
    if (gold)
        FrontierAwardSymbol(FRONTIER_FACILITY_PIKE);
    u32 goal = gold ? 154 : 77;
    u32 expected = gold ? FRONTIER_BRAIN_GOLD : FRONTIER_BRAIN_SILVER;
    for (u32 i = 1; i <= 11; i++)
    {
        gSaveBlock2Ptr->frontier.curChallengeBattleNum = i;
        gSaveBlock2Ptr->frontier.pikeWinStreaks[FRONTIER_LVL_50] = goal - 11 + i - 1;
        gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_GET_QUEEN_FIGHT_TYPE;
        CallBattlePikeFunction();
        EXPECT_EQ(gSpecialVar_Result, i == 11 ? expected : FRONTIER_BRAIN_NOT_READY);
        EXPECT_EQ(GetFrontierBrainStatus(), gSpecialVar_Result);
        if (i == 10)
        {
            gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_SET_HINT_ROOM;
            CallBattlePikeFunction();
            EXPECT_EQ(gSpecialVar_Result, TRUE);
            EXPECT_EQ((u32)gSaveBlock2Ptr->frontier.pikeHintedRoomType, PIKE_ROOM_BRAIN);
        }
        gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_IS_FINAL_ROOM;
        CallBattlePikeFunction();
        EXPECT_EQ(gSpecialVar_Result, FALSE);
    }
    gSaveBlock2Ptr->frontier.curChallengeBattleNum++;
    CallBattlePikeFunction();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
}

TEST("Frontier Brain prepared facilities preserve rewards but reset the streak on retirement")
{
    u32 f = 0;
    PARAMETRIZE { f = FRONTIER_FACILITY_PALACE; }
    PARAMETRIZE { f = FRONTIER_FACILITY_ARENA; }
    SetUpFrontierBrain(f);
    u32 silver = f == FRONTIER_FACILITY_PALACE ? 2 : 3;
    for (u32 clear = 1; clear <= silver; clear++)
        AwardPreparedFrontierClear(f, GetPreparedFrontierBrainStatus(f));
    EXPECT_EQ(GetPlayerSymbolCountForFacility(f), 1);
    ResetPreparedFrontierStreak(f);
    EXPECT_EQ(GetCurrentFacilityWinStreak(), 0);
    for (u32 clear = 1; clear <= silver * 2; clear++)
    {
        u8 status = GetPreparedFrontierBrainStatus(f);
        EXPECT_EQ(status, clear == silver ? FRONTIER_BRAIN_STREAK
                        : clear == silver * 2 ? FRONTIER_BRAIN_GOLD : FRONTIER_BRAIN_NOT_READY);
        AwardPreparedFrontierClear(f, status);
        EXPECT_EQ(GetCurrentFacilityWinStreak(), clear);
        EXPECT_EQ(GetPlayerSymbolCountForFacility(f), clear == silver * 2 ? 2 : 1);
    }
    EXPECT_EQ(GetPlayerSymbolCountForFacility(f), 2);
    bool32 foundShow = FALSE;
    for (u32 i = NUM_NORMAL_TVSHOW_SLOTS; i < TV_SHOWS_COUNT; i++)
    {
        TVShow *show = &gSaveBlock1Ptr->tvShows[i];
        if (show->common.kind == TVSHOW_FRONTIER)
        {
            EXPECT_EQ(show->frontier.facilityAndMode, f == FRONTIER_FACILITY_PALACE ? FRONTIER_SHOW_PALACE_SINGLES : FRONTIER_SHOW_ARENA);
            EXPECT_EQ(show->frontier.winStreak, silver * 2);
            foundShow = TRUE;
        }
    }
    EXPECT(foundShow);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.progress[f].clears, silver * 3);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.progress[f].bpEarned, silver * 3 * (f == FRONTIER_FACILITY_PALACE ? 9 : 6));
}

TEST("Frontier clear streak records survive retirement and export full runs instead of stages")
{
    struct PlayerHallRecords records = {0};
    gSaveBlock2Ptr->playerName[0] = EOS;
    gSaveBlock2Ptr->frontier.opponentNames[0][0] = EOS;
    gSaveBlock2Ptr->frontier.opponentNames[1][0] = EOS;
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_ARENA].bestStage = 5;
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_PALACE].bestStage = 3;
    // Preserve a streak from before the record slots existed, even on a loss.
    VarSet(VAR_DRAFT_HOUSE_CLEAR_STREAK, 12);
    EXPECT_EQ(GetPreparedFrontierClearRecord(FRONTIER_FACILITY_PALACE), 12);
    ResetPreparedFrontierStreak(FRONTIER_FACILITY_PALACE);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_PALACE, FRONTIER_BRAIN_NOT_READY);
    EXPECT_EQ(GetPreparedFrontierClearStreak(FRONTIER_FACILITY_PALACE), 1);
    EXPECT_EQ(GetPreparedFrontierClearRecord(FRONTIER_FACILITY_PALACE), 12);
    EXPECT_EQ(GetPreparedFrontierClearRecord(FRONTIER_FACILITY_ARENA), 0);
    VarSet(VAR_GRAND_CASINO_CLEAR_STREAK, 5);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_ARENA, FRONTIER_BRAIN_GOLD);
    ResetPreparedFrontierStreak(FRONTIER_FACILITY_ARENA);
    EXPECT_EQ(GetPreparedFrontierClearStreak(FRONTIER_FACILITY_ARENA), 0);
    EXPECT_EQ(GetPreparedFrontierClearRecord(FRONTIER_FACILITY_ARENA), 6);
    EXPECT_EQ(GetPreparedFrontierClearStreak(FRONTIER_FACILITY_PALACE), 1);
    GetPlayerHallRecords(&records);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_PALACE][FRONTIER_LVL_50].winStreak, 12);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_ARENA][FRONTIER_LVL_50].winStreak, 6);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_PALACE][FRONTIER_LVL_OPEN].winStreak, 0);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_ARENA][FRONTIER_LVL_OPEN].winStreak, 0);
}

TEST("Frontier shared boards use the better desk and preserve the NPC Multi record")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    struct PlayerHallRecords records = {0};
    gSaveBlock2Ptr->playerName[0] = EOS;
    frontier->domeRecordWinStreaks[FRONTIER_MODE_SINGLES][FRONTIER_LVL_50] = 2;
    frontier->domeRecordWinStreaks[FRONTIER_MODE_DOUBLES][FRONTIER_LVL_50] = 4;
    frontier->factoryRecordWinStreaks[FRONTIER_MODE_SINGLES][FRONTIER_LVL_50] = 25;
    frontier->factoryRecordWinStreaks[FRONTIER_MODE_DOUBLES][FRONTIER_LVL_50] = 15;
    frontier->towerRecordWinStreaks[FRONTIER_MODE_LINK_MULTIS][FRONTIER_LVL_50] = 16;
    GetPlayerHallRecords(&records);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_DOME][FRONTIER_LVL_50].winStreak, 4);
    EXPECT_EQ(records.onePlayer[RANKING_HALL_FACTORY][FRONTIER_LVL_50].winStreak, 25);
    EXPECT_EQ(records.twoPlayers[FRONTIER_LVL_50].winStreak, 16);
    EXPECT_EQ(records.twoPlayers[FRONTIER_LVL_50].name2[PLAYER_NAME_LENGTH], EOS);
}

TEST("Frontier Trainer Card reconciles past earnings and counts each payout only once")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    struct TrainerCard card = {0};
    gSaveBlock2Ptr->playerName[0] = EOS;
    frontier->cardBattlePoints = 10;
    frontier->battlePoints = 2;
    frontier->progress[FRONTIER_FACILITY_TOWER].bpEarned = 10;
    frontier->progress[FRONTIER_FACILITY_ARENA].bpEarned = 6;
    frontier->progress[FRONTIER_FACILITY_PALACE].bpEarned = 12;
    EXPECT_EQ(GetFrontierCardBattlePoints(), 28);
    EXPECT_EQ(frontier->battlePoints, 2);
    VarSet(VAR_DAILY_BP, 0);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_ARENA, FRONTIER_BRAIN_NOT_READY);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_PALACE, FRONTIER_BRAIN_NOT_READY);
    AwardFrontierClear(FRONTIER_FACILITY_DOME, 11);
    EXPECT_EQ(frontier->battlePoints, 28);
    EXPECT_EQ(VarGet(VAR_DAILY_BP), 26);
    EXPECT_EQ(frontier->cardBattlePoints, 54);
    EXPECT_EQ(GetFrontierCardBattlePoints(), 54);
    TrainerCard_GenerateCardForLinkPlayer(&card);
    EXPECT_EQ((u16)card.linkPoints.frontier, 54);
    frontier->cardBattlePoints = UINT16_MAX - 2;
    frontier->battlePoints = MAX_BATTLE_FRONTIER_POINTS - 1;
    AwardPreparedFrontierClear(FRONTIER_FACILITY_PALACE, FRONTIER_BRAIN_SILVER);
    EXPECT_EQ(frontier->battlePoints, MAX_BATTLE_FRONTIER_POINTS);
    EXPECT_EQ(frontier->cardBattlePoints, UINT16_MAX);
    EXPECT_EQ(VarGet(VAR_DAILY_BP), 35);
}

TEST("Frontier Maniac follows active desks, symbol tiers, rematches and the live rental plans")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    for (u32 topic = 0; topic < FRONTIER_MANIAC_FACILITY_COUNT; topic++)
    {
        const u8 *message = BufferFrontierManiacAdvice(topic, 0);
        EXPECT(message != NULL);
        EXPECT_NE(gStringVar2[0], EOS);
        EXPECT_NE(gStringVar3[0], EOS);
    }
    frontier->domeWinStreaks[FRONTIER_MODE_DOUBLES][FRONTIER_LVL_50] = 1;
    frontier->domeWinStreaks[FRONTIER_MODE_SINGLES][FRONTIER_LVL_50] = 22; // Inactive
    frontier->domeWinStreaks[FRONTIER_MODE_SINGLES][FRONTIER_LVL_OPEN] = 99;
    frontier->winStreakActiveFlags = STREAK_DOME_DOUBLES_50;
    EXPECT(BufferFrontierManiacAdvice(FRONTIER_MANIAC_DOME, 0) == BattleFrontier_Lounge2_Text_DomeTip);
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Double Restricted Doubles")), 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("2")), 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Kyogre and Palkia")), 0);
    FrontierAwardSymbol(FRONTIER_FACILITY_DOME);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_DOME, 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("2")), 0);
    frontier->domeWinStreaks[FRONTIER_MODE_DOUBLES][FRONTIER_LVL_50] = 2;
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_DOME, 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("4")), 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Koraidon and Reshiram")), 0);
    FrontierAwardSymbol(FRONTIER_FACILITY_DOME);
    frontier->domeWinStreaks[FRONTIER_MODE_DOUBLES][FRONTIER_LVL_50] = 5;
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_DOME, 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("6")), 0);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_FACTORY, 0);
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Standard Doubles")), 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("5")), 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Tailwind")), 0);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_FACTORY, 1);
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Open Pool Doubles")), 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Sun")), 0);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_PALACE, 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Grassy Terrain")), 0);
    FrontierAwardSymbol(FRONTIER_FACILITY_PALACE);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_PALACE, 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Grassy Terrain")), 0);
    VarSet(VAR_DRAFT_HOUSE_CLEAR_STREAK, 2);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_PALACE, 0);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Trick Room")), 0);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_ARENA, CASINO_REG_NO_SUBLEGENDARIES);
    EXPECT_EQ(StringCompare(gStringVar3, COMPOUND_STRING("Politoed and Kingdra")), 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("3")), 0);
    FrontierAwardSymbol(FRONTIER_FACILITY_PIKE);
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_PIKE, 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("7")), 0);
    frontier->winStreakActiveFlags |= STREAK_PIKE_50;
    frontier->pikeWinStreaks[FRONTIER_LVL_50] = 77;
    BufferFrontierManiacAdvice(FRONTIER_MANIAC_PIKE, 0);
    EXPECT_EQ(StringCompare(gStringVar2, COMPOUND_STRING("14")), 0);
}

TEST("Frontier Casino reports all roster and item conflicts and allows empty hands")
{
    static const u16 species[PARTY_SIZE] = {SPECIES_KYOGRE, SPECIES_GROUDON, SPECIES_LATIOS, SPECIES_SCIZOR, SPECIES_POLITOED, SPECIES_PIKACHU};
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreateMon(&gPlayerParty[i], species[i], 50, 31, FALSE, 0, OT_ID_PRESET, 1);
    gSpecialVar_0x8004 = CASINO_REG_DOUBLE_RESTRICTED;
    EXPECT(ValidateGrandCasinoParty());
    gPlayerParty[3].box.heldItem = gPlayerParty[4].box.heldItem = ITEM_LEFTOVERS;
    EXPECT(!ValidateGrandCasinoParty());
    EXPECT(!gSpecialVar_0x8005 && gSpecialVar_0x8006 && !gSpecialVar_0x8007);
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Scizor, Politoed")), 0);
    gSpecialVar_0x8004 = CASINO_REG_NO_SUBLEGENDARIES;
    EXPECT(!ValidateGrandCasinoParty());
    EXPECT(gSpecialVar_0x8005 && gSpecialVar_0x8006);
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Kyogre, Groudon,\nLatios, Scizor,\lPolitoed")), 0);
    gSpecialVar_0x8004 = CASINO_REG_RESTRICTED;
    gPlayerParty[3].box.heldItem = ITEM_NONE;
    EXPECT(!ValidateGrandCasinoParty());
    EXPECT_EQ(StringCompare(gStringVar1, COMPOUND_STRING("Kyogre, Groudon")), 0);
    ZeroMonData(&gPlayerParty[0]);
    EXPECT(!ValidateGrandCasinoParty());
    EXPECT(gSpecialVar_0x8007 && !gSpecialVar_0x8005 && !gSpecialVar_0x8006);
}

TEST("Frontier item clause checks entrants only and the Pyramid returns original items after a reorder")
{
    static const u8 order[] = {4, 2, 3, 1};
    static const u16 species[] = {SPECIES_PIKACHU, SPECIES_RAICHU, SPECIES_STARMIE, SPECIES_KINGDRA};
    for (u32 i = 0; i < ARRAY_COUNT(order); i++)
    {
        CreateMon(&gPlayerParty[i], species[i], 50, 31, FALSE, 0, OT_ID_PRESET, 1);
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = order[i];
    }
    gPlayerParty[0].box.heldItem = gPlayerParty[3].box.heldItem = ITEM_LEFTOVERS;
    gPlayerParty[2].box.heldItem = ITEM_FOCUS_SASH;
    EXPECT(FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, order, 3));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_TOWER, 0, order, 4));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_DOME, 0, order, 4));
    EXPECT(!FrontierRosterAllowed(FRONTIER_FACILITY_PIKE, 0, order, 4));
    EXPECT(FrontierRosterAllowed(FRONTIER_FACILITY_PYRAMID, 0, order, 4));
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_HELD_ITEMS;
    // Resetting immediately after the lobby save must not remove real items.
    gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_SAVING;
    gSpecialVar_0x8005 = FALSE;
    CallBattlePyramidFunction();
    EXPECT_EQ((u16)gPlayerParty[0].box.heldItem, ITEM_LEFTOVERS);
    gSaveBlock2Ptr->frontier.challengeStatus = 0;
    gSpecialVar_0x8005 = TRUE;
    CallBattlePyramidFunction();
    for (u32 i = 0; i < ARRAY_COUNT(order); i++)
    {
        EXPECT_EQ((u16)gPlayerParty[i].box.heldItem, ITEM_NONE);
        gPlayerParty[i].box.heldItem = ITEM_ORAN_BERRY;
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = i + 1;
    }
    gSpecialVar_0x8005 = FALSE;
    CallBattlePyramidFunction();
    EXPECT_EQ((u16)gPlayerParty[0].box.heldItem, ITEM_LEFTOVERS);
    EXPECT_EQ((u16)gPlayerParty[1].box.heldItem, ITEM_NONE);
    EXPECT_EQ((u16)gPlayerParty[2].box.heldItem, ITEM_FOCUS_SASH);
    EXPECT_EQ((u16)gPlayerParty[3].box.heldItem, ITEM_LEFTOVERS);
}

TEST("Frontier wagers resolve only once for the chosen facility and regulation")
{
    VarSet(VAR_FRONTIER_GAMBLER_SET_CHALLENGE, 8); // Older Palace wager
    VarSet(VAR_FRONTIER_GAMBLER_STATE, FRONTIER_GAMBLER_PLACED_BET);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_ARENA, FRONTIER_BRAIN_NOT_READY);
    EXPECT_EQ(VarGet(VAR_FRONTIER_GAMBLER_STATE), FRONTIER_GAMBLER_PLACED_BET);
    AwardPreparedFrontierClear(FRONTIER_FACILITY_PALACE, FRONTIER_BRAIN_NOT_READY);
    ResetPreparedFrontierStreak(FRONTIER_FACILITY_PALACE);
    EXPECT_EQ(VarGet(VAR_FRONTIER_GAMBLER_STATE), FRONTIER_GAMBLER_WON);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.battlePoints, 15);
    VarSet(VAR_FRONTIER_GAMBLER_SET_CHALLENGE, FRONTIER_GAMBLER_CHALLENGE_COUNT);
    VarSet(VAR_FRONTIER_GAMBLER_STATE, FRONTIER_GAMBLER_PLACED_BET);
    ResolveFrontierWager(FRONTIER_FACILITY_TOWER, FRONTIER_MODE_MULTIS, TRUE);
    EXPECT_EQ(VarGet(VAR_FRONTIER_GAMBLER_STATE), FRONTIER_GAMBLER_PLACED_BET);
    ResolveFrontierWager(FRONTIER_FACILITY_TOWER, FRONTIER_MULTI_RESTRICTED, FALSE);
    EXPECT_EQ(VarGet(VAR_FRONTIER_GAMBLER_STATE), FRONTIER_GAMBLER_LOST);
}

TEST("Frontier point targets use actual streak units and Factory offers stay legal")
{
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    EXPECT_EQ(FrontierPointTarget(FRONTIER_FACILITY_TOWER, 0), 14);
    EXPECT_EQ(FrontierPointTarget(FRONTIER_FACILITY_TOWER, 15), 36);
    EXPECT_EQ(FrontierPointTarget(FRONTIER_FACILITY_DOME, 3), 36);
    EXPECT_EQ(FrontierPointTarget(FRONTIER_FACILITY_FACTORY, 49), 36);
    EXPECT_EQ(FrontierPointTarget(FRONTIER_FACILITY_FACTORY, MAX_STREAK), 36);
    u32 total[2] = {0};
    for (u32 late = 0; late < 2; late++)
    {
        for (u32 board = 0; board < 8; board++)
        {
            u16 offers[PARTY_SIZE];
            for (u32 i = 0; i < PARTY_SIZE; i++)
            {
                u32 id = ChooseFactoryRentalSet(board % 2, offers, i, FrontierPointTarget(FRONTIER_FACILITY_FACTORY, late * 49));
                EXPECT(id < count);
                offers[i] = id;
                total[late] += sets[id].draftPoints;
                EXPECT(FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, board % 2, sets[id].species));
                for (u32 j = 0; j < i; j++)
                {
                    EXPECT_NE(SpeciesToNationalPokedexNum(sets[offers[j]].species), SpeciesToNationalPokedexNum(sets[id].species));
                    EXPECT(!sets[id].heldItem || sets[id].heldItem != sets[offers[j]].heldItem);
                }
            }
        }
    }
    EXPECT(total[1] > total[0] + 10 * PARTY_SIZE * 8);
}

TEST("Frontier Tower and Dome payouts increase and the fourth Tower clear awards the Winning Ribbon")
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    SetUpFrontierBrain(FRONTIER_FACILITY_DOME);
    frontier->domeWinStreaks[0][FRONTIER_LVL_50] = 1;
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_GIVE_BATTLE_POINTS;
    CallFrontierUtilFunc();
    EXPECT_EQ(frontier->battlePoints, 5);
    SetUpFrontierBrain(FRONTIER_FACILITY_TOWER);
    frontier->towerWinStreaks[0][FRONTIER_LVL_50] = 4;
    CallFrontierUtilFunc();
    EXPECT_EQ(frontier->battlePoints, 9);
    for (u32 i = 0; i < FRONTIER_ROSTER_SIZE; i++)
    {
        frontier->selectedPartyMons[i] = i + 1;
        CreateMon(GetSavedPlayerPartyMon(i), SPECIES_PIKACHU, 50, 31, FALSE, 0, OT_ID_PRESET, 1);
    }
    gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_GIVE_RIBBONS;
    frontier->towerWinStreaks[0][FRONTIER_LVL_50] = 12;
    CallBattleTowerFunc();
    EXPECT(!gSpecialVar_Result);
    frontier->towerWinStreaks[0][FRONTIER_LVL_50] = 16;
    CallBattleTowerFunc();
    EXPECT(gSpecialVar_Result);
    for (u32 i = 0; i < FRONTIER_ROSTER_SIZE; i++)
        EXPECT(GetMonData(GetSavedPlayerPartyMon(i), MON_DATA_WINNING_RIBBON));
    CallBattleTowerFunc();
    EXPECT(!gSpecialVar_Result);
}

TEST("Frontier Gold unlocks each visiting Brain only outside the home facility")
{
    static const u16 pics[] = {
        TRAINER_PIC_SALON_MAIDEN_ANABEL, TRAINER_PIC_DOME_ACE_TUCKER, TRAINER_PIC_PALACE_MAVEN_SPENSER,
        TRAINER_PIC_ARENA_TYCOON_GRETA, TRAINER_PIC_FACTORY_HEAD_NOLAND, TRAINER_PIC_PIKE_QUEEN_LUCY,
        TRAINER_PIC_PYRAMID_KING_BRANDON,
    };
    static const u16 graphics[] = {
        OBJ_EVENT_GFX_ANABEL, OBJ_EVENT_GFX_TUCKER, OBJ_EVENT_GFX_SPENSER, OBJ_EVENT_GFX_GRETA,
        OBJ_EVENT_GFX_NOLAND, OBJ_EVENT_GFX_LUCY, OBJ_EVENT_GFX_BRANDON,
    };
    u32 regular = GetFrontierFacilityTrainerCount() - NUM_FRONTIER_FACILITIES - 1; // One rival per save.
    EXPECT(!IsFrontierTrainerId(TRAINER_FRONTIER_BRAIN));
    EXPECT(!IsFrontierTrainerId(TRAINER_RECORD_MIXING_FRIEND));
    u32 guest = 0;
    for (u32 i = 0; i < NUM_FRONTIER_FACILITIES; i++)
        PARAMETRIZE { guest = i; }
    {
        FlagSet(FLAG_SYS_TOWER_SILVER + 2 * guest);
        EXPECT_EQ(GetFrontierOpponentCount(FRONTIER_FACILITY_TOWER), regular);
        FlagSet(FLAG_SYS_TOWER_GOLD + 2 * guest);
        for (u32 host = 0; host < NUM_FRONTIER_FACILITIES; host++)
        {
            SetUpFrontierBrain(host);
            EXPECT_EQ(GetFrontierOpponentCount(host), regular + (host != guest));
            if (host == guest)
                continue;
            u16 id = GetFrontierOpponentId(host, regular);
            EXPECT_NE(id, TRAINER_FRONTIER_BRAIN);
            EXPECT_EQ(GetFrontierTrainerFrontSpriteId(id), pics[guest]);
            EXPECT_EQ(GetBattleFacilityTrainerGfxId(id), graphics[guest]);
            EXPECT_EQ(GetFrontierTrainerProfileId(id), regular + 1 + guest);
            u16 set = ChooseFrontierTrainerSet(id, NULL, 0);
            EXPECT(FrontierSpeciesAllowed(host, FRONTIER_MODE_SINGLES, gCustomBattleFrontierMons[set].species));
        }
        FlagClear(FLAG_SYS_TOWER_GOLD + 2 * guest);
    }
}

TEST("Frontier draws unique trainer IDs without using record-mixing slots")
{
    u32 regular = GetFrontierFacilityTrainerCount() - NUM_FRONTIER_FACILITIES - 1; // One rival per save.
    for (u32 guest = 0; guest < NUM_FRONTIER_FACILITIES; guest++)
        FlagSet(FLAG_SYS_TOWER_GOLD + 2 * guest);
    u32 host = 0;
    for (u32 i = 0; i < NUM_FRONTIER_FACILITIES; i++)
        PARAMETRIZE { host = i; }
    {
        EXPECT_EQ(GetFrontierOpponentCount(host), regular + NUM_FRONTIER_FACILITIES - 1);
        u16 prior[8];
        for (u32 i = 0; i < ARRAY_COUNT(prior); i++)
        {
            prior[i] = DrawFrontierOpponent(host, prior, i);
            for (u32 j = 0; j < i; j++)
                EXPECT_NE(prior[i], prior[j]);
        }
    }
}

TEST("Frontier Shield eligibility uses the best streak even after starting over")
{
    SetUpFrontierBrain(FRONTIER_FACILITY_TOWER);
    for (u32 mode = 0; mode <= FRONTIER_MULTI_RESTRICTED; mode++)
    {
        VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
        gSaveBlock2Ptr->frontier.towerRecordWinStreaks[mode][FRONTIER_LVL_50] = 64;
        gSaveBlock2Ptr->frontier.towerWinStreaks[mode][FRONTIER_LVL_50] = 1;
        gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_GET_DATA;
        gSpecialVar_0x8005 = TOWER_DATA_BEST_WIN_STREAK;
        CallBattleTowerFunc();
        EXPECT_EQ(gSpecialVar_Result, 64);
        gSpecialVar_0x8005 = TOWER_DATA_WIN_STREAK;
        CallBattleTowerFunc();
        EXPECT_EQ(gSpecialVar_Result, 1);
    }
}
