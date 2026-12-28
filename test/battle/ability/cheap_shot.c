#include "global.h"
#include "test/battle.h"

ASSUMPTIONS
{
    ASSUME(GetSpeciesType(SPECIES_UMBREON, 0) == TYPE_DARK);
    ASSUME(GetMoveCategory(MOVE_TACKLE) != DAMAGE_CATEGORY_STATUS);
    ASSUME(GetMovePriority(MOVE_TACKLE) == 0);
    ASSUME(GetMoveCategory(MOVE_CONFUSE_RAY) == DAMAGE_CATEGORY_STATUS);
    ASSUME(GetMovePriority(MOVE_CONFUSE_RAY) == 0);
    ASSUME(GetMovePriority(MOVE_VITAL_THROW) == -1);
}

TEST("Cheap Shot is Mega Grimmsnarl's ability")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_GRIMMSNARL_MEGA].abilities[0], ABILITY_CHEAP_SHOT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GRIMMSNARL_MEGA].abilities[1], ABILITY_CHEAP_SHOT);
    EXPECT_EQ(gSpeciesInfo[SPECIES_GRIMMSNARL_MEGA].abilities[2], ABILITY_CHEAP_SHOT);
}

SINGLE_BATTLE_TEST("Cheap Shot increases the priority of damaging moves by one")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        OPPONENT(SPECIES_GRIMMSNARL_MEGA) { Speed(5); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    }
}

SINGLE_BATTLE_TEST("Cheap Shot does not increase the priority of status moves")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        OPPONENT(SPECIES_GRIMMSNARL_MEGA) { Speed(5); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CONFUSE_RAY); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CONFUSE_RAY, opponent);
    }
}

SINGLE_BATTLE_TEST("Dark-type opponents are immune to positive-priority Cheap Shot moves")
{
    GIVEN {
        PLAYER(SPECIES_UMBREON);
        OPPONENT(SPECIES_GRIMMSNARL_MEGA);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TACKLE); }
    } SCENE {
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, opponent);
        MESSAGE("It doesn't affect Umbreon…");
    }
}

SINGLE_BATTLE_TEST("Dark-type opponents are not immune when Cheap Shot only raises a move to neutral priority")
{
    GIVEN {
        PLAYER(SPECIES_UMBREON);
        OPPONENT(SPECIES_GRIMMSNARL_MEGA);
    } WHEN {
        TURN { MOVE(opponent, MOVE_VITAL_THROW); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_VITAL_THROW, opponent);
        NOT MESSAGE("It doesn't affect Umbreon…");
    }
}

DOUBLE_BATTLE_TEST("Cheap Shot moves can affect allied Dark-type Pokemon")
{
    GIVEN {
        PLAYER(SPECIES_GRIMMSNARL_MEGA);
        PLAYER(SPECIES_UMBREON);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TACKLE, target: playerRight); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, playerLeft);
        NOT MESSAGE("It doesn't affect Umbreon…");
    }
}

SINGLE_BATTLE_TEST("Cheap Shot applies on the turn Grimmsnarl Mega Evolves")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(10); }
        OPPONENT(SPECIES_GRIMMSNARL) { Speed(5); Item(ITEM_GRIMMSNARLITE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_GRIMMSNARL_MEGA);
    }
}
