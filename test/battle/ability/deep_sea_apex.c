#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_util.h"
#include "battle_ai_main.h"

SINGLE_BATTLE_TEST("Deep sea Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_CLAMPERL; ability = ABILITY_PEARL_TRAP; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_HUNTAIL; ability = ABILITY_ABYSSAL_JAWS; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GOREBYSS; ability = ABILITY_BEAUTY_BELOW; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_RELICANTH; ability = ABILITY_TRUE_ANCIENT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

DOUBLE_BATTLE_TEST("Pearl Trap redirects single-target attacks and retaliates on contact")
{
    GIVEN {
        PLAYER(SPECIES_CLAMPERL) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_TACKLE, target: playerRight); } }
    SCENE { HP_BAR(playerLeft); ABILITY_POPUP(playerLeft, ABILITY_PEARL_TRAP); HP_BAR(opponentLeft, damage: 200); }
    THEN { EXPECT_EQ(opponentLeft->hp, 600); EXPECT_EQ(playerRight->hp, playerRight->maxHP); }
}

SINGLE_BATTLE_TEST("Pearl Trap retaliates once per contact hit including fatal hits")
{
    bool32 fatal;
    PARAMETRIZE { fatal = FALSE; }
    PARAMETRIZE { fatal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CLAMPERL) { Item(ITEM_APEX_METEORITE); HP(fatal ? 1 : 1000); MaxHP(1000); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN { MOVE(opponent, MOVE_DOUBLE_KICK); if (fatal) SEND_OUT(player, 1); } }
    THEN { EXPECT_EQ(opponent->hp, fatal ? 600 : 400); }
}

SINGLE_BATTLE_TEST("Pearl Trap respects contact protection indirect immunity and non-contact moves")
{
    enum Move move;
    enum Item item;
    enum Ability ability;
    PARAMETRIZE { move = MOVE_TACKLE; item = ITEM_PROTECTIVE_PADS; ability = ABILITY_PRESSURE; }
    PARAMETRIZE { move = MOVE_TACKLE; item = ITEM_NONE; ability = ABILITY_MAGIC_GUARD; }
    PARAMETRIZE { move = MOVE_TACKLE; item = ITEM_NONE; ability = ABILITY_LONG_REACH; }
    PARAMETRIZE { move = MOVE_WATER_GUN; item = ITEM_NONE; ability = ABILITY_PRESSURE; }
    GIVEN { PLAYER(SPECIES_CLAMPERL) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(1000); } OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Item(item); Ability(ability); } }
    WHEN { TURN { MOVE(opponent, move); } }
    THEN { EXPECT_EQ(opponent->hp, 800); }
}

SINGLE_BATTLE_TEST("Abyssal Jaws dives before attacking then deals one and a half times Strong Jaw damage", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_HUNTAIL) { Ability(ABILITY_STRONG_JAW); Item(item); Speed(100); MovesWithPP({MOVE_BITE, 10}); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_BITE, criticalHit: FALSE, secondaryEffect: FALSE); if (item != ITEM_NONE) MOVE(opponent, MOVE_TACKLE); }
        if (item != ITEM_NONE) TURN { SKIP_TURN(player); }
    } SCENE {
        if (item != ITEM_NONE) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_DIVE, player);
            MESSAGE("Huntail hid underwater!");
            MESSAGE("Huntail avoided the attack!");
        }
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->pp[0], 9);
        EXPECT_EQ((u32)player->volatiles.semiInvulnerable, STATE_NONE);
    } FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 3 / 2); }
}

SINGLE_BATTLE_TEST("Abyssal Jaws bypasses protection only with its released biting move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_BITE; }
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    GIVEN { PLAYER(SPECIES_HUNTAIL) { Item(ITEM_APEX_METEORITE); Moves(move); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, move, secondaryEffect: FALSE); } TURN { SKIP_TURN(player); MOVE(opponent, MOVE_PROTECT); } }
    THEN { EXPECT_EQ(opponent->hp == opponent->maxHP, move != MOVE_BITE); }
}

SINGLE_BATTLE_TEST("Abyssal Jaws leaves status spread and native charging moves alone")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_GROWL; }
    PARAMETRIZE { move = MOVE_SURF; }
    PARAMETRIZE { move = MOVE_SOLARBEAM; }
    GIVEN { PLAYER(SPECIES_HUNTAIL) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, move); } }
    THEN { EXPECT_EQ(gBattleStruct->abyssalJawsMoves[B_BATTLER_0], MOVE_NONE); EXPECT_EQ((u32)player->volatiles.semiInvulnerable, STATE_NONE); }
}

SINGLE_BATTLE_TEST("Beauty Below infatuates with damaging and targeted status moves and sharply raises two distinct stats")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_GROWL; }
    PARAMETRIZE { move = MOVE_ATTRACT; }
    GIVEN { PLAYER(SPECIES_GOREBYSS) { Item(ITEM_APEX_METEORITE); Gender(MON_FEMALE); } OPPONENT(SPECIES_WOBBUFFET) { Gender(MON_FEMALE); } }
    WHEN { TURN { MOVE(player, move); } }
    THEN {
        EXPECT_EQ((u32)opponent->volatiles.infatuation, INFATUATED_WITH(B_BATTLER_0));
        u32 boosted = 0;
        for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) {
            if (player->statStages[stat] == DEFAULT_STAT_STAGE + 2) boosted++;
            else EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE);
        }
        EXPECT_EQ(boosted, 2);
    }
}

