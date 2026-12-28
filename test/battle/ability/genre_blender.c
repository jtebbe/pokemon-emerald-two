#include "global.h"
#include "battle_util.h"
#include "test/battle.h"

ASSUMPTIONS
{
    ASSUME(IsSoundMove(MOVE_HYPER_VOICE));
    ASSUME(IsSoundMove(MOVE_OVERDRIVE));
    ASSUME(GetMoveType(MOVE_HYPER_VOICE) == TYPE_NORMAL);
    ASSUME(GetMoveType(MOVE_OVERDRIVE) == TYPE_ELECTRIC);
    ASSUME(GetSpeciesType(SPECIES_TOXTRICITY_AMPED, 0) == TYPE_ELECTRIC);
    ASSUME(GetSpeciesType(SPECIES_TOXTRICITY_AMPED, 1) == TYPE_POISON);
}

TEST("Genre Blender replaces Technician on Toxtricity")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_AMPED].abilities[2], ABILITY_GENRE_BLENDER);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_LOW_KEY].abilities[2], ABILITY_GENRE_BLENDER);
#if P_GIGANTAMAX_FORMS
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_AMPED_GMAX].abilities[2], ABILITY_GENRE_BLENDER);
    EXPECT_EQ(gSpeciesInfo[SPECIES_TOXTRICITY_LOW_KEY_GMAX].abilities[2], ABILITY_GENRE_BLENDER);
#endif
}

SINGLE_BATTLE_TEST("Genre Blender changes Toxtricity's secondary type at end of turn")
{
    GIVEN {
        PLAYER(SPECIES_TOXTRICITY_AMPED) { Ability(ABILITY_GENRE_BLENDER); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_GENRE_BLENDER);
        MESSAGE("Toxtricity's switched up to the Fairy genre!");
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_ELECTRIC);
        EXPECT_EQ(IsGenreBlenderType(player->types[1]), TRUE);
        EXPECT_NE(player->types[1], TYPE_POISON);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Genre Blender can activate on consecutive end turns")
{
    GIVEN {
        PLAYER(SPECIES_TOXTRICITY_AMPED) { Ability(ABILITY_GENRE_BLENDER); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_GENRE_BLENDER);
        ABILITY_POPUP(player, ABILITY_GENRE_BLENDER);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_ELECTRIC);
        EXPECT_EQ(IsGenreBlenderType(player->types[1]), TRUE);
        EXPECT_NE(player->types[1], TYPE_ELECTRIC);
    }
}

SINGLE_BATTLE_TEST("Genre Blender turns sound moves into the user's secondary type")
{
    GIVEN {
        ASSUME(GetSpeciesType(SPECIES_CLEFABLE, 0) == TYPE_FAIRY);
        PLAYER(SPECIES_TOXTRICITY_AMPED) { Ability(ABILITY_GENRE_BLENDER); Moves(MOVE_HYPER_VOICE); }
        OPPONENT(SPECIES_CLEFABLE);
    } WHEN {
        TURN { MOVE(player, MOVE_HYPER_VOICE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HYPER_VOICE, player);
        MESSAGE("It's super effective!");
    }
}

SINGLE_BATTLE_TEST("Genre Blender leaves Overdrive Electric")
{
    GIVEN {
        ASSUME(GetSpeciesType(SPECIES_DONPHAN, 0) == TYPE_GROUND);
        PLAYER(SPECIES_TOXTRICITY_AMPED) { Ability(ABILITY_GENRE_BLENDER); Moves(MOVE_OVERDRIVE); }
        OPPONENT(SPECIES_DONPHAN);
    } WHEN {
        TURN { MOVE(player, MOVE_OVERDRIVE); }
    } SCENE {
        MESSAGE("It doesn't affect the opposing Donphan…");
        NOT HP_BAR(opponent);
    }
}
