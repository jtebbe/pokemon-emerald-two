#ifndef GUARD_PC_STORAGE_H
#define GUARD_PC_STORAGE_H

#define PC_CACHE_BOXES 3
#define PC_MONS_PER_PAGE (SECTOR_DATA_SIZE / sizeof(struct BoxPokemon))

// Box pointers last only while their box remains resident. For a distant
// lookup, keep a box/slot pair or a value copy, never the old pointer.
struct BoxPokemon *PCStorageBox(u32 box);
void PCStoragePrefetch(u32 box);
bool32 PCStorageWindow(u32 box);
void PCStorageReset(bool32 fresh);
bool32 PCStorageFaulted(void);
bool32 PCStorageFresh(void);
bool32 PCStorageStage(void);
bool32 PCStoragePageChanged(u32 page);
void PCStoragePageEdits(u32 page, const struct BoxPokemon **edits);
void PCStorageSaved(void);
void PCStorageNoteEdit(void);
bool32 PCStorageNeedsCheckpoint(void);
bool32 PCStorageFinish(void);
s32 PCStorageIndex(const struct BoxPokemon *mon);
#if TESTING
void PCStorageTestFlash(u8 *normalSectors, s32 failAfterBytes);
void PCStorageTestFailure(s32 failAfterBytes);
void PCStorageTestWriteFailure(s32 sector);
u32 PCStorageTestResidentCount(void);
u32 PCStorageTestWrites(void);
u32 PCStorageTestReads(void);
u32 PCStorageTestReadBytes(void);
u32 PCStorageTestErases(void);
#endif
#endif
