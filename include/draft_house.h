#ifndef GUARD_DRAFT_HOUSE_H
#define GUARD_DRAFT_HOUSE_H

struct FrontierTrainer;
struct Trainer;

void ShowDraftHouse(void);
const struct FrontierTrainer *GetDraftHouseCpuTrainer(u32 draftSlot);
const struct Trainer *GetDraftHouseOpponent(void);
void RestoreDraftHousePlayerParty(void);

#if TESTING
struct FrontierDraftTags;
struct TrainerMon;
s32 DraftHouseTestScoreMon(s32 points, const struct TrainerMon *mon, const struct TrainerMon *teammate,
                           const struct TrainerMon *availablePartner, u32 preference, const struct FrontierDraftTags *tags);
#endif

#endif // GUARD_DRAFT_HOUSE_H
