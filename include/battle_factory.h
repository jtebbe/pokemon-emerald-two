#ifndef GUARD_BATTLE_FACTORY_H
#define GUARD_BATTLE_FACTORY_H

#define FACTORY_IV_INDEX 7 // Fixed save slot after the original opponent schedule
#define FACTORY_SET_INDEX(slot) (FACTORY_IV_INDEX + 1 + (slot) * 3)

void CallBattleFactoryFunction(void);
bool8 InBattleFactory(void);
u8 GetFactoryMonFixedIV(u8 challengeNum, bool8 isLastBattle);
void FillFactoryBrainParty(void);
void CreateFactoryOpponent(u32 slot, u16 setId, u8 iv);
enum FactorySwapResult
{
    FACTORY_SWAP_OK,
    FACTORY_SWAP_INVALID,
    FACTORY_SWAP_DUPLICATE_SPECIES,
    FACTORY_SWAP_DUPLICATE_ITEM,
};
enum FactorySwapResult CheckFactorySwap(u32 player, u32 opponent);
void SwapFactoryRental(u32 player, u32 opponent);
void StoreFactoryRental(struct RentalMon *rental, u16 monId, struct Pokemon *mon);
void RestoreFactoryRental(struct RentalMon *rental, struct Pokemon *mon);
u8 GetNumPastRentalsRank(u8 battleMode, u8 lvlMode);
void SetMonMoveAvoidReturn(struct Pokemon *mon, u16 moveArg, u8 moveSlot);

#endif // GUARD_BATTLE_FACTORY_H
