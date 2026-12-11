#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"

SINGLE_BATTLE_TEST("Forest Hoenn Apex abilities require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item = ITEM_NONE;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_RALTS; ability = ABILITY_PROTECTIVE_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_KIRLIA; ability = ABILITY_PROTECTIVE_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GARDEVOIR; ability = ABILITY_PROTECTIVE_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GARDEVOIR_MEGA; ability = ABILITY_PROTECTIVE_POWER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GALLADE; ability = ABILITY_GALLANT_GUARDIAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GALLADE_MEGA; ability = ABILITY_GALLANT_GUARDIAN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SURSKIT; ability = ABILITY_SWIFT_SKITTER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_MASQUERAIN; ability = ABILITY_SWIFT_SKITTER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHROOMISH; ability = ABILITY_BLOOM_BOXER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BRELOOM; ability = ABILITY_BLOOM_BOXER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SLAKOTH; ability = ABILITY_SIESTA_STRENGTH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SLAKING; ability = ABILITY_SIESTA_STRENGTH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_VIGOROTH; ability = ABILITY_HYPERENERGETIC; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN {
        PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

SINGLE_BATTLE_TEST("Protective Power doubles effective Special Attack only when outnumbered", s16 damage)
{
    enum Item item;
    u32 spatk;
    enum Move move;
    bool32 outnumbered;
    PARAMETRIZE { item = ITEM_NONE; spatk = 100; move = MOVE_SWIFT; outnumbered = TRUE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; spatk = 100; move = MOVE_SWIFT; outnumbered = TRUE; }
    PARAMETRIZE { item = ITEM_NONE; spatk = 200; move = MOVE_SWIFT; outnumbered = TRUE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; spatk = 100; move = MOVE_SWIFT; outnumbered = FALSE; }
    PARAMETRIZE { item = ITEM_NONE; spatk = 100; move = MOVE_SCRATCH; outnumbered = TRUE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; spatk = 100; move = MOVE_SCRATCH; outnumbered = TRUE; }
    GIVEN {
        PLAYER(SPECIES_RALTS) { Item(item); Ability(ABILITY_PRESSURE); SpAttack(spatk); Attack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(2000); MaxHP(2000); SpDefense(100); Defense(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(outnumbered ? 100 : 0); }
    } WHEN { TURN { MOVE(player, move, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY {
        EXPECT_GT(results[1].damage, results[0].damage);
        EXPECT_EQ(results[1].damage, results[2].damage);
        EXPECT_EQ(results[0].damage, results[3].damage);
        EXPECT_EQ(results[4].damage, results[5].damage);
    }
}

SINGLE_BATTLE_TEST("Protective Power raises entry Speed only for its trainer's final healthy Pokemon")
{
    bool32 reserve;
    PARAMETRIZE { reserve = FALSE; }
    PARAMETRIZE { reserve = TRUE; }
    GIVEN {
        PLAYER(SPECIES_KIRLIA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(reserve ? 100 : 0); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + !reserve);
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_0), 1 + reserve);
    }
}

SINGLE_BATTLE_TEST("Protective Power sees field knockouts and boosts a final replacement's entry Speed")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        PLAYER(SPECIES_RALTS) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); } }
    THEN {
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_0), 1);
        EXPECT(IsProtectivePowerOutnumbered(B_BATTLER_0));
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

DOUBLE_BATTLE_TEST("Protective Power counts its living ally and reserves without a final-mon boost")
{
    GIVEN {
        PLAYER(SPECIES_GARDEVOIR) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET) { HP(0); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_0), 2);
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_1), 3);
        EXPECT(IsProtectivePowerOutnumbered(B_BATTLER_0));
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Gallant Guardian keeps its selected action and counters once after a whole multi-hit move without extra PP")
{
    bool32 first;
    PARAMETRIZE { first = FALSE; }
    PARAMETRIZE { first = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Speed(first ? 500 : 1); MovesWithPP({MOVE_CELEBRATE, 5}, {MOVE_SLASH, 0}); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Speed(100); }
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_DOUBLE_KICK); } }
    SCENE {
        if (first) ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        HP_BAR(player); HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SLASH, player);
        HP_BAR(opponent);
        if (!first) ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN);
    } THEN { EXPECT_EQ(player->pp[0], 4); EXPECT_EQ(player->pp[1], 0); }
}

