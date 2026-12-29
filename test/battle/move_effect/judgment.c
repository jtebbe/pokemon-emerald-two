#include "global.h"
#include "battle_tower.h"
#include "constants/battle_frontier_custom_mons.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Frontier Arceus uses Fairy and Ground Judgment with its respective Plates")
{
    u32 id, target;
    PARAMETRIZE { id = CUSTOM_FRONTIER_MON_ARCEUS_TAILWIND_SETTER; target = SPECIES_MACHAMP; }
    PARAMETRIZE { id = CUSTOM_FRONTIER_MON_ARCEUS_CALM_MIND; target = SPECIES_JOLTEON; }
    GIVEN {
        const struct TrainerMon *set = &gCustomBattleFrontierMons[id];
        ASSUME(set->moves[0] == MOVE_JUDGMENT);
        PLAYER(set->species) { Ability(set->ability); Item(set->heldItem); }
        OPPONENT(target);
    } WHEN {
        TURN { MOVE(player, MOVE_JUDGMENT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_JUDGMENT, player);
        MESSAGE("It's super effective!");
    }
}
