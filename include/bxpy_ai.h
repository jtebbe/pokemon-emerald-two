#ifndef GUARD_BXPY_AI_H
#define GUARD_BXPY_AI_H

#include "battle.h"
#include "battle_ai_main.h"

struct BXPYAiPartyData
{
    u32 scores[PARTY_SIZE];
    u32 profile;
    u8 trainer;
    u8 size;
    u8 count;
    bool8 brain;
    u32 checkedMatchups; // Convenient debugging tool
};

struct BXPYOption
{
    s32 score;
    u8 first;
    u8 second;
};

void BXPY_PrepareTrainer(enum BattlerId battler, struct BXPYAiPartyData *data, u32 pickSize);
struct BXPYOption BXPY_ChooseOption(struct BXPYOption *options, u32 count, bool32 brain);
void BXPY_ChooseParty(const struct BXPYAiPartyData *a, u8 *orderA, const struct BXPYAiPartyData *b, u8 *orderB);
void BXPY_ScorePartyMons(enum BattlerId battler, struct BXPYAiPartyData *bxpyAiPartyData);
void BXPY_ClearAIData(void);
bool32 BXPY_SetupAIData(void);

#endif // GUARD_BXPY_AI_H
