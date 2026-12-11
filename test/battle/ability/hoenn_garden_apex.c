#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"

static s32 CoreStages(const struct BattlePokemon *mon)
{
    s32 total = 0;
    for (enum Stat stat = STAT_ATK; stat <= STAT_SPDEF; stat++)
        total += mon->statStages[stat] - DEFAULT_STAT_STAGE;
    return total;
}

SINGLE_BATTLE_TEST("Garden Apex assignments require the Meteorite")
{
    enum Species species;
    enum Ability ability;
    enum Item item;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { species = SPECIES_VOLBEAT; ability = ABILITY_SHINING_SIGNAL; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ILLUMISE; ability = ABILITY_STIM_SCENT; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_BUDEW; ability = ABILITY_THORNS_EMBRACE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ROSELIA; ability = ABILITY_THORNS_EMBRACE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_ROSERADE; ability = ABILITY_THORNS_EMBRACE; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_GULPIN; ability = ABILITY_TOXIC_GLUTTON; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SWALOT; ability = ABILITY_TOXIC_GLUTTON; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CARVANHA; ability = ABILITY_RAPID_N_RASH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHARPEDO; ability = ABILITY_RAPID_N_RASH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_SHARPEDO_MEGA; ability = ABILITY_RAPID_N_RASH; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WAILMER; ability = ABILITY_LORD_OF_THE_SEA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_WAILORD; ability = ABILITY_LORD_OF_THE_SEA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_NUMEL; ability = ABILITY_BLAZING_CALDERA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CAMERUPT; ability = ABILITY_BLAZING_CALDERA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
        PARAMETRIZE { species = SPECIES_CAMERUPT_MEGA; ability = ABILITY_BLAZING_CALDERA; item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; }
    }
    GIVEN { PLAYER(species) { Ability(ABILITY_PRESSURE); Item(item); } OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); } }
    WHEN { TURN {} }
    THEN { EXPECT_EQ(GetBattlerAbility(B_BATTLER_0) == ability, item == ITEM_APEX_METEORITE); }
}

SINGLE_BATTLE_TEST("Signals raise their fixed stat and exactly one other core stat in singles")
{
    enum Species species;
    enum Stat fixed;
    PARAMETRIZE { species = SPECIES_VOLBEAT; fixed = STAT_SPATK; }
    PARAMETRIZE { species = SPECIES_ILLUMISE; fixed = STAT_SPEED; }
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        EXPECT_EQ(player->statStages[fixed], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(CoreStages(player), 2);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
    }
}

DOUBLE_BATTLE_TEST("Signals boost each ally independently and double their stages with the matching partner")
{
    enum Species source, ally;
    enum Stat fixed;
    u32 stages;
    PARAMETRIZE { source = SPECIES_VOLBEAT; ally = SPECIES_WOBBUFFET; fixed = STAT_SPATK; stages = 1; }
    PARAMETRIZE { source = SPECIES_VOLBEAT; ally = SPECIES_ILLUMISE; fixed = STAT_SPATK; stages = 2; }
    PARAMETRIZE { source = SPECIES_ILLUMISE; ally = SPECIES_WOBBUFFET; fixed = STAT_SPEED; stages = 1; }
    PARAMETRIZE { source = SPECIES_ILLUMISE; ally = SPECIES_VOLBEAT; fixed = STAT_SPEED; stages = 2; }
    GIVEN {
        PLAYER(source) { Item(ITEM_APEX_METEORITE); }
        PLAYER(ally) { Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(playerLeft->statStages[fixed], DEFAULT_STAT_STAGE + stages);
        EXPECT_EQ(playerRight->statStages[fixed], DEFAULT_STAT_STAGE + stages);
        EXPECT_EQ(CoreStages(playerLeft), stages * 2);
        EXPECT_EQ(CoreStages(playerRight), stages * 2);
        EXPECT_EQ(CoreStages(opponentLeft), 0);
        EXPECT_EQ(CoreStages(opponentRight), 0);
    }
}

DOUBLE_BATTLE_TEST("Shining Signal and Stim Scent both activate when paired with Meteorites")
{
    GIVEN {
        PLAYER(SPECIES_VOLBEAT) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_ILLUMISE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_SHINING_SIGNAL); ABILITY_POPUP(playerRight, ABILITY_STIM_SCENT); }
    THEN {
        EXPECT_EQ(CoreStages(playerLeft), 8);
        EXPECT_EQ(CoreStages(playerRight), 8);
        EXPECT_GE(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2);
        EXPECT_GE(playerLeft->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_GE(playerRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2);
        EXPECT_GE(playerRight->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 2);
    }
}

SINGLE_BATTLE_TEST("Signals choose randomly among the four other core stats")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_VOLBEAT; }
    PARAMETRIZE { species = SPECIES_ILLUMISE; }
    PASSES_RANDOMLY(1, 4, RNG_SIGNAL_BOOST);
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    SCENE {
        if (species == SPECIES_VOLBEAT) MESSAGE("Volbeat's Attack rose!");
        else MESSAGE("Illumise's Attack rose!");
    }
}

