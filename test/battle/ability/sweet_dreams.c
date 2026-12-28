#include "global.h"
#include "test/battle.h"

ASSUMPTIONS
{
    ASSUME(GetMoveType(MOVE_MOONBLAST) == TYPE_FAIRY);
    ASSUME(GetMovePower(MOVE_MOONBLAST) > 0);
    ASSUME(GetMoveType(MOVE_CHARM) == TYPE_FAIRY);
    ASSUME(GetMoveCategory(MOVE_CHARM) == DAMAGE_CATEGORY_STATUS);
    ASSUME(GetMoveType(MOVE_PSYCHIC) != TYPE_FAIRY);
    ASSUME(GetMovePower(MOVE_PSYCHIC) > 0);
}

TEST("Sweet Dreams is Mega Alcremie's ability")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_ALCREMIE_MEGA].abilities[0], ABILITY_SWEET_DREAMS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ALCREMIE_MEGA].abilities[1], ABILITY_SWEET_DREAMS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ALCREMIE_MEGA].abilities[2], ABILITY_SWEET_DREAMS);
}

SINGLE_BATTLE_TEST("Sweet Dreams gives the user's Fairy-type attacks a 30% chance to inflict sleep")
{
    PASSES_RANDOMLY(3, 10, RNG_SWEET_DREAMS);
    GIVEN {
        PLAYER(SPECIES_ALCREMIE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MOONBLAST); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MOONBLAST, player);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_SWEET_DREAMS);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
        STATUS_ICON(opponent, sleep: TRUE);
    } THEN {
        EXPECT(opponent->status1 & STATUS1_SLEEP);
    }
}

DOUBLE_BATTLE_TEST("Sweet Dreams gives an ally's Fairy-type attacks a chance to inflict sleep")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_ALCREMIE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_MOONBLAST, target: opponentLeft, WITH_RNG(RNG_SWEET_DREAMS, TRUE)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MOONBLAST, playerLeft);
        HP_BAR(opponentLeft);
        ABILITY_POPUP(playerRight, ABILITY_SWEET_DREAMS);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponentLeft);
        STATUS_ICON(opponentLeft, sleep: TRUE);
    } THEN {
        EXPECT(opponentLeft->status1 & STATUS1_SLEEP);
    }
}

SINGLE_BATTLE_TEST("Sweet Dreams can add sleep to a Fairy-type status move used on an opponent")
{
    GIVEN {
        PLAYER(SPECIES_ALCREMIE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CHARM, WITH_RNG(RNG_SWEET_DREAMS, TRUE)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CHARM, player);
        ABILITY_POPUP(player, ABILITY_SWEET_DREAMS);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
        STATUS_ICON(opponent, sleep: TRUE);
    } THEN {
        EXPECT(opponent->status1 & STATUS1_SLEEP);
    }
}

SINGLE_BATTLE_TEST("Sweet Dreams does not affect non-Fairy attacks")
{
    GIVEN {
        PLAYER(SPECIES_ALCREMIE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_PSYCHIC, WITH_RNG(RNG_SWEET_DREAMS, TRUE)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PSYCHIC, player);
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SWEET_DREAMS);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->status1, STATUS1_NONE);
    }
}

SINGLE_BATTLE_TEST("Sweet Dreams respects sleep immunity and secondary-effect protection")
{
    enum Ability ability;
    u16 item;

    PARAMETRIZE { ability = ABILITY_INSOMNIA;   item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_SHIELD_DUST; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_NONE;        item = ITEM_COVERT_CLOAK; }

    GIVEN {
        PLAYER(SPECIES_ALCREMIE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); }
    } WHEN {
        TURN { MOVE(player, MOVE_MOONBLAST, WITH_RNG(RNG_SWEET_DREAMS, TRUE)); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SWEET_DREAMS);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->status1, STATUS1_NONE);
    }
}

SINGLE_BATTLE_TEST("Sweet Dreams can activate on the turn Alcremie Mega Evolves")
{
    GIVEN {
        PLAYER(SPECIES_ALCREMIE) { Item(ITEM_ALCREMITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MOONBLAST, gimmick: GIMMICK_MEGA, WITH_RNG(RNG_SWEET_DREAMS, TRUE)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MOONBLAST, player);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_SWEET_DREAMS);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ALCREMIE_MEGA);
        EXPECT(opponent->status1 & STATUS1_SLEEP);
    }
}
