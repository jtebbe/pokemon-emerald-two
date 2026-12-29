#include "global.h"
#include "constants/battle_pyramid.h"
#include "save.h"
#include "frontier_facility.h"
#include "frontier_rest.h"
#include "battle_factory.h"
#include "data.h"
#include "load_save.h"
#include "item.h"
#include "new_game.h"
#include "overworld.h"
#include "hall_of_fame.h"
#include "pc_storage.h"
#include "fieldmap.h"
#include "task.h"
#include "link.h"
#include "pokeball.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/battle_frontier_trainers.h"
#include "constants/battle_partner.h"
#include "constants/battle_tower.h"
#include "constants/frontier_util.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/trainers.h"
#include "constants/game_stat.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/region_map_sections.h"

COMMON_DATA u32 gDamagedSaveSectors = 0;
COMMON_DATA u32 gSaveCounter = 0;
COMMON_DATA u16 gSaveFileStatus = 0;
COMMON_DATA MainCallback gGameContinueCallback = NULL;
EWRAM_DATA struct SaveSector gSaveDataBuffer = {0};

#define LOG_BODY (SECTOR_SIGNATURE ^ 0x5245444F)
#define LOG_SEAL (SECTOR_SIGNATURE ^ 0x5345414C)
#define LOG_END 0xFFFF
#define LOG_FILL 0x8000u
#define PAGE_WORDS (SECTOR_DATA_SIZE / 4)
// Page zero starts with an invariant header. Bump SAVE_FORMAT_VERSION when
// field semantics or offsets change, even when the block lengths do not.
struct SaveLayout
{
    u16 version;
    u16 block2Size;
    u16 block1Size;
    u16 block3Size;
    u16 storageSize;
    u16 boxMonSize;
    u16 boxCount;
    u16 slotsPerBox;
};

static const struct SaveLayout sLayout =
{
    .version = SAVE_FORMAT_VERSION,
    .block2Size = sizeof(struct SaveBlock2),
    .block1Size = sizeof(struct SaveBlock1),
    .block3Size = sizeof(struct SaveBlock3),
    .storageSize = sizeof(struct PokemonStorage),
    .boxMonSize = sizeof(struct BoxPokemon),
    .boxCount = TOTAL_BOXES_COUNT,
    .slotsPerBox = IN_BOX_COUNT,
};

STATIC_ASSERT(TRAINER_PARTNER(PARTNER_COUNT) <= TRAINER_PREPARED_FACILITY, PartnerIdsFit);
STATIC_ASSERT(TRAINERS_COUNT <= MAX_TRAINERS_COUNT && MAX_TRAINERS_COUNT <= SAVE_TRAINER_FLAG_CAPACITY, TrainerFlagsFit);
STATIC_ASSERT(NATIONAL_DEX_COUNT <= SAVE_DEX_CAPACITY, NationalDexFits);
STATIC_ASSERT(NUM_SPECIES <= SAVE_NUZLOCKE_SPECIES_CAPACITY, NuzlockeSpeciesFit);
STATIC_ASSERT(MAPSEC_COUNT <= SAVE_MAPSEC_CAPACITY && MAPSEC_COUNT <= METLOC_SPECIAL_EGG, MapSectionsFit);
STATIC_ASSERT(SECTORS_COUNT * SECTOR_SIZE == 128 * 1024, SaveFitsFlash);
STATIC_ASSERT(NUM_SECTORS_PER_SLOT == SECTOR_LOG_FIRST && SECTOR_LOG_FIRST + 1 == SECTOR_ID_HOF_1
           && SECTOR_ID_HOF_1 + NUM_HOF_SECTORS == SECTOR_LOG_LAST && SECTOR_LOG_LAST + 1 == SECTOR_SCRATCH
           && SECTOR_SCRATCH + 1 == SECTORS_COUNT, SaveSectorsDisjoint);
STATIC_ASSERT(sizeof(struct SaveLayout) == 16, SaveLayoutHeaderSize);
STATIC_ASSERT(SAVE_FORMAT_VERSION > 0 && SAVE_FORMAT_VERSION <= 255, SaveVersionFits);
STATIC_ASSERT(sizeof(struct SaveSector) == SECTOR_SIZE, SaveSectorSize);
STATIC_ASSERT(sizeof(struct SaveLayout) + sizeof(struct SaveBlock1) + sizeof(struct SaveBlock2) + sizeof(struct SaveBlock3)
            + sizeof(struct PokemonStorage) + sizeof(gTMHMPocketExtension) <= NUM_CORE_SAVE_SECTORS * SECTOR_DATA_SIZE, ResidentDataFits);
STATIC_ASSERT(sizeof(gTMHMPocketExtension) == 40, MachineExtensionSize);
STATIC_ASSERT(NUM_SECTORS_PER_SLOT * PAGE_WORDS < LOG_END, LogOffsetFits);

// A transaction is a sorted list of (word offset, word count, replacement
// words). The seal is programmed last. Scratch preserves a complete replacement
// page while the corresponding home sector is being erased.
static EWRAM_DATA u16 sLog[SECTOR_DATA_SIZE] = {0};
static EWRAM_DATA bool8 sFailed = FALSE;
static EWRAM_DATA bool8 sLogFull = FALSE;

bool32 SaveLogFull(void)
{
    return sLogFull;
}

