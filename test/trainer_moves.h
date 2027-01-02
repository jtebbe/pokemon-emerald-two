#ifndef GUARD_TEST_TRAINER_MOVES_H
#define GUARD_TEST_TRAINER_MOVES_H

#include "daycare.h"
#include "move.h"
#include "pokemon.h"
#include "constants/form_change_types.h"

static inline bool32 TrainerCanLearnMove(u32 species, u32 move)
{
    if (species == SPECIES_SMEARGLE && !IsMoveSketchBanned(move))
        return TRUE;

    // Some signature moves are offered on fusion, outside the level-up list.
    // Both parents share this table, so require the actual fused form.
    const struct Fusion *fusion = gFusionTablePointers[species];
    for (; fusion && fusion->fusionStorageIndex != FUSION_TERMINATOR; fusion++)
        if (fusion->fusingIntoMon == species && fusion->fusionMove != MOVE_NONE && fusion->fusionMove == move)
            return TRUE;

    // Appliance moves are taught by the Rotom Catalog, outside the learnsets.
    if ((species == SPECIES_ROTOM_HEAT && move == MOVE_OVERHEAT)
     || (species == SPECIES_ROTOM_WASH && move == MOVE_HYDRO_PUMP)
     || (species == SPECIES_ROTOM_FROST && move == MOVE_BLIZZARD)
     || (species == SPECIES_ROTOM_FAN && move == MOVE_AIR_SLASH)
     || (species == SPECIES_ROTOM_MOW && move == MOVE_LEAF_STORM))
        return TRUE;

    // Include later level-up moves and moves retained through evolution.
    for (; species != SPECIES_NONE; species = GetSpeciesPreEvolution(species))
    {
        const struct LevelUpMove *levelUp = GetSpeciesLevelUpLearnset(species);
        for (u32 i = 0; levelUp[i].move != LEVEL_UP_MOVE_END; i++)
            if (levelUp[i].move == move)
                return TRUE;
        if (CanLearnTeachableMove(species, move) || SpeciesCanLearnEggMove(species, move))
            return TRUE;
    }
    return FALSE;
}

// Check the evolved form's mechanics even though the party lists its base ability.
static inline bool32 TrainerHasMegaSynergy(const struct TrainerMon *mon)
{
    bool32 payoff = FALSE;
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = mon->moves[i];
        if (move == MOVE_NONE)
            continue;
        switch (mon->heldItem)
        {
        case ITEM_ABSOLITE_Z:
        case ITEM_BAXCALIBRITE:
            payoff |= IsSlicingMove(move);
            break;
        case ITEM_CHIMECHITE:
            payoff |= IsSoundMove(move) && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS;
            break;
        case ITEM_MEOWSTICITE:
            if (move == MOVE_FAKE_OUT)
                return FALSE;
            payoff |= move == MOVE_EXPANDING_FORCE;
            break;
        case ITEM_STARMINITE:
            if (move == MOVE_SKILL_SWAP)
                return FALSE;
            payoff |= GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL;
            break;
        case ITEM_FERALIGITE:
            payoff |= GetMoveType(move) == TYPE_NORMAL && GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL;
            break;
        case ITEM_STARAPTITE:
        case ITEM_CRABOMINITE:
            payoff |= move == MOVE_CLOSE_COMBAT || move == MOVE_ICE_HAMMER;
            break;
        case ITEM_VICTREEBELITE:
            payoff |= GetMoveType(move) == TYPE_POISON && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS;
            break;
        default:
            return TRUE;
        }
    }
    return payoff;
}

#endif
