#ifndef GUARD_NUZLOCKE_H
#define GUARD_NUZLOCKE_H

bool32 IsHardcoreNuzlockeEnabled(void);
bool32 IsHardcoreNuzlockeStarted(void);
void SetHardcoreNuzlockeEnabled(bool32 enabled);
void StartHardcoreNuzlocke(void);
void ResetHardcoreNuzlocke(void);
void Script_StartHardcoreNuzlocke(void);
u16 Script_IsHardcoreNuzlockeEnabled(void);
u16 Script_IsNuzlockeSelectedPartyNicknameValid(void);
u16 Script_IsNuzlockeSelectedBoxNicknameValid(void);
bool32 IsNuzlockeNicknameValid(u16 species, const u8 *nickname);
bool32 ShouldForceNuzlockeNickname(u16 species, const u8 *nickname);
bool32 IsHardcoreNuzlockeBattleItemAllowed(u16 itemId);
void HardcoreNuzlockePrepareWildBattle(bool32 isDouble);
void HardcoreNuzlockeClearBattleState(void);
bool32 HardcoreNuzlockeCanThrowBallAt(u16 species);
void HardcoreNuzlockeRegisterOwnedSpecies(u16 species);
void HardcoreNuzlockeRegisterCaughtSpecies(u16 species);
void Script_RegisterSelectedPartyNuzlockeFamily(void);
void Script_RegisterSelectedBoxNuzlockeFamily(void);
bool32 HardcoreNuzlockeIsSpeciesClauseDupe(u16 species);
bool32 HardcoreNuzlockeHasMapSecEncounter(u16 mapSec);
void HardcoreNuzlockeSetMapSecEncounter(u16 mapSec);
void HardcoreNuzlockeDeleteFaintedPartyMons(void);
bool32 HardcoreNuzlockePartyWiped(void);
bool32 HardcoreNuzlockeHandleBattleEnd(void);
void HardcoreNuzlockeDeleteSaveAndReset(void);

#endif // GUARD_NUZLOCKE_H
