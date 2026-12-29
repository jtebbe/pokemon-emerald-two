#include "global.h"
#include "test/battle.h"


SINGLE_BATTLE_TEST("Imported moves: Serrated Slice scatters Spikes only from Steel targets")
{
    u32 species;
    PARAMETRIZE { species = SPECIES_REGISTEEL; }
    PARAMETRIZE { species = SPECIES_AGGRON; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    GIVEN {
        ASSUME(GetMoveCriticalHitStage(MOVE_SERRATED_SLICE) == 1);
        ASSUME(IsSlicingMove(MOVE_SERRATED_SLICE));
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(species) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SERRATED_SLICE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SERRATED_SLICE, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ((u32)gSideTimers[B_SIDE_OPPONENT].spikesAmount, species == SPECIES_WOBBUFFET ? 0 : 1);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Dazzling Dash raises Speed only when slower, and crits only when faster")
{
    u32 speed;
    PARAMETRIZE { speed = 50; }
    PARAMETRIZE { speed = 100; }
    PARAMETRIZE { speed = 150; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(speed); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_DAZZLING_DASH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DAZZLING_DASH, player);
        HP_BAR(opponent);
        if (speed > 100)
            MESSAGE("A critical hit!");
        else
            NOT MESSAGE("A critical hit!");
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (speed < 100));
    }
}

SINGLE_BATTLE_TEST("Imported moves: Mind Crush uses the user's Sp. Def, not Sp. Atk", s16 damage)
{
    u32 spAtk, spDef;
    PARAMETRIZE { spAtk = 100; spDef = 100; }
    PARAMETRIZE { spAtk = 200; spDef = 100; }
    PARAMETRIZE { spAtk = 100; spDef = 200; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { SpAttack(spAtk); SpDefense(spDef); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_MIND_CRUSH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MIND_CRUSH, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_GT(results[2].damage, results[0].damage);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Haunting Shrieks hits once plus once per fainted, non-egg teammate")
{
    u32 fainted;
    PARAMETRIZE { fainted = 0; }
    PARAMETRIZE { fainted = 1; }
    PARAMETRIZE { fainted = 5; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        for (u32 j = 0; j < 5; j++)
            PLAYER(SPECIES_WOBBUFFET) { HP(j < fainted ? 0 : 100); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
    } WHEN {
        TURN { MOVE(player, MOVE_HAUNTING_SHRIEKS); }
    } SCENE {
        for (u32 j = 0; j <= fainted; j++) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_HAUNTING_SHRIEKS, player);
            HP_BAR(opponent);
        }
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_HAUNTING_SHRIEKS, player);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Corrode damages Steel, lowers both defenses, and removes only Steel typing")
{
    u32 species;
    PARAMETRIZE { species = SPECIES_REGISTEEL; }
    PARAMETRIZE { species = SPECIES_AGGRON; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(species) { HP(1000); MaxHP(1000); Ability(species == SPECIES_REGISTEEL ? ABILITY_LIGHT_METAL : ABILITY_STURDY); }
    } WHEN {
        TURN { MOVE(player, MOVE_CORRODE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CORRODE, player);
        HP_BAR(opponent);
        if (species == SPECIES_REGISTEEL)
            MESSAGE("It's super effective!");
        else
            NOT MESSAGE("It's super effective!"); // Rock resists Poison: 2x Steel * 0.5x Rock.
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(opponent->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - 1);
        EXPECT(!IS_BATTLER_OF_TYPE(B_BATTLER_1, TYPE_STEEL));
        if (species == SPECIES_AGGRON)
            EXPECT(IS_BATTLER_OF_TYPE(B_BATTLER_1, TYPE_ROCK));
    }
}

SINGLE_BATTLE_TEST("Imported moves: Fierce Rushdown gains priority at half HP including odd max HP")
{
    u32 hp;
    PARAMETRIZE { hp = 499; }
    PARAMETRIZE { hp = 500; }
    PARAMETRIZE { hp = 501; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(hp); MaxHP(1001); }
    } WHEN {
        TURN { MOVE(player, MOVE_FIERCE_RUSHDOWN); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (hp <= 500) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_FIERCE_RUSHDOWN, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_FIERCE_RUSHDOWN, player);
        }
    }
}

SINGLE_BATTLE_TEST("Imported moves: Dark Imitation copies this turn's attack before or after the target acts without a damage boost", s16 damage)
{
    u32 move;
    u32 speed;
    PARAMETRIZE { move = MOVE_TACKLE; speed = 200; }
    PARAMETRIZE { move = MOVE_DARK_IMITATION; speed = 200; }
    PARAMETRIZE { move = MOVE_DARK_IMITATION; speed = 50; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(speed); Moves(move); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(3000); MaxHP(3000); Moves(MOVE_TACKLE); }
    } WHEN {
        TURN { MOVE(player, move); MOVE(opponent, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->moves[0], move);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Dark Imitation can copy self-targeting status moves")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(200); HP(200); MaxHP(1000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(200); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_DARK_IMITATION); MOVE(opponent, MOVE_RECOVER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DARK_IMITATION, player);
        HP_BAR(player, hp: 700);
        HP_BAR(opponent, hp: 700);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Simplify turns all target types into pure Normal and counts distinct types for priority")
{
    bool32 dual;
    PARAMETRIZE { dual = FALSE; }
    PARAMETRIZE { dual = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(dual ? SPECIES_GARDEVOIR : SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SIMPLIFY); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (dual) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SIMPLIFY, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SIMPLIFY, player);
        }
    } THEN {
        EXPECT_EQ(opponent->types[0], TYPE_NORMAL);
        EXPECT_EQ(opponent->types[1], TYPE_NORMAL);
        EXPECT_EQ(opponent->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Mud Bath replaces only the secondary type and heals one third of max HP")
{
    u32 species;
    u32 maxHp;
    PARAMETRIZE { species = SPECIES_WOBBUFFET; maxHp = 300; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; maxHp = 301; }
    GIVEN {
        PLAYER(species) { HP(50); MaxHP(maxHp); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MUD_BATH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MUD_BATH, player);
        HP_BAR(player, hp: 150);
    } THEN {
        EXPECT_EQ(player->types[0], species == SPECIES_WOBBUFFET ? TYPE_PSYCHIC : TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Mud Bath cures non-volatile status while healing")
{
    u32 status;
    PARAMETRIZE { status = STATUS1_POISON; }
    PARAMETRIZE { status = STATUS1_TOXIC_POISON; }
    PARAMETRIZE { status = STATUS1_PARALYSIS; }
    PARAMETRIZE { status = STATUS1_BURN; }
    PARAMETRIZE { status = STATUS1_FROSTBITE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(50); MaxHP(300); Status1(status); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MUD_BATH, WITH_RNG(RNG_PARALYSIS, TRUE)); }
    } SCENE {
        STATUS_ICON(player, none: TRUE);
        HP_BAR(player, hp: 150);
    } THEN {
        EXPECT_EQ(player->status1, STATUS1_NONE);
    }
}

DOUBLE_BATTLE_TEST("Imported moves: Gemshot hits both foes once or twice and never hits its ally")
{
    bool32 rocks;
    PARAMETRIZE { rocks = FALSE; }
    PARAMETRIZE { rocks = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(80); }
        PLAYER(SPECIES_WYNAUT) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(60); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); HP(3000); MaxHP(3000); }
    } WHEN {
        TURN {
            if (rocks) { MOVE(playerRight, MOVE_STEALTH_ROCK); }
            MOVE(playerLeft, MOVE_GEMSHOT);
        }
    } SCENE {
        for (u32 j = 0; j < (rocks ? 2 : 1); j++) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_GEMSHOT, playerLeft);
            HP_BAR(opponentLeft);
            HP_BAR(opponentRight);
        }
        NOT HP_BAR(playerRight);
    }
}

DOUBLE_BATTLE_TEST("Imported moves: Harsh Zephyr hits only its selected foe without Tailwind and both foes with Tailwind")
{
    bool32 tailwind;
    PARAMETRIZE { tailwind = FALSE; }
    PARAMETRIZE { tailwind = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); HP(3000); MaxHP(3000); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); HP(3000); MaxHP(3000); }
    } WHEN {
        TURN {
            if (tailwind) { MOVE(playerRight, MOVE_TAILWIND); }
            MOVE(playerLeft, MOVE_HARSH_ZEPHYR, target: opponentRight);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HARSH_ZEPHYR, playerLeft);
        if (tailwind) {
            HP_BAR(opponentLeft);
        }
        HP_BAR(opponentRight);
    } THEN {
        EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], tailwind ? DEFAULT_STAT_STAGE - 1 : DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponentRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(playerRight->hp, playerRight->maxHP);
    }
}

