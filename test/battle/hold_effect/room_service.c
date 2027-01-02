#include "global.h"
#include "test/battle.h"

ASSUMPTIONS
{
    ASSUME(gItemsInfo[ITEM_ROOM_SERVICE].holdEffect == HOLD_EFFECT_ROOM_SERVICE);
}

SINGLE_BATTLE_TEST("Room Service lowers the holder's Speed by two stages on switch-in")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_U_TURN) == EFFECT_HIT_ESCAPE);
        ASSUME(GetMoveEffect(MOVE_TRICK_ROOM) == EFFECT_TRICK_ROOM);
        ASSUME(GetMoveEffect(MOVE_EXPLOSION) == EFFECT_EXPLOSION);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_EKANS) { Ability(ABILITY_INTIMIDATE); Item(ITEM_ROOM_SERVICE); }
        OPPONENT(SPECIES_WYNAUT) { HP(1); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_TRICK_ROOM); }
        TURN { MOVE(player, MOVE_EXPLOSION); SEND_OUT(player, 1); SEND_OUT(opponent, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRICK_ROOM, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EXPLOSION, player);
        HP_BAR(opponent);
        MESSAGE("2 sent out Wynaut!");
        ABILITY_POPUP(player, ABILITY_INTIMIDATE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2);
    }
}

DOUBLE_BATTLE_TEST("Room Service resolves through Ilex Whimsy when Celebi starts Trick Room")
{
    GIVEN {
        PLAYER(SPECIES_ZARUDE) { Ability(ABILITY_DEFIANT); Item(ITEM_LEFTOVERS); }
        PLAYER(SPECIES_PALKIA) { Ability(ABILITY_LORD_OF_SPACE); Item(ITEM_LIFE_ORB); }
        OPPONENT(SPECIES_CELEBI) { Ability(ABILITY_ILEX_WHIMSY); Item(ITEM_ROOM_SERVICE); }
        OPPONENT(SPECIES_THROH) { Ability(ABILITY_GUTS); Item(ITEM_FLAME_ORB); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TRICK_ROOM); }
        TURN { MOVE(opponentLeft, MOVE_CALM_MIND); }
    } SCENE {
        ABILITY_POPUP(opponentLeft, ABILITY_ILEX_WHIMSY);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRICK_ROOM, opponentLeft);
        NOT MESSAGE("The opposing Celebi is protected by the mist!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponentLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CALM_MIND, opponentLeft);
    } THEN {
        EXPECT_EQ(opponentLeft->item, ITEM_NONE);
        EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2);
    }
}

SINGLE_BATTLE_TEST("Room Service bypasses Ilex Whimsy while an opposing Speed drop is still blocked")
{
    GIVEN {
        PLAYER(SPECIES_CELEBI) { Ability(ABILITY_ILEX_WHIMSY); Item(ITEM_ROOM_SERVICE); }
        OPPONENT(SPECIES_PALKIA);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_ROOM); }
        TURN { MOVE(opponent, MOVE_SCARY_FACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        MESSAGE("Using Room Service, the Speed of Celebi harshly fell!");
        MESSAGE("The opposing Palkia used Scary Face!");
        MESSAGE("Celebi is protected by the mist!");
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2);
        EXPECT_EQ(player->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Room Service cannot be reflected by the holder's Mirror Armor")
{
    GIVEN {
        PLAYER(SPECIES_CORVIKNIGHT) { Ability(ABILITY_MIRROR_ARMOR); Item(ITEM_ROOM_SERVICE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_ROOM); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2);
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->item, ITEM_NONE);
    }
}