DOUBLE_BATTLE_TEST("Signals do not double their stages for a fainted matching partner")
{
    GIVEN {
        PLAYER(SPECIES_VOLBEAT) { Item(ITEM_APEX_METEORITE); Speed(100); }
        PLAYER(SPECIES_ILLUMISE) { HP(1); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(20); }
    } WHEN { TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); } }
    THEN { EXPECT_EQ(CoreStages(playerLeft), 2); EXPECT_EQ(CoreStages(playerRight), 0); }
}

DOUBLE_BATTLE_TEST("Signal boosts respect Contrary on an ally")
{
    GIVEN {
        PLAYER(SPECIES_VOLBEAT) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_CONTRARY); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN {} }
    THEN { EXPECT_EQ(CoreStages(playerLeft), 2); EXPECT_EQ(CoreStages(playerRight), -2); }
}

DOUBLE_BATTLE_TEST("Thorn's Embrace infatuates both opponents regardless of gender")
{
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); Gender(MON_MALE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_NIDOKING);
        OPPONENT(SPECIES_STARMIE);
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_THORNS_EMBRACE); }
    THEN {
        EXPECT_EQ((u32)opponentLeft->volatiles.infatuation, INFATUATED_WITH(B_BATTLER_0));
        EXPECT_EQ((u32)opponentRight->volatiles.infatuation, INFATUATED_WITH(B_BATTLER_0));
        EXPECT_EQ((u32)playerRight->volatiles.infatuation, 0);
    }
}

DOUBLE_BATTLE_TEST("Thorn's Embrace respects Oblivious and team Aroma Veil")
{
    bool32 aroma;
    PARAMETRIZE { aroma = FALSE; }
    PARAMETRIZE { aroma = TRUE; }
    GIVEN {
        PLAYER(SPECIES_BUDEW) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(aroma ? ABILITY_PRESSURE : ABILITY_OBLIVIOUS); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(aroma ? ABILITY_AROMA_VEIL : ABILITY_OBLIVIOUS); }
    } WHEN { TURN {} }
    THEN { EXPECT(!opponentLeft->volatiles.infatuation); EXPECT(!opponentRight->volatiles.infatuation); }
}

SINGLE_BATTLE_TEST("Thorn's Embrace supports Mental Herb and Destiny Knot on entry")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_MENTAL_HERB; }
    PARAMETRIZE { item = ITEM_DESTINY_KNOT; }
    GIVEN {
        PLAYER(SPECIES_ROSERADE) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(item); }
    } WHEN { TURN {} }
    THEN {
        EXPECT_EQ(!!opponent->volatiles.infatuation, item == ITEM_DESTINY_KNOT);
        EXPECT_EQ(!!player->volatiles.infatuation, item == ITEM_DESTINY_KNOT);
        if (item == ITEM_MENTAL_HERB) EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Thorn's Embrace Grass attacks trap and badly poison independently of immunities")
{
    enum Species target;
    bool32 trapped, poisoned;
    PARAMETRIZE { target = SPECIES_WOBBUFFET; trapped = TRUE; poisoned = TRUE; }
    PARAMETRIZE { target = SPECIES_BELDUM; trapped = TRUE; poisoned = FALSE; }
    PARAMETRIZE { target = SPECIES_DUSKULL; trapped = FALSE; poisoned = TRUE; }
    GIVEN {
        WITH_CONFIG(B_GHOSTS_ESCAPE, GEN_9);
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(target) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_VINE_WHIP); } }
    THEN {
        EXPECT_EQ(!!opponent->volatiles.escapePrevention, trapped);
        EXPECT_EQ(!!(opponent->status1 & STATUS1_TOXIC_POISON), poisoned);
    }
}

