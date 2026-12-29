#ifndef GUARD_GRAND_CASINO_H
#define GUARD_GRAND_CASINO_H

#include "constants/grand_casino.h"

struct Trainer;

#if TESTING
void GrandCasinoTestSetRules(u32 rules);
bool32 GrandCasinoTestPrepareParties(u32 rules);
bool32 GrandCasinoTestBuildRoster(u32 regulation, u16 *roster);
#endif

const struct Trainer *GetGrandCasinoOpponent(void);
bool16 ValidateGrandCasinoParty(void);
void StartGrandCasino(void);
bool32 GrandCasinoHasRule(u32 rules);
bool32 GrandCasinoOpponentSlotSwapped(u32 slot);
bool32 GrandCasinoGimmicksDisabled(void);
void GrandCasinoApplyStartingRules(void);
void RestoreGrandCasinoPlayerParty(void);
u32 GetGrandCasinoReelSymbolCount(void);
u32 GetGrandCasinoReelRule(u32 symbol);
u32 GetGrandCasinoReelResult(u32 reel);
void SpinGrandCasinoReels(void);

#endif
