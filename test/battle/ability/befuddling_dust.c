#include "global.h"
#include "test/battle.h"

TEST("Befuddling Dust is Mega Butterfree's ability and uses its custom base stats")
{
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseHP, 60);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseAttack, 45);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseDefense, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseSpAttack, 130);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseSpDefense, 100);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].baseSpeed, 80);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].abilities[0], ABILITY_BEFUDDLING_DUST);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].abilities[1], ABILITY_BEFUDDLING_DUST);
    EXPECT_EQ(gSpeciesInfo[SPECIES_BUTTERFREE_MEGA].abilities[2], ABILITY_BEFUDDLING_DUST);
}

SINGLE_BATTLE_TEST("Befuddling Dust inflicts poison, sleep, or paralysis after damage")
{
    u32 rng;
    u8 statusAnim;

    PARAMETRIZE { rng = 0; statusAnim = B_ANIM_STATUS_PSN; }
    PARAMETRIZE { rng = 1; statusAnim = B_ANIM_STATUS_SLP; }
    PARAMETRIZE { rng = 2; statusAnim = B_ANIM_STATUS_PRZ; }

    GIVEN {
        ASSUME(GetMovePower(MOVE_SWIFT) > 0);
        ASSUME(GetMoveCategory(MOVE_SWIFT) != DAMAGE_CATEGORY_STATUS);
        PLAYER(SPECIES_BUTTERFREE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT, WITH_RNG(RNG_BEFUDDLING_DUST, rng)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SWIFT, player);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_BEFUDDLING_DUST);
        MESSAGE("Butterfree scattered befuddling dust!");
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponent);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            STATUS_ICON(opponent, poison: TRUE);
        } else if (statusAnim == B_ANIM_STATUS_SLP) {
            STATUS_ICON(opponent, sleep: TRUE);
        } else {
            STATUS_ICON(opponent, paralysis: TRUE);
        }
    } THEN {
        if (statusAnim == B_ANIM_STATUS_PSN) {
            EXPECT(opponent->status1 & STATUS1_POISON);
        } else if (statusAnim == B_ANIM_STATUS_SLP) {
            EXPECT(opponent->status1 & STATUS1_SLEEP);
        } else {
            EXPECT(opponent->status1 & STATUS1_PARALYSIS);
        }
    }
}

SINGLE_BATTLE_TEST("Befuddling Dust selects only statuses the target is not immune to")
{
    u16 species;
    enum Ability ability;
    u8 statusAnim;

    PARAMETRIZE { species = SPECIES_ARBOK;  ability = ABILITY_LIMBER;   statusAnim = B_ANIM_STATUS_SLP; }
    PARAMETRIZE { species = SPECIES_ARBOK;  ability = ABILITY_INSOMNIA; statusAnim = B_ANIM_STATUS_PRZ; }
    PARAMETRIZE { species = SPECIES_RAICHU; ability = ABILITY_INSOMNIA; statusAnim = B_ANIM_STATUS_PSN; }

    GIVEN {
        WITH_CONFIG(CONFIG_PARALYZE_ELECTRIC, GEN_6);
        PLAYER(SPECIES_BUTTERFREE_MEGA);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT, WITH_RNG(RNG_BEFUDDLING_DUST, 0)); }
    } SCENE {
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_BEFUDDLING_DUST);
        MESSAGE("Butterfree scattered befuddling dust!");
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponent);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            STATUS_ICON(opponent, poison: TRUE);
        } else if (statusAnim == B_ANIM_STATUS_SLP) {
            STATUS_ICON(opponent, sleep: TRUE);
        } else {
            STATUS_ICON(opponent, paralysis: TRUE);
        }
    }
}

SINGLE_BATTLE_TEST("Befuddling Dust is blocked by Shield Dust and Covert Cloak")
{
    enum Ability ability;
    u16 item;

    PARAMETRIZE { ability = ABILITY_SHIELD_DUST; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_NONE;        item = ITEM_COVERT_CLOAK; }

    GIVEN {
        PLAYER(SPECIES_BUTTERFREE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Item(item); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_BEFUDDLING_DUST);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponent);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->status1, STATUS1_NONE);
    }
}

SINGLE_BATTLE_TEST("Befuddling Dust does not activate when no status can be inflicted")
{
    GIVEN {
        PLAYER(SPECIES_BUTTERFREE_MEGA);
        OPPONENT(SPECIES_WOBBUFFET) { Status1(STATUS1_BURN); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT); }
    } SCENE {
        HP_BAR(opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_BEFUDDLING_DUST);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PSN, opponent);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponent);
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponent);
        }
    } THEN {
        EXPECT(opponent->status1 & STATUS1_BURN);
    }
}
