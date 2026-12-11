#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_ai_switch.h"

SINGLE_BATTLE_TEST("Route two Hoenn Apex abilities require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item = ITEM_NONE;
    for (u32 useItem = 0; useItem < 2; useItem++) {
        PARAMETRIZE { species = SPECIES_LOTAD; ability = ABILITY_AQUA_ARTISTE; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LOMBRE; ability = ABILITY_AQUA_ARTISTE; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_LUDICOLO; ability = ABILITY_AQUA_ARTISTE; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SEEDOT; ability = ABILITY_CANOPYS_SHADOW; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_NUZLEAF; ability = ABILITY_CANOPYS_SHADOW; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHIFTRY; ability = ABILITY_CANOPYS_SHADOW; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_TAILLOW; ability = ABILITY_DIVE_BOMBER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SWELLOW; ability = ABILITY_DIVE_BOMBER; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WINGULL; ability = ABILITY_GULP_UP; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_PELIPPER; ability = ABILITY_GULP_UP; item = useItem ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN {
        PLAYER(species) { Item(item); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE);
    }
}

SINGLE_BATTLE_TEST("Aqua Artiste uses Rain Dance after its selected move without spending extra PP")
{
    GIVEN {
        PLAYER(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); MovesWithPP({MOVE_CELEBRATE, 5}, {MOVE_RAIN_DANCE, 7}); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_CELEBRATE); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player);
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
        EXPECT_EQ(player->pp[0], 4);
        EXPECT_EQ(player->pp[1], 7);
    }
}

SINGLE_BATTLE_TEST("Aqua Artiste gets Rain Dish healing without repeating Rain Dance while rain lasts")
{
    GIVEN {
        PLAYER(SPECIES_LOMBRE) { Item(ITEM_APEX_METEORITE); HP(400); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} TURN {} }
    SCENE {
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player);
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_SIMPLE_HEAL, player);
        HP_BAR(player, damage: -50);
        NOT ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
    }
    THEN {
        EXPECT_EQ(player->hp, 450);
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
        EXPECT_EQ(gBattleStruct->weatherDuration, 4);
    }
}

SINGLE_BATTLE_TEST("Aqua Artiste skips Rain Dance when an opponent has already set rain")
{
    GIVEN {
        PLAYER(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_RAIN_DANCE); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
    }
}

DOUBLE_BATTLE_TEST("Two Aqua Artiste holders only perform one end-of-turn Rain Dance")
{
    GIVEN {
        PLAYER(SPECIES_LOTAD) { Item(ITEM_APEX_METEORITE); Speed(100); }
        PLAYER(SPECIES_LOMBRE) { Item(ITEM_APEX_METEORITE); Speed(90); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(70); }
    } WHEN { TURN {} }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, playerLeft);
        NONE_OF {
            ABILITY_POPUP(playerLeft, ABILITY_AQUA_ARTISTE);
            ABILITY_POPUP(playerRight, ABILITY_AQUA_ARTISTE);
        }
    }
}

SINGLE_BATTLE_TEST("Aqua Artiste skips Rain Dance during entry-created regular or primal rain")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_DRIZZLE; }
    PARAMETRIZE { ability = ABILITY_PRIMORDIAL_SEA; }
    GIVEN {
        PLAYER(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_KYOGRE) { Ability(ability); }
    } WHEN { TURN {} }
    SCENE { NOT ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE); }
}

SINGLE_BATTLE_TEST("Aqua Artiste copies dances with Dancer and still takes its normal turn")
{
    GIVEN {
        PLAYER(SPECIES_LOTAD) { Item(ITEM_APEX_METEORITE); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(opponent, MOVE_QUIVER_DANCE); MOVE(player, MOVE_CELEBRATE); } }
    SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_QUIVER_DANCE, opponent);
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_QUIVER_DANCE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player);
    } THEN { EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1); }
}

SINGLE_BATTLE_TEST("Aqua Artiste's automatic Rain Dance does not start an unintended Dancer chain")
{
    GIVEN {
        PLAYER(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DANCER); }
    } WHEN { TURN {} }
    SCENE {
        ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player);
        NONE_OF { ABILITY_POPUP(opponent, ABILITY_DANCER); ABILITY_POPUP(player, ABILITY_AQUA_ARTISTE); }
    }
}