SINGLE_BATTLE_TEST("Gallant Guardian selects randomly among damaging slicing moves")
{
    u32 choice;
    PARAMETRIZE { choice = 0; }
    PARAMETRIZE { choice = 1; }
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Moves(MOVE_CELEBRATE, MOVE_SLASH, MOVE_SCRATCH, MOVE_AERIAL_ACE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SWIFT, WITH_RNG(RNG_GALLANT_GUARDIAN_MOVE, choice)); } }
    SCENE {
        ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN);
        ANIMATION(ANIM_TYPE_MOVE, choice ? MOVE_AERIAL_ACE : MOVE_SLASH, player);
        NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN);
    }
}

SINGLE_BATTLE_TEST("Gallant Guardian does not counter without a damaging slicing move")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Moves(MOVE_CELEBRATE, MOVE_SWORDS_DANCE, MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SWIFT); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
}

SINGLE_BATTLE_TEST("Gallant Guardian supplies Sharpness without multiplying counter damage twice", s16 damage)
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(mode == 0 ? ITEM_NONE : ITEM_APEX_METEORITE); Ability(ABILITY_SHARPNESS); HP(2000); MaxHP(2000); Attack(100); Speed(1); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(2000); MaxHP(2000); Defense(100); Speed(100); }
    } WHEN { TURN {
        MOVE(player, mode == 2 ? MOVE_CELEBRATE : MOVE_SLASH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0));
        if (mode == 2) MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0));
    } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); EXPECT_EQ(results[1].damage, results[2].damage); }
}

DOUBLE_BATTLE_TEST("Gallant Guardian counters each separate incoming move and aims at the attacker including an ally")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Speed(1); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        PLAYER(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); Speed(300); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_TACKLE, target: playerLeft); MOVE(opponentLeft, MOVE_SWIFT); } }
    SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_GALLANT_GUARDIAN); HP_BAR(playerRight);
        ABILITY_POPUP(playerLeft, ABILITY_GALLANT_GUARDIAN); HP_BAR(opponentLeft);
        NOT ABILITY_POPUP(playerLeft, ABILITY_GALLANT_GUARDIAN);
    }
}

SINGLE_BATTLE_TEST("Gallant Guardian does not respond to blocked, missed, or Substitute damage")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_PROTECT, MOVE_SUBSTITUTE, MOVE_SLASH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TACKLE, hit: FALSE); }
    } SCENE { NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
}

SINGLE_BATTLE_TEST("Gallant Guardian does not counter after fainting")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(1); Speed(1); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
}

SINGLE_BATTLE_TEST("Gallant Guardian counterattacks do not recurse between two holders")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_SLASH); }
        OPPONENT(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
    } WHEN { TURN { MOVE(player, MOVE_SLASH); MOVE(opponent, MOVE_CELEBRATE); } }
    SCENE { HP_BAR(opponent); ABILITY_POPUP(opponent, ABILITY_GALLANT_GUARDIAN); HP_BAR(player); NONE_OF { ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); ABILITY_POPUP(opponent, ABILITY_GALLANT_GUARDIAN); } }
}

SINGLE_BATTLE_TEST("Gallant Guardian's Solar Blade counter fires immediately while its selected use still charges")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Speed(1); MovesWithPP({MOVE_SOLAR_BLADE, 5}); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); Speed(100); }
    } WHEN { TURN { MOVE(player, MOVE_SOLAR_BLADE); MOVE(opponent, MOVE_TACKLE); } }
    SCENE { HP_BAR(player); ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); HP_BAR(opponent); NOT HP_BAR(opponent); }
    THEN { EXPECT(player->volatiles.chargeTurn); EXPECT_EQ(player->pp[0], 4); }
}

SINGLE_BATTLE_TEST("Gallant Guardian counters Future Sight at end of turn without replacing its action")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
    } WHEN { TURN { MOVE(opponent, MOVE_FUTURE_SIGHT); } TURN {} TURN {} }
    SCENE { HP_BAR(player); ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); HP_BAR(opponent); NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
}

SINGLE_BATTLE_TEST("Swift Skitter scales evasion by height up to fifty percent")
{
    enum Species attacker;
    u32 accuracy;
    PARAMETRIZE { attacker = SPECIES_EEVEE; accuracy = 100; }
    PARAMETRIZE { attacker = SPECIES_SURSKIT; accuracy = 100; }
    PARAMETRIZE { attacker = SPECIES_KIRLIA; accuracy = 72; }
    PARAMETRIZE { attacker = SPECIES_WARTORTLE; accuracy = 66; }
    PARAMETRIZE { attacker = SPECIES_WAILORD; accuracy = 66; }
    PASSES_RANDOMLY(accuracy, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_SURSKIT) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); }
        OPPONENT(attacker) { Ability(ABILITY_PRESSURE); }
    } WHEN { TURN { MOVE(opponent, MOVE_POUND); } }
    SCENE { HP_BAR(player); }
}

