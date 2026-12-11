#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_main.h"

SINGLE_BATTLE_TEST("Hoenn legends Apex assignments require their Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_LUVDISC; ability = ABILITY_MATCHMAKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ALOMOMOLA; ability = ABILITY_MATCHMAKER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BAGON; ability = ABILITY_DREAMS_OF_FLIGHT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHELGON; ability = ABILITY_DREAMS_OF_FLIGHT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SALAMENCE; ability = ABILITY_SKY_SOVEREIGN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SALAMENCE_MEGA; ability = ABILITY_SKY_SOVEREIGN; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_REGIROCK; ability = ABILITY_ANCIENT_RUBBLE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_REGICE; ability = ABILITY_PERMAFROST; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_REGISTEEL; ability = ABILITY_RIGID_FRAME; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LATIOS; ability = ABILITY_JETSTREAM_RIDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LATIAS; ability = ABILITY_JETSTREAM_RIDER; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_KYOGRE; ability = ABILITY_TORRENTIAL_TIDE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GROUDON; ability = ABILITY_DESSICATION; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_RAYQUAZA; ability = ABILITY_SKY_ADJUDICATOR; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_JIRACHI; ability = ABILITY_WISH_GRANTED; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; ability = ABILITY_COSMIC_ENIGMA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_DEOXYS_COSMIC; ability = ABILITY_VOID_HORROR; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

DOUBLE_BATTLE_TEST("Matchmaker charms and drains only its opposite opponent")
{
    GIVEN {
        PLAYER(SPECIES_LUVDISC) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ((u32)opponentLeft->volatiles.infatuation, INFATUATED_WITH(B_BATTLER_0));
        EXPECT_EQ((u32)opponentRight->volatiles.infatuation, 0);
        for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) {
            EXPECT_EQ(playerLeft->statStages[stat], DEFAULT_STAT_STAGE + 1);
            EXPECT_EQ(opponentLeft->statStages[stat], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponentRight->statStages[stat], DEFAULT_STAT_STAGE);
        }
    }
}

SINGLE_BATTLE_TEST("Matchmaker gains only stats actually drained and respects Contrary and Clear Body")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_PRESSURE; }
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; }
    GIVEN { PLAYER(SPECIES_LUVDISC) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); } }
    WHEN { TURN {} }
    THEN {
        for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) {
            EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + (ability == ABILITY_PRESSURE));
            EXPECT_EQ(opponent->statStages[stat], DEFAULT_STAT_STAGE + (ability == ABILITY_CONTRARY) - (ability == ABILITY_PRESSURE));
        }
    }
}

SINGLE_BATTLE_TEST("Matchmaker remembers a successful Attack drain before Defiant reacts")
{
    GIVEN { PLAYER(SPECIES_LUVDISC) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DEFIANT); } }
    WHEN { TURN {} }
    THEN { for (u32 stat = STAT_ATK; stat <= STAT_SPDEF; stat++) EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + 1); EXPECT_GT(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Dreams of Flight shares Aerilate and halves Ground damage", s16 damage)
{
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { ability = ABILITY_AERILATE; move = MOVE_TACKLE; }
    PARAMETRIZE { ability = ABILITY_DREAMS_OF_FLIGHT; move = MOVE_TACKLE; }
    PARAMETRIZE { ability = ABILITY_AERILATE; move = MOVE_EARTH_POWER; }
    PARAMETRIZE { ability = ABILITY_DREAMS_OF_FLIGHT; move = MOVE_EARTH_POWER; }
    GIVEN { PLAYER(SPECIES_BAGON) { Ability(ability); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { if (move == MOVE_TACKLE) MOVE(player, move, criticalHit: FALSE); else MOVE(opponent, move, criticalHit: FALSE, secondaryEffect: FALSE); } }
    SCENE { if (move == MOVE_TACKLE) HP_BAR(opponent, captureDamage: &results[i].damage); else HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); EXPECT_EQ(results[2].damage / 2, results[3].damage); }
}

SINGLE_BATTLE_TEST("Sky Sovereign boosts damage against Flying targets by fifty percent", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_SALAMENCE) { Item(item); Ability(ABILITY_PRESSURE); } OPPONENT(SPECIES_PIDGEY) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN, criticalHit: FALSE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 3 / 2); }
}

