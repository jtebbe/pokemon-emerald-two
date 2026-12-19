#include "global.h"
#include "item.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "load_save.h"
#include "new_game.h"
#include "overworld.h"
#include "script.h"
#include "tilesets.h"
#include "constants/heal_locations.h"
#include "constants/event_objects.h"
#include "constants/layouts.h"
#include "constants/map_scripts.h"
#include "constants/maps.h"
#include "test/test.h"

extern const struct MapHeader *const *const gMapGroups[MAP_GROUPS_COUNT];

TEST("Unused object graphics slots resolve safely after removing decorations")
{
    for (u32 graphicsId = 0; graphicsId < NUM_OBJ_EVENT_GFX; graphicsId++)
        EXPECT(GetObjectEventGraphicsInfo(graphicsId) != NULL);
    EXPECT(GetObjectEventGraphicsInfo(NUM_OBJ_EVENT_GFX) == GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_NINJA_BOY));
}

TEST("The world has four map groups with the Draft House in the special group")
{
    EXPECT_EQ(MAP_GROUPS_COUNT, 4);
    EXPECT_EQ(MAP_GROUP_OUTDOOR, 0);
    EXPECT_EQ(MAP_GROUP_INDOOR, 1);
    EXPECT_EQ(MAP_GROUP_DUNGEON, 2);
    EXPECT_EQ(MAP_GROUP_SPECIAL, 3);
    EXPECT(gMapGroups[MAP_GROUP_OUTDOOR] != NULL);
    EXPECT(gMapGroups[MAP_GROUP_INDOOR] == NULL);
    EXPECT(gMapGroups[MAP_GROUP_DUNGEON] == NULL);
    EXPECT(gMapGroups[MAP_GROUP_SPECIAL] != NULL);
    EXPECT_EQ(gMapGroups[MAP_GROUP_SPECIAL][MAP_NUM(MAP_DRAFT_HOUSE_ROOM)]->mapLayoutId, LAYOUT_DRAFT_HOUSE_ROOM);
}

TEST("Outdoor is the authored 26 by 23 Lumber Village and Mirage Tower map")
{
    const struct MapHeader *map = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_OUTDOOR), MAP_NUM(MAP_OUTDOOR));
    EXPECT_EQ(map->mapLayoutId, LAYOUT_OUTDOOR);
    EXPECT_EQ(map->mapLayout->width, 26);
    EXPECT_EQ(map->mapLayout->height, 23);
    EXPECT(map->mapLayout->primaryTileset == &gTileset_LumberVillage);
    EXPECT(map->mapLayout->secondaryTileset == &gTileset_MirageTower);
    EXPECT(map->allowRunning);
    EXPECT(!map->allowEscaping);
}

TEST("Outdoor contains fifteen demo trainers without other events")
{
    const struct MapHeader *map = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_OUTDOOR), MAP_NUM(MAP_OUTDOOR));
    EXPECT(map->mapScripts != NULL);
    EXPECT_EQ(map->mapScripts[0], 0);
    EXPECT(map->connections == NULL);
    EXPECT_EQ(map->events->objectEventCount, 15);
    EXPECT_EQ(map->events->warpCount, 0);
    EXPECT_EQ(map->events->coordEventCount, 0);
    EXPECT_EQ(map->events->bgEventCount, 0);
    EXPECT(map->events->objectEvents != NULL);
    for (u32 i = 0; i < map->events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &map->events->objectEvents[i];
        EXPECT(object->script != NULL);
        EXPECT_LT(object->x, map->mapLayout->width);
        EXPECT_LT(object->y, map->mapLayout->height);
    }
    EXPECT(map->events->warps == NULL);
    EXPECT(map->events->coordEvents == NULL);
    EXPECT(map->events->bgEvents == NULL);

    gMapHeader = *map;
    EXPECT(MapHeaderGetScriptTable(MAP_SCRIPT_ON_LOAD) == NULL);
}

TEST("Outdoor loads its authored terrain and its border is blocked")
{
    gMapHeader = *Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_OUTDOOR), MAP_NUM(MAP_OUTDOOR));
    const struct MapLayout *layout = gMapHeader.mapLayout;
    InitMap();
    for (u32 y = 0; y < layout->height; y++)
    {
        for (u32 x = 0; x < layout->width; x++)
        {
            u16 block = layout->map[y * layout->width + x];
            EXPECT_EQ(MapGridGetMetatileIdAt(x + MAP_OFFSET, y + MAP_OFFSET), UNPACK_METATILE(block));
            EXPECT_EQ(MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET), UNPACK_COLLISION(block));
            EXPECT_EQ(MapGridGetElevationAt(x + MAP_OFFSET, y + MAP_OFFSET), UNPACK_ELEVATION(block));
        }
    }
    EXPECT_NE(MapGridGetCollisionAt(MAP_OFFSET - 1, MAP_OFFSET), 0);
    EXPECT_NE(MapGridGetCollisionAt(MAP_OFFSET + layout->width, MAP_OFFSET), 0);
    EXPECT_NE(MapGridGetCollisionAt(MAP_OFFSET, MAP_OFFSET - 1), 0);
    EXPECT_NE(MapGridGetCollisionAt(MAP_OFFSET, MAP_OFFSET + layout->height), 0);
    const struct HealLocation *heal = GetHealLocation(HEAL_LOCATION_OUTDOOR);
    EXPECT_EQ(MapGridGetCollisionAt(MAP_OFFSET + heal->x, MAP_OFFSET + heal->y), 0);
    EXPECT_EQ(MapGridGetCollisionAt(MAP_OFFSET + 10, MAP_OFFSET + 10), 0);
}

TEST("New game and whiteout use the Outdoor heal location without a healer NPC")
{
    struct WarpData respawn;
    SetBagItemsPointers();
    NewGameInitData();
    EXPECT_EQ(gSaveData.location.mapGroup, MAP_GROUP(MAP_OUTDOOR));
    EXPECT_EQ(gSaveData.location.mapNum, MAP_NUM(MAP_OUTDOOR));
    const struct HealLocation *heal = GetHealLocation(HEAL_LOCATION_OUTDOOR);
    EXPECT_EQ(gSaveData.pos.x, heal->x);
    EXPECT_EQ(gSaveData.pos.y, heal->y);
    EXPECT_EQ(gSaveData.mapLayoutId, LAYOUT_OUTDOOR);
    EXPECT_EQ(GetHealLocationIndexByWarpData(&gSaveData.lastHealLocation), HEAL_LOCATION_OUTDOOR);
    EXPECT_EQ(GetHealNpcLocalId(HEAL_LOCATION_OUTDOOR), LOCALID_NONE);
    SetWhiteoutRespawnWarpAndHealerNPC(&respawn);
    EXPECT_EQ(respawn.mapGroup, MAP_GROUP(MAP_OUTDOOR));
    EXPECT_EQ(respawn.mapNum, MAP_NUM(MAP_OUTDOOR));
    EXPECT_EQ(respawn.x, heal->x);
    EXPECT_EQ(respawn.y, heal->y);
    EXPECT(FlagGet(FLAG_RECEIVED_RUNNING_SHOES));
}
