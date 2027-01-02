#include "global.h"
#include "gpu_regs.h"
#include "battle.h"
#include "battle_tower.h"
#include "battle_pyramid.h"
#include "battle_factory.h"
#include "battle_pike.h"
#include "constants/battle_factory.h"
#include "constants/battle_pike.h"
#include "constants/battle_pyramid.h"
#include "constants/event_object_movement.h"
#include "constants/frontier_util.h"
#include "constants/trainer_types.h"
#include "event_scripts.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "frontier_util.h"
#include "scanline_effect.h"
#include "trainer_see.h"
#include "constants/battle_dome.h"
#include "constants/battle_ai.h"
#include "constants/battle_tower.h"
#include "constants/battle_partner.h"
#include "constants/opponents.h"
#include "pokeball.h"
#include "field_message_box.h"
#include "battle_dome.h"
extern void ChoosePartyForBattleFrontier(void);
#include "bxpy.h"
#include "bxpy_ai.h"
extern struct BXPYState *sBXPYState;
extern void Task_BXPY_PartySelection(u8);
extern void Task_HandleMonMenu(u8);
#include "battle_controllers.h"
#include "data.h"
#include "battle_main.h"
#include "battle_util.h"
#include "battle_setup.h"
#include "event_data.h"
#include "party_menu.h"
#include "constants/region_map_sections.h"
#include "frontier_facility.h"
#include "frontier_pics.h"
#include "task.h"
#include "event_object_movement.h"
#include "field_screen_effect.h"
#include "grand_casino.h"
#include "frontier_rest.h"
#include "save.h"
#include "constants/script_menu.h"
#include "load_save.h"
#include "main.h"
#include "m4a.h"
#include "menu.h"
#include "new_game.h"
#include "nuzlocke.h"
#include "overworld.h"
#include "palette.h"
#include "constants/rgb.h"
#include "pokemon.h"
#include "random.h"
#include "script.h"
#include "string_util.h"
#include "constants/maps.h"
#include "constants/songs.h"
#include "constants/tms_hms.h"
#include "constants/layouts.h"
#include "wild_encounter.h"
#include "constants/battle_script_commands.h"

// Drive the real board without duplicating its private layout.
#include "../src/draft_house.c"
#include "link.h"
#include "daycare.h"
#include "pokemon_storage_system.h"
#include "swsh_storage_system.h"

extern const u8 RustboroCity_House1_EventScript_Trader[];
extern const u8 Common_EventScript_WonderTrader[];
extern const u8 MauvilleCity_EventScript_RolloutTutor[];
extern const u8 LilycoveCity_MoveDeletersHouse_EventScript_ChooseMonAndMoveToForget[];
extern const u8 Route117_PokemonDayCare_EventScript_GiveMonToRaise[];

extern void HandleTurnActionSelectionState(void);
extern void HandleInputChooseAction(u32);
extern void PlayerHandleYesNoInput(u32);
extern void HandleEndTurn_BattleLost(void);
extern bool16 IsGrandCasinoActive(void);

// Exercise the actual move replacement screen with a normal move and every HM.
#define HM_MOVE(name) MOVE_##name,
static const u16 sMovesToReplace[] = {MOVE_GROWL, FOREACH_HM(HM_MOVE)};
#undef HM_MOVE

enum
{
    CASINO_CLEAR_1,
    CASINO_CLEAR_2,
    CASINO_SILVER,
    CASINO_CLEAR_4,
    CASINO_CLEAR_5,
    CASINO_GOLD,
    CASINO_FORFEIT,
    DRAFT_LOSS,
    DRAFT_CLEAR_1,
    DRAFT_SILVER,
    DRAFT_CLEAR_3,
    DRAFT_GOLD,
    TOWER_SIGNUP,
    MULTI_SIGNUP,
    PYRAMID_SIGNUP,
    TOWER_MATCH,
    DOME_MATCH,
    TOWER_MULTI,
    TOWER_RESTRICTED_MULTI,
    PIKE_INJURED,
    PIKE_DOUBLE,
    PIKE_BRAIN,
    FACTORY_MATCH,
    PYRAMID_MATCH,
    STEVEN_MULTI,
    PIKE_WILD,
    PYRAMID_WILD,
    PIKE_WALK,
    PYRAMID_WALK,
    PYRAMID_FLOOR,
    PC_TRADE,
    PC_WONDER_EGG,
    PC_WONDER_CANCEL,
    PC_WONDER,
    PARTY_WONDER,
    PC_TUTOR,
    PC_TUTOR_REPLACE,
    PC_TUTOR_REPLACE_LAST = PC_TUTOR_REPLACE + ARRAY_COUNT(sMovesToReplace) - 1,
    PC_TUTOR_DUPLICATE,
    PC_DELETE,
    PC_DAYCARE,
    PC_EVOLVE,
    CASE_COUNT,
};

static struct
{
    u32 ready, frame, age, boardVisits, summaryLeft;
    u8 restMenuFrames, rests;
    struct FrontierRest rest;
    struct Pokemon draftedParty[PARTY_SIZE];
    struct FrontierProgress beforeMatch;
    u16 lastMap;
    u8 caseId, checked, bouts, backCase, backStep, draftPageStep;
    bool8 draftComplete, testedBoardBack, testedCpuBack, testedMenuBack;
    u16 draftSets[DRAFT_HOUSE_TOTAL_PICKS];
    u8 draftSlots[DRAFT_HOUSE_TOTAL_PICKS];
    bool8 entered, active, summaryDone, runChosen;
    bool8 previewIn, previewOut, checkingIntro, battleFade;
    bool8 checkedTrainers;
    u8 introBalls;
    bool8 visitedCorridor, visitedBattleRoom;
    struct Pokemon playerParty[PARTY_SIZE];
    struct BoxPokemon tradeOffer;
    bool8 sawTradePrompt;
    const struct SongHeader *previewSong;
    u32 previewClock;
} probe;
#define MMIO16(addr) (*(volatile u16 *)(addr))

static void Log(const char *s)
{
    volatile char *out = (volatile char *)0x4fff600;
    while (*s) *out++ = *s++;
    *out = 0;
    MMIO16(0x4fff700) = 0x103;
}

static void Hex(unsigned value)
{
    char str[9];
    for (int i = 7; i >= 0; i--)
    {
        str[i] = "0123456789ABCDEF"[value & 15];
        value >>= 4;
    }
    str[8] = 0;
    Log(str);
}

static void Done(unsigned status)
{
    static const char *const failures[] =
    {
        [10] = "Facility timeout",
        [11] = "Expected level 50 prepared doubles with four per side",
        [12] = "Party changed after battle",
        [13] = "Casino quit did not register as a forfeit",
        [14] = "Party changed after facility exit",
        [15] = "Casino record or symbol missing",
        [16] = "Draft record, payout or symbol missing",
        [17] = "Incorrect Frontier corridor, battle room or return desk",
        [20] = "Storage timeout",
        [21] = "Evolution stone was not consumed",
        [22] = "PC action changed the party",
        [23] = "NPC trade failed",
        [24] = "Tutor did not fill empty slot",
        [25] = "Move Deleter did not compact moves",
        [26] = "Day Care deposit failed",
        [27] = "Tutor replacement failed",
        [28] = "Tutor taught a duplicate move",
        [29] = "PC buffered navigation failed",
        [30] = "Incomplete preview roster",
        [31] = "Wrong selected party or lead",
        [32] = "Wrong game count or match result",
        [33] = "Expected six visible Pokémon on the Dome card",
        [34] = "Could not register Frontier roster",
        [35] = "Pike damage or original slots not preserved",
        [36] = "Tower Multi partner or opponent preview mismatch",
        [37] = "Frontier wild encounter did not send out a pair with the full party",
        [38] = "Incorrect Frontier match or Brain counters",
        [39] = "Wrong final opponent or drafted roster",
        [40] = "Wager did not settle on the final result",
        [41] = "Specialist generated an illegal team",
        [42] = "Salon visitor, dialogue or team mismatch",
        [43] = "Wrong preview badge or field status",
        [44] = "B failed to undo the first preview pick",
        [45] = "Draft did not finish with six unique picks per trainer and 24 unclaimed slots",
        [46] = "Draft page navigation or third-page selection failed",
        [47] = "Tournament did not retain the drafted sets and original slots",
        [48] = "B exited the draft or failed to close the pick menu",
        [49] = "Wrong Battle Casino map music",
        [50] = "Wrong Battle Palace map music",
        [51] = "Draft board did not retain the Battle Palace theme",
        [52] = "Rest offered outside a completed round",
        [53] = "Suspended challenge did not load from Flash",
        [54] = "Suspended opponents or drafted builds changed",
        [55] = "Unexpected number of rest opportunities",
        [56] = "Incorrect Silver or Gold host introduction",
        [57] = "Pyramid trainer approach or floor timeout",
        [58] = "Pyramid trainer or team mismatch",
        [59] = "Pyramid vision lost during floor popup",
        [60] = "Pyramid trainer flag leaked, missed or repeated",
        [61] = "Unexpected Frontier AI flags",
        [62] = "Pyramid did not restore party after loss",
        [63] = "Pyramid floor trainer received an item",
        [64] = "Brandon lost a held item",
        [65] = "Invalid trainer draw or rental offer",
        [66] = "Facility knockout triggered Hardcore Nuzlocke death rules",
        [67] = "Preview handoff was not black",
        [68] = "Missing preview fade",
        [69] = "Tower Multi scrolled the dialogue or used unloaded partner graphics",
        [70] = "Preview sprites disabled",
        [71] = "Missing fade from black into battle",
        [72] = "Wrong Multi intro portraits",
        [73] = "Wrong send-out ball palette",
        [74] = "Incomplete Multi intro",
        [75] = "Steven battle timed out",
        [76] = "Wonder Trade changed the wrong slot or accepted a rejected offer",
        [77] = "Invalid Wonder Trade result",
        [78] = "Wonder Trade did not survive save and reload",
        [79] = "Wonder Trade family missing from Nuzlocke species clause",
        [80] = "BXPY changed or restarted background music",
    };
    if (status == 0)
#ifdef FRONTIER_AUDIT
        Log("Specialist audit passed");
#else
        Log("Frontier playthrough passed");
#endif
    else
    {
        Log(status < ARRAY_COUNT(failures) ? failures[status] : "Wrong preview weather or field status");
        Log("Failed case and status");
        Hex(probe.caseId);
        Hex(status);
    }
    register unsigned r0 asm("r0") = status;
    asm volatile("swi 3" : : "r"(r0) : "memory");
    for (;;) {}
}

// Use each live battle's flags and actual party layout, including Multi gaps.
// Check the wipe predicate without ever invoking the save reset path.
static void CheckFacilityKnockouts(void)
{
    u16 hp[PARTY_SIZE], species[PARTY_SIZE], items[PARTY_SIZE];
    u8 mode = gSaveBlock3Ptr->nuzlockeMode;
    u8 style = gSaveBlock2Ptr->optionsBattleStyle;
    SetHardcoreNuzlockeEnabled(TRUE);
    StartHardcoreNuzlocke();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        hp[i] = gPlayerParty[i].hp;
        species[i] = gPlayerParty[i].box.species;
        items[i] = gPlayerParty[i].box.heldItem;
        gPlayerParty[i].hp = 0;
    }
    if (!IsHardcoreNuzlockeStarted() || HardcoreNuzlockePartyWiped())
    {
        Log("Unexpected wipe or inactive Hardcore Nuzlocke");
        Hex(gBattleTypeFlags);
        Done(66);
    }
    HardcoreNuzlockeDeleteFaintedPartyMons();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (species[i] != gPlayerParty[i].box.species || items[i] != gPlayerParty[i].box.heldItem)
        {
            Log("Party slot changed during knockout cleanup");
            Hex(i);
            Done(66);
        }
        if (species[i] == SPECIES_NONE && hp[i])
            Log("Empty party slot already had HP before knockout check");
        gPlayerParty[i].hp = hp[i];
    }
    gSaveBlock3Ptr->nuzlockeMode = mode;
    gSaveBlock2Ptr->optionsBattleStyle = style;
}