SINGLE_BATTLE_TEST("Aqua Artiste does not use Rain Dance after fainting")
{
    GIVEN {
        PLAYER(SPECIES_LOTAD) { Item(ITEM_APEX_METEORITE); HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); } }
    SCENE { NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player); }
    THEN { EXPECT(!(gBattleWeather & B_WEATHER_RAIN)); }
}

DOUBLE_BATTLE_TEST("Canopy's Shadow moves first within its bracket with a Grass ally, but respects higher priority")
{
    enum Species ally;
    enum Move opposingMove;
    PARAMETRIZE { ally = SPECIES_BULBASAUR; opposingMove = MOVE_TACKLE; }
    PARAMETRIZE { ally = SPECIES_NUZLEAF; opposingMove = MOVE_TACKLE; }
    PARAMETRIZE { ally = SPECIES_WOBBUFFET; opposingMove = MOVE_TACKLE; }
    PARAMETRIZE { ally = SPECIES_BULBASAUR; opposingMove = MOVE_QUICK_ATTACK; }
    GIVEN {
        PLAYER(SPECIES_SEEDOT) { Item(ITEM_APEX_METEORITE); Speed(1); HP(2000); MaxHP(2000); }
        PLAYER(ally) { Speed(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); }
    } WHEN { TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); MOVE(opponentLeft, opposingMove, target: playerLeft); } }
    SCENE {
        if (ally != SPECIES_WOBBUFFET && opposingMove == MOVE_TACKLE) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, playerLeft);
            ANIMATION(ANIM_TYPE_MOVE, opposingMove, opponentLeft);
        } else {
            ANIMATION(ANIM_TYPE_MOVE, opposingMove, opponentLeft);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, playerLeft);
        }
    }
}

DOUBLE_BATTLE_TEST("Canopy's Shadow doubles evasion with Grass allies, including Grass and Dark allies")
{
    enum Species ally;
    PARAMETRIZE { ally = SPECIES_BULBASAUR; }
    PARAMETRIZE { ally = SPECIES_NUZLEAF; }
    PARAMETRIZE { ally = SPECIES_UMBREON; }
    PASSES_RANDOMLY(ally == SPECIES_UMBREON ? 100 : 50, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); }
        PLAYER(ally);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_POUND, target: playerLeft); } }
    SCENE { HP_BAR(playerLeft); }
}

DOUBLE_BATTLE_TEST("Canopy's Shadow bypasses attack accuracy with a Dark ally")
{
    enum Species ally;
    PARAMETRIZE { ally = SPECIES_BULBASAUR; }
    PARAMETRIZE { ally = SPECIES_NUZLEAF; }
    PARAMETRIZE { ally = SPECIES_UMBREON; }
    if (ally == SPECIES_BULBASAUR)
        PASSES_RANDOMLY(50, 100, RNG_ACCURACY);
    GIVEN {
        PLAYER(SPECIES_NUZLEAF) { Item(ITEM_APEX_METEORITE); }
        PLAYER(ally);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerLeft, MOVE_ZAP_CANNON, target: opponentLeft, hit: FALSE); } }
    SCENE { HP_BAR(opponentLeft); }
}

DOUBLE_BATTLE_TEST("Canopy's Shadow ignores combined resistances with a Dark ally", s16 damage)
{
    enum Species ally;
    PARAMETRIZE { ally = SPECIES_WOBBUFFET; }
    PARAMETRIZE { ally = SPECIES_UMBREON; }
    GIVEN {
        PLAYER(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); }
        PLAYER(ally);
        OPPONENT(SPECIES_CHARIZARD) { HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerLeft, MOVE_ENERGY_BALL, target: opponentLeft); } }
    SCENE { HP_BAR(opponentLeft, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_MUL_EQ(results[0].damage, Q_4_12(4), results[1].damage); }
}

DOUBLE_BATTLE_TEST("Canopy's Shadow preserves type and ability immunities")
{
    enum Species target;
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { target = SPECIES_UMBREON; ability = ABILITY_SYNCHRONIZE; move = MOVE_PSYCHIC; }
    PARAMETRIZE { target = SPECIES_WOBBUFFET; ability = ABILITY_FLASH_FIRE; move = MOVE_EMBER; }
    GIVEN {
        PLAYER(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_UMBREON);
        OPPONENT(target) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerLeft, move, target: opponentLeft); } }
    SCENE { NOT HP_BAR(opponentLeft); }
}