static u16 Checksum(void)
{
    return SaveSectorChecksum(gSaveDataBuffer.data, SECTOR_DATA_SIZE)
         ^ gSaveDataBuffer.id ^ gSaveDataBuffer.counter ^ (gSaveDataBuffer.counter >> 16);
}

static bool32 WritePage(u32 physical, u16 id, u32 magic, u32 generation)
{
    gSaveDataBuffer.id = id;
    gSaveDataBuffer.counter = generation;
    gSaveDataBuffer.signature = magic;
    gSaveDataBuffer.checksum = Checksum();
    return SaveFlashWriteBuffer(physical);
}

static bool32 ReadPage(u32 physical, u16 id, u32 magic)
{
    SaveFlashRead(physical, 0, &gSaveDataBuffer, SECTOR_SIZE);
    return gSaveDataBuffer.signature == magic && gSaveDataBuffer.id == id
        && gSaveDataBuffer.checksum == Checksum();
}

bool32 SaveReadPage(u32 page)
{
    return ReadPage(page, page, SECTOR_SIGNATURE);
}

// Only decode a checked layout. A migration for a future format belongs
// here, before any bytes are interpreted as the current in-memory structs.
static u8 CheckLayout(void)
{
    u32 signature = gSaveDataBuffer.signature;
    if (signature == UINT32_MAX)
        return SAVE_STATUS_EMPTY;
    if (gSaveDataBuffer.id != 0 || gSaveDataBuffer.checksum != Checksum())
        return SAVE_STATUS_CORRUPT;
    if (signature == SAVE_LEGACY_SIGNATURE)
        return SAVE_STATUS_INCOMPATIBLE;
    if ((signature & ~0xFFu) != SAVE_FORMAT_FAMILY)
        return SAVE_STATUS_CORRUPT;

    struct SaveLayout layout;
    memcpy(&layout, gSaveDataBuffer.data, sizeof(layout));
    if (layout.version != (signature & 0xFF))
        return SAVE_STATUS_CORRUPT;
    if (memcmp(&layout, &sLayout, sizeof(layout)) != 0)
        return SAVE_STATUS_INCOMPATIBLE;
    return SAVE_STATUS_OK;
}

// Every segment starts and ends on a word boundary. During a journaled
// save the checked page stays intact while we compare it to resident RAM.
STATIC_ASSERT(sizeof(struct SaveBlock1) % 4 == 0 && sizeof(struct SaveBlock2) % 4 == 0
           && sizeof(struct SaveBlock3) % 4 == 0 && sizeof(struct PokemonStorage) % 4 == 0
           && sizeof(struct BoxPokemon) % 4 == 0, SaveSegmentsAligned);

struct SaveLogCursor
{
    u32 used;
    u32 lastRun;
};

static bool32 AppendChanges(u32 page, u32 offset, const void *src, u32 size, struct SaveLogCursor *log)
{
    const u32 *old = (const void *)(gSaveDataBuffer.data + offset);
    const u32 *words = src;
    u32 length = size / sizeof(u32);
    for (u32 i = 0; i < length;)
    {
        // Always publish page zero so its generation advances on a PC-only edit.
        if (old[i] == words[i] && (page || offset || i))
        {
            i++;
            continue;
        }
        u32 start = i++;
        // A fill costs two words. Four equal words also pay for splitting
        // a literal run on either side. Include unchanged words in a fill.
        while (i < length && words[i] == words[start])
            i++;
        bool32 fill = i - start >= 4;
        if (!fill)
        {
            i = start + 1;
            while (i < length && old[i] != words[i])
            {
                if (i + 3 < length && words[i] == words[i + 1]
                    && words[i] == words[i + 2] && words[i] == words[i + 3])
                    break;
                i++;
            }
        }
        u32 count = i - start;
        u32 address = page * PAGE_WORDS + offset / sizeof(u32) + start;
        u32 stored = fill ? 1 : count;
        // Adjacent literal runs can span blocks or mons within one page.
        bool32 extend = !fill && log->used && sLog[log->lastRun] / PAGE_WORDS == page
                     && sLog[log->lastRun] + sLog[log->lastRun + 1] == address;
        if (log->used + (extend ? 0 : 2) + stored * 2 >= ARRAY_COUNT(sLog))
            return FALSE;
        if (extend)
            sLog[log->lastRun + 1] += count;
        else
        {
            log->lastRun = log->used;
            sLog[log->used++] = address;
            sLog[log->used++] = count | (fill ? LOG_FILL : 0);
        }
        memcpy(sLog + log->used, words + start, stored * sizeof(u32));
        log->used += stored * 2;
    }
    return TRUE;
}

enum SaveTransfer
{
    LOAD_CORE,
    WRITE_PAGE,
    LOG_CHANGES,
};