// Exercise both B paths in the first preview of each challenge. The rest of
// the playthrough must still reach the battle with the requested lead.
static bool32 CheckPreviewBack(u32 selected)
{
    if (probe.backCase != probe.caseId)
    {
        probe.backCase = probe.caseId;
        probe.backStep = 0;
    }
    if (probe.backStep == 0 || (probe.backStep == 1 && selected == 1))
    {
        probe.backStep++;
        return TRUE;
    }
    if (probe.backStep == 2)
    {
        if (selected != 0)
            Done(44);
        probe.backStep++;
    }
    return FALSE;
}

static bool32 IsCasino(void)
{
    return probe.caseId <= CASINO_FORFEIT;
}

// Use the actual menu, saving, map reload and resume scripts. Only bypass
// the title screen, so the probe can compare the two sides of the reset.
extern bool8 __real_ScriptMenu_Multichoice(u8, u8, u8, bool8);
bool8 __wrap_ScriptMenu_Multichoice(u8 left, u8 top, u8 id, bool8 ignoreB)
{
    bool8 opened = __real_ScriptMenu_Multichoice(left, top, id, ignoreB);
    if (opened && id == MULTI_FRONTIER_INTERMISSION
     && (probe.caseId == CASINO_SILVER || probe.caseId == DRAFT_SILVER))
    {
        memset(&probe.rest, 0, sizeof(probe.rest));
        if (IsCasino())
        {
            if (!StoreCasinoRest(&probe.rest) || probe.rest.casino.round != probe.rests + 1)
                Done(52);
        }
        else
        {
            if (!StorePalaceRest(&probe.rest) || probe.rest.palace.roundSize != (4 >> probe.rests))
                Done(52);
            memcpy(probe.draftedParty, sDraftHouseGauntlet.draftParty, sizeof(probe.draftedParty));
        }
        probe.restMenuFrames = 16;
    }
    return opened;
}

static void ReloadFrontierRest(void)
{
    SetVBlankHBlankCallbacksToNull();
    memset(&sDraftHouseGauntlet, 0, sizeof(sDraftHouseGauntlet));
    ZeroPlayerPartyMons();
    if (LoadGameSave(SAVE_NORMAL) != SAVE_STATUS_OK || !HasFrontierRest() || !UseContinueGameWarp())
        Done(53);
    SetMainCallback2(CB2_ContinueSavedGame);
}

void __wrap_DoSoftReset(void)
{
    Log("Reloading suspended challenge");
    SetMainCallback2(ReloadFrontierRest);
}

extern bool16 __real_ResumeFrontierRest(void);
bool16 __wrap_ResumeFrontierRest(void)
{
    struct FrontierRest restored = {0};
    if (!__real_ResumeFrontierRest() || HasFrontierRest()
     || !(IsCasino() ? StoreCasinoRest(&restored) : StorePalaceRest(&restored))
     || memcmp(&restored, &probe.rest, sizeof(restored)) != 0
     || (!IsCasino() && memcmp(sDraftHouseGauntlet.draftParty, probe.draftedParty, sizeof(probe.draftedParty)) != 0))
        Done(54);
    probe.rests++;
    Log("Restored original challenge and all rosters");
    return TRUE;
}

static s16 LobbyDeskX(void)
{
    return IsCasino() ? 7 : probe.caseId == DRAFT_LOSS ? 5 : 19;
}

static void GoToLobby(void)
{
    u16 map = IsCasino() ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY : MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY;
    probe.visitedCorridor = probe.visitedBattleRoom = FALSE;
    SetWarpDestination(MAP_GROUP(map), MAP_NUM(map), -1, LobbyDeskX(), IsCasino() ? 8 : 7);
    WarpIntoMap();
    ResetInitialPlayerAvatarState();
    gFieldCallback = FieldCB_DefaultWarpExit;
    SetMainCallback2(CB2_LoadMap);
}

// Linker wrapping supplies fixtures only during this startup check.
extern const struct Trainer *__real_GetPreparedFrontierTrainer(void);
static const struct Trainer *sWeatherTrainer;

const struct Trainer *__wrap_GetPreparedFrontierTrainer(void)
{
    return sWeatherTrainer ? sWeatherTrainer : __real_GetPreparedFrontierTrainer();
}

static void CheckPreviewWeather(void)
{
    static const u8 weather[] = { WEATHER_RAIN, WEATHER_DROUGHT, WEATHER_SANDSTORM, WEATHER_TRAINER_SNOW, WEATHER_TRAINER_HAIL, WEATHER_FOG_HORIZONTAL };
    static const u32 expected[] = { B_WEATHER_RAIN_NORMAL, B_WEATHER_SUN_NORMAL, B_WEATHER_SANDSTORM, B_WEATHER_SNOW, B_WEATHER_HAIL, B_WEATHER_FOG };
    struct Trainer trainer = { .startingStatus = STARTING_STATUS_TRICK_ROOM };
    u32 flags = gBattleTypeFlags;
    u16 opponent = TRAINER_BATTLE_PARAM.opponentA;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_PREPARED_FACILITY;
    sWeatherTrainer = &trainer;
    for (u32 i = 0; i < ARRAY_COUNT(weather) * 2; i++)
    {
        u32 index = i / 2;
        trainer.startingWeather = weather[index] | ((i % 2) ? WEATHER_TRAINER_TEMPORARY : 0);
        if (!BXPY_SetupAIData() || gBattleWeather != expected[index] || !(gFieldStatuses & STATUS_FIELD_TRICK_ROOM))
            Done(30 + i);
        gBattleWeather = B_WEATHER_NONE;
        if (!ApplyStartingWeather(FALSE) || gBattleWeather != expected[index]
         || gWishFutureKnock.weatherDuration != ((i % 2) ? 5 : 0)
         || gBattleCommunication[MULTISTRING_CHOOSER] != weather[index])
            Done(50 + i);
        gWishFutureKnock.weatherDuration = 0;
        BXPY_ClearAIData();
    }
    sWeatherTrainer = NULL;
    TRAINER_BATTLE_PARAM.opponentA = opponent;
    gBattleTypeFlags = flags;
    Log("Trainer preview weather passed");
}


#ifdef FRONTIER_AUDIT
// Run the production picker in the emulator. Report counts, not simulated wins.
// Each line is one six-mon team, keyed by profile and point target.
static void AuditSpecialists(void)
{
    const u32 tower = FRONTIER_FACILITY_TOWER;
    SeedRng(444);
    VarSet(VAR_FRONTIER_FACILITY, tower);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    u32 count = GetFrontierOpponentCount(tower);
    for (u32 i = 0; i < count; i++)
    {
        u16 trainer = GetFrontierOpponentId(tower, i);
        u32 profile = GetFrontierTrainerProfileId(trainer);
        u32 specialty = gFrontierTrainers[profile].specialty;
        if (!specialty)
            continue;
        for (u32 run = 0; run < 12; run++)
        {
            u16 picks[PARTY_SIZE];
            u32 points = 0, matches = 0, supports = 0, needs = 0, fields = 0;
            u32 benefits = 0, repeated = 0;
            u32 streak = run % 3 == 0 ? 0 : run % 3 == 1 ? 8 : 15;
            gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][FRONTIER_LVL_50] = streak;
            for (u32 n = 0; n < PARTY_SIZE; n++)
            {
                u16 id = ChooseFrontierTrainerSet(trainer, picks, n);
                const struct TrainerMon *mon = &gCustomBattleFrontierMons[id];
                if (!IsFrontierSetUnique(id, picks, n) || !FrontierSpeciesAllowed(tower, FRONTIER_MODE_SINGLES, mon->species))
                    Done(41);
                picks[n] = id;
                struct DraftHouseMonProfile member = GetDraftHouseMonProfile(mon);
                matches += (member.types & specialty) != 0;
                points += mon->draftPoints;
                supports |= CoreEnabler(mon->species, mon->ability);
                needs |= CorePayoff(mon->species, mon->ability);
                fields |= member.pairs.enablers;
                repeated |= benefits & WeatherBenefit(mon);
                benefits |= WeatherBenefit(mon);
            }
            Log("Specialist");
            Hex((profile << 16) | (FrontierPointTarget(tower, streak) << 8) | matches);
            Hex((points << 16) | ((needs & ~supports) != 0)
                | ((__builtin_popcount(fields & DRAFT_WEATHER_STYLES) > 1) << 1)
                | ((__builtin_popcount(fields & DRAFT_TERRAIN_STYLES) > 1) << 2)
                | (((repeated & ~fields) != 0) << 3));
            for (u32 n = 0; n < PARTY_SIZE; n += 2)
                Hex((picks[n] << 16) | picks[n + 1]);
        }
    }
    Done(0);
}
#endif

void FrontierTestInit(void)
{
    MMIO16(0x4fff780) = 0xc0de;
    memset(&probe, 0, sizeof(probe));
    probe.ready = 0xFACE0812;
    SetSaveBlocksPointers(0);
    Sav2_ClearSetDefault();
    NewGameInitData();
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_FAST;
    gSaveBlock2Ptr->playerName[0] = 0xBB;
    gSaveBlock2Ptr->playerName[1] = EOS;
    const u16 roster[] = {SPECIES_PIKACHU, SPECIES_WAILORD, SPECIES_KINGDRA, SPECIES_ARMALDO, SPECIES_SWAMPERT, SPECIES_TORKOAL};
    const u16 items[] = {ITEM_LIGHT_BALL, ITEM_LEFTOVERS, ITEM_CHOICE_SPECS, ITEM_ASSAULT_VEST, ITEM_SITRUS_BERRY, ITEM_CHARCOAL};
    for (unsigned i = 0; i < PARTY_SIZE; i++)
    {
        CreateMon(&gPlayerParty[i], roster[i], 64, 20, FALSE, 0, OT_ID_PRESET, 1);
        SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &items[i]);
    }
    gPlayerPartyCount = PARTY_SIZE;
    memcpy(probe.playerParty, gPlayerParty, sizeof(probe.playerParty));
#ifdef FRONTIER_AUDIT
    AuditSpecialists();
#endif
    Log("Begin facility playthrough");
    CheckPreviewWeather();
    GoToLobby();
}

static void CheckCompleteDraft(void)
{
    bool8 used[DRAFT_HOUSE_BOARD_CAPACITY] = {0};
    u8 counts[DRAFT_HOUSE_ORDER_SLOTS] = {0};
    u32 unclaimed = 0;

    if (sDraftHouse->pickCount != 48 || GetActiveDraftHouseSlot() != DRAFT_HOUSE_ORDER_SLOTS)
        Done(45);
    for (u32 i = 0; i < sDraftHouse->pickCount; i++)
    {
        u32 slot = sDraftHouse->picks[i].slotId;
        if (slot >= ARRAY_COUNT(used) || used[slot] || !sDraftHouse->picked[slot])
            Done(45);
        used[slot] = TRUE;
        probe.draftSlots[i] = slot;
        probe.draftSets[i] = sDraftHouse->boardMons[slot];

        u32 round = i / DRAFT_HOUSE_ORDER_SLOTS;
        u32 seat = GetDraftHouseRoundSlot(round, i % DRAFT_HOUSE_ORDER_SLOTS);
        counts[seat]++;
        if (seat == sDraftHouse->playerDraftSlot)
        {
            if (round == 0 && slot / DRAFT_HOUSE_MONS_PER_PAGE != 2)
                Done(46);
            if (GetMonData(&sDraftHouse->draftParty[round], MON_DATA_SPECIES) != gCustomBattleFrontierMons[probe.draftSets[i]].species)
                Done(45);
        }
    }
    for (u32 i = 0; i < ARRAY_COUNT(counts); i++)
        if (counts[i] != PARTY_SIZE)
            Done(45);
    for (u32 i = 0; i < ARRAY_COUNT(used); i++)
        if (!sDraftHouse->picked[i])
            unclaimed++;
    if (unclaimed != 24)
        Done(45);
    if (!probe.testedCpuBack || !probe.testedBoardBack || !probe.testedMenuBack)
        Done(48);
    probe.draftComplete = TRUE;
    Log("Draft passed with 48 picks and 24 unclaimed slots");
}

