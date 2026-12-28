#ifndef GUARD_ENCOUNTER_RANDOMIZER_H
#define GUARD_ENCOUNTER_RANDOMIZER_H

#include "constants/encounter_randomizer.h"

#define ENCOUNTER_RANDOMIZER_SETTING_WEIGHTED             (1 << 0)
#define ENCOUNTER_RANDOMIZER_SETTING_RESTRICTED_LEGENDS   (1 << 1)
#define ENCOUNTER_RANDOMIZER_SETTING_SUBLEGENDS           (1 << 2)
#define ENCOUNTER_RANDOMIZER_SETTING_MYTHICALS            (1 << 3)

void EncounterRandomizer(void);
bool32 IsEncounterRandomizerEnabled(void);
bool32 IsEncounterRandomizerAllowedInCurrentMap(void);
u16 GetRandomizedWildEncounterSpecies(u16 species);
u16 GetRandomizedWildEncounterSpeciesForSlot(u16 species, u32 slotSalt);
u16 GetRandomizedWildEncounterSpeciesForSeed(u16 species, u16 seed, u16 settings);
u16 GetRandomizedWildEncounterSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 slotSalt);
u16 GetRandomizedGiftSpecies(u16 species, u32 giftSlot);
u16 GetRandomizedGiftSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 giftSlot);
u16 GetRandomizedGiftEggSpecies(u16 species, u32 giftSlot);
u16 GetRandomizedGiftEggSpeciesForSeedAndSlot(u16 species, u16 seed, u16 settings, u32 giftSlot);
bool32 IsValidEncounterRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings);
bool32 IsValidGiftEggRandomizerSpecies(u16 species, u16 originalSpecies, u16 settings);
u16 ScriptGetRandomizedGiftSpecies(void);
u16 ScriptGetRandomizedGiftEggSpecies(void);

#endif // GUARD_ENCOUNTER_RANDOMIZER_H
