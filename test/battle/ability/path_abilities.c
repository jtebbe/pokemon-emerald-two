#include "global.h"
#include "test/battle.h"

TEST("Path abilities are hidden abilities of both Hero and Crowned forms")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZACIAN_HERO].abilities[0], ABILITY_INTREPID_SWORD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZACIAN_HERO].abilities[2], ABILITY_PATH_OF_SWORDS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZACIAN_CROWNED].abilities[0], ABILITY_INTREPID_SWORD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZACIAN_CROWNED].abilities[2], ABILITY_PATH_OF_SWORDS);

    EXPECT_EQ(gSpeciesInfo[SPECIES_ZAMAZENTA_HERO].abilities[0], ABILITY_DAUNTLESS_SHIELD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZAMAZENTA_HERO].abilities[2], ABILITY_PATH_OF_SHIELDS);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZAMAZENTA_CROWNED].abilities[0], ABILITY_DAUNTLESS_SHIELD);
    EXPECT_EQ(gSpeciesInfo[SPECIES_ZAMAZENTA_CROWNED].abilities[2], ABILITY_PATH_OF_SHIELDS);
}

SINGLE_BATTLE_TEST("Path abilities transform their user after a knockout and raise Speed")
{
    u32 baseSpecies;
    u32 crownedSpecies;
    u32 ability;
    u32 crownedMove;

    PARAMETRIZE { baseSpecies = SPECIES_ZACIAN_HERO; crownedSpecies = SPECIES_ZACIAN_CROWNED; ability = ABILITY_PATH_OF_SWORDS; crownedMove = MOVE_BEHEMOTH_BLADE; }
    PARAMETRIZE { baseSpecies = SPECIES_ZAMAZENTA_HERO; crownedSpecies = SPECIES_ZAMAZENTA_CROWNED; ability = ABILITY_PATH_OF_SHIELDS; crownedMove = MOVE_BEHEMOTH_BASH; }

    GIVEN {
        PLAYER(baseSpecies) { Ability(ability); Moves(MOVE_TACKLE, MOVE_IRON_HEAD); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); SEND_OUT(opponent, 1); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, crownedSpecies);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->moves[1], crownedMove);
    }
}

SINGLE_BATTLE_TEST("Path abilities continue raising Speed after their user is Crowned")
{
    u32 crownedSpecies;
    u32 ability;

    PARAMETRIZE { crownedSpecies = SPECIES_ZACIAN_CROWNED; ability = ABILITY_PATH_OF_SWORDS; }
    PARAMETRIZE { crownedSpecies = SPECIES_ZAMAZENTA_CROWNED; ability = ABILITY_PATH_OF_SHIELDS; }

    GIVEN {
        PLAYER(crownedSpecies) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); SEND_OUT(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(player, ability);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, crownedSpecies);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Path abilities revert their temporary Crowned form when switching out")
{
    u32 baseSpecies;
    u32 ability;

    PARAMETRIZE { baseSpecies = SPECIES_ZACIAN_HERO; ability = ABILITY_PATH_OF_SWORDS; }
    PARAMETRIZE { baseSpecies = SPECIES_ZAMAZENTA_HERO; ability = ABILITY_PATH_OF_SHIELDS; }

    GIVEN {
        PLAYER(baseSpecies) { Ability(ability); Moves(MOVE_TACKLE, MOVE_IRON_HEAD); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); SEND_OUT(opponent, 1); }
        TURN { SWITCH(player, 1); }
    } THEN {
        EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), baseSpecies);
        EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE2), MOVE_IRON_HEAD);
    }
}

SINGLE_BATTLE_TEST("Path abilities revert their temporary Crowned form after fainting")
{
    u32 baseSpecies;
    u32 ability;

    PARAMETRIZE { baseSpecies = SPECIES_ZACIAN_HERO; ability = ABILITY_PATH_OF_SWORDS; }
    PARAMETRIZE { baseSpecies = SPECIES_ZAMAZENTA_HERO; ability = ABILITY_PATH_OF_SHIELDS; }

    GIVEN {
        PLAYER(baseSpecies) { Ability(ability); HP(1); Moves(MOVE_TACKLE, MOVE_IRON_HEAD, MOVE_CELEBRATE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_DEOXYS_SPEED) { Moves(MOVE_EXTREME_SPEED); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_EXTREME_SPEED); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), baseSpecies);
        EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE2), MOVE_IRON_HEAD);
    }
}
