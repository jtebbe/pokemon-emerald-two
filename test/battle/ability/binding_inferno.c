#include "global.h"
#include "test/battle.h"

TEST("Mega Centiskorch's Binding Inferno is its ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseHP, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseAttack, 155);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseDefense, 95);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseSpAttack, 90);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseSpDefense, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].baseSpeed, 75);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].abilities[0], ABILITY_BINDING_INFERNO);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].abilities[1], ABILITY_BINDING_INFERNO);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CENTISKORCH_MEGA].abilities[2], ABILITY_BINDING_INFERNO);
}

SINGLE_BATTLE_TEST("Mega Centiskorch's Binding Inferno burns and traps a target after a contact move")
{
    GIVEN {
        ASSUME(MoveMakesContact(MOVE_TACKLE));
        PLAYER(SPECIES_CENTISKORCH_MEGA) { Item(ITEM_GRIP_CLAW); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_BINDING_INFERNO);
        STATUS_ICON(opponent, burn: TRUE);
    } THEN {
        EXPECT(opponent->status1 & STATUS1_BURN);
        EXPECT(opponent->volatiles.wrapped);
        EXPECT(opponent->volatiles.wrappedMove == MOVE_FIRE_SPIN);
    }
}

SINGLE_BATTLE_TEST("Mega Centiskorch's Binding Inferno still traps a target that cannot be burned")
{
    GIVEN {
        ASSUME(MoveMakesContact(MOVE_TACKLE));
        PLAYER(SPECIES_CENTISKORCH_MEGA) { Item(ITEM_GRIP_CLAW); }
        OPPONENT(SPECIES_VULPIX) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_BINDING_INFERNO);
        NOT STATUS_ICON(opponent, burn: TRUE);
    } THEN {
        EXPECT(!(opponent->status1 & STATUS1_BURN));
        EXPECT(opponent->volatiles.wrapped);
    }
}

SINGLE_BATTLE_TEST("Mega Centiskorch's Binding Inferno does not activate after a non-contact move")
{
    GIVEN {
        ASSUME(!MoveMakesContact(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_CENTISKORCH_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        HP_BAR(opponent);
        NOT ABILITY_POPUP(player, ABILITY_BINDING_INFERNO);
    } THEN {
        EXPECT(!(opponent->status1 & STATUS1_BURN));
        EXPECT(!opponent->volatiles.wrapped);
    }
}

SINGLE_BATTLE_TEST("Mega Centiskorch's Binding Inferno respects contact-preventing items")
{
    GIVEN {
        ASSUME(MoveMakesContact(MOVE_TACKLE));
        PLAYER(SPECIES_CENTISKORCH_MEGA) { Item(ITEM_PROTECTIVE_PADS); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        NOT ABILITY_POPUP(player, ABILITY_BINDING_INFERNO);
    } THEN {
        EXPECT(!(opponent->status1 & STATUS1_BURN));
        EXPECT(!opponent->volatiles.wrapped);
    }
}
