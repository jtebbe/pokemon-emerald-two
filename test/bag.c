#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "item_use.h"
#include "item_menu.h"
#include "party_menu.h"
#include "load_save.h"
#include "pokemon.h"
#include "test/overworld_script.h"
#include "test/test.h"
#include "constants/layouts.h"

TEST("Mega Stones sharing Sablenite tiles have distinct icon palettes")
{
    for (u32 item = ITEM_BUTTERFRITE; item <= ITEM_URSHIFUITE_RAPID_STRIKE; item++)
    {
        const u16 *palette = gItemsInfo[item].iconPalette;
        EXPECT(palette != NULL);
        EXPECT(memcmp(palette, gItemsInfo[ITEM_SABLENITE].iconPalette, PLTT_SIZE_4BPP) != 0);
        for (u32 other = ITEM_BUTTERFRITE; other < item; other++)
            EXPECT(memcmp(palette, gItemsInfo[other].iconPalette, PLTT_SIZE_4BPP) != 0);
    }
}

TEST("Transform pocket fits every transformation item and survives sorting and bag restore")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TRANSFORM_ITEMS];
    u32 count = 0;
    ClearBag();
    EXPECT(AddBagItem(ITEM_POTION, 7));
    EXPECT(AddBagItem(ITEM_TM01, 1));
    for (u32 item = ITEMS_COUNT - 1; item > ITEM_NONE; item--)
    {
        if (GetItemPocket(item) != POCKET_TRANSFORM_ITEMS)
            continue;
        EXPECT(CheckBagHasSpace(item, 1));
        EXPECT(AddBagItem(item, 1));
        count++;
    }
    EXPECT_GT(count, BAG_TRANSFORM_ITEMS_BASE_COUNT);
    EXPECT(count <= pocket->capacity);
    SortItemsInBag(pocket, SORT_BY_INDEX);
    LoadPlayerBag();
    ClearBag();
    EXPECT(!IsBagPocketNonEmpty(POCKET_TRANSFORM_ITEMS));
    SavePlayerBag();
    for (u32 item = 1; item < ITEMS_COUNT; item++)
        if (GetItemPocket(item) == POCKET_TRANSFORM_ITEMS)
            EXPECT(CheckBagHasItem(item, 1));
    EXPECT(CheckBagHasItem(ITEM_POTION, 7));
    EXPECT(CheckBagHasItem(ITEM_TM01, 1));
    u16 first = GetBagItemId(POCKET_TRANSFORM_ITEMS, 0);
    u16 last = GetBagItemId(POCKET_TRANSFORM_ITEMS, count - 1);
    EXPECT(RemoveBagItem(first, 1));
    CompactItemsInBagPocket(POCKET_TRANSFORM_ITEMS);
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, count - 2), last);
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, count - 1), ITEM_NONE);
}

TEST("Transform pocket preserves v2 stacks and the final packed slot across key changes")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TRANSFORM_ITEMS];
    u32 key = gSaveBlock2Ptr->encryptionKey;
    u32 last = pocket->capacity - 1;
    u32 base = BAG_TRANSFORM_ITEMS_BASE_COUNT - 1;
    ClearBag();
    // Simulate a v2 stack in the last physical slot.
    pocket->itemSlots[base].itemId = ITEM_BUTTERFRITE;
    pocket->itemSlots[base].quantity = 42 ^ key;
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, last), ITEM_NONE);
    BagPocket_SetSlotItemIdAndCount(pocket, last, ITEM_URSHIFUITE_RAPID_STRIKE, MAX_BAG_ITEM_CAPACITY);
    BagPocket_SetSlotItemIdAndCount(pocket, base - 1, ITEM_MACHAMPITE, 33);
    LoadPlayerBag();
    ClearBag();
    gSaveBlock2Ptr->encryptionKey = key ^ 0xABCD;
    SavePlayerBag();
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, last), ITEM_URSHIFUITE_RAPID_STRIKE);
    EXPECT_EQ(GetBagItemQuantity(POCKET_TRANSFORM_ITEMS, last), MAX_BAG_ITEM_CAPACITY);
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, base), ITEM_BUTTERFRITE);
    EXPECT_EQ(GetBagItemQuantity(POCKET_TRANSFORM_ITEMS, base), 42);
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, base - 1), ITEM_MACHAMPITE);
    EXPECT_EQ(GetBagItemQuantity(POCKET_TRANSFORM_ITEMS, base - 1), 33);
    BagPocket_SetSlotItemIdAndCount(pocket, last, ITEM_NONE, 0);
    EXPECT_EQ(GetBagItemId(POCKET_TRANSFORM_ITEMS, last), ITEM_NONE);
    EXPECT_EQ(GetBagItemQuantity(POCKET_TRANSFORM_ITEMS, base), 42);
    ApplyNewEncryptionKeyToBagItems(key);
    gSaveBlock2Ptr->encryptionKey = key;
}