SINGLE_BATTLE_TEST("Dive Bomber scales physical damage continuously without a modifier cap", s16 damage; u32 speed)
{
    enum Item item = ITEM_NONE;
    u32 speed = 100;
    for (u32 rate = 0; rate < 7; rate++) {
        static const u32 speeds[] = { 50, 100, 150, 199, 200, 250, 2000 };
        PARAMETRIZE { speed = speeds[rate]; item = ITEM_NONE; }
        PARAMETRIZE { speed = speeds[rate]; item = ITEM_APEX_METEORITE; }
    }
    GIVEN {
        PLAYER(SPECIES_SWELLOW) { Item(item); Speed(speed); Attack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_BATTLE_ARMOR); Speed(100); HP(20000); MaxHP(20000); Defense(100); }
    } WHEN { TURN { MOVE(player, MOVE_TACKLE); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    THEN { results[i].speed = speed; }
    FINALLY {
        for (u32 j = 0; j < 14; j += 2)
            EXPECT_EQ(results[j + 1].damage, results[j].damage * max(100, results[j].speed) / 100);
    }
}

SINGLE_BATTLE_TEST("Dive Bomber always crits physical attacks at twice the target's Speed")
{
    u32 speed = 100;
    enum Move move;
    PARAMETRIZE { speed = 199; move = MOVE_TACKLE; }
    PARAMETRIZE { speed = 200; move = MOVE_TACKLE; }
    PARAMETRIZE { speed = 300; move = MOVE_TACKLE; }
    PARAMETRIZE { speed = 300; move = MOVE_WATER_GUN; }
    GIVEN {
        PLAYER(SPECIES_TAILLOW) { Item(ITEM_APEX_METEORITE); Speed(speed); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(2000); MaxHP(2000); }
    } WHEN { TURN { MOVE(player, move); } }
    SCENE { if (speed >= 200 && move == MOVE_TACKLE) MESSAGE("A critical hit!"); else NOT MESSAGE("A critical hit!"); }
}

SINGLE_BATTLE_TEST("Dive Bomber does not boost special moves", s16 damage)
{
    enum Item item = ITEM_NONE;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_SWELLOW) { Item(item); Speed(300); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(player, MOVE_WATER_GUN); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[1].damage); }
}

SINGLE_BATTLE_TEST("Dive Bomber uses current Speed stages for damage and critical hits")
{
    GIVEN {
        PLAYER(SPECIES_SWELLOW) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN { TURN { MOVE(player, MOVE_AGILITY); } TURN { MOVE(player, MOVE_TACKLE); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_TACKLE, player); MESSAGE("A critical hit!"); }
}

DOUBLE_BATTLE_TEST("Gulp Up swallows its ally, boosts only defenses, then releases and heals if there are not two reserves")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_GULP_UP); MESSAGE("Pelipper gulped up its ally!"); HP_BAR(playerLeft, damage: -400); }
    THEN {
        EXPECT_EQ(playerLeft->hp, 500);
        EXPECT_EQ(playerLeft->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(playerLeft->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(playerLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerLeft->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE);
        EXPECT(!gBattleStruct->battlerState[B_BATTLER_2].commandingDondozo);
        EXPECT(!IsCommanderActive(B_BATTLER_0));
    }
}

DOUBLE_BATTLE_TEST("Gulp Up hides its ally from attacks until the end of the turn")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_TACKLE, target: playerRight); } }
    SCENE { NOT HP_BAR(playerRight); }
    THEN { EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE); }
}

DOUBLE_BATTLE_TEST("Gulp Up switches both battlers to two reserves while ignoring trapping")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_BULBASAUR);
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
    } WHEN { TURN { SKIP_TURN(playerRight); SEND_OUT(playerLeft, 2); SEND_OUT(playerRight, 3); } }
    THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_BULBASAUR);
        EXPECT_EQ(playerRight->species, SPECIES_CHARMANDER);
        EXPECT(!IsCommanderActive(B_BATTLER_0));
        EXPECT(!IsCommanderActive(B_BATTLER_2));
    }
}

DOUBLE_BATTLE_TEST("Gulp Up requires two healthy reserves and otherwise heals once")
{
    bool32 fainted;
    PARAMETRIZE { fainted = FALSE; }
    PARAMETRIZE { fainted = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        if (fainted) PLAYER(SPECIES_WOBBUFFET) { HP(0); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} TURN {} }
    THEN { EXPECT_EQ(playerLeft->hp, 500); EXPECT_EQ(playerLeft->species, SPECIES_WINGULL); }
}