SINGLE_BATTLE_TEST("Thorn's Embrace also applies to successful Grass status moves")
{
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_LEECH_SEED, hit: TRUE); } }
    THEN { EXPECT(opponent->volatiles.leechSeed); EXPECT(opponent->volatiles.escapePrevention); EXPECT(opponent->status1 & STATUS1_TOXIC_POISON); }
}

SINGLE_BATTLE_TEST("Thorn's Embrace does not trap or poison through Protect, Substitute, or a miss")
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); Speed(200); }
    } WHEN {
        TURN { if (mode == 1) MOVE(opponent, MOVE_SUBSTITUTE, WITH_RNG(RNG_INFATUATION, FALSE)); }
        TURN { MOVE(player, MOVE_RAZOR_LEAF, hit: mode != 2); if (mode == 0) MOVE(opponent, MOVE_PROTECT, WITH_RNG(RNG_INFATUATION, FALSE)); }
    } THEN { EXPECT(!opponent->volatiles.escapePrevention); EXPECT(!(opponent->status1 & STATUS1_PSN_ANY)); }
}

DOUBLE_BATTLE_TEST("Thorn's Embrace does not apply its Grass effects to an ally")
{
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(playerLeft, MOVE_VINE_WHIP, target: playerRight); } }
    THEN { EXPECT(!playerRight->volatiles.escapePrevention); EXPECT(!(playerRight->status1 & STATUS1_PSN_ANY)); }
}

SINGLE_BATTLE_TEST("Thorn's Embrace trapping and infatuation end when the holder leaves")
{
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, MOVE_VINE_WHIP); } TURN { SWITCH(player, 1); } }
    THEN { EXPECT(!opponent->volatiles.escapePrevention); EXPECT(!opponent->volatiles.infatuation); EXPECT(opponent->status1 & STATUS1_TOXIC_POISON); }
}

SINGLE_BATTLE_TEST("Toxic Glutton gives Stockpile plus-one priority")
{
    GIVEN {
        PLAYER(SPECIES_GULPIN) { Item(ITEM_APEX_METEORITE); Speed(1); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
    } WHEN { TURN { MOVE(player, MOVE_STOCKPILE); MOVE(opponent, MOVE_SCRATCH); } }
    SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_STOCKPILE, player); ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent); }
}

SINGLE_BATTLE_TEST("Toxic Glutton's Spit Up is Poison, badly poisons, and retains Stockpile's stages")
{
    enum Species target;
    PARAMETRIZE { target = SPECIES_CLEFAIRY; }
    PARAMETRIZE { target = SPECIES_DUSKULL; }
    PARAMETRIZE { target = SPECIES_BELDUM; }
    GIVEN {
        PLAYER(SPECIES_SWALOT) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(target) { HP(4000); MaxHP(4000); Ability(ABILITY_BATTLE_ARMOR); }
    } WHEN { TURN { MOVE(player, MOVE_STOCKPILE); } TURN { MOVE(player, MOVE_SPIT_UP); } }
    SCENE {
        if (target == SPECIES_CLEFAIRY) EFFECTIVENESS_SE(opponent, SE_SUPER_EFFECTIVE);
        if (target != SPECIES_BELDUM) { HP_BAR(opponent); STATUS_ICON(opponent, badPoison: TRUE); }
        else NOT HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ((u32)player->volatiles.stockpileCounter, 0);
        EXPECT_EQ((u32)player->volatiles.stockpileDef, 0);
        EXPECT_EQ((u32)player->volatiles.stockpileSpDef, 0);
        EXPECT_EQ(!!(opponent->status1 & STATUS1_TOXIC_POISON), target != SPECIES_BELDUM);
    }
}