static bool32 TransferCore(u32 page, enum SaveTransfer op, struct SaveLogCursor *log)
{
    struct SaveLayout header = sLayout;
    const struct { void *data; u32 size; } blocks[] =
    {
        { &header, sizeof(header) },
        { gSaveBlock2Ptr, sizeof(*gSaveBlock2Ptr) },
        { gSaveBlock1Ptr, sizeof(*gSaveBlock1Ptr) },
        { gSaveBlock3Ptr, sizeof(*gSaveBlock3Ptr) },
        { gPokemonStoragePtr, sizeof(*gPokemonStoragePtr) },
        { &gTMHMPocketExtension, sizeof(gTMHMPocketExtension) },
    };
    u32 pageStart = page * SECTOR_DATA_SIZE;
    u32 start = 0;
    if (op == WRITE_PAGE)
        memset(gSaveDataBuffer.data, 0, SECTOR_DATA_SIZE);
    for (u32 i = 0; i < ARRAY_COUNT(blocks); i++)
    {
        u32 first = max(pageStart, start);
        u32 end = min(pageStart + SECTOR_DATA_SIZE, start + blocks[i].size);
        if (first < end)
        {
            u32 offset = first - pageStart;
            u8 *ram = (u8 *)blocks[i].data + (first - start);
            u8 *disk = gSaveDataBuffer.data + offset;
            if (op == LOAD_CORE)
                memcpy(ram, disk, end - first);
            else if (op == WRITE_PAGE)
                memcpy(disk, ram, end - first);
            else if (!AppendChanges(page, offset, ram, end - first, log))
                return FALSE;
        }
        start += blocks[i].size;
    }
    return TRUE;
}

static bool32 UpdatePage(u32 page, enum SaveTransfer op, struct SaveLogCursor *log)
{
    if (page < NUM_CORE_SAVE_SECTORS)
        return TransferCore(page, op, log);

    const struct BoxPokemon *edits[PC_MONS_PER_PAGE];
    PCStoragePageEdits(page - NUM_CORE_SAVE_SECTORS, edits);
    for (u32 i = 0; i < ARRAY_COUNT(edits); i++)
    {
        if (edits[i] == NULL)
            continue;
        u32 offset = i * sizeof(struct BoxPokemon);
        if (op == WRITE_PAGE)
            memcpy(gSaveDataBuffer.data + offset, edits[i], sizeof(struct BoxPokemon));
        else if (!AppendChanges(page, offset, edits[i], sizeof(struct BoxPokemon), log))
            return FALSE;
    }
    return TRUE;
}

// Check the entire sealed log before making even the first home write.
static bool32 ValidLog(void)
{
    u32 next = 0;
    if (sLog[0] != 0)
        return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(sLog);)
    {
        u32 address = sLog[i++];
        if (address == LOG_END)
            return TRUE;
        if (i == ARRAY_COUNT(sLog) || address < next || address >= NUM_SECTORS_PER_SLOT * PAGE_WORDS)
            return FALSE;
        u32 run = sLog[i++];
        u32 count = run & ~LOG_FILL;
        if (!count || address % PAGE_WORDS + count > PAGE_WORDS)
            return FALSE;
        next = address + count;
        i += (run & LOG_FILL) ? 2 : 2 * count;
    }
    return FALSE;
}

static bool32 Replay(u32 generation)
{
    if (!ValidLog())
        return FALSE;
    u32 cursor = 0;
    while (cursor < ARRAY_COUNT(sLog) && sLog[cursor] != LOG_END)
    {
        u32 page = sLog[cursor] / PAGE_WORDS;
        if (page >= NUM_SECTORS_PER_SLOT)
            return FALSE;
        if (!SaveReadPage(page))
        {
            if (!ReadPage(SECTOR_SCRATCH, page, SECTOR_SIGNATURE) || gSaveDataBuffer.counter != generation
                || !SaveFlashWriteBuffer(page))
                return FALSE;
        }
        bool32 done = gSaveDataBuffer.counter == generation;
        while (cursor < ARRAY_COUNT(sLog) && sLog[cursor] / PAGE_WORDS == page)
        {
            u32 start = sLog[cursor++] % PAGE_WORDS;
            u32 run = sLog[cursor++];
            u32 count = run & ~LOG_FILL;
            u8 *dest = gSaveDataBuffer.data + start * 4;
            if (run & LOG_FILL)
            {
                for (u32 i = 0; i < count; i++)
                    memcpy(dest + i * 4, sLog + cursor, 4);
                cursor += 2;
            }
            else
            {
                memcpy(dest, sLog + cursor, count * 4);
                cursor += count * 2;
            }
        }
        if (!done && (!WritePage(SECTOR_SCRATCH, page, SECTOR_SIGNATURE, generation)
                   || !SaveFlashWriteBuffer(page)))
            return FALSE;
    }
    return cursor < ARRAY_COUNT(sLog) && SaveFlashErase(SECTOR_LOG_LAST);
}

static bool32 Recover(void)
{
    u32 magic;
    SaveFlashRead(SECTOR_LOG_LAST, SECTOR_SIGNATURE_OFFSET, &magic, sizeof(magic));
    if (magic != LOG_SEAL)
        return TRUE;
    if (!ReadPage(SECTOR_LOG_LAST, SECTOR_LOG_LAST, LOG_SEAL))
        return FALSE;
    u32 generation = gSaveDataBuffer.counter;
    memcpy((u8 *)sLog + SECTOR_DATA_SIZE, gSaveDataBuffer.data, SECTOR_DATA_SIZE);
    if (!ReadPage(SECTOR_LOG_FIRST, SECTOR_LOG_FIRST, LOG_BODY) || generation != gSaveDataBuffer.counter)
        return FALSE;
    memcpy(sLog, gSaveDataBuffer.data, SECTOR_DATA_SIZE);
    return Replay(generation);
}