DOUBLE_BATTLE_TEST("Imported moves: Storm Sacrifice pays HP once in doubles and activates terrain items")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(100); MaxHP(100); }
        PLAYER(SPECIES_WYNAUT) { Item(ITEM_ELECTRIC_SEED); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_STORM_SACRIFICE); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 75);
        EXPECT_EQ(playerRight->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(playerRight->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Storm Sacrifice can faint its user and keeps both field effects")
{
    u32 hp;
    PARAMETRIZE { hp = 1; }
    PARAMETRIZE { hp = 25; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(hp); MaxHP(100); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_STORM_SACRIFICE); SEND_OUT(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STORM_SACRIFICE, player);
        HP_BAR(player, hp: 0);
        MESSAGE("Wobbuffet fainted!");
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
        EXPECT(gFieldStatuses & STATUS_FIELD_ELECTRIC_TERRAIN);
        EXPECT_EQ(gWishFutureKnock.weatherDuration, 0);
        EXPECT_EQ(gFieldTimers.terrainTimer, 0);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Sunbloom sets sun when it hits a substitute or knocks out its target")
{
    bool32 substitute;
    PARAMETRIZE { substitute = FALSE; }
    PARAMETRIZE { substitute = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(substitute ? 1000 : 1); MaxHP(1000); Speed(2); }
        OPPONENT(SPECIES_WYNAUT) { Speed(2); }
    } WHEN {
        TURN {
            if (substitute) { MOVE(opponent, MOVE_SUBSTITUTE); }
            MOVE(player, MOVE_SUNBLOOM);
            if (!substitute) { SEND_OUT(opponent, 1); }
        }
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_SUN);
        EXPECT_EQ(gWishFutureKnock.weatherDuration, 4);
    }
}

DOUBLE_BATTLE_TEST("Imported moves: Meteoric Wrath KOs all four battlers in one impact")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_METEORIC_WRATH); }
        TURN {}
        TURN {}
    } SCENE {
        HP_BAR(playerLeft, hp: 0);
        HP_BAR(opponentLeft, hp: 0);
        HP_BAR(playerRight, hp: 0);
        HP_BAR(opponentRight, hp: 0);
    } THEN {
        EXPECT_EQ(playerLeft->hp, 0);
        EXPECT_EQ(playerRight->hp, 0);
        EXPECT_EQ(opponentLeft->hp, 0);
        EXPECT_EQ(opponentRight->hp, 0);
        EXPECT_EQ(gBattleStruct->meteoricWrathTimer, 0);
    }
}