DOUBLE_BATTLE_TEST("Gulp Up frees its ally if the holder faints before the end of the turn")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); HP(1); Speed(1); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); }
    } WHEN { TURN { MOVE(opponentLeft, MOVE_THUNDERBOLT, target: playerLeft); SEND_OUT(playerLeft, 2); } }
    THEN {
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 1);
        EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE);
        EXPECT(!gBattleStruct->battlerState[B_BATTLER_2].commandingDondozo);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up's fallback release is not prevented by Heal Block")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_HEAL_BLOCK, target: playerLeft); } }
    THEN { EXPECT_EQ(playerLeft->hp, 100); EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE); }
}

AI_DOUBLE_BATTLE_TEST("Canopy's Shadow AI knows it moves first with a Grass ally")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); Speed(1); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_BULBASAUR) { Speed(10); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_SCRATCH, MOVE_SCRATCH, CONSIDER_PRIORITY), AI_IS_FASTER); }
}

AI_SINGLE_BATTLE_TEST("Dive Bomber AI forecasts its Speed multiplier and guaranteed critical hit")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SWELLOW) { Item(ITEM_APEX_METEORITE); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_TACKLE };
        struct SimulatedDamage empowered = AI_CalcDamage(&calc, B_BATTLER_0, B_BATTLER_1);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_NONE;
        struct SimulatedDamage normal = AI_CalcDamage(&calc, B_BATTLER_0, B_BATTLER_1);
        gAiLogicData->abilities[B_BATTLER_0] = ABILITY_DIVE_BOMBER;
        EXPECT_GT(empowered.median, normal.median * 2);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up resets on switching out and can gulp again on a later entry")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_INNER_FOCUS); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_INNER_FOCUS); }
    } WHEN {
        TURN {}
        TURN { SWITCH(playerLeft, 2); }
        TURN { SWITCH(playerLeft, 0); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 800);
        EXPECT_EQ(playerLeft->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ((u32)playerRight->volatiles.semiInvulnerable, STATE_NONE);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up still grants its fallback heal if the swallowed ally faints to poison")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); HP(100); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(playerLeft->hp, 500);
        EXPECT_EQ(playerRight->hp, 0);
        EXPECT(!IsCommanderActive(B_BATTLER_0));
    }
}

static bool8 sGulpCandidatesSeen[PARTY_SIZE];
static struct SimulatedDamage sGulpIncoming[PARTY_SIZE];
static void ObserveGulpCandidate(struct SwitchAiContext *context)
{
    u32 slot = context->partyMonIndex;
    if (gBattlerPartyIndexes[context->battler] != 0 || slot < 2 || slot > 3 || context->opposingBattler != B_BATTLER_0)
        return;
    sGulpCandidatesSeen[slot] = TRUE;
    sGulpIncoming[slot] = gAiLogicData->simulatedDmg[B_BATTLER_0][context->battler][0];
}

AI_DOUBLE_BATTLE_TEST("Gulp Up switch AI forecasts its entry defenses without hiding the real ally")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_SMART_MON_CHOICES | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); HP(2000); MaxHP(2000); Moves(MOVE_TACKLE); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(20); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); Speed(2); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_PELIPPER) { Speed(2); Moves(MOVE_TACKLE); }
    } WHEN {
        memset(sGulpCandidatesSeen, 0, sizeof(sGulpCandidatesSeen));
        gDynamicAiMonChoiceFunc = ObserveGulpCandidate;
        TURN { MOVE(playerLeft, MOVE_TACKLE, target: opponentLeft); EXPECT_SEND_OUT(opponentLeft, 2); }
        TURN { SKIP_TURN(opponentRight); }
    } THEN {
        gDynamicAiMonChoiceFunc = NULL;
        EXPECT(sGulpCandidatesSeen[2]);
        EXPECT(sGulpCandidatesSeen[3]);
        EXPECT_MUL_EQ(sGulpIncoming[3].median, Q_4_12(0.5), sGulpIncoming[2].median);
        EXPECT_EQ((u32)opponentRight->volatiles.semiInvulnerable, STATE_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("Aqua Artiste AI favors an attack over spending its selected turn on Rain Dance")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); Moves(MOVE_RAIN_DANCE, MOVE_SURF); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_SURF); } }
}