static bool32 Changed(u32 page)
{
    return page < NUM_CORE_SAVE_SECTORS || PCStoragePageChanged(page - NUM_CORE_SAVE_SECTORS);
}

// Only compact the on-disk copy. A storage menu may still have live
// pointers and sprites that refer to the original party positions.
static void CompactSavedParty(void)
{
    u32 dest = 0;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = GetSavedPlayerPartyMon(i);
        if (mon->box.species != SPECIES_NONE)
            SavePlayerPartyMon(dest++, mon);
    }
    *GetSavedPlayerPartyCount() = dest;
    while (dest < PARTY_SIZE)
        ZeroMonData(GetSavedPlayerPartyMon(dest++));
}

static EWRAM_DATA bool8 sDirect = FALSE;
static EWRAM_DATA bool8 sLinkPrepared = FALSE;
static EWRAM_DATA u8 sLinkWarpFlags = 0;

static bool32 PrepareSave(bool32 overwrite, bool32 checkpoint)
{
    sLogFull = FALSE;
    if ((!overwrite && (gSaveFileStatus == SAVE_STATUS_INCOMPATIBLE || gSaveFileStatus == SAVE_STATUS_CORRUPT))
     || sFailed || !SaveFlashAvailable() || !PCStorageStage())
        return FALSE;
    bool32 fresh = PCStorageFresh();
    if (fresh && !overwrite && gSaveFileStatus == SAVE_STATUS_OK)
        return FALSE;
    CopyPartyAndObjectsToSave();
    if (checkpoint)
        CompactSavedParty();
    if (overwrite && fresh && (!SaveFlashErase(SECTOR_ID_HOF_1) || !SaveFlashErase(SECTOR_ID_HOF_2)))
        return FALSE;

    struct SaveLogCursor log = {0};
    sDirect = fresh;
    if (!fresh)
    {
        for (u32 page = 0; page < NUM_SECTORS_PER_SLOT; page++)
        {
            if (!Changed(page))
                continue;
            if (!SaveReadPage(page))
                return FALSE;
            if (!UpdatePage(page, LOG_CHANGES, &log))
            {
                // Never invalidate a good header to make an oversized save.
                // No flash writes have happened. A smaller batch can retry.
                sLogFull = TRUE;
                return FALSE;
            }
        }
    }
    if (!sDirect)
    {
        sLog[log.used++] = LOG_END;
        memset(sLog + log.used, 0, sizeof(sLog) - log.used * sizeof(*sLog));
    }
    return TRUE;
}

static bool32 WriteLogBody(void)
{
    if (sDirect)
        return TRUE;
    memcpy(gSaveDataBuffer.data, sLog, SECTOR_DATA_SIZE);
    return WritePage(SECTOR_LOG_FIRST, SECTOR_LOG_FIRST, LOG_BODY, gSaveCounter + 1);
}

static bool32 PublishSave(void)
{
    u32 generation = gSaveCounter + 1;
    if (sDirect)
    {
        // Initial format or explicit replacement only. Invalidate the
        // header first and publish it last so a mixed save cannot be loaded.
        if (!SaveFlashErase(SECTOR_LOG_LAST) || !SaveFlashErase(0))
            return FALSE;
        for (u32 page = 1; page < NUM_SECTORS_PER_SLOT; page++)
        {
            if (!Changed(page))
                continue;
            memset(gSaveDataBuffer.data, 0, SECTOR_DATA_SIZE);
            if (!UpdatePage(page, WRITE_PAGE, NULL) || !WritePage(page, page, SECTOR_SIGNATURE, generation))
                return FALSE;
        }
        TransferCore(0, WRITE_PAGE, NULL);
        if (!WritePage(0, 0, SECTOR_SIGNATURE, generation))
            return FALSE;
    }
    else
    {
        memcpy(gSaveDataBuffer.data, (u8 *)sLog + SECTOR_DATA_SIZE, SECTOR_DATA_SIZE);
        if (!WritePage(SECTOR_LOG_LAST, SECTOR_LOG_LAST, LOG_SEAL, generation) || !Replay(generation))
            return FALSE;
    }
    gSaveCounter = generation;
    PCStorageSaved();
    gDifferentSaveFile = FALSE;
    gSaveFileStatus = SAVE_STATUS_OK;
    return TRUE;
}

void Save_ResetSaveCounters(void)
{
    gSaveCounter = 0;
    gDamagedSaveSectors = 0;
    sFailed = FALSE;
    sLogFull = FALSE;
    sLinkPrepared = FALSE;
}

void ClearSaveData(void)
{
    for (u32 i = 0; i < SECTORS_COUNT; i++)
        SaveFlashErase(i);
    PCStorageReset(TRUE);
    Save_ResetSaveCounters();
}

