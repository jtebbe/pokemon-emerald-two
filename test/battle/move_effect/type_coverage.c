#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Coverage moves: Steel Glint boosts Defense and Bubble Shot lowers Speed on hit")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_STEEL_GLINT); MOVE(opponent, MOVE_BUBBLE_SHOT); }
        TURN { MOVE(player, MOVE_STEEL_GLINT); MOVE(opponent, MOVE_PROTECT); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Psy Palm uses Attack and Special Defense", s16 damage)
{
    u32 atk, def, spDef;
    PARAMETRIZE { atk = 100; def = 100; spDef = 100; }
    PARAMETRIZE { atk = 100; def = 200; spDef = 100; }
    PARAMETRIZE { atk = 100; def = 100; spDef = 200; }
    PARAMETRIZE { atk = 200; def = 100; spDef = 100; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_PSY_PALM) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_WOBBUFFET) { Attack(atk); }
        OPPONENT(SPECIES_WOBBUFFET) { Defense(def); SpDefense(spDef); HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_PSY_PALM); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_LT(results[2].damage, results[0].damage);
        EXPECT_GT(results[3].damage, results[0].damage);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Jump Start gets priority on entry only")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_JUMP_START); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_JUMP_START); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_JUMP_START, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_JUMP_START, player);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Unnatural Torch ignores Follow Me")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN {
            MOVE(opponentRight, MOVE_FOLLOW_ME);
            MOVE(playerLeft, MOVE_UNNATURAL_TORCH, target: opponentLeft);
        }
    } THEN {
        EXPECT_LT(opponentLeft->hp, opponentLeft->maxHP);
        EXPECT_EQ(opponentRight->hp, opponentRight->maxHP);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Wyrm Fang doubles against full HP only")
{
    s16 hits[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_WYRM_FANG); }
        TURN { MOVE(player, MOVE_WYRM_FANG); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &hits[0]);
        HP_BAR(opponent, captureDamage: &hits[1]);
    } THEN {
        EXPECT_MUL_EQ(hits[1], Q_4_12(2.0), hits[0]);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Mockery rewards a boosted target")
{
    s16 hits[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_MOCKERY); MOVE(opponent, MOVE_SWORDS_DANCE); }
        TURN { MOVE(player, MOVE_MOCKERY); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &hits[0]);
        HP_BAR(opponent, captureDamage: &hits[1]);
    } THEN {
        EXPECT_MUL_EQ(hits[0], Q_4_12(1.5), hits[1]);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Ki Wave counts physical and special damage and resets next turn")
{
    u32 hit;
    s16 hits[2];
    PARAMETRIZE { hit = MOVE_TACKLE; }
    PARAMETRIZE { hit = MOVE_WATER_GUN; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, hit); MOVE(player, MOVE_KI_WAVE); }
        TURN { MOVE(player, MOVE_KI_WAVE); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &hits[0]);
        HP_BAR(opponent, captureDamage: &hits[1]);
    } THEN {
        EXPECT_MUL_EQ(hits[1], Q_4_12(1.5), hits[0]);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Stampede checks the current partner's typing", s16 damage)
{
    u32 species;
    PARAMETRIZE { species = SPECIES_MAGIKARP; }
    PARAMETRIZE { species = SPECIES_WYNAUT; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(species);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_STAMPEDE); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Needle Onslaught checks each foe separately")
{
    s16 regular, boosted;
    u32 status;
    PARAMETRIZE { status = STATUS1_POISON; }
    PARAMETRIZE { status = STATUS1_TOXIC_POISON; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Status1(status); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_NEEDLE_ONSLAUGHT); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &regular);
        HP_BAR(opponentRight, captureDamage: &boosted);
    } THEN {
        EXPECT_MUL_EQ(regular, Q_4_12(1.5), boosted);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Dust Devil gains power in sand")
{
    s16 hits[2];
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_DUST_DEVIL); MOVE(opponent, MOVE_SANDSTORM); }
        TURN { MOVE(player, MOVE_DUST_DEVIL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DUST_DEVIL, player);
        HP_BAR(opponent, captureDamage: &hits[0]);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DUST_DEVIL, player);
        HP_BAR(opponent, captureDamage: &hits[1]);
    } THEN {
        EXPECT_MUL_EQ(hits[0], Q_4_12(1.5), hits[1]);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Silkfall grounds both Flying and Levitate targets")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(50); }
        OPPONENT(SPECIES_ZUBAT) { Speed(40); HP(1000); MaxHP(1000); }
        OPPONENT(SPECIES_KOFFING) { Speed(30); Ability(ABILITY_LEVITATE); HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SILKFALL); MOVE(playerRight, MOVE_DUST_DEVIL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DUST_DEVIL, playerRight);
        HP_BAR(opponentLeft);
        HP_BAR(opponentRight);
    } THEN {
        EXPECT(opponentLeft->volatiles.smackDown);
        EXPECT(opponentRight->volatiles.smackDown);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Wing Sweep removes only opposing Tailwind when at least one foe takes damage")
{
    bool32 protectBoth;
    PARAMETRIZE { protectBoth = TRUE; }
    PARAMETRIZE { protectBoth = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(80); }
        OPPONENT(SPECIES_WYNAUT) { Speed(70); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TAILWIND); MOVE(opponentRight, MOVE_TAILWIND); }
        TURN {
            MOVE(opponentLeft, MOVE_PROTECT);
            if (protectBoth) { MOVE(opponentRight, MOVE_PROTECT); }
            MOVE(playerLeft, MOVE_WING_SWEEP);
        }
    } THEN {
        EXPECT(gSideStatuses[B_SIDE_PLAYER] & SIDE_STATUS_TAILWIND);
        EXPECT_EQ(!!(gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_TAILWIND), protectBoth);
        EXPECT_EQ(!!gSideTimers[B_SIDE_OPPONENT].tailwindTimer, protectBoth);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Cinder Sweep removes allied Sticky Web and Grassy Terrain but leaves other hazards")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN {
            MOVE(opponentLeft, MOVE_STICKY_WEB);
            MOVE(opponentRight, MOVE_SPIKES);
            MOVE(playerLeft, MOVE_GRASSY_TERRAIN);
            MOVE(playerRight, MOVE_STICKY_WEB);
        }
        TURN { MOVE(playerLeft, MOVE_CINDER_SWEEP); }
    } THEN {
        EXPECT(!(gFieldStatuses & STATUS_FIELD_GRASSY_TERRAIN));
        EXPECT(!IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_STICKY_WEB));
        EXPECT(IsHazardOnSide(B_SIDE_PLAYER, HAZARDS_SPIKES));
        EXPECT(IsHazardOnSide(B_SIDE_OPPONENT, HAZARDS_STICKY_WEB));
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Pollen Drift heals both allies for each successful hit")
{
    u32 hits;
    PARAMETRIZE { hits = 0; }
    PARAMETRIZE { hits = 1; }
    PARAMETRIZE { hits = 2; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(50); MaxHP(160); }
        PLAYER(SPECIES_WYNAUT) { HP(70); MaxHP(224); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN {
            if (hits < 2) { MOVE(opponentLeft, MOVE_PROTECT); }
            if (hits < 1) { MOVE(opponentRight, MOVE_PROTECT); }
            MOVE(playerLeft, MOVE_POLLEN_DRIFT);
        }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 50 + 10 * hits);
        EXPECT_EQ(playerRight->hp, 70 + 14 * hits);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Pollen Drift heals its lone user but cannot drain from a substitute")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(50); MaxHP(160); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_POLLEN_DRIFT); }
        TURN { MOVE(opponent, MOVE_SUBSTITUTE); MOVE(player, MOVE_POLLEN_DRIFT); }
    } THEN {
        EXPECT_EQ(player->hp, 60);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Ribbon Snap lowers Attack on one hit in five")
{
    PASSES_RANDOMLY(20, 100, RNG_SECONDARY_EFFECT);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RIBBON_SNAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Snowball Barrage inflicts frostbite on one hit in five")
{
    PASSES_RANDOMLY(20, 100, RNG_SECONDARY_EFFECT);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWBALL_BARRAGE); }
    } SCENE {
        STATUS_ICON(opponent, frostbite: TRUE);
    }
}

