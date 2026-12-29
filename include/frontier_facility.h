#ifndef GUARD_FRONTIER_FACILITY_H
#define GUARD_FRONTIER_FACILITY_H

struct Pokemon;
struct Trainer;
struct TrainerMon;

#define PREPARED_FRONTIER_PARTY_SIZE 4

#define FRONTIER_CANDIDATE_COUNT 8

struct FrontierScore
{
    u8 player;
    u8 opponent;
};

enum FrontierMatchResult
{
    FRONTIER_MATCH_NEXT_GAME,
    FRONTIER_MATCH_WON,
    FRONTIER_MATCH_LOST,
    FRONTIER_MATCH_ABORTED,
};

// Keep the four historical desk indices for records. All desks play doubles.
#define FRONTIER_MULTI_RESTRICTED FRONTIER_MODE_LINK_MULTIS
#define FACTORY_TEAM_SIZE FRONTIER_DOUBLES_PARTY_SIZE

void DescribeFrontierTeam(const struct TrainerMon *mons, u32 size, const u8 **report);
bool32 FrontierSameSpecies(u16 first, u16 second);
bool32 FrontierIsRestricted(u16 species);
bool32 FrontierIsSublegendary(u16 species);
u32 FrontierRestrictedLimit(u32 facility, u32 mode);
bool32 FrontierSpeciesAllowed(u32 facility, u32 mode, u16 species);
bool32 FrontierRosterAllowed(u32 facility, u32 mode, const u8 *order, u32 count);
void FrontierNormalizeMon(struct Pokemon *mon);
void FrontierNormalizeParty(void);
void FrontierSaveOriginalLevel(u32 slot, const struct Pokemon *mon);
u32 FrontierBringSize(u32 facility, u32 mode);
u32 FrontierPickSize(u32 facility, u32 mode, u32 available, bool32 brain);
enum FrontierMatchResult FrontierRecordGame(struct FrontierScore *score, u32 facility, u32 outcome);
void FrontierTrackMatch(u32 facility, enum FrontierMatchResult result, bool32 brain);
void FrontierTrackClear(u32 facility, u32 points);
void FrontierPreviewExit(bool32 confirmed);
void FrontierTrackSelection(const u8 *slots);
void FrontierAppendScore(u8 *text);
void SetFrontierPreviewSet(u32 slot, u16 setId);
bool32 ChooseFrontierPreviewParty(u32 profile, u32 offset, u32 size, u32 count, const u32 *matchups, u32 *order);

// Opponent IDs retain the five saved record-mixing slots between the original
// 300 trainers and the newer profiles. Never use a profile index as a save ID.
struct FrontierDialogue
{
    const u8 *greeting;
    const u8 *victory;
    const u8 *defeat;
    const u8 *offer;
    const u8 *accept;
    const u8 *decline;
};

const struct FrontierDialogue *GetFrontierDialogue(u32 trainerId);
u16 GetFrontierGuestId(u32 guest);
bool32 IsFrontierTrainerId(u32 trainerId);
u32 GetFrontierTrainerProfileId(u32 trainerId);
const struct Trainer *GetFrontierOpponent(u32 trainerId);
u32 GetFrontierOpponentCount(u32 facility);
u16 GetFrontierOpponentId(u32 facility, u32 index);
u16 DrawFrontierOpponent(u32 facility, const u16 *previous, u32 count);
u32 FrontierPointTarget(u32 facility, u32 streak);
u16 ChooseFactoryRentalSet(u32 mode, const u16 *offers, u32 count, u32 target);
u16 ChooseFrontierSetForMode(u32 facility, u32 mode, u32 trainerId, const u16 *picks, u32 count, u32 limit);
u16 ChooseFrontierSetWithLimit(u32 trainerId, const u16 *picks, u32 count, u32 limit);
u16 ChooseFrontierPartnerSet(u32 trainerId, const u16 *picks, u32 count, const u16 *excluded, u32 excludedCount);
u16 ChooseFrontierTrainerSet(u32 trainerId, const u16 *picks, u32 count);
u16 ChooseFrontierSetFromSample(u32 profileId, const u16 *picks, u32 count, const u16 *sample, u32 size);
const struct TrainerMon *GetFrontierFacilitySets(u32 *count);
const struct Trainer *GetFrontierFacilityTrainer(u32 index);
u32 GetFrontierFacilityTrainerCount(void);
u16 GetFrontierFacilityTrainerGraphics(const struct Trainer *trainer);
struct Pokemon *GetPalaceDraftParty(void);
void PrepareFrontierFacilityMatch(u32 battleType);
void FrontierAwardSymbol(u32 facility);
u16 GetPreparedFrontierClearStreak(u32 facility);
u16 GetPreparedFrontierClearRecord(u32 facility);
u8 GetPreparedFrontierBrainStatus(u32 facility);
void ResetPreparedFrontierStreak(u32 facility);
void AwardPreparedFrontierClear(u32 facility, u8 brainStatus);
void CreateFacilityMonSeeded(const struct TrainerMon *set, u16 level, u8 fixedIV, u32 otId, u32 seed, struct Pokemon *mon);

#endif