static unsigned InputDraft(void)
{
    if (gPaletteFade.active || sDraftHouse->transition != DRAFT_HOUSE_STAY)
        return 0;
    // B must not abort either the player or the CPU turn.
    if (!probe.testedCpuBack && GetActiveDraftHouseSlot() != sDraftHouse->playerDraftSlot)
    {
        probe.testedCpuBack = TRUE;
        return B_BUTTON;
    }
    unsigned pick = sDraftHouse->pickCount % DRAFT_HOUSE_ORDER_SLOTS;
    if (sDraftHouse->pickCount / DRAFT_HOUSE_ORDER_SLOTS % 2)
        pick = DRAFT_HOUSE_ORDER_SLOTS - 1 - pick;
    if (pick != sDraftHouse->playerDraftSlot || sDraftHouse->cpuPhase == DRAFT_HOUSE_CPU_SHOWING_PICK)
        return 0;
    if (!probe.testedBoardBack)
    {
        probe.testedBoardBack = TRUE;
        return B_BUTTON;
    }
    // Test wraparound in both directions, then inspect and draft a third-page set.
    static const u8 pages[] = {0, 2, 0, 1, 2};
    if (probe.draftPageStep < ARRAY_COUNT(pages))
    {
        if (!probe.draftPageStep && sDraftHouse->page != 0)
            return R_BUTTON;
        if (sDraftHouse->page != pages[probe.draftPageStep++])
            Done(46);
        if (probe.draftPageStep < ARRAY_COUNT(pages))
            return probe.draftPageStep == 1 ? L_BUTTON : R_BUTTON;
    }
    if (sDraftHouse->menuOpen)
    {
        if (!probe.testedMenuBack)
        {
            probe.testedMenuBack = TRUE;
            return B_BUTTON;
        }
        if (!probe.summaryDone && probe.caseId == DRAFT_SILVER)
        {
            probe.summaryDone = 1;
            probe.summaryLeft = 0;
            Log("Draft opens set summary");
            return A_BUTTON;
        }
        return Menu_GetCursorPos() == 0 ? DPAD_DOWN : A_BUTTON;
    }
    unsigned cursor = sDraftHouse->cursorSlot;
    unsigned pageOffset = sDraftHouse->page * DRAFT_HOUSE_MONS_PER_PAGE;
    if (!sDraftHouse->picked[pageOffset + cursor])
        return A_BUTTON;
    for (unsigned slot = 0; slot < DRAFT_HOUSE_MONS_PER_PAGE; slot++)
    {
        if (sDraftHouse->picked[pageOffset + slot])
            continue;
        if (cursor / DRAFT_HOUSE_GRID_COLUMNS < slot / DRAFT_HOUSE_GRID_COLUMNS)
            return DPAD_DOWN;
        if (cursor / DRAFT_HOUSE_GRID_COLUMNS > slot / DRAFT_HOUSE_GRID_COLUMNS)
            return DPAD_UP;
        return cursor < slot ? DPAD_RIGHT : DPAD_LEFT;
    }
    return R_BUTTON;
}

static void CheckWonderTrade(void)
{
    bool32 party = probe.caseId == PARTY_WONDER;
    struct BoxPokemon *box = GetBoxedMonPtr(0, 0);
    if (probe.caseId != PC_WONDER && memcmp(box, &probe.tradeOffer, sizeof(*box)))
        Done(76);
    if (probe.caseId == PC_WONDER_EGG || probe.caseId == PC_WONDER_CANCEL)
    {
        if (gSpecialVar_0x8004 != PC_MON_CHOSEN || probe.sawTradePrompt != (probe.caseId == PC_WONDER_CANCEL))
            Done(76);
        return;
    }
    struct BoxPokemon received = party ? gPlayerParty[1].box : *box;
    u32 species = received.species;
    if (!species || species >= NUM_SPECIES || received.metLocation != METLOC_IN_GAME_TRADE
     || received.isEgg || received.otId == (party ? probe.playerParty[1].box.otId : probe.tradeOffer.otId)
     || !GetBoxMonData(&received, MON_DATA_MOVE1) || !GetBoxMonData(&received, MON_DATA_PP1)
     || GetAbilityBySpecies(species, received.abilityNum) == ABILITY_NONE
     || gSpeciesInfo[species].isMegaEvolution || gSpeciesInfo[species].isGigantamax)
    {
        Hex(species);
        Hex(received.metLocation);
        Hex(received.otId);
        Hex(gSpecialVar_0x8004);
        Hex(gSpecialVar_0x8005);
        Done(77);
    }
    if (HandleSavingData(SAVE_NORMAL) != SAVE_STATUS_OK || LoadGameSave(SAVE_NORMAL) != SAVE_STATUS_OK)
        Done(78);
    LoadPlayerParty();
    if (memcmp(&received, party ? &gPlayerParty[1].box : GetBoxedMonPtr(0, 0), sizeof(received)))
        Done(78);
    if (party)
    {
        // Remove the received Pokémon from the party so the live roster cannot
        // mask a missing entry in the saved species clause history.
        gPlayerParty[1] = probe.playerParty[1];
        if (!HardcoreNuzlockeIsSpeciesClauseDupe(species))
            Done(79);
        ResetHardcoreNuzlocke();
        Log("Wonder Trade family remembered after removal");
    }
    Log(party ? "Party Wonder Trade saved and reloaded" : "PC Wonder Trade saved and reloaded");
}

// Run the NPC scripts against a full party and verify the changes in box 1.
static u16 RunStorageCase(bool32 readyField)
{
    u8 slot = probe.caseId == PC_EVOLVE ? 2 : 0;
    struct BoxPokemon *box = GetBoxedMonPtr(0, slot);
    if (!probe.entered)
    {
        if (!readyField || probe.age < 100)
            return 0;
        probe.entered = TRUE;
        probe.summaryLeft = 0;
        probe.age = 0;
        Log("Begin storage case");
        Hex(probe.caseId);
        struct Pokemon mon;
        CreateMon(&mon, probe.caseId == PC_TRADE ? SPECIES_RALTS : SPECIES_PIKACHU, 64, 20, FALSE, 0, OT_ID_PLAYER_ID, 0);
        bool32 replacing = probe.caseId >= PC_TUTOR_REPLACE && probe.caseId <= PC_TUTOR_REPLACE_LAST;
        u16 firstMove = probe.caseId == PC_DELETE ? MOVE_SURF : MOVE_GROWL;
        if (replacing)
            firstMove = sMovesToReplace[probe.caseId - PC_TUTOR_REPLACE];
        SetMonMoveSlot(&mon, firstMove, 0);
        SetMonMoveSlot(&mon, MOVE_THUNDER_SHOCK, 1);
        SetMonMoveSlot(&mon, MOVE_QUICK_ATTACK, 2);
        SetMonMoveSlot(&mon, replacing ? MOVE_THUNDER_WAVE : MOVE_NONE, 3);
        if (probe.caseId == PC_TUTOR_DUPLICATE)
            SetMonMoveSlot(&mon, MOVE_COUNTER, 0);
        if (probe.caseId == PC_EVOLVE)
        {
            // Exercise both directions of the full-box scroll, then move
            // across the info panel boundary to the only eligible Pikachu.
            gSaveBlock2Ptr->optionsButtonMode = OPTIONS_BUTTON_MODE_LR;
            for (u32 i = 0; i < IN_BOX_COUNT; i++)
            {
                SetBoxMonAt(0, i, &gPlayerParty[1].box);
                SetBoxMonAt(1, i, &gPlayerParty[2].box);
            }
            u16 stone = ITEM_THUNDER_STONE;
            SetMonData(&mon, MON_DATA_HELD_ITEM, &stone);
        }
        if (probe.caseId == PC_WONDER_EGG)
            mon.box.isEgg = TRUE;
        SetBoxMonAt(0, slot, &mon.box);
        switch (probe.caseId)
        {
        case PC_TRADE:
            ScriptContext_SetupScript(RustboroCity_House1_EventScript_Trader);
            break;
        case PC_WONDER_EGG ... PARTY_WONDER:
            if (probe.caseId == PARTY_WONDER)
                SetHardcoreNuzlockeEnabled(TRUE);
            probe.tradeOffer = mon.box;
            probe.sawTradePrompt = FALSE;
            ScriptContext_SetupScript(Common_EventScript_WonderTrader);
            break;
        case PC_TUTOR:
        case PC_TUTOR_REPLACE ... PC_TUTOR_REPLACE_LAST:
        case PC_TUTOR_DUPLICATE:
            ScriptContext_SetupScript(MauvilleCity_EventScript_RolloutTutor);
            break;
        case PC_DELETE:
            ScriptContext_SetupScript(LilycoveCity_MoveDeletersHouse_EventScript_ChooseMonAndMoveToForget);
            break;
        case PC_DAYCARE:
            ScriptContext_SetupScript(Route117_PokemonDayCare_EventScript_GiveMonToRaise);
            break;
        case PC_EVOLVE:
            CleanupOverworldWindowsAndTilemaps();
            EnterPokeStorage_SwSh(0); // Move Pokemon
            break;
        }
        return 0;
    }
    if (probe.age > 5000)
    {
        Log("Storage timeout");
        Hex((uintptr_t)gMain.callback2);
        Hex(gSpecialVar_0x8004);
        Hex(gSpecialVar_0x8005);
        Done(20);
    }
    if (probe.caseId == PC_EVOLVE)
    {
        // Tap the next direction before each first animation completes.
        if (probe.age == 100)
            return START_BUTTON;
        if (probe.age == 110)
            return R_BUTTON;
        if (probe.age == 112)
            return L_BUTTON;
        if ((probe.age == 128 && StorageGetCurrentBox() != 1)
         || (probe.age == 142 && StorageGetCurrentBox() != 0))
            Done(29);
        if (probe.age == 145 || probe.age == 147)
            return DPAD_RIGHT;
        // Open the context menu, go past Summary, then choose Evolve.
        if (probe.age == 190 || probe.age == 210)
            return DPAD_DOWN;
        if (probe.age == 160 || (probe.age >= 230 && probe.age % 12 == 0 && GetBoxMonData(box, MON_DATA_SPECIES) != SPECIES_RAICHU))
            return A_BUTTON;
        if (GetBoxMonData(box, MON_DATA_SPECIES) != SPECIES_RAICHU || gPaletteFade.active || ++probe.summaryLeft < 60)
            return 0;
        if (GetBoxMonData(box, MON_DATA_HELD_ITEM) != ITEM_NONE)
            Done(21);
    }
    else if (!readyField || probe.age < (probe.caseId <= PARTY_WONDER ? 2600 : 1500) || ScriptContext_IsEnabled() || ArePlayerFieldControlsLocked())
    {
        // The NPC may finish before the observation window ends. Don't press
        // A again at an idle desk and accidentally start a second challenge.
        if ((readyField && !ArePlayerFieldControlsLocked()) || probe.age % 12)
            return 0;
        if (readyField && gSpecialVar_Result == 0xFF && probe.caseId >= PC_WONDER_EGG && probe.caseId <= PARTY_WONDER)
        {
            if (probe.caseId == PARTY_WONDER && !StringCompare(gStringVar4, COMPOUND_STRING("Choose a Pokémon from your PC?")))
                return B_BUTTON;
            if (!StringCompare(gStringVar4, COMPOUND_STRING("Are you sure you want to send it?")))
            {
                probe.sawTradePrompt = TRUE;
                if (probe.caseId == PC_WONDER_CANCEL)
                    return B_BUTTON;
            }
        }
        if (probe.caseId == PARTY_WONDER && FuncIsActiveTask(Task_HandleChooseMonInput) && gPartyMenu.slotId == 0)
            return DPAD_DOWN;
        if (probe.caseId == PC_DAYCARE && CountPokemonInDaycare(&gSaveBlock1Ptr->daycare))
            return B_BUTTON;
        return A_BUTTON;
    }
    if (probe.caseId >= PC_WONDER_EGG && probe.caseId <= PARTY_WONDER)
        CheckWonderTrade();
    if (memcmp(probe.playerParty, gPlayerParty, sizeof(probe.playerParty)) || gPlayerPartyCount != PARTY_SIZE)
        Done(22);
    if (probe.caseId == PC_TRADE && (!FlagGet(FLAG_RUSTBORO_NPC_TRADE_COMPLETED) || GetBoxMonData(box, MON_DATA_SPECIES) != SPECIES_SEEDOT))
    {
        Hex(FlagGet(FLAG_RUSTBORO_NPC_TRADE_COMPLETED));
        Hex(GetBoxMonData(box, MON_DATA_SPECIES));
        Hex(gSpecialVar_0x800A);
        Hex(gSpecialVar_0x800B);
        Done(23);
    }
    if (probe.caseId == PC_TUTOR && GetBoxMonData(box, MON_DATA_MOVE4) != MOVE_COUNTER)
        Done(24);
    if (probe.caseId >= PC_TUTOR_REPLACE && probe.caseId <= PC_TUTOR_REPLACE_LAST
     && (GetBoxMonData(box, MON_DATA_MOVE1) != MOVE_COUNTER || GetBoxMonData(box, MON_DATA_MOVE2) != MOVE_THUNDER_SHOCK
      || GetBoxMonData(box, MON_DATA_MOVE3) != MOVE_QUICK_ATTACK || GetBoxMonData(box, MON_DATA_MOVE4) != MOVE_THUNDER_WAVE))
        Done(27);
    if (probe.caseId == PC_TUTOR_REPLACE_LAST)
        Log("Tutor replaced a regular move and every HM");
    if (probe.caseId == PC_TUTOR_DUPLICATE && (GetBoxMonData(box, MON_DATA_MOVE4) != MOVE_NONE || GetBoxMonData(box, MON_DATA_MOVE1) != MOVE_COUNTER))
        Done(28);
    if (probe.caseId == PC_DELETE && (GetBoxMonData(box, MON_DATA_MOVE1) != MOVE_THUNDER_SHOCK || GetBoxMonData(box, MON_DATA_MOVE3) != MOVE_NONE))
        Done(25);
    if (probe.caseId == PC_DAYCARE && (GetBoxMonData(box, MON_DATA_SPECIES) || CountPokemonInDaycare(&gSaveBlock1Ptr->daycare) != 1))
        Done(26);
    Log("Storage case passed");
    probe.entered = probe.age = 0;
    if (++probe.caseId == CASE_COUNT)
        Done(0);
    return 0;
}

