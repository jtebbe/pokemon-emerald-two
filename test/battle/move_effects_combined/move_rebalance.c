#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Clamp halves Attack until the user leaves the field")
{
    s16 normal, clamped, freed;
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Defense(100); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Defense(100); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Attack(200); Speed(1); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH, criticalHit: FALSE); }
        TURN { MOVE(player, MOVE_CLAMP, hit: TRUE); MOVE(opponent, MOVE_SCRATCH, criticalHit: FALSE); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_SCRATCH, criticalHit: FALSE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player, captureDamage: &normal);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CLAMP, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player, captureDamage: &clamped);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player, captureDamage: &freed);
    } THEN {
        EXPECT_MUL_EQ(clamped, Q_4_12(2.0), normal);
        EXPECT_EQ(freed, normal);
    }
}

SINGLE_BATTLE_TEST("Snap Trap reduces both defenses while the target is bound")
{
    enum Move move;
    s16 normal, trapped;
    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Attack(120); SpAttack(120); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Defense(150); SpDefense(150); Speed(1); }
    } WHEN {
        TURN { MOVE(player, move, criticalHit: FALSE); }
        TURN { MOVE(player, MOVE_SNAP_TRAP); }
        TURN { MOVE(player, move, criticalHit: FALSE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &normal);
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(opponent, captureDamage: &trapped);
    } THEN {
        EXPECT_MUL_EQ(normal, Q_4_12(1.5), trapped);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

DOUBLE_BATTLE_TEST("Strange Steam and Aeroblast hit both foes and spare the user’s ally")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_STRANGE_STEAM; }
    PARAMETRIZE { move = MOVE_AEROBLAST; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, move); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, playerLeft);
        HP_BAR(opponentLeft);
        HP_BAR(opponentRight);
        NOT HP_BAR(playerRight);
    }
}

DOUBLE_BATTLE_TEST("Toxic Thread and Noble Roar apply their effects to both foes")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_TOXIC_THREAD; }
    PARAMETRIZE { move = MOVE_NOBLE_ROAR; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, move); }
    } THEN {
        if (move == MOVE_TOXIC_THREAD)
        {
            EXPECT(opponentLeft->status1 & STATUS1_POISON);
            EXPECT(opponentRight->status1 & STATUS1_POISON);
            EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponentRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(playerRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        }
        else
        {
            EXPECT_EQ(opponentLeft->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponentRight->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponentLeft->statStages[STAT_SPATK], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponentRight->statStages[STAT_SPATK], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(playerRight->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        }
    }
}

SINGLE_BATTLE_TEST("Fire Lash uses the higher offensive stat and lowers the matching defense")
{
    bool32 physical;
    PARAMETRIZE { physical = TRUE; }
    PARAMETRIZE { physical = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Attack(physical ? 120 : 60); SpAttack(physical ? 60 : 120); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_FIRE_LASH, WITH_RNG(RNG_SECONDARY_EFFECT_2, TRUE)); }
    } THEN {
        EXPECT(opponent->status1 & STATUS1_BURN);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - physical);
        EXPECT_EQ(opponent->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE - !physical);
    }
}

SINGLE_BATTLE_TEST("Doom Desire checks for full HP when the delayed hit lands")
{
    bool32 full;
    PARAMETRIZE { full = TRUE; }
    PARAMETRIZE { full = FALSE; }
    PASSES_RANDOMLY(full ? 24 : 1, 24, RNG_CRITICAL_HIT);
    GIVEN {
        WITH_CONFIG(B_CRIT_CHANCE, GEN_7);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_DOOM_DESIRE); }
        TURN {
            if (!full)
                MOVE(player, MOVE_FALSE_SWIPE, criticalHit: FALSE);
        }
        TURN {}
    } SCENE {
        MESSAGE("The opposing Wobbuffet took the Doom Desire attack!");
        MESSAGE("A critical hit!");
    }
}