DOUBLE_BATTLE_TEST("Gulp Up switches an opposing pair too")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_BULBASAUR);
        OPPONENT(SPECIES_CHARMANDER);
    } WHEN {
        TURN { SKIP_TURN(opponentRight); SEND_OUT(opponentLeft, 2); SEND_OUT(opponentRight, 3); }
    } THEN {
        EXPECT_EQ(opponentLeft->species, SPECIES_BULBASAUR);
        EXPECT_EQ(opponentRight->species, SPECIES_CHARMANDER);
    }
}

MULTI_BATTLE_TEST("Gulp Up needs one reserve for each owner when allies have separate parties")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_BULBASAUR);
        PARTNER(SPECIES_WOBBUFFET);
        PARTNER(SPECIES_CHARMANDER);
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); SEND_OUT(playerLeft, 1); SEND_OUT(playerRight, 1); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_BULBASAUR);
        EXPECT_EQ(playerRight->species, SPECIES_CHARMANDER);
    }
}

DOUBLE_BATTLE_TEST("Gulp Up arriving during an end-turn switch waits for the next turn instead of looping")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SKIP_TURN(playerRight); SEND_OUT(playerLeft, 2); SEND_OUT(playerRight, 3); }
        TURN { SKIP_TURN(playerRight); SEND_OUT(playerLeft, 0); SEND_OUT(playerRight, 1); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_WINGULL);
        EXPECT_EQ(playerRight->species, SPECIES_WOBBUFFET);
        EXPECT(gBattleStruct->battlerState[B_BATTLER_0].gulpUpPending);
    }
}

AI_SINGLE_BATTLE_TEST("Canopy's Shadow and Gulp Up AI do not value ally-only effects in singles")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_1, ABILITY_CANOPYS_SHADOW, gAiLogicData), NO_INCREASE);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_1, ABILITY_GULP_UP, gAiLogicData), NO_INCREASE);
    }
}

AI_DOUBLE_BATTLE_TEST("Canopy's Shadow AI values only compatible allies and recognizes stacked bonuses")
{
    enum Species ally;
    enum AIScore expected;
    PARAMETRIZE { ally = SPECIES_WOBBUFFET; expected = NO_INCREASE; }
    PARAMETRIZE { ally = SPECIES_BULBASAUR; expected = GOOD_EFFECT; }
    PARAMETRIZE { ally = SPECIES_UMBREON; expected = GOOD_EFFECT; }
    PARAMETRIZE { ally = SPECIES_NUZLEAF; expected = BEST_EFFECT; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SHIFTRY) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CELEBRATE); }
        OPPONENT(ally) { Moves(MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_1, ABILITY_CANOPYS_SHADOW, gAiLogicData), expected); }
}

DOUBLE_BATTLE_TEST("Gulp Up's swallowed ally cannot copy dances or use its automatic Rain Dance")
{
    GIVEN {
        PLAYER(SPECIES_PELIPPER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_LUDICOLO) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(opponentLeft, MOVE_QUIVER_DANCE); } }
    SCENE {
        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_QUIVER_DANCE, playerRight);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, playerRight);
        }
    } THEN {
        EXPECT_EQ(playerRight->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT(!(gBattleWeather & B_WEATHER_RAIN));
    }
}

DOUBLE_BATTLE_TEST("Gulp Up's deferred resolution respects the eight-bit turn counter wrapping")
{
    GIVEN {
        PLAYER(SPECIES_WINGULL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        u8 savedTurn = gBattleResults.battleTurnCounter;
        gBattleStruct->battlerState[B_BATTLER_0].gulpUpPending = TRUE;
        gBattleStruct->battlerState[B_BATTLER_0].gulpUpResolveTurn = 0;
        gBattleResults.battleTurnCounter = 255;
        TryGulpUpEndTurn(B_BATTLER_0);
        EXPECT(gBattleStruct->battlerState[B_BATTLER_0].gulpUpPending);
        gBattleResults.battleTurnCounter = 0;
        TryGulpUpEndTurn(B_BATTLER_0);
        EXPECT(!gBattleStruct->battlerState[B_BATTLER_0].gulpUpPending);
        gBattleResults.battleTurnCounter = savedTurn;
    }
}
