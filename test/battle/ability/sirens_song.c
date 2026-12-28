#include "global.h"
#include "test/battle.h"

TEST("Siren's Song is Mega Lapras's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseHP, 130);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseAttack, 95);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseDefense, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseSpAttack, 125);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseSpDefense, 120);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].baseSpeed, 65);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].abilities[0], ABILITY_SIRENS_SONG);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].abilities[1], ABILITY_SIRENS_SONG);
    EXPECT_EQ(gSpeciesInfo[SPECIES_LAPRAS_MEGA].abilities[2], ABILITY_SIRENS_SONG);
}

SINGLE_BATTLE_TEST("Siren's Song has a 50% chance to infatuate after a damaging sound move")
{
    PASSES_RANDOMLY(1, 2, RNG_SIRENS_SONG);
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        ASSUME(GetMovePower(MOVE_HYPER_VOICE) > 0);
        PLAYER(SPECIES_LAPRAS_MEGA) { Gender(MON_MALE); }
        OPPONENT(SPECIES_WOBBUFFET) { Gender(MON_MALE); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HYPER_VOICE, player);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_SIRENS_SONG);
        MESSAGE("Lapras sang a siren's song!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponent);
        MESSAGE("The opposing Wobbuffet fell in love!");
    } THEN {
        EXPECT(opponent->volatiles.infatuation);
    }
}

SINGLE_BATTLE_TEST("Siren's Song can infatuate a genderless Pokemon")
{
    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_LAPRAS_MEGA) { Gender(MON_MALE); }
        OPPONENT(SPECIES_STARMIE);
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_SIRENS_SONG, TRUE)); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_SIRENS_SONG);
        MESSAGE("Lapras sang a siren's song!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponent);
    } THEN {
        EXPECT(opponent->volatiles.infatuation);
    }
}

SINGLE_BATTLE_TEST("Siren's Song does not activate for non-sound moves")
{
    GIVEN {
        ASSUME(!IsSoundMove(MOVE_SURF));
        PLAYER(SPECIES_LAPRAS_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SIRENS_SONG);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponent);
        }
    } THEN {
        EXPECT(!opponent->volatiles.infatuation);
    }
}

SINGLE_BATTLE_TEST("Siren's Song is blocked by infatuation immunity abilities")
{
    enum Ability ability;

    PARAMETRIZE { ability = ABILITY_OBLIVIOUS; }
    PARAMETRIZE { ability = ABILITY_AROMA_VEIL; }

    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_LAPRAS_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SIRENS_SONG);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponent);
        }
    } THEN {
        EXPECT(!opponent->volatiles.infatuation);
    }
}

SINGLE_BATTLE_TEST("Siren's Song is blocked by Shield Dust and Covert Cloak")
{
    enum Ability ability;
    u16 item;

    PARAMETRIZE { ability = ABILITY_SHIELD_DUST; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_NONE;        item = ITEM_COVERT_CLOAK; }

    GIVEN {
        ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
        PLAYER(SPECIES_LAPRAS_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); }
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE, WITH_RNG(RNG_SIRENS_SONG, TRUE)); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_SIRENS_SONG);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponent);
        }
    } THEN {
        EXPECT(!opponent->volatiles.infatuation);
    }
}
