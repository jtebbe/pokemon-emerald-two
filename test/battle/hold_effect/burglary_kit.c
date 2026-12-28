#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Burglary Kit ignores Reflect, Light Screen and Aurora Veil without removing them", s16 damage)
{
    u32 screen, move, item;
    PARAMETRIZE { screen = MOVE_CELEBRATE;    move = MOVE_TACKLE;     item = ITEM_NONE; }
    PARAMETRIZE { screen = MOVE_REFLECT;      move = MOVE_TACKLE;     item = ITEM_NONE; }
    PARAMETRIZE { screen = MOVE_REFLECT;      move = MOVE_TACKLE;     item = ITEM_BURGLARY_KIT; }
    PARAMETRIZE { screen = MOVE_AURORA_VEIL;  move = MOVE_TACKLE;     item = ITEM_BURGLARY_KIT; }
    PARAMETRIZE { screen = MOVE_CELEBRATE;    move = MOVE_WATER_GUN;  item = ITEM_NONE; }
    PARAMETRIZE { screen = MOVE_LIGHT_SCREEN; move = MOVE_WATER_GUN;  item = ITEM_NONE; }
    PARAMETRIZE { screen = MOVE_LIGHT_SCREEN; move = MOVE_WATER_GUN;  item = ITEM_BURGLARY_KIT; }
    PARAMETRIZE { screen = MOVE_AURORA_VEIL;  move = MOVE_WATER_GUN;  item = ITEM_BURGLARY_KIT; }

    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Attack(150); SpAttack(150); Item(item); }
        OPPONENT(SPECIES_NINETALES_ALOLA) { Ability(ABILITY_SNOW_WARNING); }
    } WHEN {
        TURN { MOVE(opponent, screen); }
        TURN { MOVE(player, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        if (screen != MOVE_CELEBRATE)
            EXPECT(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SCREEN_ANY);
    } FINALLY {
        EXPECT_GT(results[0].damage, results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
        EXPECT_EQ(results[0].damage, results[3].damage);
        EXPECT_GT(results[4].damage, results[5].damage);
        EXPECT_EQ(results[4].damage, results[6].damage);
        EXPECT_EQ(results[4].damage, results[7].damage);
    }
}

SINGLE_BATTLE_TEST("Burglary Kit damages the target behind Substitute")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_BURGLARY_KIT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT(opponent->volatiles.substitute);
    }
}

DOUBLE_BATTLE_TEST("Burglary Kit respects Protect, Wide Guard and Quick Guard")
{
    u32 shield, move;
    PARAMETRIZE { shield = MOVE_PROTECT;     move = MOVE_TACKLE; }
    PARAMETRIZE { shield = MOVE_WIDE_GUARD;  move = MOVE_HYPER_VOICE; }
    PARAMETRIZE { shield = MOVE_QUICK_GUARD; move = MOVE_QUICK_ATTACK; }

    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_BURGLARY_KIT); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            MOVE(opponentLeft, shield);
            if (shield == MOVE_WIDE_GUARD)
                MOVE(playerLeft, move);
            else if (shield == MOVE_QUICK_GUARD)
                MOVE(playerLeft, move, target: opponentRight);
            else
                MOVE(playerLeft, move, target: opponentLeft);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, shield, opponentLeft);
        NONE_OF {
            HP_BAR(opponentLeft);
            HP_BAR(opponentRight);
        }
    } THEN {
        EXPECT_EQ(opponentLeft->hp, opponentLeft->maxHP);
        EXPECT_EQ(opponentRight->hp, opponentRight->maxHP);
    }
}
