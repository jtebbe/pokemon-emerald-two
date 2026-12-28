#ifndef GUARD_SAVE_H
#define GUARD_SAVE_H

#include "main.h"

// Incompatible single-slot layout. Pages 0..4 hold the resident blocks,
// 5..26 hold PC data, 27 and 30 hold the redo log, 31 is recovery scratch.
#define SECTOR_DATA_SIZE 4084
#define SECTOR_FOOTER_SIZE 12
#define SECTOR_SIZE (SECTOR_DATA_SIZE + SECTOR_FOOTER_SIZE)
// The signature family distinguishes supported layouts from unrelated data.
// Keep the previous unversioned signature for diagnostics only.
#define SAVE_LEGACY_SIGNATURE 0x08012042
#define SAVE_FORMAT_VERSION   2
#define SAVE_FORMAT_FAMILY    0x50453200
#define SECTOR_SIGNATURE      (SAVE_FORMAT_FAMILY | SAVE_FORMAT_VERSION)
#define NUM_CORE_SAVE_SECTORS 5
#define NUM_PC_SAVE_SECTORS 22
#define NUM_SECTORS_PER_SLOT (NUM_CORE_SAVE_SECTORS + NUM_PC_SAVE_SECTORS)
#define SECTOR_LOG_FIRST 27
#define SECTOR_ID_HOF_1 28
#define SECTOR_ID_HOF_2 29
#define SECTOR_LOG_LAST 30
#define SECTOR_SCRATCH 31
#define SECTORS_COUNT 32
#define NUM_HOF_SECTORS 2

#define SAVE_STATUS_EMPTY    0
#define SAVE_STATUS_OK       1
#define SAVE_STATUS_CORRUPT  2
#define SAVE_STATUS_INCOMPATIBLE 3
#define SAVE_STATUS_NO_FLASH 4
#define SAVE_STATUS_ERROR    0xFF

// Do save types
enum
{
    SAVE_NORMAL,
    SAVE_LINK, // Link / Battle Frontier
    SAVE_EREADER, // deprecated in Emerald
    SAVE_HALL_OF_FAME,
    SAVE_OVERWRITE_DIFFERENT_FILE,
};

struct SaveSector
{
    u8 data[SECTOR_DATA_SIZE];
    u16 id;
    u16 checksum;
    u32 signature;
    u32 counter;
}; // size is SECTOR_SIZE (0x1000)

#define SECTOR_SIGNATURE_OFFSET offsetof(struct SaveSector, signature)
#define SECTOR_COUNTER_OFFSET   offsetof(struct SaveSector, counter)

extern u32 gDamagedSaveSectors;
extern u32 gSaveCounter;
extern u16 gSaveFileStatus;
extern MainCallback gGameContinueCallback;

extern struct SaveSector gSaveDataBuffer;

struct BoxPokemon;
bool32 SaveBoxMonValid(const struct BoxPokemon *mon);
bool32 SaveLogFull(void);
void ClearSaveData(void);
void Save_ResetSaveCounters(void);
u8 HandleSavingData(u8 saveType);
u8 TrySavingData(u8 saveType);
bool8 LinkFullSave_Init(void);
bool8 LinkFullSave_WriteSector(void);
bool8 LinkFullSave_ReplaceLastSector(void);
bool8 LinkFullSave_SetLastSectorSignature(void);
bool8 WriteSaveBlock2(void);
bool8 WriteSaveBlock1Sector(void);
u8 LoadGameSave(u8 saveType);
u16 GetSaveBlocksPointersBaseOffset(void);
void Task_LinkFullSave(u8 taskId);

// save_failed_screen.c
void DoSaveFailedScreen(u8 saveType);

bool32 SaveFlashAvailable(void);
void SaveFlashRead(u32 sector, u32 offset, void *dest, u32 size);
bool32 SaveFlashErase(u32 sector);
bool32 SaveFlashWriteBuffer(u32 sector);
u16 SaveSectorChecksum(const void *data, u32 size);
bool32 SaveReadPage(u32 page);
bool32 SaveStorageCheckpoint(void);

#endif // GUARD_SAVE_H
