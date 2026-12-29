#ifndef GUARD_FRONTIER_REST_H
#define GUARD_FRONTIER_REST_H

#include "constants/draft_house.h"
#include "constants/grand_casino.h"

#define FRONTIER_REST_SIGNATURE 0x5201

// Only one challenge can be suspended. Factory rentals and these snapshots
// share the same space on Flash, with challengeStatus and facility as the tag.
struct FrontierRest
{
    u16 signature;
    u16 previousOpponentGfx;
    u8 facility;
    u8 brainStatus;
    union
    {
        struct
        {
            u16 opponents[GRAND_CASINO_ROUNDS];
            u8 regulation;
            u8 round;
        } casino;
        struct
        {
            u16 pickedSets[DRAFT_HOUSE_TOTAL_PICKS];
            u8 pickedSlots[DRAFT_HOUSE_TOTAL_PICKS];
            u16 cpuTrainers[DRAFT_HOUSE_ORDER_SLOTS - 1];
            u8 entrants[DRAFT_HOUSE_ORDER_SLOTS];
            u8 roundSize;
            u8 playerPosition;
            u8 playerSlot;
            u8 lobbyX;
        } palace;
    };
};

bool32 StoreCasinoRest(struct FrontierRest *rest);
void RestoreCasinoRest(const struct FrontierRest *rest);
bool32 StorePalaceRest(struct FrontierRest *rest);
bool32 ValidPalaceRest(const struct FrontierRest *rest, u32 stage, u32 mode);
void RestorePalaceRest(const struct FrontierRest *rest);
bool32 HasFrontierRest(void);
bool32 ValidFrontierRest(void);
bool16 SaveFrontierRest(void);
u16 GetFrontierRestStatus(void);
bool16 ResumeFrontierRest(void);

#endif // GUARD_FRONTIER_REST_H