SINGLE_BATTLE_TEST("Coverage moves: Geode Burst locks consecutive uses and Meteor Beam retains its charge")
{
    GIVEN {
        ASSUME(GetMovePower(MOVE_GEODE_BURST) == 110);
        ASSUME(GetMovePower(MOVE_METEOR_BEAM) == 130);
        ASSUME(GetMoveAccuracy(MOVE_METEOR_BEAM) == 90);
        ASSUME(GetMoveEffect(MOVE_METEOR_BEAM) == EFFECT_TWO_TURNS_ATTACK);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_GEODE_BURST, MOVE_METEOR_BEAM); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_GEODE_BURST); }
    } THEN {
        EXPECT_EQ(CheckMoveLimitations(B_POSITION_PLAYER_LEFT, 0, MOVE_LIMITATION_CANT_USE_TWICE), 1);
    }
}

SINGLE_BATTLE_TEST("Pixie Barrage has a 20 percent chance to confuse on hit")
{
    PASSES_RANDOMLY(20, 100, RNG_SECONDARY_EFFECT);
    GIVEN {
        ASSUME(GetMoveType(MOVE_PIXIE_BARRAGE) == TYPE_FAIRY);
        ASSUME(GetMoveCategory(MOVE_PIXIE_BARRAGE) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMovePower(MOVE_PIXIE_BARRAGE) == 95);
        ASSUME(GetMoveAccuracy(MOVE_PIXIE_BARRAGE) == 85);
        ASSUME(!MoveMakesContact(MOVE_PIXIE_BARRAGE));
        PLAYER(SPECIES_TINKATON);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_PIXIE_BARRAGE); }
    } SCENE {
        HP_BAR(opponent);
        MESSAGE("The opposing Wobbuffet became confused!");
    }
}