SINGLE_BATTLE_TEST("Sky Sovereign adds two critical stages against grounded targets")
{
    GIVEN { PLAYER(SPECIES_SALAMENCE) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        struct DamageContext ctx = {.battlerAtk = B_BATTLER_0, .battlerDef = B_BATTLER_1, .move = MOVE_WATER_GUN};
        ctx.abilities[B_BATTLER_0] = ABILITY_SKY_SOVEREIGN;
        EXPECT_EQ(CalcCritChanceStage(&ctx), 2);
        ctx.abilities[B_BATTLER_1] = ABILITY_LEVITATE;
        EXPECT_EQ(CalcCritChanceStage(&ctx), 0);
    }
}

SINGLE_BATTLE_TEST("Sky Sovereign chooses KO boosts from the victim's Flying type")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_PIDGEY; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    GIVEN { PLAYER(SPECIES_SALAMENCE) { Item(ITEM_APEX_METEORITE); } OPPONENT(species) { HP(1); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); } }
    THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (species == SPECIES_PIDGEY));
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + (species != SPECIES_PIDGEY));
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + (species != SPECIES_PIDGEY));
    }
}

SINGLE_BATTLE_TEST("Ancient Rubble sets opposing Stealth Rock and stacks Spikes on repeat entries")
{
    GIVEN { PLAYER(SPECIES_REGIROCK) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN { SWITCH(player, 1); } TURN { SWITCH(player, 0); } }
    THEN { EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_STEALTH_ROCK)); EXPECT_EQ((u32)gSideTimers[B_SIDE_OPPONENT].spikesAmount, 2); EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_SPIKES)); }
}

DOUBLE_BATTLE_TEST("Permafrost sharply slows all non-Ice battlers including its ally")
{
    GIVEN { PLAYER(SPECIES_REGICE) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); OPPONENT(SPECIES_GLALIE); }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE); EXPECT_EQ(playerRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2); EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 2); EXPECT_EQ(opponentRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Rigid Frame blocks neutral and resisted attacks but leaves status and indirect damage intact")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_TACKLE; }
    GIVEN { PLAYER(SPECIES_REGISTEEL) { Item(ITEM_APEX_METEORITE); Status1(STATUS1_POISON); HP(800); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, move); } }
    SCENE { ABILITY_POPUP(player, ABILITY_RIGID_FRAME); HP_BAR(player, damage: 100); }
    THEN { EXPECT_EQ(player->hp, 700); }
}

SINGLE_BATTLE_TEST("Rigid Frame doubles damage from super-effective attacks", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_REGISTEEL) { Item(item); Ability(ABILITY_PRESSURE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, MOVE_FLAMETHROWER, criticalHit: FALSE, secondaryEffect: FALSE); } }
    SCENE { HP_BAR(player, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 2); }
}

SINGLE_BATTLE_TEST("Jetstream Rider starts two-turn Tailwind and extends an active one by five")
{
    GIVEN { PLAYER(SPECIES_LATIAS) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_TAILWIND); } }
    THEN { EXPECT(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_TAILWIND); EXPECT_EQ(gSideTimers[B_SIDE_PLAYER].tailwindTimer, 6); }
}

SINGLE_BATTLE_TEST("Torrential Tide and Dessication survive their holder switching and reject normal weather")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_KYOGRE; }
    PARAMETRIZE { species = SPECIES_GROUDON; }
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { SWITCH(player, 1); MOVE(opponent, species == SPECIES_KYOGRE ? MOVE_SUNNY_DAY : MOVE_RAIN_DANCE); } TURN {} }
    THEN { EXPECT(gBattleWeather & (species == SPECIES_KYOGRE ? B_WEATHER_RAIN_PRIMAL : B_WEATHER_SUN_PRIMAL)); EXPECT_EQ(gBattleStruct->weatherDuration, 0); EXPECT(gBattleStruct->persistentPrimalWeather); }
}