SINGLE_BATTLE_TEST("Toxic Glutton can Stockpile again and Swallow only removes the new boosts")
{
    GIVEN {
        PLAYER(SPECIES_GULPIN) { Item(ITEM_APEX_METEORITE); HP(1000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(8000); MaxHP(8000); }
    } WHEN {
        TURN { MOVE(player, MOVE_STOCKPILE); }
        TURN { MOVE(player, MOVE_SPIT_UP); }
        TURN { MOVE(player, MOVE_STOCKPILE); }
        TURN { MOVE(player, MOVE_SWALLOW); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ((u32)player->volatiles.stockpileCounter, 0);
        EXPECT_EQ(player->hp, 1500);
    }
}

SINGLE_BATTLE_TEST("Toxic Glutton cannot use Spit Up without Stockpile")
{
    GIVEN {
        WITH_CONFIG(B_SPIT_UP_SELECTABLE, GEN_9);
        PLAYER(SPECIES_GULPIN) { Item(ITEM_APEX_METEORITE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN { TURN { MOVE(player, MOVE_SPIT_UP); } }
    SCENE { NONE_OF { ANIMATION(ANIM_TYPE_MOVE, MOVE_SPIT_UP, player); HP_BAR(opponent); } }
}

SINGLE_BATTLE_TEST("Rapid n' Rash retains Reckless's power boost", s16 damage)
{
    enum Item item;
    enum Move move;
    for (u32 apex = 0; apex < 2; apex++) {
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_DOUBLE_EDGE; }
        PARAMETRIZE { item = apex ? ITEM_APEX_METEORITE : ITEM_NONE; move = MOVE_HIGH_JUMP_KICK; }
    }
    GIVEN {
        PLAYER(SPECIES_CARVANHA) { Item(item); Ability(ABILITY_RECKLESS); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(player, move, criticalHit: FALSE, hit: TRUE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); } }
    SCENE { HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_EQ(results[0].damage, results[2].damage); EXPECT_EQ(results[1].damage, results[3].damage); }
}

SINGLE_BATTLE_TEST("Rapid n' Rash gives recoil and crash moves extra priority without affecting other moves")
{
    GIVEN { PLAYER(SPECIES_SHARPEDO) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { TURN {} }
    THEN {
        const enum Move moves[] = { MOVE_DOUBLE_EDGE, MOVE_WILD_CHARGE, MOVE_HIGH_JUMP_KICK, MOVE_STEEL_BEAM, MOVE_CHLOROBLAST, MOVE_STRUGGLE, MOVE_TACKLE, MOVE_CELEBRATE, MOVE_SELF_DESTRUCT };
        for (u32 j = 0; j < ARRAY_COUNT(moves); j++)
            EXPECT_EQ(GetBattleMovePriorityForTarget(B_BATTLER_0, ABILITY_RAPID_N_RASH, moves[j], B_BATTLER_1), j < 6 ? 1 : 0);
    }
}

DOUBLE_BATTLE_TEST("Lord of the Sea traps both opponents in ordinary Whirlpools without trapping its ally")
{
    GIVEN {
        PLAYER(SPECIES_WAILMER) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN {} }
    SCENE { ABILITY_POPUP(playerLeft, ABILITY_LORD_OF_THE_SEA); HP_BAR(opponentLeft, damage: 100); HP_BAR(opponentRight, damage: 100); }
    THEN {
        EXPECT(opponentLeft->volatiles.wrapped); EXPECT(opponentRight->volatiles.wrapped);
        EXPECT_EQ((u32)opponentLeft->volatiles.wrappedMove, MOVE_WHIRLPOOL);
        EXPECT_EQ((u32)opponentRight->volatiles.wrappedMove, MOVE_WHIRLPOOL);
        EXPECT_EQ((u32)opponentLeft->volatiles.wrappedBy, B_BATTLER_0);
        EXPECT(!playerRight->volatiles.wrapped);
    }
}

SINGLE_BATTLE_TEST("Lord of the Sea's Whirlpools end when their source leaves")
{
    GIVEN {
        PLAYER(SPECIES_WAILORD) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN { TURN {} TURN { SWITCH(player, 1); } }
    THEN { EXPECT(!opponent->volatiles.wrapped); EXPECT_EQ(opponent->hp, 700); }
}

SINGLE_BATTLE_TEST("Lord of the Sea boosts damage against Whirlpool targets", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_APEX_METEORITE; }
    GIVEN {
        PLAYER(SPECIES_WAILORD) { Item(item); Ability(ABILITY_PRESSURE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(8000); MaxHP(8000); }
    } WHEN {
        TURN { MOVE(player, MOVE_WHIRLPOOL, hit: TRUE); }
        TURN { MOVE(player, MOVE_SWIFT, criticalHit: FALSE, WITH_RNG(RNG_DAMAGE_MODIFIER, 0)); }
    } SCENE { ANIMATION(ANIM_TYPE_MOVE, MOVE_SWIFT, player); HP_BAR(opponent, captureDamage: &results[i].damage); }
    FINALLY { EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage); }
}

SINGLE_BATTLE_TEST("Blazing Caldera sets a four-turn sea of fire only once per battle")
{
    GIVEN {
        PLAYER(SPECIES_NUMEL) { Item(ITEM_APEX_METEORITE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN {}
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN {}
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_BLAZING_CALDERA);
        HP_BAR(opponent, damage: 100); HP_BAR(opponent, damage: 100);
        HP_BAR(opponent, damage: 100); HP_BAR(opponent, damage: 100);
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(opponent->hp, 400);
        EXPECT(!(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SEA_OF_FIRE));
        EXPECT_EQ(gSideTimers[B_SIDE_OPPONENT].seaOfFireTimer, 0);
        EXPECT(GetBattlerPartyState(B_BATTLER_0)->blazingCalderaUsed);
    }
}

SINGLE_BATTLE_TEST("Blazing Caldera includes Earth Eater even against Mold Breaker")
{
    GIVEN {
        PLAYER(SPECIES_CAMERUPT) { Item(ITEM_APEX_METEORITE); HP(400); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); HP(4000); MaxHP(4000); }
    } WHEN { TURN { MOVE(opponent, MOVE_EARTH_POWER); } }
    SCENE { ABILITY_POPUP(player, ABILITY_BLAZING_CALDERA); HP_BAR(player, damage: -200); }
    THEN { EXPECT_EQ(player->hp, 600); }
}

DOUBLE_BATTLE_TEST("Blazing Caldera respects Fire typing and Magic Guard without hurting its own side")
{
    GIVEN {
        PLAYER(SPECIES_NUMEL) { Item(ITEM_APEX_METEORITE); HP(800); MaxHP(800); }
        PLAYER(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_CHARMANDER) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_GUARD); HP(800); MaxHP(800); }
    } WHEN { TURN {} }
    SCENE { NONE_OF { HP_BAR(playerLeft); HP_BAR(playerRight); HP_BAR(opponentLeft); HP_BAR(opponentRight); } }
}

AI_SINGLE_BATTLE_TEST("Toxic Glutton AI recognizes Stockpile priority and Poison Spit Up")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_CLEFAIRY) { Speed(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_GULPIN) { Item(ITEM_APEX_METEORITE); Speed(1); Moves(MOVE_STOCKPILE, MOVE_SPIT_UP); }
        TIE_BREAK_SCORE(RNG_AI_SCORE_TIE_SINGLES, SCORE_TIE_HI, 0);
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_STOCKPILE); }
        TURN { EXPECT_MOVE(opponent, MOVE_SPIT_UP); }
    } THEN { EXPECT(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_STOCKPILE, MOVE_SCRATCH, CONSIDER_PRIORITY)); }
}

