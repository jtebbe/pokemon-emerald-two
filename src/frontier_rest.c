#include "global.h"
#include "constants/battle_frontier.h"
#include "constants/frontier_util.h"
#include "constants/maps.h"
#include "event_data.h"
#include "frontier_facility.h"
#include "frontier_rest.h"
#include "load_save.h"
#include "overworld.h"
#include "pokemon.h"
#include "save.h"

STATIC_ASSERT(sizeof(struct FrontierRest) <= sizeof(gSaveBlock2Ptr->frontier.rentalMons), FrontierRestFitsRentalStorage);

static bool32 ValidOpponents(const u16 *ids, u32 count, u32 facility)
{
    for (u32 i = 0; i < count; i++)
    {
        if (!IsFrontierTrainerId(ids[i]) || ids[i] == GetFrontierGuestId(facility))
            return FALSE;
        for (u32 j = 0; j < i; j++)
            if (ids[j] == ids[i])
                return FALSE;
    }
    return TRUE;
}

static bool32 ValidRest(const struct FrontierRest *rest)
{
    u32 facility = gSaveBlock1Ptr->vars[VAR_FRONTIER_FACILITY - VARS_START];
    if (rest->signature != FRONTIER_REST_SIGNATURE || rest->facility != facility || rest->brainStatus > FRONTIER_BRAIN_STREAK_LONG)
        return FALSE;
    if (facility == FRONTIER_FACILITY_ARENA)
        return rest->casino.regulation < CASINO_REG_COUNT
            && rest->casino.round > 0 && rest->casino.round < GRAND_CASINO_ROUNDS
            && rest->casino.round == gSaveBlock2Ptr->frontier.progress[facility].stage
            && ValidOpponents(rest->casino.opponents, ARRAY_COUNT(rest->casino.opponents), facility);
    if (facility == FRONTIER_FACILITY_PALACE)
        return ValidOpponents(rest->palace.cpuTrainers, ARRAY_COUNT(rest->palace.cpuTrainers), facility)
            && ValidPalaceRest(rest, gSaveBlock2Ptr->frontier.progress[facility].stage,
                               gSaveBlock1Ptr->vars[VAR_FRONTIER_BATTLE_MODE - VARS_START]);
    return FALSE;
}

// These checks also run before the party and script globals have been loaded.
bool32 HasFrontierRest(void)
{
    u32 facility = gSaveBlock1Ptr->vars[VAR_FRONTIER_FACILITY - VARS_START];
    return gSaveBlock2Ptr->frontier.challengeStatus == CHALLENGE_STATUS_PAUSED
        && (facility == FRONTIER_FACILITY_ARENA || facility == FRONTIER_FACILITY_PALACE);
}

bool32 ValidFrontierRest(void)
{
    struct FrontierRest rest;
    memcpy(&rest, gSaveBlock2Ptr->frontier.rentalMons, sizeof(rest));
    return ValidRest(&rest) && (rest.facility != FRONTIER_FACILITY_ARENA || *GetSavedPlayerPartyCount() == PARTY_SIZE);
}

static bool32 WriteRestSave(u8 status, const struct FrontierRest *rest)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    bool32 casino = rest->facility == FRONTIER_FACILITY_ARENA;
    u16 lobby = casino ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY : MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY;

    // Only the permanent party is live between rounds. Do not use the
    // Tower's registered-party backup, which predates this challenge.
    VarSet(VAR_OBJ_GFX_ID_F, rest->previousOpponentGfx);
    frontier->challengeStatus = status;
    memset(frontier->rentalMons, 0, sizeof(frontier->rentalMons));
    if (status == CHALLENGE_STATUS_PAUSED)
        memcpy(frontier->rentalMons, rest, sizeof(*rest));
    SetContinueGameWarp(MAP_GROUP(lobby), MAP_NUM(lobby), -1, casino ? 7 : rest->palace.lobbyX, casino ? 8 : 7);
    SetContinueGameWarpStatus();
    u8 result = TrySavingData(SAVE_LINK);
    ClearContinueGameWarpStatus();

    // The snapshot belongs only to the suspended save, never to Factory.
    frontier->challengeStatus = 0;
    memset(frontier->rentalMons, 0, sizeof(frontier->rentalMons));
    return result == SAVE_STATUS_OK;
}

bool16 SaveFrontierRest(void)
{
    struct FrontierRest rest = { .signature = FRONTIER_REST_SIGNATURE, .facility = VarGet(VAR_FRONTIER_FACILITY) };
    if (rest.facility == FRONTIER_FACILITY_ARENA)
    {
        if (!StoreCasinoRest(&rest))
            return FALSE;
    }
    else if (rest.facility != FRONTIER_FACILITY_PALACE || !StorePalaceRest(&rest))
        return FALSE;
    return ValidRest(&rest) && WriteRestSave(CHALLENGE_STATUS_PAUSED, &rest);
}

u16 GetFrontierRestStatus(void)
{
    u32 facility = VarGet(VAR_FRONTIER_FACILITY);
    if (facility != FRONTIER_FACILITY_ARENA && facility != FRONTIER_FACILITY_PALACE)
        return 0;
    u16 lobby = facility == FRONTIER_FACILITY_ARENA ? MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY : MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY;
    if (gSaveBlock1Ptr->location.mapGroup != MAP_GROUP(lobby) || gSaveBlock1Ptr->location.mapNum != MAP_NUM(lobby))
        return 0;

    u8 status = gSaveBlock2Ptr->frontier.challengeStatus;
    if (status == CHALLENGE_STATUS_SAVING)
    {
        // The player reset after resuming without taking another rest.
        ResetPreparedFrontierStreak(facility);
        gSaveBlock2Ptr->frontier.challengeStatus = 0;
    }
    return status;
}

bool16 ResumeFrontierRest(void)
{
    if (!HasFrontierRest() || !ValidFrontierRest())
        return FALSE;

    struct FrontierRest rest;
    memcpy(&rest, gSaveBlock2Ptr->frontier.rentalMons, sizeof(rest));
    // Like the Tower, consume a rest before returning to the challenge.
    if (!WriteRestSave(CHALLENGE_STATUS_SAVING, &rest))
        return FALSE;
    if (rest.facility == FRONTIER_FACILITY_ARENA)
        RestoreCasinoRest(&rest);
    else
        RestorePalaceRest(&rest);
    return TRUE;
}