static bool32 HallOfFame(bool32 load)
{
    if (!gHoFSaveBuffer)
        return FALSE;
    for (u32 i = 0; i < NUM_HOF_SECTORS; i++)
    {
        u32 page = SECTOR_ID_HOF_1 + i;
        u8 *ptr = (u8 *)gHoFSaveBuffer + i * SECTOR_DATA_SIZE;
        if (load)
        {
            if (!SaveReadPage(page))
                return FALSE;
            memcpy(ptr, gSaveDataBuffer.data, SECTOR_DATA_SIZE);
        }
        else
        {
            memcpy(gSaveDataBuffer.data, ptr, SECTOR_DATA_SIZE);
            if (!WritePage(page, page, SECTOR_SIGNATURE, gSaveCounter))
                return FALSE;
        }
    }
    if (load)
        for (u32 i = 0; i < HALL_OF_FAME_MAX_TEAMS; i++)
            for (u32 j = 0; j < PARTY_SIZE; j++)
                if (gHoFSaveBuffer[i].mon[j].species > SPECIES_EGG)
                    return FALSE;
    return TRUE;
}

u8 HandleSavingData(u8 saveType)
{
    if (saveType == SAVE_HALL_OF_FAME && GetGameStat(GAME_STAT_ENTERED_HOF) < 999)
        IncrementGameStat(GAME_STAT_ENTERED_HOF);
    if (sLinkPrepared || !PrepareSave(saveType == SAVE_OVERWRITE_DIFFERENT_FILE, FALSE)
     || !WriteLogBody() || !PublishSave()
     || (saveType == SAVE_HALL_OF_FAME && !HallOfFame(FALSE)))
    {
        if (!sLogFull)
            sFailed = TRUE;
        return SAVE_STATUS_ERROR;
    }
    return SAVE_STATUS_OK;
}

u8 TrySavingData(u8 saveType)
{
    if (!SaveFlashAvailable())
        return SAVE_STATUS_ERROR;
    u8 result = HandleSavingData(saveType);
    if (result != SAVE_STATUS_OK)
        DoSaveFailedScreen(saveType);
    return result;
}

bool32 SaveStorageCheckpoint(void)
{
    // Never implicitly overwrite another character's file.
    if (!SaveFlashAvailable() || (gDifferentSaveFile && gSaveFileStatus != SAVE_STATUS_EMPTY))
        return FALSE;
    if (gBackupMapLayout.map != NULL)
        SaveMapView();
    if (sLinkPrepared || !PrepareSave(FALSE, TRUE) || !WriteLogBody() || !PublishSave())
    {
        if (!sLogFull)
            sFailed = TRUE;
        return FALSE;
    }
    return TRUE;
}

// Validate raw IDs before any access to the species, move or item tables.
// Empty records may have stale bytes after the species has been cleared.
bool32 SaveBoxMonValid(const struct BoxPokemon *mon)
{
    return mon->species == SPECIES_NONE
        || (mon->species < NUM_SPECIES && mon->heldItem < ITEMS_COUNT
         && mon->move1 < MOVES_COUNT && mon->move2 < MOVES_COUNT
         && mon->move3 < MOVES_COUNT && mon->move4 < MOVES_COUNT
         && mon->abilityNum < NUM_ABILITY_SLOTS && mon->teraType < NUMBER_OF_MON_TYPES
         && mon->pokeball < POKEBALL_COUNT);
}

static bool32 ValidTowerMon(const struct BattleTowerPokemon *mon)
{
    if (!mon->species)
        return TRUE;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        if (mon->moves[i] >= MOVES_COUNT)
            return FALSE;
    return mon->species < NUM_SPECIES && mon->heldItem < ITEMS_COUNT
        && mon->nature < NUM_NATURES && mon->teraType < NUMBER_OF_MON_TYPES
        && mon->abilityNum < NUM_ABILITY_SLOTS && mon->level <= MAX_LEVEL;
}

static bool32 ValidTowerRecord(const struct EmeraldBattleTowerRecord *record)
{
    if (record->lvlMode >= FRONTIER_LVL_MODE_COUNT || record->facilityClass >= FACILITY_CLASSES_COUNT)
        return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(record->party); i++)
        if (!ValidTowerMon(&record->party[i]))
            return FALSE;
    return TRUE;
}

static bool32 HasSavedTowerPartner(const struct BattleFrontier *frontier)
{
    u32 mode = gSaveBlock1Ptr->vars[VAR_FRONTIER_BATTLE_MODE - VARS_START];
    return frontier->challengeStatus == CHALLENGE_STATUS_PAUSED
        && gSaveBlock1Ptr->vars[VAR_FRONTIER_FACILITY - VARS_START] == FRONTIER_FACILITY_TOWER
        && (mode == FRONTIER_MODE_MULTIS || mode == FRONTIER_MULTI_RESTRICTED);
}

static bool32 ValidTowerPartner(const struct BattleFrontier *frontier)
{
    if (!HasSavedTowerPartner(frontier))
        return TRUE;
    u32 id = frontier->trainerIds[TOWER_PARTNER_ID];
    u32 limit;
    // Visiting Brains use ordinary Frontier sets too. The host can only be an opponent.
    if (IsFrontierTrainerId(id) && id != GetFrontierGuestId(FRONTIER_FACILITY_TOWER))
        limit = NUM_CUSTOM_FRONTIER_MONS;
    else if (id >= TRAINER_RECORD_MIXING_FRIEND && id < TRAINER_RECORD_MIXING_FRIEND + BATTLE_TOWER_RECORD_COUNT)
        limit = FRONTIER_ROSTER_SIZE;
    else if (id >= TRAINER_RECORD_MIXING_APPRENTICE && id < TRAINER_RECORD_MIXING_APPRENTICE + APPRENTICE_COUNT)
        limit = MULTI_PARTY_SIZE;
    else
        return FALSE;
    for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
        if (frontier->trainerIds[TOWER_PARTNER_MONS + i] >= limit)
            return FALSE;
    return TRUE;
}