SINGLE_BATTLE_TEST("Swift Skitter respects never-miss moves and cannot be suppressed by Mold Breaker")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SWIFT; }
    PARAMETRIZE { move = MOVE_POUND; }
    if (move == MOVE_POUND) PASSES_RANDOMLY(66, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_SURSKIT) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WAILORD) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE { HP_BAR(player); }
}

SINGLE_BATTLE_TEST("Bloom Boxer triggers each of Effect Spore's three statuses on contact")
{
    u32 choice, status;
    PARAMETRIZE { choice = 0; status = STATUS1_POISON; }
    PARAMETRIZE { choice = 1; status = STATUS1_PARALYSIS; }
    PARAMETRIZE { choice = 2; status = STATUS1_SLEEP; }
    GIVEN {
        PLAYER(SPECIES_SHROOMISH) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE, WITH_RNG(RNG_EFFECT_SPORE, choice)); } }
    SCENE { ABILITY_POPUP(player, ABILITY_BLOOM_BOXER); }
    THEN { EXPECT(opponent->status1 & status); }
}

SINGLE_BATTLE_TEST("Bloom Boxer retains contact and powder immunity rules")
{
    enum Species species;
    enum Item item;
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_NONE; ability = ABILITY_PRESSURE; move = MOVE_SWIFT; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_PROTECTIVE_PADS; ability = ABILITY_PRESSURE; move = MOVE_TACKLE; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_SAFETY_GOGGLES; ability = ABILITY_PRESSURE; move = MOVE_TACKLE; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_NONE; ability = ABILITY_OVERCOAT; move = MOVE_TACKLE; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_NONE; ability = ABILITY_LONG_REACH; move = MOVE_TACKLE; }
    PARAMETRIZE { species = SPECIES_BULBASAUR; item = ITEM_NONE; ability = ABILITY_PRESSURE; move = MOVE_TACKLE; }
    GIVEN {
        PLAYER(SPECIES_BRELOOM) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(species) { Item(item); Ability(ability); }
    } WHEN { TURN { MOVE(opponent, move); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_BLOOM_BOXER); }
    THEN { EXPECT_EQ(opponent->status1, STATUS1_NONE); }
}

SINGLE_BATTLE_TEST("Bloom Boxer prioritizes single-target moves only against statused targets")
{
    u32 status;
    PARAMETRIZE { status = STATUS1_NONE; }
    PARAMETRIZE { status = STATUS1_POISON; }
    GIVEN {
        PLAYER(SPECIES_BRELOOM) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(status); Speed(100); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_CELEBRATE); } }
    SCENE {
        if (status) { ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent); }
        else { ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent); ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player); }
    } THEN {
        EXPECT_EQ(BloomBoxerGainsPriority(B_BATTLER_0, MOVE_SCRATCH, B_BATTLER_1), !!status);
        EXPECT(!BloomBoxerGainsPriority(B_BATTLER_0, MOVE_SURF, B_BATTLER_1));
        EXPECT(!BloomBoxerGainsPriority(B_BATTLER_0, MOVE_SWORDS_DANCE, B_BATTLER_1));
    }
}

SINGLE_BATTLE_TEST("Siesta Strength uses ordinary Rest after its selected move without spending extra PP")
{
    GIVEN {
        PLAYER(SPECIES_SLAKING) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); MovesWithPP({MOVE_SCRATCH, 5}); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, MOVE_SCRATCH); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player); ABILITY_POPUP(player, ABILITY_SIESTA_STRENGTH); ANIMATION(ANIM_TYPE_MOVE, MOVE_REST, player); }
    THEN { EXPECT_EQ(player->hp, 800); EXPECT(player->status1 & STATUS1_SLEEP); EXPECT_EQ(player->pp[0], 4); }
}

SINGLE_BATTLE_TEST("Siesta Strength does not Rest again while sleeping")
{
    GIVEN {
        PLAYER(SPECIES_SLAKOTH) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); Status1(STATUS1_SLEEP); Moves(MOVE_SLEEP_TALK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_SLEEP_TALK); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_SIESTA_STRENGTH); }
    THEN { EXPECT_EQ(player->hp, 100); EXPECT(player->status1 & STATUS1_SLEEP); }
}

