#include "global.h"
#include "battle_util.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Soul Dew gives Latias and Latios their normal special boosts in the Frontier")
{
    u32 species;
    PARAMETRIZE { species = SPECIES_LATIAS; }
    PARAMETRIZE { species = SPECIES_LATIOS; }

    GIVEN {
        ASSUME(B_SOUL_DEW_BOOST < GEN_7);
        PLAYER(species) { Item(ITEM_SOUL_DEW); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct DamageContext attack = {
            .battlerAtk = B_POSITION_PLAYER_LEFT,
            .battlerDef = B_POSITION_OPPONENT_LEFT,
            .move = MOVE_SURF, .moveType = TYPE_WATER,
        };
        struct DamageContext defense = {
            .battlerAtk = B_POSITION_OPPONENT_LEFT,
            .battlerDef = B_POSITION_PLAYER_LEFT,
            .move = MOVE_SURF, .moveType = TYPE_WATER,
        };
        u32 flags = gBattleTypeFlags;
        s32 boostedAttack = CalculateMoveDamage(&attack);
        s32 boostedDefense = CalculateMoveDamage(&defense);
        gBattleTypeFlags |= BATTLE_TYPE_BATTLE_TOWER;
        s32 towerAttack = CalculateMoveDamage(&attack);
        s32 towerDefense = CalculateMoveDamage(&defense);
        player->item = ITEM_NONE;
        s32 normalAttack = CalculateMoveDamage(&attack);
        s32 normalDefense = CalculateMoveDamage(&defense);
        player->item = ITEM_SOUL_DEW;
        gBattleTypeFlags = flags;
        EXPECT_EQ(towerAttack, boostedAttack);
        EXPECT_EQ(towerDefense, boostedDefense);
        EXPECT_GT(towerAttack, normalAttack);
        EXPECT_LT(towerDefense, normalDefense);
    }
}
