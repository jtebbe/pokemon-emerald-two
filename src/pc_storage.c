#include "global.h"
#include "load_save.h"
#include "new_game.h"
#include "pc_storage.h"

#define INVALID_BOX 0xFF
#define PENDING_SLOTS (4 * IN_BOX_COUNT)
STATIC_ASSERT(sizeof(struct BoxPokemon) == 72, BoxPokemonFormat);
STATIC_ASSERT(PC_MONS_PER_PAGE * NUM_PC_SAVE_SECTORS >= TOTAL_BOXES_COUNT * IN_BOX_COUNT, AllBoxesFit);

struct CacheBox
{
    struct BoxPokemon mons[IN_BOX_COUNT];
    struct BoxPokemon baseline[IN_BOX_COUNT];
    u8 box;
};

// Keep evicted edits in RAM until a safe checkpoint. This also catches writes
// through legacy BoxPokemon pointers, including edits from the summary menu.
struct PendingMon
{
    struct BoxPokemon mon;
    u16 slot;
};

static EWRAM_DATA struct CacheBox sCache[PC_CACHE_BOXES] = {0};
static EWRAM_DATA struct PendingMon sPending[PENDING_SLOTS] = {0};
static EWRAM_DATA u32 sPrefetched = 0;
static EWRAM_DATA u32 sCount = 0;
static EWRAM_DATA u32 sEdits = 0;
static EWRAM_DATA u32 sDirtyPages = 0;
static EWRAM_DATA bool8 sInitialized = FALSE;
static EWRAM_DATA bool8 sFresh = FALSE;
static EWRAM_DATA bool8 sFault = FALSE;

void PCStorageReset(bool32 fresh)
{
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
        sCache[i].box = INVALID_BOX;
    sPrefetched = UINT32_MAX;
    sFresh = fresh;
    sInitialized = TRUE;
    sFault = FALSE;
    sCount = sEdits = sDirtyPages = 0;
}

bool32 PCStorageFresh(void) { return !sInitialized || sFresh; }
bool32 PCStorageFaulted(void) { return sFault; }

void PCStorageNoteEdit(void)
{
    sEdits++;
}

bool32 PCStorageNeedsCheckpoint(void)
{
    if (gDifferentSaveFile && gSaveFileStatus != SAVE_STATUS_EMPTY)
        return FALSE;
    // A whole group can move without evicting any cached box. Count writes
    // cheaply, then compare actual changes only after a box worth of edits.
    if (sEdits >= IN_BOX_COUNT && !PCStorageStage())
        return TRUE;
    return sCount >= PENDING_SLOTS - PC_CACHE_BOXES * IN_BOX_COUNT;
}

static bool32 Stage(struct CacheBox *entry)
{
    if (entry->box == INVALID_BOX || !memcmp(entry->baseline, entry->mons, sizeof(entry->mons)))
        return TRUE;
    for (u32 i = 0; i < IN_BOX_COUNT; i++)
    {
        if (!memcmp(&entry->baseline[i], &entry->mons[i], sizeof(struct BoxPokemon)))
            continue;
        u32 slot = entry->box * IN_BOX_COUNT + i;
        u32 j;
        for (j = 0; j < sCount && sPending[j].slot != slot; j++)
            ;
        if (j == PENDING_SLOTS)
            return FALSE;
        if (j == sCount)
            sCount++;
        sPending[j].slot = slot;
        sPending[j].mon = entry->mons[i];
        sDirtyPages |= 1u << (slot / PC_MONS_PER_PAGE);
        entry->baseline[i] = entry->mons[i];
    }
    return TRUE;
}

bool32 PCStorageStage(void)
{
    sEdits = 0;
    sPrefetched = UINT32_MAX;
    if (!sInitialized)
        PCStorageReset(TRUE);
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
        if (!Stage(&sCache[i]))
            sFault = TRUE;
    return !sFault;
}

// Browsing should never write flash. After a completed move, keep the
// party, held items, bag and box changes in the same save transaction.
bool32 PCStorageFinish(void)
{
    if (!PCStorageStage())
        return FALSE;
    if (sCount == 0 || (gDifferentSaveFile && gSaveFileStatus != SAVE_STATUS_EMPTY))
        return TRUE;
    return SaveStorageCheckpoint();
}

bool32 PCStoragePageChanged(u32 page)
{
    return sFresh || (sDirtyPages & (1u << page));
}

// The save writer visits pending slots in flash order. Pointers are valid
// until the current checkpoint finishes or the next edit is staged.
void PCStoragePageEdits(u32 page, const struct BoxPokemon **edits)
{
    memset(edits, 0, PC_MONS_PER_PAGE * sizeof(*edits));
    for (u32 i = 0; i < sCount; i++)
    {
        u32 pos = sPending[i].slot - page * PC_MONS_PER_PAGE;
        if (pos < PC_MONS_PER_PAGE)
            edits[pos] = &sPending[i].mon;
    }
}

void PCStorageSaved(void)
{
    sCount = sEdits = sDirtyPages = 0;
    sFresh = FALSE;
}