SINGLE_BATTLE_TEST("Beauty Below does not boost again for an already-infatuated opponent")
{
    GIVEN { PLAYER(SPECIES_GOREBYSS) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN); } TURN { MOVE(player, MOVE_WATER_GUN); } }
    THEN { u32 stages = 0; for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) stages += player->statStages[stat] - DEFAULT_STAT_STAGE; EXPECT_EQ(stages, 4); }
}

SINGLE_BATTLE_TEST("Beauty Below respects Oblivious Aroma Veil misses and Substitute")
{
    enum Ability ability;
    bool32 substitute, hit;
    PARAMETRIZE { ability = ABILITY_OBLIVIOUS; substitute = FALSE; hit = TRUE; }
    PARAMETRIZE { ability = ABILITY_AROMA_VEIL; substitute = FALSE; hit = TRUE; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; substitute = FALSE; hit = FALSE; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; substitute = TRUE; hit = TRUE; }
    GIVEN { PLAYER(SPECIES_GOREBYSS) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); HP(4000); MaxHP(4000); } }
    WHEN { TURN { if (substitute) MOVE(opponent, MOVE_SUBSTITUTE); } TURN { MOVE(player, hit ? MOVE_WATER_GUN : MOVE_HYDRO_PUMP, hit: hit); } }
    THEN { EXPECT_EQ((u32)opponent->volatiles.infatuation, 0); for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Beauty Below's infatuation immobilizes at fifty percent")
{
    PASSES_RANDOMLY(1, 2, RNG_INFATUATION);
    GIVEN { PLAYER(SPECIES_GOREBYSS) { Item(ITEM_APEX_METEORITE); Speed(100); } OPPONENT(SPECIES_WOBBUFFET) { Speed(1); } }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN); MOVE(opponent, MOVE_CELEBRATE); } }
    SCENE { MESSAGE("The opposing Wobbuffet is immobilized by love!"); }
}

DOUBLE_BATTLE_TEST("Beauty Below receives no boosts for infatuation caused by an ally")
{
    GIVEN {
        PLAYER(SPECIES_GOREBYSS) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerRight, MOVE_ATTRACT, target: opponentLeft); } }
    THEN { for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(playerLeft->statStages[stat], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("True Ancient uses type-based damage categories in either direction", s16 damage)
{
    enum Move move;
    enum Item item;
    bool32 attacking;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { move = MOVE_WATERFALL; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; attacking = TRUE; }
        PARAMETRIZE { move = MOVE_POWER_GEM; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; attacking = TRUE; }
        PARAMETRIZE { move = MOVE_WATERFALL; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; attacking = FALSE; }
        PARAMETRIZE { move = MOVE_POWER_GEM; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; attacking = FALSE; }
    }
    GIVEN {
        PLAYER(SPECIES_RELICANTH) { Item(item); Ability(ABILITY_PRESSURE); Attack(200); SpAttack(50); Defense(100); SpDefense(100); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(200); SpAttack(50); Defense(100); SpDefense(100); HP(4000); MaxHP(4000); }
    } WHEN { TURN { if (attacking) MOVE(player, move, criticalHit: FALSE, secondaryEffect: FALSE); else MOVE(opponent, move, criticalHit: FALSE, secondaryEffect: FALSE); } }
    SCENE { if (attacking) HP_BAR(opponent, captureDamage: &results[i].damage); else HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_LT(results[4].damage, results[0].damage); EXPECT_GT(results[5].damage, results[1].damage); EXPECT_LT(results[6].damage, results[2].damage); EXPECT_GT(results[7].damage, results[3].damage); }
}

SINGLE_BATTLE_TEST("True Ancient is immune to Fairy moves even through Mold Breaker")
{
    GIVEN { PLAYER(SPECIES_RELICANTH) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); } }
    WHEN { TURN { MOVE(opponent, MOVE_MOONBLAST); } }
    SCENE { ABILITY_POPUP(player, ABILITY_TRUE_ANCIENT); NOT HP_BAR(player); }
    THEN { EXPECT_EQ(player->hp, player->maxHP); }
}

DOUBLE_BATTLE_TEST("True Ancient changes only its own recipient of a spread move", s16 ancient; s16 ordinary)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_RELICANTH) { Item(item); Ability(ABILITY_PRESSURE); Defense(50); SpDefense(200); HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_WOBBUFFET) { Defense(50); SpDefense(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(100); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_HYPER_VOICE, criticalHit: FALSE); } }
    SCENE { HP_BAR(playerLeft, captureDamage: &results[i].ancient); HP_BAR(playerRight, captureDamage: &results[i].ordinary); }
    FINALLY { EXPECT_GT(results[1].ancient, results[0].ancient); EXPECT_EQ(results[0].ordinary, results[1].ordinary); }
}