AI_SINGLE_BATTLE_TEST("Rapid n' Rash AI recognizes recoil priority")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(200); HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_SHARPEDO) { Item(ITEM_APEX_METEORITE); Speed(1); HP(4000); MaxHP(4000); Moves(MOVE_DOUBLE_EDGE); }
    } WHEN { TURN {} }
    THEN { EXPECT(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_DOUBLE_EDGE, MOVE_SCRATCH, CONSIDER_PRIORITY)); }
}

AI_SINGLE_BATTLE_TEST("Blazing Caldera AI avoids feeding Earth Eater")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_CAMERUPT) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); Moves(MOVE_EARTH_POWER, MOVE_SURF); }
    } WHEN { TURN { EXPECT_MOVE(opponent, MOVE_SURF); SCORE_LT(opponent, MOVE_EARTH_POWER, MOVE_SURF); } }
}

SINGLE_BATTLE_TEST("Infatuation prevents action thirty percent of the time regardless of gender")
{
    PASSES_RANDOMLY(3, 10, RNG_INFATUATION);
    GIVEN {
        PLAYER(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); HP(2000); MaxHP(2000); Gender(MON_MALE); }
        OPPONENT(SPECIES_WOBBUFFET) { Gender(MON_MALE); }
    } WHEN { TURN { MOVE(opponent, MOVE_SCRATCH); } }
    THEN { EXPECT_EQ(player->hp, 2000); }
}