static bool32 LoadBox(struct CacheBox *entry, u32 box, u32 *lastPage)
{
    u32 start = box * IN_BOX_COUNT;
    if (sFresh)
        memset(entry->mons, 0, sizeof(entry->mons));
    else
    {
        for (u32 i = 0; i < IN_BOX_COUNT;)
        {
            u32 page = (start + i) / PC_MONS_PER_PAGE;
            u32 pos = (start + i) % PC_MONS_PER_PAGE;
            u32 count = min(IN_BOX_COUNT - i, PC_MONS_PER_PAGE - pos);
            if (*lastPage != page && !SaveReadPage(NUM_CORE_SAVE_SECTORS + page))
                return FALSE;
            *lastPage = page;
            memcpy(&entry->mons[i], gSaveDataBuffer.data + pos * sizeof(struct BoxPokemon), count * sizeof(struct BoxPokemon));
            for (u32 j = 0; j < count; j++)
                if (!SaveBoxMonValid(&entry->mons[i + j]))
                    return FALSE;
            i += count;
        }
    }
    for (u32 i = 0; i < sCount; i++)
    {
        u32 pos = sPending[i].slot - start;
        if (pos < IN_BOX_COUNT)
            entry->mons[pos] = sPending[i].mon;
    }
    memcpy(entry->baseline, entry->mons, sizeof(entry->mons));
    entry->box = box;
    return TRUE;
}

static struct CacheBox *FindBox(u32 box)
{
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
        if (sCache[i].box == box)
            return &sCache[i];
    return NULL;
}

// During a scroll the incoming box is already resident. Fetch the first
// page of its new neighbor one frame early when that box spans two pages.
// The shared sector buffer is consumed on the next frame of the same task.
void PCStoragePrefetch(u32 box)
{
    if (!sInitialized || sFresh || sFault || box >= TOTAL_BOXES_COUNT)
        return;
    u32 neighbor = (box + 1) % TOTAL_BOXES_COUNT;
    if (FindBox(neighbor))
        neighbor = (box + TOTAL_BOXES_COUNT - 1) % TOTAL_BOXES_COUNT;
    u32 start = neighbor * IN_BOX_COUNT;
    if (!FindBox(neighbor) && start % PC_MONS_PER_PAGE + IN_BOX_COUNT > PC_MONS_PER_PAGE)
    {
        u32 page = start / PC_MONS_PER_PAGE;
        if (SaveReadPage(NUM_CORE_SAVE_SECTORS + page))
            sPrefetched = page;
    }
}

bool32 PCStorageWindow(u32 box)
{
    if (!sInitialized)
        PCStorageReset(TRUE);
    if (box >= TOTAL_BOXES_COUNT || sFault)
        return FALSE;
    u32 wanted[] = {(box + TOTAL_BOXES_COUNT - 1) % TOTAL_BOXES_COUNT, box, (box + 1) % TOTAL_BOXES_COUNT};
    u32 lastPage = sPrefetched;
    sPrefetched = UINT32_MAX;
    if (gSaveDataBuffer.id != NUM_CORE_SAVE_SECTORS + lastPage)
        lastPage = UINT32_MAX;
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
    {
        struct CacheBox *entry = &sCache[i];
        if (entry->box != wanted[0] && entry->box != wanted[1] && entry->box != wanted[2])
        {
            if (!Stage(entry))
            {
                sFault = TRUE;
                return FALSE;
            }
            entry->box = INVALID_BOX;
        }
    }
    for (u32 i = 0; i < ARRAY_COUNT(wanted); i++)
    {
        if (!FindBox(wanted[i]) && !LoadBox(FindBox(INVALID_BOX), wanted[i], &lastPage))
        {
            sFault = TRUE;
            return FALSE;
        }
    }
    return TRUE;
}

struct BoxPokemon *PCStorageBox(u32 box)
{
    if (sInitialized && !sFault && box < TOTAL_BOXES_COUNT)
    {
        struct CacheBox *entry = FindBox(box);
        if (entry)
            return entry->mons;
    }
    if (PCStorageWindow(box))
        return FindBox(box)->mons;
    // A failed page is never written back. Let the caller finish this frame.
    sFault = TRUE;
    memset(gSaveDataBuffer.data, 0, sizeof(sCache[0].mons));
    return (void *)gSaveDataBuffer.data;
}

s32 PCStorageIndex(const struct BoxPokemon *mon)
{
    if (!sInitialized || !mon)
        return -1;
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
        if (sCache[i].box != INVALID_BOX && (u32)mon - (u32)sCache[i].mons < sizeof(sCache[i].mons))
            return sCache[i].box * IN_BOX_COUNT + (mon - sCache[i].mons);
    return -1;
}

#if TESTING
u32 PCStorageTestResidentCount(void)
{
    u32 count = 0;
    for (u32 i = 0; i < PC_CACHE_BOXES; i++)
        count += sCache[i].box != INVALID_BOX;
    return count;
}
#endif