AI_SINGLE_BATTLE_TEST("True Ancient AI respects Fairy immunity")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_RELICANTH) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_MOONBLAST, MOVE_WATER_GUN); } }
    WHEN { TURN { EXPECT_MOVE(opponent, MOVE_WATER_GUN); } }
}

SINGLE_BATTLE_TEST("True Ancient also applies to delayed attacks including a caster that switched out", s16 damage)
{
    enum Item item;
    bool32 casting;
    PARAMETRIZE { item = ITEM_NONE; casting = FALSE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; casting = FALSE; }
    PARAMETRIZE { item = ITEM_NONE; casting = TRUE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; casting = TRUE; }
    GIVEN {
        PLAYER(SPECIES_RELICANTH) { Item(item); Ability(ABILITY_PRESSURE); Attack(200); SpAttack(50); Defense(100); SpDefense(100); HP(4000); MaxHP(4000); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Attack(200); SpAttack(50); Defense(100); SpDefense(100); HP(4000); MaxHP(4000); }
    } WHEN {
        TURN { if (casting) MOVE(player, MOVE_DOOM_DESIRE, criticalHit: FALSE); else MOVE(opponent, MOVE_DOOM_DESIRE, criticalHit: FALSE); }
        TURN { if (casting) SWITCH(player, 1); }
        TURN {}
    } SCENE { if (casting) HP_BAR(opponent, captureDamage: &results[i].damage); else HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_GT(results[1].damage, results[0].damage); EXPECT_GT(results[3].damage, results[2].damage); }
}

SINGLE_BATTLE_TEST("Abyssal Jaws cancels its underwater state and queued attack when flinched")
{
    GIVEN {
        PLAYER(SPECIES_HUNTAIL) { Item(ITEM_APEX_METEORITE); Speed(100); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_NO_GUARD); Item(ITEM_RAZOR_FANG); Speed(200); }
    } WHEN { TURN { MOVE(player, MOVE_BITE); } TURN { SKIP_TURN(player); MOVE(opponent, MOVE_FLING); } }
    SCENE { MESSAGE("Huntail hid underwater!"); MESSAGE("Huntail flinched and couldn't move!"); }
    THEN { EXPECT_EQ(gBattleStruct->abyssalJawsMoves[B_BATTLER_0], MOVE_NONE); EXPECT_EQ((u32)player->volatiles.semiInvulnerable, STATE_NONE); EXPECT_EQ((u32)player->volatiles.multipleTurns, FALSE); }
}

SINGLE_BATTLE_TEST("Abyssal Jaws keeps Dive's Surf vulnerability", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_HUNTAIL) { Item(item); Ability(ABILITY_PRESSURE); Speed(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(player, item == ITEM_NONE ? MOVE_CELEBRATE : MOVE_BITE); MOVE(opponent, MOVE_SURF, criticalHit: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 2); }
}

DOUBLE_BATTLE_TEST("Instruct cannot release an Abyssal Jaws attack during its dive turn")
{
    GIVEN {
        PLAYER(SPECIES_HUNTAIL) { Item(ITEM_APEX_METEORITE); Moves(MOVE_BITE); Speed(300); }
        PLAYER(SPECIES_ORANGURU) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_BITE, target: opponentLeft); MOVE(playerRight, MOVE_INSTRUCT, target: playerLeft); } }
    THEN {
        EXPECT_EQ(gBattleStruct->abyssalJawsMoves[B_BATTLER_0], MOVE_BITE);
        EXPECT_EQ((u32)playerLeft->volatiles.semiInvulnerable, STATE_UNDERWATER);
        EXPECT_EQ(opponentLeft->hp, opponentLeft->maxHP);
    }
}

AI_SINGLE_BATTLE_TEST("True Ancient AI chooses and predicts the type-based attacking stat", s16 damage)
{
    PARAMETRIZE {}
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_RELICANTH) { Item(ITEM_APEX_METEORITE); Defense(100); SpDefense(100); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(200); SpAttack(50); Moves(MOVE_SHADOW_BALL, MOVE_WATERFALL); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_SHADOW_BALL, criticalHit: FALSE, secondaryEffect: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[0].damage); }
    THEN {
        struct SimulatedDamage expected = gAiLogicData->simulatedDmg[B_BATTLER_1][B_BATTLER_0][0];
        EXPECT_GE(results[0].damage, expected.minimum); EXPECT_LE(results[0].damage, expected.maximum);
    }
}

AI_SINGLE_BATTLE_TEST("Abyssal Jaws AI forecasts Strong Jaw and its released damage bonus", s16 damage)
{
    PARAMETRIZE {}
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_HUNTAIL) { Item(ITEM_APEX_METEORITE); Moves(MOVE_BITE); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_BITE); } TURN { SKIP_TURN(opponent); } }
    SCENE { HP_BAR(player, captureDamage: &results[0].damage); }
    THEN {
        struct SimulatedDamage expected = gAiLogicData->simulatedDmg[B_BATTLER_1][B_BATTLER_0][0];
        EXPECT_GE(results[0].damage, expected.minimum); EXPECT_LE(results[0].damage, expected.maximum);
    }
}