SINGLE_BATTLE_TEST("Signals keep random boosts useful after the fixed stat is capped")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_VOLBEAT; }
    PARAMETRIZE { species = SPECIES_ILLUMISE; }
    GIVEN { PLAYER(species) { Item(ITEM_APEX_METEORITE); } OPPONENT(SPECIES_WOBBUFFET); }
    WHEN { for (u32 turn = 0; turn < 15; turn++) TURN {} }
    THEN {
        EXPECT_EQ(player->statStages[species == SPECIES_VOLBEAT ? STAT_SPATK : STAT_SPEED], MAX_STAT_STAGE);
        EXPECT_EQ(CoreStages(player), 21);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
    }
}

AI_SINGLE_BATTLE_TEST("Thorn's Embrace AI values Grass trapping and toxic poisoning")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_ROSELIA) { Item(ITEM_APEX_METEORITE); Moves(MOVE_VINE_WHIP, MOVE_TACKLE); }
    } WHEN { TURN { SCORE_GT(opponent, MOVE_VINE_WHIP, MOVE_TACKLE); EXPECT_MOVE(opponent, MOVE_VINE_WHIP); } }
}

AI_SINGLE_BATTLE_TEST("Lord of the Sea AI includes its Whirlpool damage bonus")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { HP(4000); MaxHP(4000); }
        OPPONENT(SPECIES_WAILORD) { Item(ITEM_APEX_METEORITE); Moves(MOVE_SWIFT); }
    } WHEN { TURN {} }
    THEN {
        struct AiCalcValues calc = { .move = MOVE_SWIFT };
        struct SimulatedDamage boosted = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_NONE;
        struct SimulatedDamage plain = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0);
        gAiLogicData->abilities[B_BATTLER_1] = ABILITY_LORD_OF_THE_SEA;
        EXPECT_MUL_EQ(plain.median, Q_4_12(1.5), boosted.median);
    }
}

AI_SINGLE_BATTLE_TEST("Attract AI recognizes that genderless targets can be infatuated")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_STARMIE);
        OPPONENT(SPECIES_STARMIE) { Moves(MOVE_ATTRACT, MOVE_CELEBRATE); }
    } WHEN { TURN { SCORE_GT(opponent, MOVE_ATTRACT, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_ATTRACT); } }
    THEN { EXPECT(player->volatiles.infatuation); }
}

AI_DOUBLE_BATTLE_TEST("AI self-target status forecasts stay neutral and accurate against immune opponents")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORTIFICATION); }
        PLAYER(SPECIES_UMBREON);
        OPPONENT(SPECIES_GULPIN) { Item(ITEM_APEX_METEORITE); Moves(MOVE_STOCKPILE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SABLEYE) { Item(ITEM_APEX_METEORITE); Moves(MOVE_CALM_MIND, MOVE_CELEBRATE); }
    } WHEN { TURN {} }
    THEN {
        gBattleStruct->dynamicMoveType = TYPE_FIRE;
        gBattleStruct->dynamicMoveCategory = DAMAGE_CATEGORY_PHYSICAL;
        CalcBattlerAiMovesData(gAiLogicData, B_BATTLER_1, B_BATTLER_0, AI_GetWeather(), gFieldTimers.terrain);
        EXPECT_EQ(gBattleStruct->dynamicMoveType, TYPE_NONE);
        EXPECT_EQ((u32)gBattleStruct->dynamicMoveCategory, DAMAGE_CATEGORY_NONE);
        for (enum BattlerId source = B_BATTLER_1; source <= B_BATTLER_3; source += 2)
            for (enum BattlerId target = B_BATTLER_0; target <= B_BATTLER_2; target += 2)
                for (u32 slot = 0; slot < 2; slot++)
                {
                    EXPECT_EQ(gAiLogicData->simulatedDmg[source][target][slot].median, 0);
                    EXPECT_EQ(gAiLogicData->effectiveness[source][target][slot], UQ_4_12(1.0));
                    EXPECT_EQ(gAiLogicData->moveAccuracy[source][target][slot], 101);
                }
    }
}
