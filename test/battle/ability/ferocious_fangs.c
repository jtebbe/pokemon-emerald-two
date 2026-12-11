#include "global.h"
#include "test/battle.h"
#include "battle_util.h"

SINGLE_BATTLE_TEST("Ferocious Fangs belongs to Poochyena and Mightyena and requires the Apex Meteorite")
{
    enum Species species;
    enum Item item;
    PARAMETRIZE { species = SPECIES_POOCHYENA; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_MIGHTYENA; item = ITEM_APEX_METEORITE; }
    PARAMETRIZE { species = SPECIES_POOCHYENA; item = ITEM_NONE; }
    PARAMETRIZE { species = SPECIES_MIGHTYENA; item = ITEM_NONE; }
    GIVEN {
        PLAYER(species) { Item(item); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ABILITY_FEROCIOUS_FANGS, item == ITEM_APEX_METEORITE);
    }
}

DOUBLE_BATTLE_TEST("Ferocious Fangs intimidates both foes while respecting modern Intimidate immunity")
{
    GIVEN {
        WITH_CONFIG(B_UPDATED_INTIMIDATE, GEN_9);
        PLAYER(SPECIES_POOCHYENA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_INNER_FOCUS); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_FEROCIOUS_FANGS);
    } THEN {
        EXPECT_EQ(opponentLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponentRight->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerRight->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs gives biting moves Strong Jaw's 50 percent power bonus", s16 damage)
{
    enum Item item;
    enum Move move;
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_PSYCHIC_FANGS; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_PSYCHIC_FANGS; }
    PARAMETRIZE { item = ITEM_NONE; move = MOVE_SCRATCH; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; move = MOVE_SCRATCH; }
    GIVEN {
        PLAYER(SPECIES_MIGHTYENA) { Ability(ABILITY_QUICK_FEET); Item(item); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage);
        EXPECT_EQ(results[2].damage, results[3].damage);
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs guarantees biting status effects")
{
    enum Move move;
    u32 status;
    PARAMETRIZE { move = MOVE_POISON_FANG; status = STATUS1_TOXIC_POISON; }
    PARAMETRIZE { move = MOVE_FIRE_FANG; status = STATUS1_BURN; }
    PARAMETRIZE { move = MOVE_THUNDER_FANG; status = STATUS1_PARALYSIS; }
    PARAMETRIZE { move = MOVE_ICE_FANG; status = B_USE_FROSTBITE ? STATUS1_FROSTBITE : STATUS1_FREEZE; }
    GIVEN {
        PLAYER(SPECIES_MIGHTYENA) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Speed(100); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT(opponent->status1 & status);
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs guarantees Crunch's Defense drop and preserves Contrary")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_SHADOW_TAG; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; }
    GIVEN {
        PLAYER(SPECIES_MIGHTYENA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_CRUNCH); }
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE + (ability == ABILITY_CONTRARY ? 1 : -1));
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs doubles Bite flinching to 60 percent")
{
    PASSES_RANDOMLY(3, 5, RNG_SECONDARY_EFFECT);
    GIVEN {
        PLAYER(SPECIES_POOCHYENA) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_BITE); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet flinched and couldn't move!");
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs doubles Fire Fang's separate flinch effect to 20 percent")
{
    PASSES_RANDOMLY(1, 5, RNG_SECONDARY_EFFECT + 1);
    GIVEN {
        PLAYER(SPECIES_POOCHYENA) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); Status1(STATUS1_BURN); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_FIRE_FANG); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet flinched and couldn't move!");
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs does not increase non-biting flinch or poison chances")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_AIR_SLASH; }
    PARAMETRIZE { move = MOVE_SLUDGE_BOMB; }
    PASSES_RANDOMLY(3, 10, RNG_SECONDARY_EFFECT);
    GIVEN {
        PLAYER(SPECIES_POOCHYENA) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, move); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        if (move == MOVE_AIR_SLASH)
            MESSAGE("The opposing Wobbuffet flinched and couldn't move!");
        else
            STATUS_ICON(opponent, poison: TRUE);
    }
}

SINGLE_BATTLE_TEST("Ferocious Fangs respects Shield Dust, Covert Cloak, and status immunity")
{
    enum Ability ability;
    enum Item item;
    PARAMETRIZE { ability = ABILITY_SHIELD_DUST; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_SHADOW_TAG; item = ITEM_COVERT_CLOAK; }
    PARAMETRIZE { ability = ABILITY_IMMUNITY; item = ITEM_NONE; }
    GIVEN {
        PLAYER(SPECIES_MIGHTYENA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_POISON_FANG); }
    } THEN {
        EXPECT_EQ(opponent->status1, STATUS1_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("Ferocious Fangs AI values its guaranteed Poison Fang secondary effect")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_POOCHYENA) { Item(ITEM_APEX_METEORITE); Moves(MOVE_POISON_FANG, MOVE_STRENGTH); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_POISON_FANG); }
    } THEN {
        EXPECT(player->status1 & STATUS1_TOXIC_POISON);
    }
}
