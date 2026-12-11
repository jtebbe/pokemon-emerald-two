#include "global.h"
#include "data.h"
#include "test/battle.h"
#include "constants/opponents.h"

extern const struct Trainer gDemoTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT];

AI_DOUBLE_BATTLE_TEST("Audrey's Charizard and Enamorus reject harmful attacks on their ally")
{
    enum Species species;
    enum Move move;
    PARAMETRIZE { species = SPECIES_CHARIZARD; move = MOVE_WEATHER_BALL; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; move = MOVE_SOLAR_BEAM; }
    PARAMETRIZE { species = SPECIES_ENAMORUS_INCARNATE; move = MOVE_HARSH_ZEPHYR; }
    PARAMETRIZE { species = SPECIES_ENAMORUS_INCARNATE; move = MOVE_MOONBLAST; }
    PARAMETRIZE { species = SPECIES_ENAMORUS_INCARNATE; move = MOVE_GRASS_KNOT; }

    GIVEN {
        AI_FLAGS(gDemoTrainers[DIFFICULTY_NORMAL][TRAINER_AUDREY].aiFlags);
        // Exercise Fire-type Weather Ball as well as normal damaging attacks.
        PLAYER(SPECIES_TORKOAL) { Ability(ABILITY_DROUGHT); HP(3000); MaxHP(3000); }
        PLAYER(SPECIES_WOBBUFFET) { HP(3000); MaxHP(3000); }
        OPPONENT(species) {
            Item(species == SPECIES_CHARIZARD ? ITEM_CHARIZARDITE_Y : ITEM_ASSAULT_VEST);
            Ability(species == SPECIES_CHARIZARD ? ABILITY_BLAZE : ABILITY_CONTRARY);
            Moves(move);
        }
        OPPONENT(SPECIES_HOUNDOOM) {
            Item(ITEM_APEX_METEORITE);
            Moves(MOVE_VOID_BLAST, MOVE_HEAT_WAVE, MOVE_PROTECT, MOVE_NASTY_PLOT);
        }
    } WHEN {
        TURN { SCORE_LT_VAL(opponentLeft, move, AI_SCORE_DEFAULT, target: opponentRight); }
    }
}