// These four restricted sets were removed. Prefer their final evolutions,
// then another restricted set if species or held items would overlap.
static void ReplaceRetiredFrontierSets(u16 *ids, u32 size)
{
    for (u32 slot = 0; slot < size; slot++)
    {
        if (ids[slot] < CUSTOM_FRONTIER_MON_COSMOG_RESTRICTED_1 || ids[slot] > CUSTOM_FRONTIER_MON_COSMOEM_RESTRICTED_2)
            continue;

        u32 count;
        const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
        for (u32 id = CUSTOM_FRONTIER_MON_SOLGALEO_RESTRICTED_1; id < count; id++)
        {
            if (!FrontierIsRestricted(sets[id].species))
                continue;
            u32 i;
            for (i = 0; i < size; i++)
            {
                const struct TrainerMon *other = &sets[ids[i]];
                if (other->species == sets[id].species || (other->heldItem && other->heldItem == sets[id].heldItem))
                    break;
            }
            if (i == size)
            {
                ids[slot] = id;
                break;
            }
        }
    }
}

static void RestoreFrontierSetIds(struct BattleFrontier *frontier)
{
    // Player and Tucker entries store species directly. Record partners
    // use indices into their own teams. Neither is a catalog reference.
    for (u32 i = 0; i < DOME_TOURNAMENT_TRAINERS_COUNT; i++)
    {
        u32 id = frontier->domeTrainers[i].trainerId;
        if (id != TRAINER_PLAYER && id != TRAINER_FRONTIER_BRAIN)
            ReplaceRetiredFrontierSets(frontier->domeMonIds[i], FRONTIER_ROSTER_SIZE);
    }
    if (HasSavedTowerPartner(frontier) && IsFrontierTrainerId(frontier->trainerIds[TOWER_PARTNER_ID]))
        ReplaceRetiredFrontierSets(&frontier->trainerIds[TOWER_PARTNER_MONS], MULTI_PARTY_SIZE);
}

static bool32 ValidFactorySchedule(const struct BattleFrontier *frontier)
{
    if (frontier->challengeStatus != CHALLENGE_STATUS_PAUSED
     || gSaveBlock1Ptr->vars[VAR_FRONTIER_FACILITY - VARS_START] != FRONTIER_FACILITY_FACTORY)
        return TRUE;

    u32 mode = gSaveBlock1Ptr->vars[VAR_FRONTIER_BATTLE_MODE - VARS_START];
    u32 count;
    const struct TrainerMon *sets = GetFrontierFacilitySets(&count);
    if (mode > FRONTIER_MODE_DOUBLES || frontier->trainerIds[FACTORY_IV_INDEX] > MAX_PER_STAT_IVS)
        return FALSE;
    for (u32 i = 0; i < FACTORY_TEAM_SIZE; i++)
    {
        const struct RentalMon *rental = &frontier->rentalMons[i];
        u32 id = frontier->trainerIds[FACTORY_SET_INDEX(i)];
        if (id >= count || rental->monId >= count
         || !FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, mode, sets[id].species)
         || !FrontierSpeciesAllowed(FRONTIER_FACILITY_FACTORY, mode, rental->mon.species))
            return FALSE;
    }
    return TRUE;
}