static u16 RunRegistrationCase(bool32 readyField)
{
    bool32 pyramid = probe.caseId == PYRAMID_SIGNUP;
    u32 facility = pyramid ? FRONTIER_FACILITY_PYRAMID : FRONTIER_FACILITY_TOWER;
    bool32 multi = probe.caseId == MULTI_SIGNUP;
    u32 mode = multi ? FRONTIER_MODE_MULTIS : FRONTIER_MODE_SINGLES;
    u32 size = FrontierBringSize(facility, mode);
    if (probe.age > 1600)
    {
        Hex(gPartyMenu.slotId);
        Hex(gSpecialVar_0x8005);
        for (unsigned i = 0; i < PARTY_SIZE; i++)
            Hex(gSelectedOrderFromParty[i]);
        Done(34);
    }
    if (!probe.entered)
    {
        if (!readyField || probe.age < 60)
            return 0;
        VarSet(VAR_FRONTIER_FACILITY, facility);
        VarSet(VAR_FRONTIER_BATTLE_MODE, mode);
        gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
        gSpecialVar_0x8004 = FRONTIER_LVL_50;
        gSpecialVar_0x8005 = size;
        probe.entered = TRUE;
        ChoosePartyForBattleFrontier();
        return 0;
    }
    if (readyField && probe.age > 100)
    {
        for (unsigned i = 0; i < PARTY_SIZE; i++)
            if (gSelectedOrderFromParty[i] != (i < size ? i + 1 : 0))
                Done(34);
        Log(pyramid ? "Registered four for the Pyramid" : multi ? "Registered three for Tower Multis" : "Registered six for the Tower");
        probe.entered = probe.age = 0;
        probe.caseId++;
        return 0;
    }
    if (probe.age < 100 || probe.frame % 12 || gPaletteFade.active)
        return 0;
    unsigned selected = 0;
    while (selected < size && gSelectedOrderFromParty[selected])
        selected++;
    if (selected == size)
        return START_BUTTON;
    return gPartyMenu.slotId == selected ? A_BUTTON : DPAD_DOWN;
}

