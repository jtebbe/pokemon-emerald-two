#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Double knockout: the user of a sacrificial move or fixed HP cost loses")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_EXPLOSION; }
    PARAMETRIZE { move = MOVE_FINAL_GAMBIT; }
    PARAMETRIZE { move = MOVE_STEEL_BEAM; }
    PARAMETRIZE { move = MOVE_MIND_BLOWN; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(opponent->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);
    }
}

SINGLE_BATTLE_TEST("Double knockout: the attacker wins through recoil or contact damage")
{
    enum Move move;
    enum Item attackerItem, defenderItem;
    enum Ability ability;
    PARAMETRIZE { move = MOVE_DOUBLE_EDGE; attackerItem = ITEM_NONE; defenderItem = ITEM_NONE; ability = ABILITY_SAND_VEIL; }
    PARAMETRIZE { move = MOVE_CHLOROBLAST; attackerItem = ITEM_NONE; defenderItem = ITEM_NONE; ability = ABILITY_SAND_VEIL; }
    PARAMETRIZE { move = MOVE_SCRATCH; attackerItem = ITEM_LIFE_ORB; defenderItem = ITEM_NONE; ability = ABILITY_SAND_VEIL; }
    PARAMETRIZE { move = MOVE_SCRATCH; attackerItem = ITEM_NONE; defenderItem = ITEM_ROCKY_HELMET; ability = ABILITY_SAND_VEIL; }
    PARAMETRIZE { move = MOVE_SCRATCH; attackerItem = ITEM_NONE; defenderItem = ITEM_NONE; ability = ABILITY_ROUGH_SKIN; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { HP(1); Speed(100); Item(attackerItem); }
        OPPONENT(SPECIES_GARCHOMP) { HP(1); Speed(50); Ability(ability); Item(defenderItem); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(opponent->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
    }
}

SINGLE_BATTLE_TEST("Double knockout: the Destiny Bond user loses")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_DESTINY_BOND); MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(opponent->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);
    }
}

SINGLE_BATTLE_TEST("Double knockout: the slower side wins with Perish Song")
{
    u32 playerSpeed, opponentSpeed;
    u32 outcome;
    PARAMETRIZE { playerSpeed = 100; opponentSpeed = 50; outcome = B_OUTCOME_LOST; }
    PARAMETRIZE { playerSpeed = 50; opponentSpeed = 100; outcome = B_OUTCOME_WON; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(playerSpeed); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(opponentSpeed); }
    } WHEN {
        TURN { MOVE(player, MOVE_PERISH_SONG); }
        TURN {}
        TURN {}
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleOutcome, outcome);
    }
}

SINGLE_BATTLE_TEST("Double knockout: end-of-turn weather and poison resolve in Speed order")
{
    bool32 poisoned;
    PARAMETRIZE { poisoned = FALSE; }
    PARAMETRIZE { poisoned = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(50); Status1(poisoned ? STATUS1_POISON : 0); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); Status1(poisoned ? STATUS1_POISON : 0); }
    } WHEN {
        if (poisoned)
            TURN {}
        else
            TURN { MOVE(player, MOVE_SANDSTORM); }
    } THEN {
        EXPECT_EQ(opponent->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
    }
}

DOUBLE_BATTLE_TEST("Double knockout: a final Explosion loses even when it takes out both opponents")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(30); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(40); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_AQUA_JET, target: playerRight); MOVE(playerLeft, MOVE_EXPLOSION); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 0);
        EXPECT_EQ(playerRight->hp, 0);
        EXPECT_EQ(opponentLeft->hp, 0);
        EXPECT_EQ(opponentRight->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);
    }
}

WILD_BATTLE_TEST("Double knockout: a wild Pokémon wins if it faints from recoil after the player")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_DOUBLE_EDGE); }
    } THEN {
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(opponent->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);
    }
}

MULTI_BATTLE_TEST("Double knockout: a partner can win with recoil after both Trainers lose their last Pokémon")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
        PARTNER(SPECIES_WOBBUFFET) { HP(1); Speed(25); }
        OPPONENT_A(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
        OPPONENT_B(SPECIES_WOBBUFFET) { HP(1); Speed(75); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_AQUA_JET, target: opponentLeft);
            MOVE(opponentRight, MOVE_AQUA_JET, target: playerLeft);
            MOVE(playerRight, MOVE_DOUBLE_EDGE, target: opponentRight);
        }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 0);
        EXPECT_EQ(playerRight->hp, 0);
        EXPECT_EQ(opponentLeft->hp, 0);
        EXPECT_EQ(opponentRight->hp, 0);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
    }
}