TEST("Machine pocket maps each custom TM and excludes the two signature moves")
{
    u32 index = 232;
    for (u32 move = MOVE_SERRATED_SLICE; move <= MOVE_PIXIE_BARRAGE; move++)
    {
        u16 item = GetTMHMItemIdFromMoveId(move);
        if (move == MOVE_SOULTORCH_SWING || move == MOVE_SEA_HORN)
        {
            EXPECT_EQ(item, ITEM_NONE);
            continue;
        }
        EXPECT_EQ(item, ITEM_TM232 + index - 232);
        EXPECT_EQ(GetItemTMHMIndex(item), index);
        EXPECT_EQ(GetItemPocket(item), POCKET_TM_HM);
        EXPECT_EQ(ItemIdToBattleMoveId(item), move);
        EXPECT_EQ(gItemsInfo[item].secondaryId, move);
        EXPECT(gItemsInfo[item].fieldUseFunc == ItemUseOutOfBattle_TMHM);
        EXPECT_EQ(GetItemImportance(item), I_REUSABLE_TMS);
        index++;
    }
    EXPECT_EQ(index, 275);
    EXPECT_EQ(GetItemTMHMIndex(ITEM_HM01), NUM_TECHNICAL_MACHINES + 1);
    EXPECT_EQ(GetItemTMHMIndex(ITEM_HM08), NUM_ALL_MACHINES);
}

TEST("Machine pocket sorts all TMs and HMs across slot 255 and preserves them through bag restore")
{
    ClearBag();
    for (u32 i = NUM_ALL_MACHINES; i > 0; i--)
    {
        u16 item = GetTMHMItemId(i);
        EXPECT(CheckBagHasSpace(item, 1));
        EXPECT(AddBagItem(item, 1));
    }

    SortItemsInBag(&gBagPockets[POCKET_TM_HM], SORT_BY_INDEX);
    EXPECT(AddBagItem(ITEM_HM08, MAX_BAG_ITEM_CAPACITY - 1));
    EXPECT(!AddBagItem(ITEM_HM08, 1));
    LoadPlayerBag();
    ClearBag();
    EXPECT(!IsBagPocketNonEmpty(POCKET_TM_HM));
    SavePlayerBag();
    for (u32 i = 0; i < NUM_ALL_MACHINES; i++)
    {
        u16 item = GetTMHMItemId(i + 1);
        EXPECT_EQ(GetBagItemId(POCKET_TM_HM, i), item);
        EXPECT_EQ(GetBagItemQuantity(POCKET_TM_HM, i), item == ITEM_HM08 ? MAX_BAG_ITEM_CAPACITY : 1);
        EXPECT_EQ(GetItemTMHMIndex(item), i + 1);
        EXPECT_EQ(ItemIdToBattleMoveId(item), GetTMHMMoveId(i + 1));
    }
    u16 savedScroll = gBagPosition.scrollPosition[POCKET_TM_HM];
    u16 savedCursor = gBagPosition.cursorPosition[POCKET_TM_HM];
    gBagPosition.scrollPosition[POCKET_TM_HM] = NUM_ALL_MACHINES - 1 - 6;
    gBagPosition.cursorPosition[POCKET_TM_HM] = 6;
    EXPECT_EQ(GetItemListPosition(POCKET_TM_HM), NUM_ALL_MACHINES - 1);
    EXPECT_EQ(GetBagItemId(POCKET_TM_HM, GetItemListPosition(POCKET_TM_HM)), ITEM_HM08);
    gBagPosition.scrollPosition[POCKET_TM_HM] = savedScroll;
    gBagPosition.cursorPosition[POCKET_TM_HM] = savedCursor;
    EXPECT(RemoveBagItem(ITEM_TM01, 1));
    CompactItemsInBagPocket(POCKET_TM_HM);
    EXPECT_EQ(GetBagItemId(POCKET_TM_HM, 249), ITEM_TM251);
    EXPECT_EQ(GetBagItemId(POCKET_TM_HM, NUM_ALL_MACHINES - 2), ITEM_HM08);
    EXPECT_EQ(GetBagItemId(POCKET_TM_HM, NUM_ALL_MACHINES - 1), ITEM_NONE);
}

