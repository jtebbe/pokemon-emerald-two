#include "global.h"
#include "test/battle.h"

TEST("On the Volley is Mega Cinderace's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseHP, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseAttack, 121);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseDefense, 105);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseSpAttack, 75);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseSpDefense, 95);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].baseSpeed, 154);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].abilities[0], ABILITY_ON_THE_VOLLEY);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].abilities[1], ABILITY_ON_THE_VOLLEY);
    EXPECT_EQ(gSpeciesInfo[SPECIES_CINDERACE_MEGA].abilities[2], ABILITY_ON_THE_VOLLEY);
}

TEST("On the Volley kicking move flag includes kick-based attacks")
{
    EXPECT(IsKickingMove(MOVE_AXE_KICK));
    EXPECT(IsKickingMove(MOVE_BLAZE_KICK));
    EXPECT(IsKickingMove(MOVE_DOUBLE_KICK));
    EXPECT(IsKickingMove(MOVE_HIGH_JUMP_KICK));
    EXPECT(IsKickingMove(MOVE_JUMP_KICK));
    EXPECT(IsKickingMove(MOVE_LOW_KICK));
    EXPECT(IsKickingMove(MOVE_LOW_SWEEP));
    EXPECT(IsKickingMove(MOVE_MEGA_KICK));
    EXPECT(IsKickingMove(MOVE_PYRO_BALL));
    EXPECT(IsKickingMove(MOVE_ROLLING_KICK));
    EXPECT(IsKickingMove(MOVE_THUNDEROUS_KICK));
    EXPECT(IsKickingMove(MOVE_TRIPLE_AXEL));
    EXPECT(IsKickingMove(MOVE_TRIPLE_KICK));
    EXPECT(IsKickingMove(MOVE_TROP_KICK));
    EXPECT(!IsKickingMove(MOVE_TACKLE));
    EXPECT(!IsKickingMove(MOVE_BULLET_PUNCH));
}

SINGLE_BATTLE_TEST("On the Volley increases the power of kicking moves by 50%", s16 damage)
{
    u32 move;
    enum Ability ability;

    PARAMETRIZE { move = MOVE_PYRO_BALL; ability = ABILITY_KLUTZ; }
    PARAMETRIZE { move = MOVE_PYRO_BALL; ability = ABILITY_ON_THE_VOLLEY; }
    PARAMETRIZE { move = MOVE_TACKLE; ability = ABILITY_KLUTZ; }
    PARAMETRIZE { move = MOVE_TACKLE; ability = ABILITY_ON_THE_VOLLEY; }

    GIVEN {
        ASSUME(IsKickingMove(MOVE_PYRO_BALL));
        ASSUME(!IsKickingMove(MOVE_TACKLE));
        PLAYER(SPECIES_CINDERACE) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[1].damage);
        EXPECT_EQ(results[2].damage, results[3].damage);
    }
}

SINGLE_BATTLE_TEST("On the Volley doubles damage-based recoil", s16 directDamage, s16 recoilDamage)
{
    enum Ability ability;

    PARAMETRIZE { ability = ABILITY_KLUTZ; }
    PARAMETRIZE { ability = ABILITY_ON_THE_VOLLEY; }

    GIVEN {
        ASSUME(GetMoveRecoil(MOVE_TAKE_DOWN) == 25);
        ASSUME(!IsKickingMove(MOVE_TAKE_DOWN));
        PLAYER(SPECIES_CINDERACE) { Ability(ability); HP(999); MaxHP(999); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TAKE_DOWN); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].directDamage);
        HP_BAR(player, captureDamage: &results[i].recoilDamage);
    } FINALLY {
        EXPECT_EQ(results[0].directDamage, results[1].directDamage);
        EXPECT_EQ(results[0].recoilDamage * 2, results[1].recoilDamage);
    }
}

SINGLE_BATTLE_TEST("On the Volley doubles crash damage")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_HIGH_JUMP_KICK) == EFFECT_RECOIL_IF_MISS);
        PLAYER(SPECIES_CINDERACE) { Ability(ABILITY_ON_THE_VOLLEY); HP(100); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_HIGH_JUMP_KICK); MOVE(opponent, MOVE_PROTECT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, opponent);
        HP_BAR(player, damage: 100);
        MESSAGE("Cinderace fainted!");
    }
}

SINGLE_BATTLE_TEST("On the Volley doubles fixed half-max-HP recoil")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STEEL_BEAM) == EFFECT_MAX_HP_50_RECOIL);
        PLAYER(SPECIES_CINDERACE) { Ability(ABILITY_ON_THE_VOLLEY); HP(100); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_STEEL_BEAM); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(player, damage: 100);
        MESSAGE("Cinderace fainted!");
    }
}

SINGLE_BATTLE_TEST("On the Volley doubles Chloroblast recoil")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_CHLOROBLAST) == EFFECT_CHLOROBLAST);
        PLAYER(SPECIES_CINDERACE) { Ability(ABILITY_ON_THE_VOLLEY); HP(100); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(9999); MaxHP(9999); }
    } WHEN {
        TURN { MOVE(player, MOVE_CHLOROBLAST); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(player, damage: 100);
        MESSAGE("Cinderace fainted!");
    }
}

SINGLE_BATTLE_TEST("On the Volley doubles Struggle recoil")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STRUGGLE) == EFFECT_STRUGGLE);
        PLAYER(SPECIES_CINDERACE) { Ability(ABILITY_ON_THE_VOLLEY); HP(200); MaxHP(200); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_STRUGGLE); }
    } SCENE {
        HP_BAR(player, damage: 100);
    }
}
