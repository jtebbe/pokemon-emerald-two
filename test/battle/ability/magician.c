#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Magic Show sets Magic Room on entry and suppresses held items")
{
    GIVEN {
        PLAYER(SPECIES_DELPHOX) { Ability(ABILITY_MAGICIAN); HP(100); MaxHP(160); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_MAGICIAN);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MAGIC_ROOM, player);
        NOT HP_BAR(player);
    } THEN {
        EXPECT(gFieldStatuses & STATUS_FIELD_MAGIC_ROOM);
        EXPECT_EQ(player->hp, 100);
    }
}
