#include "global.h"
#include "test/battle.h"
#include "battle_util.h"

DOUBLE_BATTLE_TEST("Gulp Up brings its swallowed ally along when phazed by a move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ROAR; }
    PARAMETRIZE { move = MOVE_WHIRLWIND; }
    PARAMETRIZE { move = MOVE_DRAGON_TAIL; }
    PARAMETRIZE { move = MOVE_CIRCLE_THROW; }
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, move, target: playerLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } SCENE {
        MESSAGE("Bulbasaur was dragged out!");
        MESSAGE("Charmander was dragged out!");
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 2);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 3);
        EXPECT(!IsCommanderActive(B_BATTLER_0));
        EXPECT(!IsCommanderActive(B_BATTLER_2));
    }
}

DOUBLE_BATTLE_TEST("Gulp Up follows a Red Card switch without consuming its Apex Meteorite")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_RED_CARD); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 2);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 3);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM), ITEM_APEX_METEORITE);
        EXPECT_EQ(opponentLeft->item, ITEM_NONE);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up follows an opposing Horn Launch ability's forced switch")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_HERACROSS) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 2);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 3);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up switches its holder alone and releases its ally when there is only one reserve")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, MOVE_ROAR, target: playerLeft); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 2);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 1);
        EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP), 100);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up releases and heals normally if phazing fails because there are no reserves")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, MOVE_ROAR, target: playerLeft); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 1);
        EXPECT_EQ(playerLeft->hp, 500);
        EXPECT(!IsCommanderActive(B_BATTLER_2));
    }
}

DOUBLE_BATTLE_TEST("Gulp Up forces both opponents out too")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_BULBASAUR);
        OPPONENT(SPECIES_CHARMANDER);
    } WHEN {
        TURN { SKIP_TURN(opponentRight); MOVE(playerLeft, MOVE_ROAR, target: opponentLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_1], 2);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_3], 3);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up's forced companion switch runs Natural Cure")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_NATURAL_CURE); Status1(STATUS1_POISON); }
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, MOVE_ROAR, target: playerLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 3);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_STATUS), STATUS1_NONE);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up follows its holder's Eject Button or Eject Pack switch")
{
    enum Item item;
    enum Move move;
    PARAMETRIZE { item = ITEM_EJECT_BUTTON; move = MOVE_TACKLE; }
    PARAMETRIZE { item = ITEM_EJECT_PACK; move = MOVE_LEER; }
    GIVEN {
        // Force the ability to exercise switch machinery with another held item.
        PLAYER(SPECIES_PELIPPER) { Ability(ABILITY_GULP_UP); Item(item); HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, move, target: playerLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); SEND_OUT(playerLeft, 3); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 3);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 2);
    }
}

MULTI_BATTLE_TEST("Gulp Up's forced companion switch respects separate owners' parties")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_BULBASAUR);
        PARTNER(SPECIES_WOBBUFFET);
        PARTNER(SPECIES_CHARMANDER);
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(opponentLeft, MOVE_ROAR, target: playerLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_BULBASAUR);
        EXPECT_EQ(playerRight->species, SPECIES_CHARMANDER);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up's companion follows a pivoting move's switch")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); MOVE(playerLeft, move, target: opponentLeft, WITH_RNG(RNG_FORCE_RANDOM_SWITCH, 0)); SEND_OUT(playerLeft, 3); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 3);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 2);
    }
}