SINGLE_BATTLE_TEST("Siesta Strength respects Rest's terrain and full-HP restrictions")
{
    enum Move terrain;
    bool32 full;
    PARAMETRIZE { terrain = MOVE_ELECTRIC_TERRAIN; full = FALSE; }
    PARAMETRIZE { terrain = MOVE_MISTY_TERRAIN; full = FALSE; }
    PARAMETRIZE { terrain = MOVE_CELEBRATE; full = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SLAKOTH) { Item(ITEM_APEX_METEORITE); HP(full ? 800 : 100); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, terrain); } }
    SCENE { NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_REST, player); }
    THEN { EXPECT_EQ(player->hp, full ? 800 : 100); EXPECT_EQ(player->status1, STATUS1_NONE); }
}

SINGLE_BATTLE_TEST("Siesta Strength cannot Rest after fainting")
{
    GIVEN {
        PLAYER(SPECIES_SLAKOTH) { Item(ITEM_APEX_METEORITE); HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); } }
    SCENE { NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_REST, player); }
}

SINGLE_BATTLE_TEST("Hyperenergetic supplies Guts and ignores burn's Attack penalty", s16 damage)
{
    enum Item item;
    enum Ability ability;
    PARAMETRIZE { item = ITEM_NONE; ability = ABILITY_GUTS; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; ability = ABILITY_PRESSURE; }
    GIVEN {
        PLAYER(SPECIES_VIGOROTH) { Item(item); Ability(ability); Status1(STATUS1_BURN); Attack(100); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); HP(2000); MaxHP(2000); Defense(100); }
    } WHEN { TURN { MOVE(player, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Hyperenergetic prevents sleep even against Mold Breaker and cures existing sleep")
{
    bool32 asleep;
    PARAMETRIZE { asleep = FALSE; }
    PARAMETRIZE { asleep = TRUE; }
    GIVEN {
        PLAYER(SPECIES_VIGOROTH) { Item(ITEM_APEX_METEORITE); Status1(asleep ? STATUS1_SLEEP : STATUS1_NONE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN { TURN { MOVE(opponent, MOVE_SPORE); } }
    THEN { EXPECT_EQ(player->status1, STATUS1_NONE); }
}

SINGLE_BATTLE_TEST("Hyperenergetic supplies Scrappy, Intimidate immunity, and Speed Boost")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_MACH_PUNCH; }
    GIVEN {
        WITH_CONFIG(B_UPDATED_INTIMIDATE, GEN_9);
        PLAYER(SPECIES_VIGOROTH) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_DUSKULL) { Ability(ABILITY_INTIMIDATE); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, move); } TURN {} }
    SCENE { HP_BAR(opponent); ABILITY_POPUP(player, ABILITY_HYPERENERGETIC); }
    THEN { EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE); EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2); }
}

SINGLE_BATTLE_TEST("Hyperenergetic follows Speed Boost's mid-turn switch timing")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_VIGOROTH) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE); }
}

AI_SINGLE_BATTLE_TEST("Siesta Strength AI chooses Sleep Talk while asleep")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_SLAKING) { Item(ITEM_APEX_METEORITE); Status1(STATUS1_SLEEP); Moves(MOVE_SLEEP_TALK, MOVE_TACKLE, MOVE_CELEBRATE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_SLEEP_TALK); } }
}

AI_SINGLE_BATTLE_TEST("Protective Power AI forecasts its outnumbered Special Attack boost")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARDEVOIR) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_SWIFT };
        struct SimulatedDamage boosted = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_PROTECTIVE_POWER;
        EXPECT_GT(boosted.median, normal.median * 3 / 2);
    }
}

AI_SINGLE_BATTLE_TEST("Bloom Boxer AI knows its priority against a statused target")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); Speed(100); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_BRELOOM) { Item(ITEM_APEX_METEORITE); Speed(1); Moves(MOVE_SCRATCH); }
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_SCRATCH, MOVE_SCRATCH, CONSIDER_PRIORITY), AI_IS_FASTER); }
}