// Exercise the same entry point as the room scripts. Force results only after
// the battle engine has accepted the real BXPY choices and opened the turn.
static u16 RunMatchCase(bool32 readyField)
{
    bool32 dome = probe.caseId == DOME_MATCH;
    bool32 restrictedMulti = probe.caseId == TOWER_RESTRICTED_MULTI;
    bool32 multi = probe.caseId == TOWER_MULTI || restrictedMulti;
    bool32 tower = probe.caseId == TOWER_MATCH || multi;
    bool32 factory = probe.caseId == FACTORY_MATCH;
    bool32 summit = probe.caseId == PYRAMID_MATCH;
    bool32 injured = probe.caseId == PIKE_INJURED;
    bool32 lucy = probe.caseId == PIKE_BRAIN;
    unsigned pick = multi ? 2 : (injured || probe.caseId == PIKE_DOUBLE) ? 3 : 4;
    unsigned bring = multi ? 3 : factory || summit ? 4 : 6;
    if (probe.age > 8500)
    {
        Hex(probe.bouts);
        Hex((uintptr_t)gMain.callback2);
        Hex((uintptr_t)gBattleMainFunc);
        Done(10);
    }
    if (dome && probe.entered && probe.summaryDone)
    {
        if (probe.age < 165)
            return 0;
        if (probe.age == 165)
        {
            unsigned icons = 0;
            for (u32 i = 0; i < MAX_SPRITES; ++i)
            {
                const struct Sprite *sprite = &gSprites[i];
                if (sprite->inUse && !sprite->invisible && sprite->x >= 96 && sprite->x <= 208
                 && sprite->y >= 34 && sprite->y <= 86)
                    icons++;
            }
            if (icons != 6)
                Done(33);
            Log("Dome card shows six icons");
        }
        if (!readyField)
            return probe.frame % 12 == 0 ? B_BUTTON : 0;
        probe.summaryDone = FALSE;
        gSpecialVar_0x8004 = BATTLE_DOME_FUNC_INIT_OPPONENT_PARTY;
        CallBattleDomeFunction();
        gSpecialVar_0x8004 = SPECIAL_BATTLE_DOME;
        DoSpecialTrainerBattle();
        return 0;
    }
    if (!probe.entered)
    {
        if (!readyField || probe.age < 60)
            return 0;
        Log("Starting Frontier match");
        Hex(probe.caseId);
        // Fast mode runs presentation tasks twice on some frames. Cover
        // both speeds across the two Multi desks and restore the default.
        if (multi)
            gSaveBlock2Ptr->optionsBattleSpeed = restrictedMulti;
        VarSet(VAR_FRONTIER_FACILITY, tower ? FRONTIER_FACILITY_TOWER : dome ? FRONTIER_FACILITY_DOME
            : factory ? FRONTIER_FACILITY_FACTORY : summit ? FRONTIER_FACILITY_PYRAMID : FRONTIER_FACILITY_PIKE);
        VarSet(VAR_FRONTIER_BATTLE_MODE, restrictedMulti ? FRONTIER_MULTI_RESTRICTED : multi ? FRONTIER_MODE_MULTIS : dome ? FRONTIER_MODE_DOUBLES : FRONTIER_MODE_SINGLES);
        gSaveBlock2Ptr->frontier.curChallengeBattleNum = 0;
        gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
        ZeroPlayerPartyMons();
        for (unsigned i = 0; i < bring; ++i)
        {
            gPlayerParty[i] = probe.playerParty[i];
            gSaveBlock2Ptr->frontier.selectedPartyMons[i] = i + 1;
        }
        CalculatePlayerPartyCount();
        FrontierNormalizeParty();
        if (injured)
        {
            // The first slot must stay fainted while the second becomes a
            // selectable lead. Check that neither moves on return to the Pike.
            u16 hp = 0;
            SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
            hp = 42;
            SetMonData(&gPlayerParty[1], MON_DATA_HP, &hp);
        }
        if (summit)
            SetFrontierBrainObjEventGfx(FRONTIER_FACILITY_PYRAMID);
        if (probe.caseId == TOWER_MATCH)
        {
            gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_SET_OPPONENT;
            CallBattleTowerFunc();
        }
        if (injured || lucy || probe.caseId == PIKE_DOUBLE)
        {
            struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
            frontier->curChallengeBattleNum = lucy ? NUM_PIKE_ROOMS : 1;
            frontier->pikeHintedRoomIndex = gSpecialVar_0x8007 = PIKE_ROOM_CENTER;
            frontier->pikeHintedRoomType = lucy ? PIKE_ROOM_BRAIN : injured ? PIKE_ROOM_HARD_BATTLE : PIKE_ROOM_DOUBLE_BATTLE;
            gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_CLEAR_TRAINER_IDS;
            CallBattlePikeFunction();
            gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_SET_ROOM_TYPE;
            CallBattlePikeFunction();
            gSpecialVar_0x8004 = BATTLE_PIKE_FUNC_SET_ROOM_OBJECTS;
            CallBattlePikeFunction();
            if (probe.caseId == PIKE_DOUBLE && (!IsFrontierTrainerId(TRAINER_BATTLE_PARAM.opponentB)
                || TRAINER_BATTLE_PARAM.opponentA == TRAINER_BATTLE_PARAM.opponentB))
                Done(65);
        }
        if (dome)
        {
            gSpecialVar_0x8004 = BATTLE_DOME_FUNC_INIT;
            CallBattleDomeFunction();
            gSpecialVar_0x8004 = BATTLE_DOME_FUNC_INIT_TRAINERS;
            CallBattleDomeFunction();
            gSpecialVar_0x8004 = BATTLE_DOME_FUNC_SET_TRAINERS;
            CallBattleDomeFunction();
            gSpecialVar_0x8004 = BATTLE_DOME_FUNC_SET_OPPONENT_ID;
            CallBattleDomeFunction();
        }
        if (multi)
        {
            // Find an imported trainer using the real draw, not a forced ID.
            // Decline, return, inspect all three mons and play with that partner.
            u16 *ids = gSaveBlock2Ptr->frontier.trainerIds;
            u16 partner = TRAINER_NONE;
            for (u32 roll = 0; roll < 24 && partner == TRAINER_NONE; roll++)
            {
                gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_LOAD_PARTNERS;
                CallBattleTowerFunc();
                for (u32 i = 0; i < 6; i++)
                {
                    u32 pic = GetFrontierTrainerFrontSpriteId(ids[i]);
                    for (u32 j = 0; j < i; j++)
                        if (ids[i] == ids[j] || GetBattleFacilityTrainerGfxId(ids[i]) == GetBattleFacilityTrainerGfxId(ids[j]))
                            Done(42);
                    if (pic >= FRONTIER_PIC_FIRST && pic <= FRONTIER_PIC_LAST)
                    {
                        partner = ids[i];
                        gSpecialVar_LastTalked = i + 2;
                    }
                }
            }
            const struct FrontierDialogue *dialogue = GetFrontierDialogue(partner);
            if (!dialogue)
                Done(42);
            gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_PARTNER_MSG;
            const u8 messages[] = {PARTNER_MSGID_INTRO, PARTNER_MSGID_MON1, PARTNER_MSGID_MON2, PARTNER_MSGID_MON3_ASK,
                                   PARTNER_MSGID_REJECT, PARTNER_MSGID_INTRO, PARTNER_MSGID_MON1, PARTNER_MSGID_MON2,
                                   PARTNER_MSGID_MON3_ASK, PARTNER_MSGID_ACCEPT};
            for (u32 i = 0; i < ARRAY_COUNT(messages); i++)
            {
                gSpecialVar_0x8005 = messages[i];
                CallBattleTowerFunc();
                if (gStringVar4[0] == EOS
                 || (messages[i] == PARTNER_MSGID_REJECT && StringCompare(gStringVar4, dialogue->decline))
                 || (messages[i] == PARTNER_MSGID_ACCEPT && StringCompare(gStringVar4, dialogue->accept)))
                    Done(42);
                HideFieldMessageBox();
            }
            if (ids[TOWER_PARTNER_ID] != partner || gPartnerTrainerId != partner)
                Done(42);
            for (u32 i = 0; i < 2 * TOWER_MATCHES_PER_CHALLENGE; i++)
            {
                if (ids[i] == partner)
                    Done(42);
                for (u32 j = 0; j < i; j++)
                    if (ids[i] == ids[j])
                        Done(42);
            }
            u32 restricted = 0;
            for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
            {
                u16 species = gCustomBattleFrontierMons[ids[TOWER_PARTNER_MONS + i]].species;
                restricted += FrontierIsRestricted(species);
                for (u32 j = 0; j < MULTI_PARTY_SIZE; j++)
                    if (SpeciesToNationalPokedexNum(species) == SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[j], MON_DATA_SPECIES)))
                        Done(42);
            }
            if (restricted != restrictedMulti)
                Done(42);
            Log("Salon visitor declined, accepted and validated");
            if (restrictedMulti)
            {
                gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MULTI_RESTRICTED][FRONTIER_LVL_50] = 7;
                gSaveBlock2Ptr->frontier.curChallengeBattleNum = TOWER_MATCHES_PER_CHALLENGE - 1;
            }
            gSpecialVar_0x8004 = BATTLE_TOWER_FUNC_SET_OPPONENT;
            CallBattleTowerFunc();
            if (restrictedMulti != (TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN))
                Done(39);
            probe.checked = 0;
        }
        if (factory)
        {
            gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_INIT;
            CallBattleFactoryFunction();
            gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_GENERATE_RENTAL_MONS;
            CallBattleFactoryFunction();
            gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_GENERATE_OPPONENT_MONS;
            CallBattleFactoryFunction();
            // Take the first four offers, bypassing only the rental UI.
            struct RentalMon *offers = gSaveBlock2Ptr->frontier.rentalMons;
            for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
            {
                const struct TrainerMon *set = &gCustomBattleFrontierMons[gFrontierTempParty[i]];
                for (u32 j = 0; j < PARTY_SIZE; j++)
                    if (FrontierSameSpecies(set->species, gCustomBattleFrontierMons[offers[j].monId].species))
                        Done(65);
                CreateFacilityMon(&gCustomBattleFrontierMons[offers[i].monId], 50, GetFactoryMonFixedIV(0, FALSE),
                                  1, FLAG_FRONTIER_MON_FACTORY, &gPlayerParty[i]);
                StoreFactoryRental(&offers[i], offers[i].monId, &gPlayerParty[i]);
            }
        }
        if (!lucy && !summit && !restrictedMulti && !IsFrontierTrainerId(TRAINER_BATTLE_PARAM.opponentA))
            Done(65);
        probe.bouts = probe.active = 0;
        probe.entered = TRUE;
        probe.boardVisits = gSaveBlock2Ptr->frontier.battlesCount;
        probe.beforeMatch = gSaveBlock2Ptr->frontier.progress[VarGet(VAR_FRONTIER_FACILITY)];
        if (dome)
        {
            probe.summaryDone = TRUE;
            gSpecialVar_0x8004 = BATTLE_DOME_FUNC_SHOW_OPPONENT_INFO;
            CallBattleDomeFunction();
            return 0;
        }
        gSpecialVar_0x8004 = tower ? SPECIAL_BATTLE_TOWER
            : factory ? SPECIAL_BATTLE_FACTORY : summit ? SPECIAL_BATTLE_PYRAMID
            : probe.caseId == PIKE_DOUBLE ? SPECIAL_BATTLE_PIKE_DOUBLE : SPECIAL_BATTLE_PIKE_SINGLE;
        DoSpecialTrainerBattle();
        return 0;
    }
    if (sBXPYState)
    {
        probe.active = FALSE;
        if (gPaletteFade.active || probe.frame % 10)
            return 0;
        if (FindTaskIdByFunc(Task_HandleMonMenu) != TASK_NONE)
            return A_BUTTON;
        if (FindTaskIdByFunc(Task_BXPY_PartySelection) == TASK_NONE)
            return B_BUTTON;
        if (sBXPYState->bringSize != bring || sBXPYState->pickSize != pick || gPlayerPartyCount != (multi ? 6 : bring - injured)
         || gEnemyPartyCount != (factory || summit || lucy ? 4 : 6))
            Done(30);
        if (summit)
        {
            for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
                if (gEnemyParty[i].box.heldItem == ITEM_NONE)
                    Done(64);
        }
        if (multi)
        {
            for (u32 trainer = 0; trainer < 3; trainer++)
            {
                struct Pokemon *party = trainer == 2 ? &gPlayerParty[MULTI_PARTY_SIZE] : &gEnemyParty[trainer * MULTI_PARTY_SIZE];
                u32 restricted = 0;
                for (u32 j = 0; j < MULTI_PARTY_SIZE; j++)
                    restricted += FrontierIsRestricted(party[j].box.species);
                if (restricted != restrictedMulti)
                    Done(36);
            }
            if (BXPY_PartySize(B_TRAINER_PLAYER) != 3
             || BXPY_PartySize(B_TRAINER_PARTNER) != 3 || BXPY_PartySize(B_TRAINER_OPPONENT_A) != 3
             || BXPY_PartySize(B_TRAINER_OPPONENT_B) != 3)
                Done(36);
            for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
            {
                u16 set = gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + i];
                if (GetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_SPECIES) != gCustomBattleFrontierMons[set].species)
                    Done(36);
            }
            if (probe.checked < 2)
            {
                if (probe.checked == 1 && sBXPYState->page != BXPY_PAGE_OPPONENT_B)
                    Done(36);
                probe.checked++;
                return SELECT_BUTTON;
            }
        }
        unsigned selected = 0;
        while (selected < pick && sBXPYState->selectedMons[selected] < PARTY_SIZE)
            selected++;
        if (CheckPreviewBack(selected))
            return B_BUTTON;
        if (selected == pick)
            return START_BUTTON;
        return sBXPYState->position == (selected + probe.bouts) % bring ? A_BUTTON : DPAD_DOWN;
    }
    if (gMain.callback2 == BattleMainCB2)
    {
        if (!probe.active && gBattleMainFunc == HandleTurnActionSelectionState)
        {
            if (gBattleHistory->itemsNo != 0
             || gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_LEFT] != (AI_FLAG_FRONTIER | AI_FLAG_DOUBLE_BATTLE)
             || gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_RIGHT] != (AI_FLAG_FRONTIER | AI_FLAG_DOUBLE_BATTLE))
                Done(61);
            // Two trainers occupy disjoint three-slot halves with a gap.
            if (!(gBattleTypeFlags & BATTLE_TYPE_DOUBLE) || (gBattleTypeFlags & BATTLE_TYPE_LINK)
             || GetMonData(&gPlayerParty[0], MON_DATA_LEVEL) != 50
             || GetMonData(&gEnemyParty[0], MON_DATA_LEVEL) != 50
             || gPlayerPartyCount != pick
             || (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS
                 ? CalculatePartyCount(gEnemyParty) != 2 || !BXPY_IsValid(&gEnemyParty[3])
                   || BXPY_IsValid(&gEnemyParty[4]) != multi || BXPY_IsValid(&gEnemyParty[5])
                 : gEnemyPartyCount != pick)
             || (multi && (!BXPY_IsValid(&gPlayerParty[3]) || !BXPY_IsValid(&gPlayerParty[4]) || BXPY_IsValid(&gPlayerParty[5])))
             || GetMonData(&gPlayerParty[0], MON_DATA_SPECIES) != (factory ? gSaveBlock2Ptr->frontier.rentalMons[0].mon.species
                 : GetMonData(&probe.playerParty[probe.bouts + injured], MON_DATA_SPECIES)))
                Done(31);
            if (injured && GetMonData(&gPlayerParty[0], MON_DATA_HP) != 42)
                Done(35);
            CheckFacilityKnockouts();
            probe.active = TRUE;
            probe.bouts++;
            Log("Frontier team selection entered battle");
            if (tower && probe.bouts == 2)
            {
                gBattleOutcome = B_OUTCOME_LOST;
                gBattleMainFunc = HandleEndTurn_BattleLost;
            }
            else
                BattleDebug_WonBattle();
        }
        return probe.frame % 8 ? 0 : A_BUTTON;
    }
    // The field also becomes idle for one frame as its fade finishes.
    if (readyField && probe.bouts && probe.age > 90)
    {
        const struct FrontierProgress *progress = &gSaveBlock2Ptr->frontier.progress[VarGet(VAR_FRONTIER_FACILITY)];
        if (progress->matchesWon != probe.beforeMatch.matchesWon + 1
         || progress->matchesLost != probe.beforeMatch.matchesLost
         || progress->brainWins != probe.beforeMatch.brainWins + (lucy || summit || restrictedMulti))
            Done(38);
        if (probe.bouts != (tower ? 3 : dome ? 2 : 1) || gBattleOutcome != B_OUTCOME_WON
         || gSaveBlock2Ptr->frontier.battlesCount != probe.boardVisits + 1)
            Done(32);
        if (gPlayerPartyCount != bring)
            Done(12);
        for (unsigned i = 0; i < bring; i++)
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) != (factory ? gSaveBlock2Ptr->frontier.rentalMons[i].mon.species
                : GetMonData(&probe.playerParty[i], MON_DATA_SPECIES)))
                Done(12);
        if (injured && (GetMonData(&gPlayerParty[0], MON_DATA_HP) != 0 || GetMonData(&gPlayerParty[1], MON_DATA_HP) != 42))
            Done(35);
        if (multi)
        {
            Log("All four Tower trainers brought three and picked two");
            Log(gSaveBlock2Ptr->optionsBattleSpeed ? "Fast Multi intro passed" : "Normal Multi intro passed");
        }
        if (factory)
        {
            // The hint is generated before the swap. Preserve the old team
            // while drawing the next one, exactly as in the pre-battle room.
            gSaveBlock2Ptr->frontier.curChallengeBattleNum = 1;
            gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_SET_OPPONENT_MONS;
            CallBattleFactoryFunction();
            gSpecialVar_0x8004 = BATTLE_FACTORY_FUNC_GENERATE_OPPONENT_MONS;
            CallBattleFactoryFunction();
            for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
                for (u32 j = 0; j < FACTORY_TEAM_SIZE; j++)
                    if (FrontierSameSpecies(gEnemyParty[i].box.species, gCustomBattleFrontierMons[gFrontierTempParty[j]].species))
                        Done(65);
            u32 slot = 0;
            while (slot < FACTORY_TEAM_SIZE && CheckFactorySwap(slot, 3) != FACTORY_SWAP_OK)
                slot++;
            if (slot == FACTORY_TEAM_SIZE)
                Done(65);
            SwapFactoryRental(slot, 3);
            if (gPlayerParty[slot].box.personality != gEnemyParty[3].box.personality
             || gPlayerParty[slot].box.species != gEnemyParty[3].box.species)
                Done(65);
            Log("Factory restored four offers, scouted and swapped");
        }
        if (lucy)
            Log("Pike Queen faced four picks");
        Log("Frontier match returned complete roster and one result");
        probe.entered = probe.age = 0;
        probe.caseId++;
    }
    return 0;
}

// Use the lobby's party and floor setup, then walk the actual trainer scripts.
// Only the trainer positions and the outcomes at the first turn are forced.
static void EnterPyramidFloor(void)
{
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PYRAMID);
    VarSet(VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_DOUBLES);
    gSaveBlock2Ptr->frontier.lvlMode = FRONTIER_LVL_50;
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_INIT;
    CallBattlePyramidFunction();
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_SEED_FLOOR;
    CallBattlePyramidFunction();
    memcpy(gPlayerParty, probe.playerParty, sizeof(probe.playerParty));
    CalculatePlayerPartyCount();
    SavePlayerParty();
    for (u32 i = 0; i < PYRAMID_ROSTER_SIZE; i++)
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = i + 1;
    gSpecialVar_0x8004 = BATTLE_PYRAMID_FUNC_HELD_ITEMS;
    gSpecialVar_0x8005 = TRUE;
    CallBattlePyramidFunction();
    gSpecialVar_0x8004 = FRONTIER_UTIL_FUNC_SET_PARTY_ORDER;
    gSpecialVar_0x8005 = PYRAMID_ROSTER_SIZE;
    CallFrontierUtilFunc();

    u16 map = MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
    SetWarpDestination(MAP_GROUP(map), MAP_NUM(map), -1, 1, 1);
    WarpIntoMap();
    ResetInitialPlayerAvatarState();
    gFieldCallback = FieldCB_DefaultWarpExit;
    SetMainCallback2(CB2_LoadMap);
}

