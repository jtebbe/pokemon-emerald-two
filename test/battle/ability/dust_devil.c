#include "global.h"
#include "test/battle.h"

TEST("Dust Devil is Mega Sandaconda's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseHP, 72);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseAttack, 122);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseDefense, 150);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseSpAttack, 120);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseSpDefense, 110);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].baseSpeed, 31);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].abilities[0], ABILITY_DUST_DEVIL);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].abilities[1], ABILITY_DUST_DEVIL);
    EXPECT_EQ(gSpeciesInfo[SPECIES_SANDACONDA_MEGA].abilities[2], ABILITY_DUST_DEVIL);
}

SINGLE_BATTLE_TEST("Dust Devil starts a sandstorm after dealing damage")
{
    GIVEN {
        PLAYER(SPECIES_SANDACONDA) { Ability(ABILITY_DUST_DEVIL); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_SAFETY_GOGGLES); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_DUST_DEVIL);
        MESSAGE("A sandstorm kicked up!");
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_SANDSTORM);
    }
}

SINGLE_BATTLE_TEST("Dust Devil deals 1/8 max HP scaled by Ground effectiveness during sandstorm", s16 damage)
{
    u32 species;
    s16 expectedDamage;

    PARAMETRIZE { species = SPECIES_HEATRAN; expectedDamage = 400; }
    PARAMETRIZE { species = SPECIES_VULPIX; expectedDamage = 200; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; expectedDamage = 100; }
    PARAMETRIZE { species = SPECIES_TREECKO; expectedDamage = 50; }
    PARAMETRIZE { species = SPECIES_PARAS; expectedDamage = 25; }
    PARAMETRIZE { species = SPECIES_PIDGEOT; expectedDamage = 0; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_SANDSTORM) == EFFECT_SANDSTORM);
        PLAYER(SPECIES_SANDACONDA) { Ability(ABILITY_DUST_DEVIL); }
        OPPONENT(species) { HP(800); MaxHP(800); Item(ITEM_SAFETY_GOGGLES); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SANDSTORM); MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TACKLE); }
    } SCENE {
        HP_BAR(opponent);
        if (expectedDamage != 0) {
            ABILITY_POPUP(player, ABILITY_DUST_DEVIL);
            HP_BAR(opponent, captureDamage: &results[i].damage);
        } else {
            NOT ABILITY_POPUP(player, ABILITY_DUST_DEVIL);
        }
    } FINALLY {
        EXPECT_EQ(results[0].damage, 400);
        EXPECT_EQ(results[1].damage, 200);
        EXPECT_EQ(results[2].damage, 100);
        EXPECT_EQ(results[3].damage, 50);
        EXPECT_EQ(results[4].damage, 25);
        EXPECT_EQ(results[5].damage, 0);
    }
}

SINGLE_BATTLE_TEST("Dust Devil does not activate after a non-damaging move")
{
    GIVEN {
        PLAYER(SPECIES_SANDACONDA) { Ability(ABILITY_DUST_DEVIL); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_DUST_DEVIL);
    } THEN {
        EXPECT(!(gBattleWeather & B_WEATHER_SANDSTORM));
    }
}
