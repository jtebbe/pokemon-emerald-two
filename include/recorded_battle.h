#ifndef GUARD_RECORDED_BATTLE_H
#define GUARD_RECORDED_BATTLE_H

#include "constants/battle.h"
#include "link.h"
#include "random.h"

extern rng_value_t gBattlePalaceMoveSelectionRngValue;

// In-memory input used by the scripted battle test runner only.
#define BATTLER_RECORD_SIZE 664

struct RecordedBattleSave
{
    struct Pokemon playerParty[PARTY_SIZE];
    struct Pokemon opponentParty[PARTY_SIZE];
    u8 playersName[MAX_LINK_PLAYERS][PLAYER_NAME_LENGTH + 1];
    u8 playersGender[MAX_LINK_PLAYERS];
    u32 playersTrainerId[MAX_LINK_PLAYERS];
    u8 playersLanguage[MAX_LINK_PLAYERS];
    rng_value_t rngSeed;
    u32 battleFlags;
    u8 playersBattlers[MAX_LINK_PLAYERS];
    u16 opponentA;
    u16 opponentB;
    u16 partnerId;
    u16 multiplayerId;
    u8 lvlMode;
    u8 frontierFacility;
    u8 frontierBrainSymbol;
    u8 battleScene:1;
    u8 textSpeed:3;
    u64 AI_scripts[MAX_BATTLERS_COUNT];
    u8 recordMixFriendName[PLAYER_NAME_LENGTH + 1];
    u8 recordMixFriendClass;
    u8 apprenticeId;
    u16 easyChatSpeech[EASY_CHAT_BATTLE_WORDS_COUNT];
    u8 recordMixFriendLanguage;
    u8 apprenticeLanguage;
    u8 battleRecord[MAX_BATTLERS_COUNT][BATTLER_RECORD_SIZE];
    u32 checksum;
};

enum
{
    RECORDED_BYTE, // Generic.
    RECORDED_ACTION_TYPE,
    RECORDED_MOVE_SLOT,
    RECORDED_MOVE_TARGET,
    RECORDED_PARTY_INDEX,
    RECORDED_BATTLE_PALACE_ACTION,
    RECORDED_ITEM_ID,
    RECORDED_ITEM_TARGET,
    RECORDED_ITEM_MOVE,
};

#if TESTING
extern u8 gRecordedBattleMultiplayerId;
void SetVariablesForRecordedBattle(struct RecordedBattleSave *src);
void SetPartiesFromRecordedSave(struct RecordedBattleSave *src);
u8 RecordedBattle_GetBattlerAction(u32 actionType, u8 battler);
u8 GetBattlerLinkPlayerGender(u32 battler);
u8 GetBattleSceneInRecordedBattle(void);
u8 GetTextSpeedInRecordedBattle(void);
u64 GetAiScriptsInRecordedBattle(u32 battler);
#else
#define gRecordedBattleMultiplayerId 0
#define GetBattleSceneInRecordedBattle() FALSE
#define GetTextSpeedInRecordedBattle() 0
#define GetAiScriptsInRecordedBattle(battler) 0
#endif
#endif
