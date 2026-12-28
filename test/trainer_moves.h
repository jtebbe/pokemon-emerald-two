#ifndef GUARD_TEST_TRAINER_MOVES_H
#define GUARD_TEST_TRAINER_MOVES_H

#include "daycare.h"
#include "move.h"
#include "pokemon.h"

static inline bool32 TrainerCanLearnMove(u32 species, u32 move)
{
    if (species == SPECIES_SMEARGLE && !IsMoveSketchBanned(move))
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

#endif