static u8 PositionPyramidTrainer(u8 localId, bool32 right)
{
    struct ObjectEventTemplate *trainer = &gSaveBlock1Ptr->objectEventTemplates[localId - 1];
    u16 id = LocalIdToPyramidTrainerId(localId);
    const struct Trainer *profile = GetFrontierOpponent(id);
    u8 name[TRAINER_NAME_LENGTH + 1];
    if (profile == NULL || GetFrontierTrainerFrontSpriteId(id) != profile->trainerPic
     || GetFrontierOpponentClass(id) != profile->trainerClass
     || trainer->graphicsId != GetFrontierFacilityTrainerGraphics(profile))
        Done(58);
    GetFrontierTrainerDisplayName(name, id);
    if (StringCompare(name, profile->trainerName))
        Done(58);

    u8 map = gSaveBlock1Ptr->location.mapNum;
    u8 group = gSaveBlock1Ptr->location.mapGroup;
    u8 event = GetObjectEventIdByLocalIdAndMap(localId, map, group);
    if (event < OBJECT_EVENTS_COUNT)
        RemoveObjectEvent(&gObjectEvents[event]);

    s16 x, y;
    PlayerGetDestCoords(&x, &y);
    trainer->x = x - MAP_OFFSET + (right ? 1 : -1);
    trainer->y = y - MAP_OFFSET;
    trainer->movementType = right ? MOVEMENT_TYPE_FACE_LEFT : MOVEMENT_TYPE_FACE_RIGHT;
    trainer->trainerType = TRAINER_TYPE_NORMAL;
    trainer->trainerRange_berryTreeId = 1;
    event = TrySpawnObjectEvent(localId, map, group);
    if (event >= OBJECT_EVENTS_COUNT)
        Done(57);
    return event;
}

static u16 RunPyramidFloorCase(bool32 readyField, u16 map)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u16 advance = probe.frame % 6 ? 0 : A_BUTTON;
    if (probe.age > 6000 || sBXPYState)
        Done(57);
    if (gMain.callback2 == BattleMainCB2)
    {
        if (!probe.active && gBattleMainFunc == HandleTurnActionSelectionState && !gBattleOutcome)
        {
            bool32 pair = probe.bouts == 1;
            if (TRAINER_BATTLE_PARAM.opponentA != LocalIdToPyramidTrainerId(pair ? 2 : 1)
             || (pair && TRAINER_BATTLE_PARAM.opponentB != LocalIdToPyramidTrainerId(3))
             || !!(gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) != pair
             || !(gBattleTypeFlags & BATTLE_TYPE_PYRAMID) || gBattlersCount != 4
             || gBattlerPartyIndexes[1] != 0 || gBattlerPartyIndexes[3] != (pair ? 3 : 1)
             || gBattleMons[1].level != 50 || gBattleMons[3].level != 50
             || !BXPY_IsValid(&gEnemyParty[0]) || !BXPY_IsValid(&gEnemyParty[pair ? 3 : 1]))
                Done(58);
            if (gBattleHistory->itemsNo != 0
             || gEnemyParty[0].box.heldItem != ITEM_NONE || gEnemyParty[pair ? 3 : 1].box.heldItem != ITEM_NONE
             || gBattleMons[1].item != ITEM_NONE || gBattleMons[3].item != ITEM_NONE)
                Done(63);
            CheckFacilityKnockouts();
            probe.active = TRUE;
            if (++probe.bouts == 3)
            {
                gBattleOutcome = B_OUTCOME_LOST;
                gBattleMainFunc = HandleEndTurn_BattleLost;
            }
            else
                BattleDebug_WonBattle();
        }
        return advance;
    }
    // The exit script increments the floor number before the old map
    // fades out. Wait for the map loader before checking the new radius.
    if (probe.bouts == 2 && !probe.active && gMain.callback2 != CB2_Overworld)
        probe.entered = FALSE;
    if (!readyField)
        return 0;
    if (map == MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY && probe.bouts == 3)
    {
        if (frontier->challengeStatus || ScriptContext_IsEnabled())
            return advance;
        if (gPlayerPartyCount != PARTY_SIZE)
            Done(62);
        for (u32 i = 0; i < PARTY_SIZE; i++)
            if (gPlayerParty[i].box.species != probe.playerParty[i].box.species
             || gPlayerParty[i].level != probe.playerParty[i].level
             || gPlayerParty[i].box.heldItem != probe.playerParty[i].box.heldItem)
                Done(62);
        Log("Pyramid trainers, hints, darkness, floor change and loss passed");
        probe.entered = probe.active = probe.age = probe.bouts = probe.checked = 0;
        probe.caseId++;
        GoToLobby();
        return 0;
    }
    if (map != MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR || probe.bouts == 3)
        return 0;
    if (!probe.entered)
    {
        // Leave the popup up without input. The outside of WIN0 must only
        // show BG0, and the middle scanline must contain the 32-pixel radius.
        if (frontier->pyramidLightRadius != 32 || !gScanlineEffect.state
         || (REG_WINOUT & 0x1F) != WINOUT_WIN01_BG0
         || gScanlineEffectRegBuffers[0][DISPLAY_HEIGHT / 2] != WIN_RANGE(88, 152))
            Done(59);
        if (++probe.checked < 100)
            return 0;
        if (frontier->curChallengeBattleNum != (probe.bouts == 2) || frontier->pyramidTrainerFlags || gPlayerPartyCount != PYRAMID_ROSTER_SIZE)
            Done(60);
        probe.entered = TRUE;
        probe.checked = 0;
        u8 event = PositionPyramidTrainer(1, FALSE);
        if (probe.bouts == 0)
        {
            if (!CheckForTrainersWantingBattle() || gNoOfApproachingTrainers != 1)
                Done(57);
        }
        else
        {
            gSelectedObjectEvent = event;
            gSpecialVar_LastTalked = 1;
            ScriptContext_SetupScript(gSaveBlock1Ptr->objectEventTemplates[0].script);
        }
        return 0;
    }
    if (ScriptContext_IsEnabled())
        return advance;
    if (probe.active && frontier->pyramidLightRadius == 32 + 4 * probe.bouts)
    {
        probe.active = FALSE;
        if (frontier->pyramidTrainerFlags != (probe.bouts == 1 ? 1 : 7))
            Done(60);
        if (probe.bouts == 1)
        {
            gSelectedObjectEvent = PositionPyramidTrainer(1, FALSE);
            if (CheckForTrainersWantingBattle())
                Done(60);
            gSpecialVar_LastTalked = 1;
            ScriptContext_SetupScript(gSaveBlock1Ptr->objectEventTemplates[0].script);
            probe.checked = 1;
        }
        else
        {
            if (CheckForTrainersWantingBattle())
                Done(60);
            ScriptContext_SetupScript(BattlePyramid_WarpToNextFloor);
            probe.checked = 0;
        }
    }
    else if (probe.checked && probe.bouts == 1)
    {
        probe.checked = 0;
        PositionPyramidTrainer(2, FALSE);
        PositionPyramidTrainer(3, TRUE);
        if (!CheckForTrainersWantingBattle() || gNoOfApproachingTrainers != 2)
            Done(60);
    }
    return 0;
}

static u16 RunWildCase(bool32 readyField)
{
    bool32 pike = probe.caseId == PIKE_WILD || probe.caseId == PIKE_WALK;
    bool32 walking = probe.caseId == PIKE_WALK || probe.caseId == PYRAMID_WALK;
    u32 size = pike ? FRONTIER_ROSTER_SIZE : PYRAMID_ROSTER_SIZE;
    if (sBXPYState || probe.age > 1800)
    {
        Log("Unexpected preview or timeout");
        Hex(probe.age);
        Hex((uintptr_t)gMain.callback2);
        Hex((uintptr_t)gBattleMainFunc);
        Done(37);
    }
    if (!probe.entered)
    {
        if (!readyField || probe.age < 60)
            return 0;
        ZeroPlayerPartyMons();
        memcpy(gPlayerParty, probe.playerParty, size * sizeof(*gPlayerParty));
        CalculatePlayerPartyCount();
        FrontierNormalizeParty();
        VarSet(VAR_FRONTIER_FACILITY, pike ? FRONTIER_FACILITY_PIKE : FRONTIER_FACILITY_PYRAMID);
        gSaveBlock2Ptr->frontier.curChallengeBattleNum = walking && !pike ? PYRAMID_FLOORS_PER_CHALLENGE - 1 : 0;
        // Drive the facility encounter tables from the test lobby.
        u16 layout = gMapHeader.mapLayoutId;
        gMapHeader.mapLayoutId = pike ? LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS : LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
        bool32 started = walking ? StandardWildEncounter(0, 0) : SweetScentWildEncounter();
        gMapHeader.mapLayoutId = layout;
        if (!started)
        {
            if (!walking)
                Done(37);
            return 0;
        }
        probe.entered = TRUE;
        probe.active = FALSE;
        return 0;
    }
    if (gMain.callback2 == BattleMainCB2)
    {
        if (!probe.active && gBattleMainFunc == HandleTurnActionSelectionState)
        {
            if (!(gBattleTypeFlags & BATTLE_TYPE_DOUBLE) || (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
             || gPlayerPartyCount != size || gEnemyPartyCount != 2 || gBattlersCount != 4
             || !(gBattleTypeFlags & (pike ? BATTLE_TYPE_PIKE : BATTLE_TYPE_PYRAMID))
             || FrontierSameSpecies(gEnemyParty[0].box.species, gEnemyParty[1].box.species)
             || gEnemyParty[0].box.heldItem || gEnemyParty[1].box.heldItem
             || !BXPY_IsValid(&gEnemyParty[0]) || !BXPY_IsValid(&gEnemyParty[1]))
            {
                Hex(gBattleTypeFlags);
                Hex(gPlayerPartyCount);
                Hex(gEnemyPartyCount);
                Hex(gBattlersCount);
                Hex(gEnemyParty[0].box.species);
                Hex(gEnemyParty[1].box.species);
                Hex(gEnemyParty[0].hp);
                Hex(gEnemyParty[1].hp);
                Done(37);
            }
            CheckFacilityKnockouts();
            Log(walking ? "Walking encounter" : "Sweet Scent encounter");
            Log(pike ? "Pike wild doubles with all six" : "Pyramid wild doubles with all four");
            probe.active = TRUE;
            BattleDebug_WonBattle();
        }
        return probe.frame % 8 ? 0 : A_BUTTON;
    }
    if (readyField && probe.active && probe.age > 90)
    {
        probe.entered = probe.active = probe.age = 0;
        if (++probe.caseId == PYRAMID_FLOOR)
        {
            probe.checked = probe.bouts = 0;
            EnterPyramidFloor();
        }
    }
    return 0;
}

static void CheckMultiSendOut(bool32 tower)
{
    if (!probe.checkedTrainers && gBattleStruct->eventState.battleIntro == BATTLE_INTRO_STATE_INTRO_TEXT)
    {
        for (u32 i = 0; i < MAX_BATTLERS_COUNT; i++)
        {
            u32 id = gBattleStruct->trainerSlideSpriteIds[i];
            if (tower && IsOnPlayerSide(i))
            {
                if (id != SPRITE_NONE)
                    Done(72);
            }
            else if (id >= MAX_SPRITES || !gSprites[id].inUse || gSprites[id].invisible)
                Done(72);
        }
        probe.checkedTrainers = TRUE;
    }
    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        const struct Sprite *sprite = &gSprites[i];
        if (!sprite->inUse || sprite->invisible)
            continue;
        for (u32 ball = 0; ball < POKEBALL_COUNT; ball++)
        {
            if (sprite->template != &gBallSpriteTemplates[ball])
                continue;
            u32 pal = sprite->oam.paletteNum;
            if (GetSpritePaletteTagByPaletteNum(pal) != gBallSpritePalettes[ball].tag
             || memcmp(&gPlttBufferUnfaded[OBJ_PLTT_ID(pal)], gBallSpritePalettes[ball].data, PLTT_SIZE_4BPP))
            {
                Hex(ball);
                Hex(pal);
                Done(73);
            }
            // Check the displayed colors too, skipping the transparent index.
            for (u32 j = 1; j < PLTT_SIZE_4BPP / sizeof(u16); j++)
                if (((vu16 *)PLTT)[OBJ_PLTT_ID(pal) + j] != gBallSpritePalettes[ball].data[j])
                {
                    Hex(ball);
                    Hex(pal);
                    Hex(j);
                    Done(73);
                }
            if (tower)
            {
                if (ball < BALL_POKE || ball > BALL_MASTER)
                    Done(73);
                probe.introBalls |= 1 << (ball - BALL_POKE);
            }
            // Steven's team can share a ball type. Count send-outs by sBattler.
            else if ((u16)sprite->data[6] < MAX_BATTLERS_COUNT)
                probe.introBalls |= 1 << sprite->data[6];
            break;
        }
    }
    if (gBattleMainFunc == HandleTurnActionSelectionState && (!probe.checkedTrainers || probe.introBalls != 0xF))
    {
        Hex(probe.introBalls);
        Done(74);
    }
}

