#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"

WILD_BATTLE_TEST("Smart Tera is available in wild battles with a valid Tera type")
{
    enum Type teraType;
    PARAMETRIZE { teraType = TYPE_GRASS; }
    PARAMETRIZE { teraType = TYPE_MYSTERY; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(55); Defense(152); Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Attack(102); Speed(2); Moves(MOVE_SEED_BOMB); TeraType(teraType); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        if (teraType == TYPE_GRASS) {
            MESSAGE("The wild Wobbuffet terastallized into the Grass type!");
            MESSAGE("Wobbuffet fainted!");
        } else {
            NONE_OF {
                MESSAGE("The wild Wobbuffet terastallized into the Grass type!");
                MESSAGE("Wobbuffet fainted!");
            }
        }
    }
}

AI_MULTI_BATTLE_TEST("Smart Tera lets an AI partner and an opposing trainer use their own Tera")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(55); Defense(152); Speed(100); Moves(MOVE_CELEBRATE); }
        PARTNER(SPECIES_WOBBUFFET) { Level(100); HP(200); Defense(152); Attack(102); Speed(3); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
        OPPONENT_A(SPECIES_WOBBUFFET) { HP(55); Defense(152); Speed(101); Moves(MOVE_CELEBRATE); }
        OPPONENT_B(SPECIES_WOBBUFFET) { Level(100); HP(200); Defense(152); Attack(102); Speed(2); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
    } WHEN {
        TURN {
            EXPECT_MOVE(playerRight, MOVE_SEED_BOMB, target: opponentLeft, gimmick: GIMMICK_TERA);
            EXPECT_MOVE(opponentRight, MOVE_SEED_BOMB, target: playerLeft, gimmick: GIMMICK_TERA);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Smart Tera: AI will tera if it enables a ko")
{
    GIVEN {
        ASSUME(GetMovePower(MOVE_SEED_BOMB) == 80);
        ASSUME(GetMovePower(MOVE_AQUA_TAIL) == 90);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_WOBBUFFET) { HP(58); Defense(152); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(102); Speed(1); Moves(MOVE_AQUA_TAIL, MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); TeraType(TYPE_FIRE); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_SEED_BOMB, gimmick: GIMMICK_TERA); SEND_OUT(player, 1); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet terastallized into the Grass type!");
        MESSAGE("Wobbuffet fainted!");
    }
}

AI_SINGLE_BATTLE_TEST("Smart Tera: AI will not tera if it gets outsped and ko'd")
{
    GIVEN {
        ASSUME(GetMovePower(MOVE_SEED_BOMB) == 80);
        ASSUME(GetMovePower(MOVE_FLAMETHROWER) == 90);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT );
        PLAYER(SPECIES_WOBBUFFET) { HP(47); Speed(100); Moves(MOVE_FLAMETHROWER, MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(60); Speed(1); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); TeraType(TYPE_FIRE); }
    } WHEN {
        TURN {}
    } SCENE {
        NOT MESSAGE("The opposing Wobbuffet terastallized into the Grass type!");
    }
}

AI_SINGLE_BATTLE_TEST("Smart Tera: AI will not tera if it gets ko'd by priority")
{
    GIVEN {
        ASSUME(GetMovePower(MOVE_SEED_BOMB) == 80);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT );
        PLAYER(SPECIES_WOBBUFFET) { HP(47); Speed(1); Moves(MOVE_QUICK_ATTACK, MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); Moves(MOVE_SEED_BOMB, MOVE_AQUA_TAIL); TeraType(TYPE_GRASS); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); TeraType(TYPE_FIRE); }
    } WHEN {
        TURN {  }
    } SCENE {
        NOT MESSAGE("The opposing Wobbuffet terastallized into the Grass type!");
    }
}

AI_SINGLE_BATTLE_TEST("Smart Tera: AI might tera if it gets saved from a ko")
{
    PASSES_RANDOMLY(90, 100, RNG_AI_CONSERVE_TERA);
    GIVEN {
        ASSUME(GetMovePower(MOVE_SEED_BOMB) == 80);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT );
        PLAYER(SPECIES_WOBBUFFET) { HP(47); Speed(100); Moves(MOVE_SEED_BOMB); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(30); Moves(MOVE_SEED_BOMB); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); TeraType(TYPE_FIRE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SEED_BOMB); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet terastallized into the Fire type!");
    }
}

