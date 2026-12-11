#include "global.h"
#include "event_object_movement.h"
#include "test/test.h"
#include "constants/event_objects.h"

TEST("Outdoor's Rocker and GBA Kid use their own compiled graphics instead of Ninja Boy")
{
    u16 graphicsId = OBJ_EVENT_GFX_ROCKER;
    u16 paletteTag = OBJ_EVENT_PAL_TAG_NPC_BLUE;
    PARAMETRIZE { graphicsId = OBJ_EVENT_GFX_ROCKER; paletteTag = OBJ_EVENT_PAL_TAG_NPC_BLUE; }
    PARAMETRIZE { graphicsId = OBJ_EVENT_GFX_GBA_KID; paletteTag = OBJ_EVENT_PAL_TAG_NPC_PINK; }

    const struct ObjectEventGraphicsInfo *info = GetObjectEventGraphicsInfo(graphicsId);
    const struct ObjectEventGraphicsInfo *fallback = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_NINJA_BOY);
    EXPECT_NE(info, fallback);
    EXPECT_NE(info->images, fallback->images);
    EXPECT_EQ(info->width, 16);
    EXPECT_EQ(info->height, 32);
    EXPECT_EQ(info->paletteTag, paletteTag);
}