static u16 RunStevenCase(bool32 readyField)
{
    if (probe.age > 4000)
        Done(75);
    if (!probe.entered)
    {
        if (!readyField || probe.age < 60)
            return 0;
        ZeroPlayerPartyMons();
        memcpy(gPlayerParty, probe.playerParty, MULTI_PARTY_SIZE * sizeof(*gPlayerParty));
        CalculatePlayerPartyCount();
        SavePlayerParty();
        TRAINER_BATTLE_PARAM.opponentA = TRAINER_MAXIE_MOSSDEEP;
        TRAINER_BATTLE_PARAM.opponentB = TRAINER_TABITHA_MOSSDEEP;
        gSpecialVar_0x8004 = SPECIAL_BATTLE_MULTI;
        gSpecialVar_0x8005 = MULTI_BATTLE_2_VS_2;
        gSpecialVar_0x8006 = PARTNER_STEVEN;
        probe.entered = TRUE;
        probe.active = probe.checkedTrainers = probe.introBalls = 0;
        DoSpecialTrainerBattle();
        return 0;
    }
    if (gMain.callback2 == BattleMainCB2 && !probe.active)
    {
        if (gPartnerTrainerId != TRAINER_PARTNER(PARTNER_STEVEN))
            Done(72);
        CheckMultiSendOut(FALSE);
        if (gBattleMainFunc == HandleTurnActionSelectionState)
        {
            probe.active = TRUE;
            gBattleOutcome = B_OUTCOME_LOST;
            gBattleMainFunc = HandleEndTurn_BattleLost;
        }
    }
    if (readyField && probe.active)
    {
        Log("Steven Multi portraits and send-outs passed");
        probe.age = probe.entered = probe.active = probe.bouts = 0;
        probe.caseId++;
    }
    return probe.frame % 8 ? 0 : A_BUTTON;
}

static u16 Run(void)
{
    probe.frame++;
    probe.age++;
    if (probe.restMenuFrames)
        return --probe.restMenuFrames == 0 ? DPAD_DOWN : 0;
    u16 map = (u8)gSaveBlock1Ptr->location.mapGroup << 8 | (u8)gSaveBlock1Ptr->location.mapNum;
    bool32 readyField = gMain.callback2 == CB2_Overworld && !gPaletteFade.active;
    if (probe.caseId >= TOWER_SIGNUP && probe.caseId <= PYRAMID_SIGNUP)
        return RunRegistrationCase(readyField);
    if (probe.caseId == STEVEN_MULTI)
        return RunStevenCase(readyField);
    if (probe.caseId >= TOWER_MATCH && probe.caseId < STEVEN_MULTI)
        return RunMatchCase(readyField);
    if (probe.caseId >= PIKE_WILD && probe.caseId < PYRAMID_FLOOR)
        return RunWildCase(readyField);
    if (probe.caseId == PYRAMID_FLOOR)
        return RunPyramidFloorCase(readyField, map);
    if (probe.caseId >= PC_TRADE)
        return RunStorageCase(readyField);
    bool32 isActive = IsCasino() ? IsGrandCasinoActive() : IsDraftHouseGauntletActive();
    if (probe.age >= 22000)
    {
        Log("Timeout: total and case frames");
        Hex(probe.frame);
        Hex(probe.age);
        Log("Timeout: case, map, bouts, callback, entered, board visits");
        Hex(probe.caseId); Hex(map); Hex(probe.bouts); Hex((uintptr_t)gMain.callback2);
        Hex(probe.entered); Hex(probe.boardVisits);
        if (sDraftHouse) { Hex(sDraftHouse->pickCount); Hex(sDraftHouse->playerDraftSlot); }
        if (gMain.inBattle)
        {
            Log("Battle function, script, turn, outcome, and controller state per battler");
            Hex((uintptr_t)gBattleMainFunc);
            Hex((uintptr_t)gBattlescriptCurrInstr);
            Hex(gBattleResults.battleTurnCounter);
            Hex(gBattleOutcome);
            for (u32 i = 0; i < gBattlersCount; i++)
            {
                Hex((uintptr_t)gBattlerControllerFuncs[i]);
                Hex(gBattleCommunication[i]);
                Hex(gBattleMons[i].species);
                Hex(gBattleMons[i].moves[0]);
            }
        }
        Done(10);
    }
    if (readyField && gMapHeader.music != (IsCasino() ? MUS_CASINO_NIGHT : MUS_GAIA_GATE))
        Done(IsCasino() ? 49 : 50);
    if (map == (IsCasino() ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_CORRIDOR : MAP_BATTLE_FRONTIER_BATTLE_PALACE_CORRIDOR))
        probe.visitedCorridor = TRUE;
    if (map == (IsCasino() ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM : MAP_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM))
    {
        if (!probe.visitedCorridor)
            Done(17);
        probe.visitedBattleRoom = TRUE;
    }
    if (map != probe.lastMap)
    {
        Log("Map"); Hex(map);
        probe.lastMap = map;
    }
    if (!probe.entered)
    {
        if (readyField)
        {
            probe.entered = 1;
            Log("Begin case");
            Hex(probe.caseId);
            // Place the wager before opening the desk. Neither a game nor
            // an intermediate round should settle a wager for a full run.
            VarSet(VAR_FRONTIER_GAMBLER_SET_CHALLENGE, IsCasino() ? 9 : 7);
            VarSet(VAR_FRONTIER_GAMBLER_STATE, FRONTIER_GAMBLER_PLACED_BET);
            // Only seed the loss case. Play every subsequent run through Gold.
            if (probe.caseId == DRAFT_LOSS)
                VarSet(VAR_DRAFT_HOUSE_CLEAR_STREAK, 1);
            return A_BUTTON; // Interact with the actual desk in front of the player.
        }
        return 0;
    }
    if (gMain.callback2 == CB2_DraftHouse)
    {
        if (GetCurrentMapMusic() != MUS_GAIA_GATE)
            Done(51);
        probe.boardVisits++;
        if (probe.boardVisits == 1)
        {
            probe.draftPageStep = 0;
            probe.draftComplete = FALSE;
            probe.testedBoardBack = probe.testedCpuBack = probe.testedMenuBack = FALSE;
            bool32 hasSpenser = GetDraftHouseCpuTrainer(SpenserSlot(sDraftHouse->playerDraftSlot))->trainer.trainerPic == TRAINER_PIC_PALACE_MAVEN_SPENSER;
            if (hasSpenser != (probe.caseId == DRAFT_LOSS || probe.caseId == DRAFT_SILVER || probe.caseId == DRAFT_GOLD))
                Done(39);
            u32 mode = LobbyDeskX() == 19 ? FRONTIER_MODE_DOUBLES : FRONTIER_MODE_SINGLES;
            if (VarGet(VAR_FRONTIER_BATTLE_MODE) != mode)
                Done(100);
            for (u32 i = 0; i < DRAFT_HOUSE_BOARD_CAPACITY; i++)
            {
                u16 species = gCustomBattleFrontierMons[sDraftHouse->boardMons[i]].species;
                if (!FrontierSpeciesAllowed(FRONTIER_FACILITY_PALACE, mode, species))
                    Done(101);
                for (u32 j = 0; j < i; j++)
                    if (FrontierSameSpecies(species, gCustomBattleFrontierMons[sDraftHouse->boardMons[j]].species))
                        Done(101);
            }
            Log("Draft board loaded");
        }
        if (!probe.draftComplete && sDraftHouse->transition == DRAFT_HOUSE_COMPLETE)
            CheckCompleteDraft();
        if (probe.frame % 4 == 0)
            return InputDraft();
        return 0;
    }
    if (sDraftHouse && probe.summaryDone)
    {
        probe.summaryLeft++;
        return probe.summaryLeft > 90 && probe.frame % 8 == 0 ? B_BUTTON : 0;
    }
    if (sBXPYState)
    {
        if (gPaletteFade.active || probe.frame % 10 != 0)
            return 0;
        if (FindTaskIdByFunc(Task_HandleMonMenu) != TASK_NONE)
            return A_BUTTON;
        if (FindTaskIdByFunc(Task_BXPY_PartySelection) == TASK_NONE)
            return B_BUTTON;
        if (!IsCasino() && (!probe.draftComplete
            || memcmp(probe.draftSets, sDraftHouseGauntlet.pickedSets, sizeof(probe.draftSets))
            || memcmp(probe.draftSlots, sDraftHouseGauntlet.pickedSlots, sizeof(probe.draftSlots))))
            Done(47);
        bool32 spenserFinal = (probe.caseId == DRAFT_SILVER || probe.caseId == DRAFT_GOLD) && probe.bouts >= 4;
        if (!IsCasino() && (GetDraftHouseOpponent() == GetSpenser()) != spenserFinal)
            Done(39);
        if (spenserFinal)
        {
            const struct DraftHouseGauntlet *draft = &sDraftHouseGauntlet;
            u32 seat = SpenserSlot(draft->playerSlot);
            if (GetDraftHouseOpponent() != GetSpenser() || GetDraftHouseOpponentSlot() != seat)
                Done(39);
            for (u32 turn = 0; turn < PARTY_SIZE; turn++)
            {
                u32 pos = turn * DRAFT_HOUSE_ORDER_SLOTS + GetDraftHouseRoundSlot(turn, seat);
                u32 set = probe.draftSets[pos];
                if (GetMonData(&gEnemyParty[turn], MON_DATA_SPECIES) != gCustomBattleFrontierMons[set].species
                 || GetMonData(&gEnemyParty[turn], MON_DATA_HELD_ITEM) != gCustomBattleFrontierMons[set].heldItem)
                    Done(39);
            }
        }
        if (IsCasino() && (GetGrandCasinoOpponent()->trainerPic == TRAINER_PIC_ARENA_TYCOON_GRETA)
            != ((probe.caseId == CASINO_SILVER || probe.caseId == CASINO_GOLD) && probe.bouts == 4))
            Done(39);
        unsigned selected = 0;
        while (selected < 4 && sBXPYState->selectedMons[selected] < PARTY_SIZE)
            selected++;
        if (CheckPreviewBack(selected))
            return B_BUTTON;
        if (selected == 4)
        {
            // The level font must have dark ink and a gray shadow on both
            // the ordinary and highlighted frames of the selection badge.
            u32 id = sBXPYState->playerSelectedSpriteId[sBXPYState->selectedMons[0]];
            if (id >= MAX_SPRITES)
                Done(43);
            const struct Sprite *badge = &gSprites[id];
            const u16 *tiles = (const u16 *)OBJ_VRAM0 + badge->sheetTileStart * 16;
            u32 palette = OBJ_PLTT_ID(badge->oam.paletteNum);
            if (gPlttBufferUnfaded[palette + BXPY_TEXT_SELECT_PALETTE_BLACK] != RGB_BLACK
             || gPlttBufferUnfaded[palette + BXPY_TEXT_SELECT_PALETTE_WHITE] != RGB_WHITE)
                Done(43);
            for (u32 frame = 0; frame < 2; frame++)
            {
                u32 colors = 0;
                for (u32 i = 0; i < 64; i++)
                {
                    u16 pixels = tiles[frame * 64 + i];
                    for (u32 shift = 0; shift < 16; shift += 4)
                        colors |= 1u << ((pixels >> shift) & 15);
                }
                if (!(colors & (1u << BXPY_TEXT_SELECT_PALETTE_BLACK))
                 || !(colors & (1u << BXPY_TEXT_SELECT_PALETTE_GRAY)))
                    Done(43);
            }
            return START_BUTTON;
        }
        if (probe.checked < 3)
        {
            probe.checked++;
            return probe.checked == 2 ? A_BUTTON : DPAD_RIGHT;
        }
        return sBXPYState->position == selected ? A_BUTTON : DPAD_DOWN;
    }
    // A drafted lead can pivot on the first turn. Choose a reserve from
    // the actual party menu before waiting for the next turn.
    if (probe.active && gMain.inBattle && gMain.callback2 != BattleMainCB2
     && gPartyMenu.menuType == PARTY_MENU_TYPE_IN_BATTLE && !gPaletteFade.active)
    {
        if (probe.frame % 6)
            return 0;
        return gPartyMenu.slotId < 2 ? DPAD_DOWN : A_BUTTON;
    }
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        if (gBattleOutcome)
            return A_BUTTON;
        if (gBattleMainFunc == HandleTurnActionSelectionState)
        {
            if (!probe.active)
            {
                if (gBattleHistory->itemsNo != 0
                 || gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_LEFT] != (AI_FLAG_FRONTIER | AI_FLAG_DOUBLE_BATTLE)
                 || gAiThinkingStruct->aiFlags[B_POSITION_OPPONENT_RIGHT] != (AI_FLAG_FRONTIER | AI_FLAG_DOUBLE_BATTLE))
                    Done(61);
                if (!(gBattleTypeFlags & BATTLE_TYPE_PREPARED_FACILITY) || !IsDoubleBattle()
                 || gPlayerPartyCount != PREPARED_FRONTIER_PARTY_SIZE || gEnemyPartyCount != PREPARED_FRONTIER_PARTY_SIZE
                 || GetMonData(&gPlayerParty[0], MON_DATA_LEVEL) != 50)
                    Done(11);
                CheckFacilityKnockouts();
                probe.active = 1;
                probe.bouts++;
                Log("Picked four and entered prepared doubles battle");
                Hex(probe.bouts);
                if (probe.caseId == DRAFT_SILVER && probe.bouts == 1)
                {
                    // Keep both leads alive for one actual turn before forcing results.
                    u16 hp = 800;
                    for (u32 battler = 0; battler < gBattlersCount; battler++)
                    {
                        if (!(battler & BIT_SIDE))
                        {
                            gBattleMons[battler].hp = hp;
                            gBattleMons[battler].maxHP = hp;
                        }
                    }
                }
            }
            if (probe.caseId == CASINO_FORFEIT)
            {
                if (probe.frame % 4)
                    return 0;
                if (gBattlerControllerFuncs[0] == HandleInputChooseAction && !probe.runChosen)
                {
                    if (!(gActionSelectionCursor[0] & 1)) return DPAD_RIGHT;
                    if (!(gActionSelectionCursor[0] & 2)) return DPAD_DOWN;
                    probe.runChosen = 1;
                }
                for (unsigned battler = 0; battler < gBattlersCount; battler++)
                {
                    if (gBattlerControllerFuncs[battler] == PlayerHandleYesNoInput && gMultiUsePlayerCursor != 0)
                        return DPAD_UP;
                }
                return A_BUTTON;
            }
            if (probe.caseId == DRAFT_SILVER && probe.bouts == 1 && !gBattleResults.battleTurnCounter)
                return probe.frame % 6 == 0 ? A_BUTTON : 0;
            if (probe.caseId == DRAFT_SILVER && probe.bouts == 1)
                Log("Draft House completed a real doubles turn");
            if (probe.caseId == DRAFT_LOSS)
            {
                gBattleOutcome = B_OUTCOME_LOST;
                gBattleMainFunc = HandleEndTurn_BattleLost;
            }
            else
            {
                BattleDebug_WonBattle();
            }
        }
        return probe.frame % 8 == 0 ? A_BUTTON : 0;
    }
    if (probe.active && readyField)
    {
        Log("Battle returned to field");
        if (memcmp(probe.playerParty, gPlayerParty, sizeof(probe.playerParty)) || gPlayerPartyCount != PARTY_SIZE)
            Done(12);
        if (probe.caseId == CASINO_FORFEIT && gBattleOutcome != B_OUTCOME_FORFEITED)
            Done(13);
        probe.active = 0;
    }
    u32 expected = IsCasino() ? (probe.caseId == CASINO_FORFEIT ? 1 : 5) : (probe.caseId == DRAFT_LOSS ? 2 : 6);
    u16 lobby = IsCasino() ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY : MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY;
    if (!IsCasino() && !isActive && readyField && map == lobby && probe.boardVisits && !probe.draftComplete)
        Done(48);
    if (!isActive && readyField && map == lobby && probe.bouts == expected)
    {
        if (memcmp(probe.playerParty, gPlayerParty, sizeof(probe.playerParty)) || gPlayerPartyCount != PARTY_SIZE)
            Done(14);
        if (!probe.visitedCorridor || !probe.visitedBattleRoom
          || gSaveBlock1Ptr->pos.x != LobbyDeskX() || gSaveBlock1Ptr->pos.y != (IsCasino() ? 8 : 7))
            Done(17);
        const struct FrontierProgress *casino = &gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_ARENA];
        const struct FrontierProgress *draft = &gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_PALACE];
        if (probe.caseId == CASINO_FORFEIT)
        {
            if (VarGet(VAR_GRAND_CASINO_CLEAR_STREAK) || !FlagGet(FLAG_SYS_ARENA_GOLD) || casino->clears != 6)
                Done(15);
        }
        else if (IsCasino())
        {
            u32 clear = probe.caseId - CASINO_CLEAR_1 + 1;
            if (VarGet(VAR_GRAND_CASINO_CLEAR_STREAK) != clear || casino->stage != 5 || casino->matchesWon != 5 * clear
             || casino->brainWins != clear / 3 || casino->clears != clear || casino->bpEarned != 6 * clear
             || FlagGet(FLAG_SYS_ARENA_SILVER) != (clear >= 3) || FlagGet(FLAG_SYS_ARENA_GOLD) != (clear == 6))
                Done(15);
        }
        else if (probe.caseId == DRAFT_LOSS)
        {
            if (VarGet(VAR_DRAFT_HOUSE_CLEAR_STREAK) || draft->clears || draft->matchesLost != 1)
                Done(16);
        }
        else
        {
            u32 clear = probe.caseId - DRAFT_CLEAR_1 + 1;
            if (VarGet(VAR_DRAFT_HOUSE_CLEAR_STREAK) != clear || draft->stage != 3 || draft->matchesWon != 3 * clear
             || draft->brainWins != clear / 2 || draft->clears != clear || draft->bpEarned != 9 * clear
             || FlagGet(FLAG_SYS_PALACE_SILVER) != (clear >= 2) || FlagGet(FLAG_SYS_PALACE_GOLD) != (clear == 4)
             || gSaveBlock2Ptr->frontier.battlePoints != 36 + 9 * clear)
                Done(16);
        }
        // Each host has separate first-visit bits for Silver and Gold.
        u32 facility = IsCasino() ? FRONTIER_FACILITY_ARENA : FRONTIER_FACILITY_PALACE;
        u32 heard = (gSaveBlock2Ptr->frontier.battledBrainFlags >> (2 * facility)) & 3;
        u32 expectedSpeeches = IsCasino()
            ? (probe.caseId >= CASINO_GOLD ? 3 : probe.caseId >= CASINO_SILVER)
            : (probe.caseId >= DRAFT_GOLD ? 3 : probe.caseId >= DRAFT_SILVER);
        if (heard != expectedSpeeches)
            Done(56);
        bool32 lost = probe.caseId == CASINO_FORFEIT || probe.caseId == DRAFT_LOSS;
        if (VarGet(VAR_FRONTIER_GAMBLER_STATE) != (lost ? FRONTIER_GAMBLER_LOST : FRONTIER_GAMBLER_WON))
            Done(40);
        if (probe.rests != (probe.caseId == CASINO_SILVER ? 4 : probe.caseId == DRAFT_SILVER ? 2 : 0))
            Done(55);
        probe.rests = 0;
        Log("Facility case frames");
        Hex(probe.age);
        Log("Facility case passed");
        Hex(probe.caseId);
        probe.caseId++;
        probe.checked = probe.runChosen = 0;
        probe.entered = probe.bouts = probe.age = probe.boardVisits = probe.summaryDone = 0;
        GoToLobby();
        return 0;
    }
    return probe.frame % 8 == 0 ? A_BUTTON : 0;
}