static bool32 ValidFrontier(const struct BattleFrontier *frontier)
{
    // The Dome stores its last level and mode one-based, with zero for no history.
    if (frontier->challengeStatus > CHALLENGE_STATUS_LOST || frontier->lvlMode >= FRONTIER_LVL_MODE_COUNT
     || frontier->towerLvlMode >= FRONTIER_LVL_MODE_COUNT || frontier->domeLvlMode > FRONTIER_LVL_MODE_COUNT
     || frontier->domeBattleMode > ARRAY_COUNT(frontier->domeWinStreaks)
     || !ValidTowerRecord(&frontier->towerPlayer) || !ValidTowerPartner(frontier) || !ValidFactorySchedule(frontier))
        return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(frontier->towerRecords); i++)
        if (!ValidTowerRecord(&frontier->towerRecords[i]))
            return FALSE;
    for (u32 i = 0; i < APPRENTICE_COUNT; i++)
    {
        const struct Apprentice *apprentice = &gSaveBlock2Ptr->apprentices[i];
        for (u32 j = 0; j < ARRAY_COUNT(apprentice->party); j++)
        {
            const struct ApprenticeMon *mon = &apprentice->party[j];
            if (mon->species >= NUM_SPECIES || mon->item >= ITEMS_COUNT)
                return FALSE;
            for (u32 k = 0; k < MAX_MON_MOVES; k++)
                if (mon->moves[k] >= MOVES_COUNT)
                    return FALSE;
        }
    }
    for (u32 i = 0; i < ARRAY_COUNT(frontier->progress); i++)
        if (frontier->progress[i].difficulty > FRONTIER_DIFFICULTY_HELL)
            return FALSE;
    bool32 pyramid = gSaveBlock1Ptr->vars[VAR_FRONTIER_FACILITY - VARS_START] == FRONTIER_FACILITY_PYRAMID;
    for (u32 i = 0; i < FRONTIER_ROSTER_SIZE; i++)
    {
        u16 heldItem = frontier->pikeHeldItemsBackup[i];
        if (pyramid)
            heldItem &= ~PYRAMID_HELD_ITEM_MARKER;
        if (frontier->selectedPartyMons[i] > PARTY_SIZE || heldItem >= ITEMS_COUNT)
            return FALSE;
    }
    if (HasFrontierRest())
    {
        if (!ValidFrontierRest())
            return FALSE;
    }
    else
    {
        for (u32 i = 0; i < ARRAY_COUNT(frontier->rentalMons); i++)
        {
            const struct RentalMon *rental = &frontier->rentalMons[i];
            if (rental->monId != UINT16_MAX && (rental->monId >= NUM_CUSTOM_FRONTIER_MONS
             || rental->ball >= POKEBALL_COUNT || !ValidTowerMon(&rental->mon)))
                return FALSE;
        }
    }
    for (u32 i = 0; i < DOME_TOURNAMENT_TRAINERS_COUNT; i++)
    {
        u32 id = frontier->domeTrainers[i].trainerId;
        bool32 species = id == TRAINER_PLAYER || id == TRAINER_FRONTIER_BRAIN;
        if ((!species && !IsFrontierTrainerId(id)) || frontier->domeWinningMoves[i] >= MOVES_COUNT_ALL)
            return FALSE;
        for (u32 j = 0; j < FRONTIER_ROSTER_SIZE; j++)
            if (frontier->domeMonIds[i][j] >= (species ? NUM_SPECIES : NUM_CUSTOM_FRONTIER_MONS))
                return FALSE;
    }
    for (u32 i = 0; i < FRONTIER_LVL_MODE_COUNT; i++)
        for (u32 j = 0; j < PYRAMID_BAG_ITEMS_COUNT; j++)
            if (frontier->pyramidBag.itemId[i][j] >= ITEMS_COUNT)
                return FALSE;
    return TRUE;
}

static bool32 ValidItems(const struct ItemSlot *items, u32 count)
{
    for (u32 i = 0; i < count; i++)
        if (items[i].itemId >= ITEMS_COUNT)
            return FALSE;
    return TRUE;
}

static bool32 ValidCore(void)
{
    const struct SaveBlock1 *save = gSaveBlock1Ptr;
    if (gPokemonStoragePtr->currentBox >= TOTAL_BOXES_COUNT || *GetSavedPlayerPartyCount() > PARTY_SIZE)
        return FALSE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        if (!SaveBoxMonValid(&GetSavedPlayerPartyMon(i)->box))
            return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(gPokemonStoragePtr->fusions); i++)
        if (!SaveBoxMonValid(&gPokemonStoragePtr->fusions[i].box))
            return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(save->daycare.mons); i++)
        if (!SaveBoxMonValid(&save->daycare.mons[i].mon))
            return FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(save->registeredItemsExtra); i++)
        if (save->registeredItemsExtra[i] >= ITEMS_COUNT)
            return FALSE;

    // On load the bag globals may still point at the previous save.
    struct BagPocket transform = { .id = POCKET_TRANSFORM_ITEMS, .itemSlots = gSaveBlock1Ptr->bag.transformItems, .capacity = BAG_TRANSFORM_ITEMS_COUNT };
    for (u32 i = 0; i < transform.capacity; i++)
    {
        struct ItemSlot slot = BagPocket_GetSlotData(&transform, i);
        if (slot.itemId != ITEM_NONE && (slot.itemId >= ITEMS_COUNT || GetItemPocket(slot.itemId) != POCKET_TRANSFORM_ITEMS))
            return FALSE;
        if ((slot.itemId == ITEM_NONE) != (slot.quantity == 0) || slot.quantity > MAX_BAG_ITEM_CAPACITY)
            return FALSE;
    }

    struct BagPocket machines = { .id = POCKET_TM_HM, .itemSlots = gSaveBlock1Ptr->bag.TMsHMs, .capacity = BAG_TMHM_COUNT };
    for (u32 i = 0; i < BAG_TMHM_COUNT; i++)
    {
        struct ItemSlot slot = BagPocket_GetSlotData(&machines, i);
        if (slot.itemId != ITEM_NONE && (slot.itemId >= ITEMS_COUNT || GetItemTMHMIndex(slot.itemId) == 0))
            return FALSE;
        if (i >= BAG_TMHM_BASE_COUNT && ((slot.itemId == ITEM_NONE) != (slot.quantity == 0) || slot.quantity > MAX_BAG_ITEM_CAPACITY))
            return FALSE;
    }

#define VALID_POCKET(pocket) ValidItems(save->pocket, ARRAY_COUNT(save->pocket))
    return save->registeredItem < ITEMS_COUNT && VALID_POCKET(pcItems)
        && VALID_POCKET(bag.items) && VALID_POCKET(bag.battleItems)
        && VALID_POCKET(bag.medicine)
        && VALID_POCKET(bag.keyItems) && VALID_POCKET(bag.pokeBalls)
        && VALID_POCKET(bag.berries)
        && ValidFrontier(&gSaveBlock2Ptr->frontier);
#undef VALID_POCKET
}

