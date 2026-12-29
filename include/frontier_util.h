#ifndef GUARD_FRONTIER_UTIL_H
#define GUARD_FRONTIER_UTIL_H

void CallFrontierUtilFunc(void);
u8 GetFrontierBrainStatus(void);
u8 GetFrontierBrainStatusForClear(u32 facility, u32 clear);
u32 GetNextFrontierBrainClear(u32 facility, u32 completed);
u16 GetFrontierCardBattlePoints(void);
void AwardFrontierClear(u32 facility, u16 points);
void CopyFrontierTrainerText(u8 whichText, u16 trainerId);
void ResetWinStreaks(void);
u32 GetFacilityWinStreakForMode(u32 facility, u32 battleMode);
u32 GetCurrentFacilityWinStreak(void);
void ResetFrontierTrainerIds(void);
u8 GetPlayerSymbolCountForFacility(u8 facility);
void ShowRankingHallRecordsWindow(void);
void ScrollRankingHallRecordsWindow(void);
void ClearRankingHallRecords(void);
void SaveGameFrontier(void);
u8 GetFrontierBrainTrainerPicIndex(void);
enum TrainerClassID GetFrontierBrainTrainerClass(void);
void CopyFrontierBrainTrainerName(u8 *dst);
bool8 IsFrontierBrainFemale(void);
void SetFrontierBrainObjEventGfx_2(void);
void CreateFrontierBrainPokemon(u8 requestedPartySize);
void SetFrontierBrainObjEventGfx(u8 facility);
bool32 IsGoldFrontierBrain(void);
const struct TrainerMon *GetCurrentFrontierBrainRoster(void);
const struct TrainerMon *GetFrontierBrainRoster(u32 facility, u32 mode, bool32 gold);
const enum FrontierTeamPreference *GetFrontierBrainPreferences(u32 facility, u32 mode, bool32 gold);
void ClearEnemyPartyAfterChallenge(void);
void ShowBattleFrontierCaughtBannedSpecies(void);

#endif // GUARD_FRONTIER_UTIL_H