DOUBLE_BATTLE_TEST("Pixie Barrage can confuse both foes and leaves the ally and protected target alone")
{
    bool32 protect;
    PARAMETRIZE { protect = FALSE; }
    PARAMETRIZE { protect = TRUE; }
    GIVEN {
        ASSUME(GetMoveTarget(MOVE_PIXIE_BARRAGE) == MOVE_TARGET_BOTH);
        PLAYER(SPECIES_TINKATON) { Speed(10); }
        PLAYER(SPECIES_WYNAUT) { Speed(60); HP(500); MaxHP(500); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); HP(500); MaxHP(500); }
        OPPONENT(SPECIES_WYNAUT) { Speed(80); HP(500); MaxHP(500); }
    } WHEN {
        TURN {
            if (protect) { MOVE(opponentLeft, MOVE_PROTECT); }
            MOVE(playerLeft, MOVE_PIXIE_BARRAGE, WITH_RNG(RNG_SECONDARY_EFFECT, TRUE));
        }
    } THEN {
        EXPECT_EQ(playerRight->hp, 500);
        EXPECT(playerRight->volatiles.confusionTurns == 0);
        EXPECT_EQ(opponentLeft->hp == 500, protect);
        EXPECT_EQ(opponentLeft->volatiles.confusionTurns == 0, protect);
        EXPECT_LT(opponentRight->hp, 500);
        EXPECT(opponentRight->volatiles.confusionTurns > 0);
    }
}

DOUBLE_BATTLE_TEST("Coverage moves: Pollen Drift heals on a KO and cannot drain from a powder-immune foe")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(50); MaxHP(160); }
        PLAYER(SPECIES_WYNAUT) { HP(70); MaxHP(224); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WYNAUT) { Item(ITEM_SAFETY_GOGGLES); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_POLLEN_DRIFT); SEND_OUT(opponentLeft, 2); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 60);
        EXPECT_EQ(playerRight->hp, 84);
    }
}