u8 LoadGameSave(u8 saveType)
{
    if (!SaveFlashAvailable())
    {
        gSaveFileStatus = SAVE_STATUS_NO_FLASH;
        return SAVE_STATUS_ERROR;
    }
    if (saveType == SAVE_HALL_OF_FAME)
        return HallOfFame(TRUE) ? SAVE_STATUS_OK : SAVE_STATUS_ERROR;
    Save_ResetSaveCounters();
    PCStorageReset(FALSE);
    gDifferentSaveFile = TRUE;
    gGameContinueCallback = NULL;
    if (!Recover())
        goto corrupt;
    for (u32 i = 0; i < NUM_CORE_SAVE_SECTORS; i++)
    {
        if (i == 0)
        {
            SaveFlashRead(0, 0, &gSaveDataBuffer, SECTOR_SIZE);
            u8 status = CheckLayout();
            if (status != SAVE_STATUS_OK)
            {
                PCStorageReset(TRUE);
                return gSaveFileStatus = status;
            }
            gSaveCounter = gSaveDataBuffer.counter;
        }
        else if (!SaveReadPage(i))
            goto corrupt;
        TransferCore(i, LOAD_CORE, NULL);
    }
    if (!ValidCore() || !PCStorageWindow(StorageGetCurrentBox()))
        goto corrupt;
    RestoreFrontierSetIds(&gSaveBlock2Ptr->frontier);
    CopyPartyAndObjectsFromSave();
    gDifferentSaveFile = FALSE;
    return gSaveFileStatus = SAVE_STATUS_OK;
corrupt:
    PCStorageReset(TRUE);
    return gSaveFileStatus = SAVE_STATUS_CORRUPT;
}

u16 GetSaveBlocksPointersBaseOffset(void)
{
    if (!SaveFlashAvailable() || !SaveReadPage(0) || CheckLayout() != SAVE_STATUS_OK)
        return 0;
    u8 *id = gSaveDataBuffer.data + sizeof(sLayout) + offsetof(struct SaveBlock2, playerTrainerId);
    return id[0] + id[1] + id[2] + id[3];
}

// Trade clears the temporary continue warp before the peers synchronize.
// Snapshot it with the party, but publish the seal only after both are ready.
static bool8 LinkSaveFailed(void)
{
    sLinkPrepared = FALSE;
    sFailed = TRUE;
    DoSaveFailedScreen(SAVE_LINK);
    return TRUE;
}

bool8 LinkFullSave_Init(void)
{
    sLinkPrepared = FALSE;
    if (sFailed || !SaveFlashAvailable())
        return LinkSaveFailed();
    return FALSE;
}

bool8 LinkFullSave_WriteSector(void)
{
    sLinkWarpFlags = gSaveBlock2Ptr->specialSaveWarpFlags;
    if (!PrepareSave(FALSE, FALSE))
        return LinkSaveFailed();
    sLinkPrepared = TRUE;
    return TRUE;
}

bool8 LinkFullSave_ReplaceLastSector(void)
{
    if (!sLinkPrepared || !WriteLogBody())
        return LinkSaveFailed();
    return FALSE;
}

bool8 LinkFullSave_SetLastSectorSignature(void)
{
    u8 flags = gSaveBlock2Ptr->specialSaveWarpFlags;
    gSaveBlock2Ptr->specialSaveWarpFlags = sLinkWarpFlags;
    bool32 ok = sLinkPrepared && PublishSave();
    gSaveBlock2Ptr->specialSaveWarpFlags = flags;
    sLinkPrepared = FALSE;
    if (!ok)
        return LinkSaveFailed();
    return FALSE;
}

bool8 WriteSaveBlock2(void)
{
    return TrySavingData(SAVE_LINK) != SAVE_STATUS_OK;
}

bool8 WriteSaveBlock1Sector(void)
{
    return TRUE;
}

#define tState         data[0]
#define tTimer         data[1]
#define tInBattleTower data[2]

void Task_LinkFullSave(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        gSoftResetDisabled = TRUE;
        tState = 1;
        break;
    case 1:
        SetLinkStandbyCallback();
        tState = 2;
        break;
    case 2:
        if (IsLinkTaskFinished())
        {
            if (!tInBattleTower)
                SaveMapView();
            tState = 3;
        }
        break;
    case 3:
        if (!tInBattleTower)
            SetContinueGameWarpStatusToDynamicWarp();
        LinkFullSave_Init();
        tState = 4;
        break;
    case 4:
        if (++tTimer == 5)
        {
            tTimer = 0;
            tState = 5;
        }
        break;
    case 5:
        if (LinkFullSave_WriteSector())
            tState = 6;
        else
            tState = 4; // Not finished, delay again
        break;
    case 6:
        LinkFullSave_ReplaceLastSector();
        tState = 7;
        break;
    case 7:
        if (!tInBattleTower)
            ClearContinueGameWarpStatus2();
        SetLinkStandbyCallback();
        tState = 8;
        break;
    case 8:
        if (IsLinkTaskFinished())
        {
            LinkFullSave_SetLastSectorSignature();
            tState = 9;
        }
        break;
    case 9:
        SetLinkStandbyCallback();
        tState = 10;
        break;
    case 10:
        if (IsLinkTaskFinished())
            tState++;
        break;
    case 11:
        if (++tTimer > 5)
        {
            gSoftResetDisabled = FALSE;
            DestroyTask(taskId);
        }
        break;
    }
}