MULTI_BATTLE_TEST("Protective Power counts each trainer's own party rather than combining partners")
{
    GIVEN {
        PLAYER(SPECIES_RALTS) { Item(ITEM_APEX_METEORITE); }
        PARTNER(SPECIES_WOBBUFFET);
        PARTNER(SPECIES_WOBBUFFET);
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_0), 1);
        EXPECT_EQ(CountHealthyTrainerMons(B_BATTLER_2), 2);
        EXPECT(IsProtectivePowerOutnumbered(B_BATTLER_0));
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Gallant Guardian does not strike a replacement after the attacker pivots out")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_BULBASAUR);
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_U_TURN); SEND_OUT(opponent, 1); } }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
    THEN { EXPECT_EQ(opponent->hp, opponent->maxHP); }
}

SINGLE_BATTLE_TEST("Gallant Guardian cannot counter an unavailable Future Sight attacker")
{
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_CELEBRATE, MOVE_SLASH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_BULBASAUR);
    } WHEN { TURN { MOVE(opponent, MOVE_FUTURE_SIGHT); } TURN { SWITCH(opponent, 1); } TURN {} }
    SCENE { HP_BAR(player); NOT ABILITY_POPUP(player, ABILITY_GALLANT_GUARDIAN); }
    THEN { EXPECT_EQ(opponent->hp, opponent->maxHP); }
}

SINGLE_BATTLE_TEST("Bloom Boxer's increased priority respects Psychic Terrain")
{
    GIVEN {
        PLAYER(SPECIES_BRELOOM) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_POISON); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(opponent, MOVE_PSYCHIC_TERRAIN); } TURN { MOVE(player, MOVE_SCRATCH); } }
    SCENE { NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player); }
}

AI_SINGLE_BATTLE_TEST("Swift Skitter AI forecasts its height-based evasion")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SURSKIT) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WAILORD) { Moves(MOVE_POUND); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_POUND); } }
    THEN { EXPECT_EQ(gAiLogicData->moveAccuracy[1][0][MOVESLOT_0], 66); }
}

AI_SINGLE_BATTLE_TEST("Gallant Guardian AI values known slicing moves")
{
    bool32 slicing;
    PARAMETRIZE { slicing = FALSE; }
    PARAMETRIZE { slicing = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); Moves(slicing ? MOVE_SLASH : MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_0, ABILITY_GALLANT_GUARDIAN, gAiLogicData), slicing ? BEST_EFFECT : NO_INCREASE); }
}

AI_SINGLE_BATTLE_TEST("Hyperenergetic AI recognizes Scrappy and sleep immunity")
{
    bool32 ghost;
    PARAMETRIZE { ghost = FALSE; }
    PARAMETRIZE { ghost = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(ghost ? SPECIES_DUSKULL : SPECIES_VIGOROTH) { Item(ghost ? ITEM_NONE : ITEM_APEX_METEORITE); Ability(ghost ? ABILITY_PRESSURE : ABILITY_HYPERENERGETIC); HP(3000); MaxHP(3000); }
        OPPONENT(ghost ? SPECIES_VIGOROTH : SPECIES_WOBBUFFET) { Item(ghost ? ITEM_APEX_METEORITE : ITEM_NONE); Moves(ghost ? MOVE_SCRATCH : MOVE_SPORE, ghost ? MOVE_CELEBRATE : MOVE_TACKLE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, ghost ? MOVE_SCRATCH : MOVE_TACKLE); if (!ghost) SCORE_LT(opponent, MOVE_SPORE, MOVE_TACKLE); } }
}

DOUBLE_BATTLE_TEST("Gallant Guardian aims spread slicing counters only at their attacker")
{
    bool32 ally;
    PARAMETRIZE { ally = FALSE; }
    PARAMETRIZE { ally = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GALLADE) { Item(ITEM_APEX_METEORITE); HP(3000); MaxHP(3000); Moves(MOVE_CELEBRATE, MOVE_RAZOR_LEAF); }
        PLAYER(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
    } WHEN { TURN {
        MOVE(playerLeft, MOVE_CELEBRATE);
        if (ally) MOVE(playerRight, MOVE_TACKLE, target: playerLeft);
        else MOVE(opponentRight, MOVE_TACKLE, target: playerLeft);
    } }
    SCENE {
        HP_BAR(playerLeft);
        ABILITY_POPUP(playerLeft, ABILITY_GALLANT_GUARDIAN);
        HP_BAR(ally ? playerRight : opponentRight);
        NONE_OF { HP_BAR(playerLeft); HP_BAR(playerRight); HP_BAR(opponentLeft); HP_BAR(opponentRight); }
    }
}
