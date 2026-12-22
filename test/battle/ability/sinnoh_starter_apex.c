#include "global.h"
#include "test/battle.h"

DOUBLE_BATTLE_TEST("Gentle Giant only takes in an ally that is both shorter and lighter")
{
    enum Species ally;
    s32 stages;
    PARAMETRIZE { ally = SPECIES_PIKACHU; stages = 3; }
    PARAMETRIZE { ally = SPECIES_METAGROSS; stages = 0; }
    PARAMETRIZE { ally = SPECIES_DRAGONAIR; stages = 0; }
    PARAMETRIZE { ally = SPECIES_TORTERRA; stages = 0; }
    GIVEN {
        PLAYER(SPECIES_TORTERRA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(ally);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
    } SCENE {
        if (stages)
        {
            ABILITY_POPUP(playerLeft, ABILITY_GENTLE_GIANT);
            NOT HP_BAR(playerRight);
        }
        else
        {
            NOT ABILITY_POPUP(playerLeft, ABILITY_GENTLE_GIANT);
            HP_BAR(playerRight);
        }
    } THEN {
        for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
            EXPECT_EQ(playerLeft->statStages[stat], DEFAULT_STAT_STAGE + stages);
        EXPECT_EQ(playerRight->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

DOUBLE_BATTLE_TEST("Gentle Giant can activate when a smaller ally switches in")
{
    GIVEN {
        PLAYER(SPECIES_TORTERRA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_DRAGONAIR);
        PLAYER(SPECIES_PIKACHU);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(playerRight, 2); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_GENTLE_GIANT);
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 3);
    }
}

SINGLE_BATTLE_TEST("Blazing Trickster burns after a successful priority attack or targeted status move")
{
    enum Move move;
    enum Species target;
    bool32 burns;
    PARAMETRIZE { move = MOVE_QUICK_ATTACK; target = SPECIES_DUSKULL; burns = TRUE; }
    PARAMETRIZE { move = MOVE_TAUNT; target = SPECIES_DUSKULL; burns = TRUE; }
    PARAMETRIZE { move = MOVE_SCRATCH; target = SPECIES_DUSKULL; burns = FALSE; }
    PARAMETRIZE { move = MOVE_SWORDS_DANCE; target = SPECIES_DUSKULL; burns = FALSE; }
    PARAMETRIZE { move = MOVE_QUICK_ATTACK; target = SPECIES_CHARMANDER; burns = FALSE; }
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(target) { HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(opponent->status1 & STATUS1_BURN, burns ? STATUS1_BURN : 0);
    }
}

SINGLE_BATTLE_TEST("Blazing Trickster inherits Scrappy's Intimidate immunity")
{
    GIVEN {
        WITH_CONFIG(B_UPDATED_INTIMIDATE, GEN_9);
        PLAYER(SPECIES_CHIMCHAR) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_GYARADOS) { Ability(ABILITY_INTIMIDATE); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Icy Emperor grants Ice STAB to the Sinnoh starter", s16 damage)
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EMPOLEON_CALICADEAN; }
    PARAMETRIZE { species = SPECIES_EMPOLEON; }
    GIVEN {
        PLAYER(species) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(player, MOVE_ICE_BEAM); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage);
    }
}

DOUBLE_BATTLE_TEST("Icy Emperor raises Attack Speed and Sp. Atk for each opposing hit on its ally")
{
    GIVEN {
        ASSUME(GetMoveStrikeCount(MOVE_DOUBLE_HIT) == 2);
        PLAYER(SPECIES_EMPOLEON) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_DOUBLE_HIT, target: playerRight); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_ICY_EMPEROR);
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(playerLeft->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(playerLeft->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
    }
}

DOUBLE_BATTLE_TEST("Icy Emperor does not react to damage to itself or an attack by its own side")
{
    GIVEN {
        PLAYER(SPECIES_EMPOLEON) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft);
            MOVE(playerLeft, MOVE_SCRATCH, target: playerRight);
        }
    } SCENE {
        NOT ABILITY_POPUP(playerLeft, ABILITY_ICY_EMPEROR);
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}