SINGLE_BATTLE_TEST("Imported moves: Inversion toggles inverse type matchups")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_VAPOREON);
    } WHEN {
        TURN { MOVE(player, MOVE_INVERSION); }
        TURN { MOVE(player, MOVE_EMBER); }
    } SCENE {
        MESSAGE("Type matchups were inverted!");
        HP_BAR(opponent);
        MESSAGE("It's super effective!");
    } THEN {
        EXPECT(IsTypeChartInverted());
    }
}

SINGLE_BATTLE_TEST("Imported moves: Sapping Vines raises and lowers the same randomly chosen core stat")
{
    enum Stat stat = STAT_ATK;
    for (enum Stat core = STAT_ATK; core < NUM_STATS; core++)
        PARAMETRIZE { stat = core; }
    GIVEN {
        PLAYER(SPECIES_EXEGGCUTE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SAPPING_VINES, WITH_RNG(RNG_SAPPING_VINES, stat)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SAPPING_VINES, player);
        HP_BAR(opponent);
    } THEN {
        for (enum Stat core = STAT_ATK; core < NUM_BATTLE_STATS; core++)
        {
            EXPECT_EQ(player->statStages[core], DEFAULT_STAT_STAGE + (core == stat));
            EXPECT_EQ(opponent->statStages[core], DEFAULT_STAT_STAGE - (core == stat));
        }
    }
}

SINGLE_BATTLE_TEST("Imported moves: Void Blast lowers all five core stats after damage, including a KO")
{
    bool32 knockout;
    PARAMETRIZE { knockout = FALSE; }
    PARAMETRIZE { knockout = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(knockout ? 1 : 1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_VOID_BLAST); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_VOID_BLAST, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
        MESSAGE("Wobbuffet's Attack, Defense, Sp. Atk, Sp. Def, and Speed fell!");
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Custom TM compatibility: Malamar reverses all five Void Blast drops with Contrary or Contrarian")
{
    bool32 mega;
    PARAMETRIZE { mega = FALSE; }
    PARAMETRIZE { mega = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MALAMAR) { Ability(ABILITY_CONTRARY); Item(ITEM_MALAMARITE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN {
            if (mega) { MOVE(player, MOVE_VOID_BLAST, gimmick: GIMMICK_MEGA); }
            else { MOVE(player, MOVE_VOID_BLAST); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_VOID_BLAST, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
        if (mega)
            MESSAGE("Malamar's Attack, Defense, Sp. Atk, Sp. Def, and Speed sharply rose!");
        else
            MESSAGE("Malamar's Attack, Defense, Sp. Atk, Sp. Def, and Speed rose!");
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->ability, mega ? ABILITY_CONTRARIAN : ABILITY_CONTRARY);
        for (enum Stat stat = STAT_ATK; stat < NUM_STATS; stat++)
            EXPECT_EQ(player->statStages[stat], DEFAULT_STAT_STAGE + (mega ? 2 : 1));
        EXPECT_EQ(player->statStages[STAT_ACC], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_EVASION], DEFAULT_STAT_STAGE);
    }
}
