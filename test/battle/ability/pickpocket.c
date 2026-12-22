#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Pickpocket steals a target's item only when the holder lands a contact move")
{
    enum Move move;
    enum Ability targetAbility;
    PARAMETRIZE { move = MOVE_SCRATCH; targetAbility = ABILITY_OWN_TEMPO; }
    PARAMETRIZE { move = MOVE_SWIFT; targetAbility = ABILITY_OWN_TEMPO; }
    PARAMETRIZE { move = MOVE_SCRATCH; targetAbility = ABILITY_STICKY_HOLD; }
    GIVEN {
        PLAYER(SPECIES_SNEASEL) { Ability(ABILITY_PICKPOCKET); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(targetAbility); Item(ITEM_LEFTOVERS); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        bool32 stolen = MoveMakesContact(move) && targetAbility != ABILITY_STICKY_HOLD;
        EXPECT_EQ(player->item, stolen ? ITEM_LEFTOVERS : ITEM_NONE);
        EXPECT_EQ(opponent->item, stolen ? ITEM_NONE : ITEM_LEFTOVERS);
    }
}

SINGLE_BATTLE_TEST("Pickpocket does not steal when its holder is hit by contact")
{
    GIVEN {
        PLAYER(SPECIES_SNEASEL) { Ability(ABILITY_PICKPOCKET); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_LEFTOVERS); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(opponent->item, ITEM_LEFTOVERS);
    }
}