SINGLE_BATTLE_TEST("Torrential Tide and Dessication snuff out Fire and Water attacks")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_KYOGRE; }
    PARAMETRIZE { species = SPECIES_GROUDON; }
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(opponent, species == SPECIES_KYOGRE ? MOVE_EMBER : MOVE_WATER_GUN); } }
    SCENE { NOT HP_BAR(player); }
    THEN { EXPECT_EQ(player->hp, player->maxHP); }
}

DOUBLE_BATTLE_TEST("Sky Adjudicator clears existing primal weather and terrain and prevents new field conditions")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ELECTRIC_SURGE); }
        PLAYER(SPECIES_RAYQUAZA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_KYOGRE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { SWITCH(playerLeft, 2); MOVE(opponentRight, MOVE_SUNNY_DAY); } TURN { MOVE(opponentRight, MOVE_ELECTRIC_TERRAIN); } }
    THEN { EXPECT_EQ(gBattleWeather, B_WEATHER_NONE); EXPECT_EQ((u32)gFieldTimers.terrain, B_TERRAIN_NONE); EXPECT(!gBattleStruct->persistentPrimalWeather); }
}

SINGLE_BATTLE_TEST("Sky Adjudicator's prevention ends on switchout")
{
    GIVEN { PLAYER(SPECIES_RAYQUAZA) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { SWITCH(player, 1); MOVE(opponent, MOVE_RAIN_DANCE); } }
    THEN { EXPECT(gBattleWeather & B_WEATHER_RAIN); }
}

SINGLE_BATTLE_TEST("Sky Adjudicator's attacking priority targets weather and terrain abilities only")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_CHLOROPHYLL; }
    PARAMETRIZE { ability = ABILITY_ELECTRIC_SURGE; }
    PARAMETRIZE { ability = ABILITY_PRESSURE; }
    GIVEN { PLAYER(SPECIES_RAYQUAZA) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattleMovePriorityForTarget(B_BATTLER_0, ABILITY_SKY_ADJUDICATOR, MOVE_WATER_GUN, B_BATTLER_1), ability == ABILITY_PRESSURE ? 0 : 1); EXPECT_EQ(GetBattleMovePriorityForTarget(B_BATTLER_0, ABILITY_SKY_ADJUDICATOR, MOVE_GROWL, B_BATTLER_1), 0); }
}

SINGLE_BATTLE_TEST("Wish Granted raises wish and desire move priority")
{
    GIVEN { PLAYER(SPECIES_JIRACHI) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattleMovePriority(B_BATTLER_0, ABILITY_WISH_GRANTED, MOVE_WISH), 1); EXPECT_EQ(GetBattleMovePriority(B_BATTLER_0, ABILITY_WISH_GRANTED, MOVE_HEALING_WISH), 1); EXPECT_EQ(GetBattleMovePriority(B_BATTLER_0, ABILITY_WISH_GRANTED, MOVE_DOOM_DESIRE), 1); }
}

SINGLE_BATTLE_TEST("Wish Granted stores a seventy-five-percent Wish even after switching out")
{
    GIVEN { PLAYER(SPECIES_JIRACHI) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } PLAYER(SPECIES_WOBBUFFET) { HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN { MOVE(player, MOVE_WISH); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT_EQ(player->hp, 700); }
}

SINGLE_BATTLE_TEST("Wish Granted enhances Doom Desire after its caster switches out", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN { PLAYER(SPECIES_JIRACHI) { Item(item); Ability(ABILITY_PRESSURE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN { MOVE(player, MOVE_DOOM_DESIRE, criticalHit: FALSE); } TURN { SWITCH(player, 1); } TURN {} }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[1].damage, results[0].damage * 3 / 2); }
}

SINGLE_BATTLE_TEST("Cosmic Enigma changes to another form then becomes Cosmic on its third end of turn")
{
    u32 turns;
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 2; }
    PARAMETRIZE { turns = 3; }
    GIVEN { PLAYER(SPECIES_DEOXYS_NORMAL) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(400); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { for (u32 turn = 0; turn < turns; turn++) TURN {} }
    THEN {
        EXPECT_EQ(gBattleStruct->cosmicEnigmaTurns[B_BATTLER_0], turns);
        EXPECT_EQ(player->species == SPECIES_DEOXYS_COSMIC, turns == 3);
        if (turns == 1) EXPECT_NE(player->species, SPECIES_DEOXYS_NORMAL);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), turns == 3 ? ABILITY_VOID_HORROR : ABILITY_COSMIC_ENIGMA);
    }
}