TEST("TMs and HMs are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TM_HM];

    ASSUME(GetItemPocket(ITEM_HM07) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM25) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM14) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM42) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM01) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM02) == POCKET_TM_HM);

    /*
     * Note: I would add a test to make sure that TMs are sorted correctly by move name,
     * but downstream users are likely to rearrange TMs so this would just be a nuisance.
     */

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_HM07;
        additem ITEM_TM25;
        additem ITEM_TM14;
        additem ITEM_TM42;
        additem ITEM_HM05;
        additem ITEM_TM05;
        additem ITEM_TM01;
        additem ITEM_HM02;
    );

    SortItemsInBag(&gBagPockets[POCKET_TM_HM], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_TM01);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_TM05);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TM14);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_TM25);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_TM42);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_HM02);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_HM05);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_HM07);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

TEST("Berries are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_BERRIES];

    ASSUME(GetItemPocket(ITEM_POMEG_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MAGOST_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_KELPSY_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MICLE_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHARTI_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_GANLON_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_ORAN_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHERI_BERRY) == POCKET_BERRIES);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_POMEG_BERRY;
        additem ITEM_MAGOST_BERRY;
        additem ITEM_KELPSY_BERRY;
        additem ITEM_MICLE_BERRY;
        additem ITEM_CHARTI_BERRY;
        additem ITEM_GANLON_BERRY;
        additem ITEM_ORAN_BERRY;
        additem ITEM_CHERI_BERRY;
    );

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

TEST("Items are correctly sorted and compacted in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    memset(pocket->itemSlots, 0, sizeof(gSaveBlock1Ptr->bag.items));

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_TINY_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_PEARL) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_PEARL) == POCKET_ITEMS);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_NUGGET;
        additem ITEM_BIG_NUGGET;
        additem ITEM_TINY_MUSHROOM;
        additem ITEM_BIG_MUSHROOM;
        additem ITEM_PEARL;
        additem ITEM_BIG_PEARL;
    );

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[3].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[4].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_ITEMS], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    // Try removing the big items, check that everything is compacted correctly

    RUN_OVERWORLD_SCRIPT(
        removeitem ITEM_BIG_NUGGET;
        removeitem ITEM_BIG_MUSHROOM;
        removeitem ITEM_BIG_PEARL;
    );

    CompactItemsInBagPocket(POCKET_ITEMS);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);
}

TEST("Infinite Repel can be used outside the Battle Pyramid")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    bool8 canUse;

    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;
    canUse = CanUseInfiniteRepel();
    gMapHeader.mapLayoutId = oldLayoutId;

    EXPECT(canUse);
}

TEST("Registered key item slots use save-compatible storage")
{
    SetRegisteredKeyItem(0, ITEM_MACH_BIKE);
    SetRegisteredKeyItem(1, ITEM_ACRO_BIKE);
    SetRegisteredKeyItem(2, ITEM_OLD_ROD);
    SetRegisteredKeyItem(3, ITEM_GOOD_ROD);

    EXPECT_EQ(gSaveBlock1Ptr->registeredItem, ITEM_MACH_BIKE);
    EXPECT_EQ(gSaveBlock1Ptr->registeredItemsExtra[0], ITEM_ACRO_BIKE);
    EXPECT_EQ(gSaveBlock1Ptr->registeredItemsExtra[1], ITEM_OLD_ROD);
    EXPECT_EQ(gSaveBlock1Ptr->registeredItemsExtra[2], ITEM_GOOD_ROD);
    EXPECT_EQ(GetRegisteredKeyItem(0), ITEM_MACH_BIKE);
    EXPECT_EQ(GetRegisteredKeyItem(1), ITEM_ACRO_BIKE);
    EXPECT_EQ(GetRegisteredKeyItem(2), ITEM_OLD_ROD);
    EXPECT_EQ(GetRegisteredKeyItem(3), ITEM_GOOD_ROD);
}

TEST("Infinite Repel cannot be used in the Battle Pyramid")
{
    u16 oldLayoutId = gMapHeader.mapLayoutId;
    bool8 canUse;

    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
    canUse = CanUseInfiniteRepel();
    gMapHeader.mapLayoutId = oldLayoutId;

    EXPECT(!canUse);
}