AI_DOUBLE_BATTLE_TEST("Smart Tera: doubles gives Tera to the partner that gains a KO in either scoring order")
{
    u32 reverseOrder;
    PARAMETRIZE { reverseOrder = 0; }
    PARAMETRIZE { reverseOrder = 100; }
    GIVEN {
        WITH_CONFIG(AI_REVERSE_BATTLER_LOGIC_ORDER_CHANCE, reverseOrder);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(55); Defense(152); Speed(100); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(200); Defense(152); Speed(101); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); Moves(MOVE_CELEBRATE); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Attack(102); Speed(2); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
    } WHEN {
        TURN {
            EXPECT_MOVE(opponentLeft, MOVE_CELEBRATE, gimmick: GIMMICK_NONE);
            EXPECT_MOVE(opponentRight, MOVE_SEED_BOMB, target: playerLeft, gimmick: GIMMICK_TERA);
        }
    } SCENE {
        MESSAGE("The opposing Wobbuffet terastallized into the Grass type!");
        MESSAGE("Wobbuffet fainted!");
    }
}

AI_DOUBLE_BATTLE_TEST("Smart Tera: doubles uses defensive Tera to survive a double target")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Level(100); Attack(100); Speed(120); Moves(MOVE_SEED_BOMB); }
        PLAYER(SPECIES_WOBBUFFET) { Level(100); Attack(100); Speed(110); Moves(MOVE_SEED_BOMB); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(65); Defense(150); Speed(1); Moves(MOVE_CELEBRATE); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET) { Defense(150); Speed(2); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_SEED_BOMB, target: opponentLeft);
            MOVE(playerRight, MOVE_SEED_BOMB, target: opponentLeft);
            EXPECT_MOVE(opponentLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA);
        }
    } SCENE {
        MESSAGE("The opposing Wobbuffet terastallized into the Fire type!");
        NOT MESSAGE("The opposing Wobbuffet fainted!");
    }
}

AI_DOUBLE_BATTLE_TEST("Smart Tera: doubles prefers a spread double KO to a single KO")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(76); Defense(152); SpDefense(150); Speed(100); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(76); Defense(152); SpDefense(150); Speed(101); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Attack(140); Speed(1); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); SpAttack(100); Speed(2); Moves(MOVE_ERUPTION); TeraType(TYPE_FIRE); }
    } WHEN {
        TURN {
            EXPECT_MOVE(opponentLeft, MOVE_SEED_BOMB, gimmick: GIMMICK_NONE);
            EXPECT_MOVE(opponentRight, MOVE_ERUPTION, gimmick: GIMMICK_TERA);
        }
    } SCENE {
        MESSAGE("The opposing Wobbuffet terastallized into the Fire type!");
        MESSAGE("Wobbuffet fainted!");
        MESSAGE("Wobbuffet fainted!");
    }
}

AI_DOUBLE_BATTLE_TEST("Smart Tera: doubles does not assume a foe's available Tera is active")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Level(100); Attack(100); Speed(120); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(110); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(60); Defense(150); Speed(1); Moves(MOVE_CELEBRATE); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(2); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_SEED_BOMB, target: opponentLeft);
            EXPECT_MOVE(opponentLeft, MOVE_CELEBRATE, gimmick: GIMMICK_NONE);
        }
    } SCENE {
        NOT MESSAGE("The opposing Wobbuffet terastallized into the Fire type!");
    }
}

AI_DOUBLE_BATTLE_TEST("Smart Tera: doubles conserves Tera when its faster partner already has the KO")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(55); Defense(152); Speed(100); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(250); Defense(152); Speed(101); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Attack(300); Speed(120); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Attack(102); Speed(1); Moves(MOVE_SEED_BOMB); TeraType(TYPE_GRASS); }
    } WHEN {
        TURN {
            EXPECT_MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft);
            EXPECT_MOVE(opponentRight, MOVE_SEED_BOMB, gimmick: GIMMICK_NONE);
        }
    } SCENE {
        NOT MESSAGE("The opposing Wobbuffet terastallized into the Grass type!");
    }
}