SINGLE_BATTLE_TEST("Cosmic Enigma reverts to its original form and restarts its counter on switching out")
{
    GIVEN { PLAYER(SPECIES_DEOXYS_SPEED) { Item(ITEM_APEX_METEORITE); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN {} TURN {} TURN { SWITCH(player, 1); } TURN { SWITCH(player, 0); } }
    THEN {
        EXPECT_EQ(gBattleStruct->cosmicEnigmaTurns[B_BATTLER_0], 1);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DEOXYS_SPEED);
        EXPECT_NE(player->species, SPECIES_DEOXYS_SPEED);
        EXPECT_NE(player->species, SPECIES_DEOXYS_COSMIC);
    }
}

SINGLE_BATTLE_TEST("Cosmic Enigma reverts its original form when it faints")
{
    GIVEN { PLAYER(SPECIES_DEOXYS_ATTACK) { Item(ITEM_APEX_METEORITE); HP(1); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} TURN {} TURN {} TURN { MOVE(opponent, MOVE_DRAGON_RAGE); SEND_OUT(player, 1); } }
    THEN { EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DEOXYS_ATTACK); }
}

SINGLE_BATTLE_TEST("Cosmic Enigma reverts to its original form when battle ends")
{
    GIVEN { PLAYER(SPECIES_DEOXYS_DEFENSE) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET) { HP(1); } }
    WHEN { TURN {} TURN {} TURN {} TURN { MOVE(player, MOVE_DRAGON_RAGE); } }
    THEN { EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DEOXYS_DEFENSE); }
}

DOUBLE_BATTLE_TEST("Void Horror drains opposing Special Defense and heals per stage actually lowered")
{
    GIVEN { PLAYER(SPECIES_DEOXYS_COSMIC) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } PLAYER(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET); OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SIMPLE); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(opponentLeft->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - 1); EXPECT_EQ(opponentRight->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - 2); EXPECT_EQ(playerLeft->hp, 250); EXPECT_EQ(playerRight->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE); }
}

SINGLE_BATTLE_TEST("Void Horror cannot heal from blocked or reversed Special Defense drops")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; }
    GIVEN { PLAYER(SPECIES_DEOXYS_COSMIC) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(player->hp, 100); }
}

SINGLE_BATTLE_TEST("Void Horror heals from a successful drop even if White Herb restores it")
{
    GIVEN { PLAYER(SPECIES_DEOXYS_COSMIC) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); } OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_WHITE_HERB); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(player->hp, 150); EXPECT_EQ(opponent->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE); }
}

TEST("Deoxys Cosmic has base 50 HP five base 150 stats and normal Deoxys graphics")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseHP, 50);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseAttack, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseDefense, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseSpAttack, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseSpDefense, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].baseSpeed, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].frontPic, gSpeciesInfo[SPECIES_DEOXYS_NORMAL].frontPic);
    EXPECT_EQ(gSpeciesInfo[SPECIES_DEOXYS_COSMIC].palette, gSpeciesInfo[SPECIES_DEOXYS_NORMAL].palette);
    EXPECT_EQ(GetBaseSpecies(SPECIES_DEOXYS_COSMIC), SPECIES_DEOXYS_NORMAL);
}

AI_SINGLE_BATTLE_TEST("Rigid Frame AI chooses a super-effective attack over a neutral attack")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_REGISTEEL) { Item(ITEM_APEX_METEORITE); HP(4000); MaxHP(4000); } OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_WATER_GUN, MOVE_EMBER); } }
    WHEN { TURN { EXPECT_MOVE(opponent, MOVE_EMBER); } }
}

AI_SINGLE_BATTLE_TEST("Jetstream Rider AI can choose Tailwind to extend its entry Tailwind")
{
    GIVEN { AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT); PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } OPPONENT(SPECIES_LATIOS) { Item(ITEM_APEX_METEORITE); Moves(MOVE_TAILWIND, MOVE_CELEBRATE); } }
    WHEN { TURN { EXPECT_MOVE(opponent, MOVE_TAILWIND); } }
}