static void CheckPreviewTransition(void)
{
    bool32 entering = gMain.callback2 == BXPY_SetupCallback && !gMain.state;
    if (entering)
    {
        probe.previewSong = gMPlayInfo_BGM.songHeader;
        probe.previewClock = gMPlayInfo_BGM.clock;
    }
    bool32 leaving = gMain.callback2 == CB2_InitBattle && IsBXPYBattle();
    bool32 towerMulti = probe.caseId == TOWER_MULTI || probe.caseId == TOWER_RESTRICTED_MULTI;
    if (entering || leaving)
    {
        for (u32 i = 0; i < PLTT_BUFFER_SIZE; i++)
            if (((vu16 *)PLTT)[i] & RGB_WHITE)
            {
                Log(entering ? "Entering preview" : "Entering battle");
                Hex(i);
                Hex(((vu16 *)PLTT)[i]);
                Done(67);
            }
        if (leaving && (!probe.previewIn || !probe.previewOut))
            Done(68);
        probe.previewIn = probe.previewOut = probe.battleFade = FALSE;
        probe.checkingIntro = leaving && (B_FAST_INTRO_NO_SLIDE || towerMulti);
        if (leaving && towerMulti)
        {
            // Exercise independent palette allocations on both sides.
            probe.introBalls = probe.checkedTrainers = 0;
            gPlayerParty[0].box.pokeball = BALL_GREAT;
            gPlayerParty[MULTI_PARTY_SIZE].box.pokeball = BALL_ULTRA;
            gEnemyParty[0].box.pokeball = BALL_POKE;
            gEnemyParty[MULTI_PARTY_SIZE].box.pokeball = BALL_MASTER;
        }
    }
    if (sBXPYState && FindTaskIdByFunc(Task_BXPY_PartySelection) != TASK_NONE)
    {
        if (gMPlayInfo_BGM.songHeader != probe.previewSong || gMPlayInfo_BGM.clock < probe.previewClock)
            Done(80);
        probe.previewClock = gMPlayInfo_BGM.clock;
        if (gPaletteFade.active && gPaletteFade.targetY == 0)
        {
            probe.previewIn = TRUE;
            // Returning from a summary or page switch requires a new
            // fade out before the final handoff to battle.
            probe.previewOut = FALSE;
        }
        if (!gPaletteFade.active && !(REG_DISPCNT & DISPCNT_OBJ_ON))
            Done(70);
    }
    if (sBXPYState && gPaletteFade.active && gPaletteFade.targetY == 16)
        probe.previewOut = TRUE;
    if (!probe.checkingIntro || gMain.callback2 != BattleMainCB2)
        return;
    if (towerMulti)
        CheckMultiSendOut(TRUE);
    if (!B_FAST_INTRO_NO_SLIDE)
    {
        if (gBattleMainFunc == HandleTurnActionSelectionState)
            probe.checkingIntro = FALSE;
        return;
    }
    // BLDY is write-only on hardware.
    u16 brightness = GetGpuReg(REG_OFFSET_BLDY);
    if ((REG_BLDCNT & BLDCNT_EFFECT_EFF_MASK) == BLDCNT_EFFECT_DARKEN && brightness > 0 && brightness < 16)
        probe.battleFade = TRUE;
    if ((gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER)
     && (gBattle_BG0_Y != 0 || (REG_DISPCNT & DISPCNT_WIN1_ON)
      || (REG_BG1CNT & BGCNT_CHARBASE(3)) == BGCNT_CHARBASE(2)
      || (REG_BG2CNT & BGCNT_CHARBASE(3)) == BGCNT_CHARBASE(2)))
        Done(69);
    if (gBattleMainFunc == HandleTurnActionSelectionState)
    {
        if (!probe.battleFade)
            Done(71);
        probe.checkingIntro = FALSE;
    }
}

bool8 FrontierTestFrame(void)
{
    if (probe.ready == 0xFACE0812)
    {
        CheckPreviewTransition();
        u16 keys = Run();
        gMain.newKeys = gMain.heldKeys = gMain.newAndRepeatedKeys = keys;
    }
    return HandleLinkConnection();
}
