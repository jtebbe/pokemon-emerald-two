#include "global.h"
#include "item.h"
#include "pokemon.h"
#include "test/test.h"

TEST("Species and forms default to no Apex ability unless explicitly assigned")
{
    for (enum Species species = SPECIES_NONE; species < NUM_SPECIES; species++)
    {
        enum Ability expected = ABILITY_NONE;
        if (species == SPECIES_BULBASAUR || species == SPECIES_IVYSAUR || species == SPECIES_VENUSAUR || species == SPECIES_VENUSAUR_MEGA)
            expected = ABILITY_ROOTBOUND;
        else if (species == SPECIES_CHARMANDER || species == SPECIES_CHARMELEON || species == SPECIES_CHARIZARD
              || species == SPECIES_CHARIZARD_MEGA_X || species == SPECIES_CHARIZARD_MEGA_Y)
            expected = ABILITY_BLAZING_GLORY;
        else if (species == SPECIES_DIALGA || species == SPECIES_DIALGA_ORIGIN)
            expected = ABILITY_TIME_DOMINUS;
        else if (species == SPECIES_CELEBI)
            expected = ABILITY_ILEX_WHIMSY;
        else if (species == SPECIES_GIRATINA_ALTERED || species == SPECIES_GIRATINA_ORIGIN)
            expected = ABILITY_DISTORTION;
        else if (species == SPECIES_PALKIA || species == SPECIES_PALKIA_ORIGIN)
            expected = ABILITY_SPACE_DOMINUS;
        else if (species == SPECIES_ARCEUS_NORMAL || (species >= SPECIES_ARCEUS_FIGHTING && species <= SPECIES_ARCEUS_FAIRY))
            expected = ABILITY_OMNIPOTENCE;
        if (species == SPECIES_UNOWN || (species >= SPECIES_UNOWN_B && species <= SPECIES_UNOWN_QUESTION)
         || species == SPECIES_UNOWN_LEXICON)
            expected = ABILITY_LEGACY_LEXICON;
        switch (species)
        {
        case SPECIES_TURTWIG:
        case SPECIES_GROTLE:
        case SPECIES_TORTERRA:
            expected = ABILITY_GENTLE_GIANT;
            break;
        case SPECIES_CHIMCHAR:
        case SPECIES_MONFERNO:
        case SPECIES_INFERNAPE:
            expected = ABILITY_BLAZING_TRICKSTER;
            break;
        case SPECIES_PIPLUP:
        case SPECIES_PRINPLUP:
        case SPECIES_EMPOLEON:
            expected = ABILITY_ICY_EMPEROR;
            break;
        case SPECIES_SNOVER:
        case SPECIES_ABOMASNOW:
        case SPECIES_ABOMASNOW_MEGA:
            expected = ABILITY_WINTERS_CARESS;
            break;
        case SPECIES_LUNATONE:
            expected = ABILITY_LUNAR_MAGIC;
            break;
        case SPECIES_SOLROCK:
            expected = ABILITY_SOLAR_PULL;
            break;
        case SPECIES_BARBOACH:
        case SPECIES_WHISCASH:
            expected = ABILITY_PONDSHAKER;
            break;
        case SPECIES_CORPHISH:
        case SPECIES_CRAWDAUNT:
            expected = ABILITY_CLAW_BASHER;
            break;
        case SPECIES_BALTOY:
        case SPECIES_CLAYDOL:
            expected = ABILITY_ANCIENT_EFFIGY;
            break;
        case SPECIES_LILEEP:
        case SPECIES_CRADILY:
            expected = ABILITY_IMMOBILE_FEEDER;
            break;
        case SPECIES_ANORITH:
        case SPECIES_ARMALDO:
            expected = ABILITY_PRIMAL_PREDATOR;
            break;
        case SPECIES_FEEBAS:
            expected = ABILITY_DREAMS_OF_BEAUTY;
            break;
        case SPECIES_MILOTIC:
            expected = ABILITY_OTHERWORDLY;
            break;
        case SPECIES_TORKOAL:
            expected = ABILITY_FAN_THE_FLAMES;
            break;
        case SPECIES_SPOINK:
        case SPECIES_GRUMPIG:
            expected = ABILITY_PEARL_POWER;
            break;
        case SPECIES_SPINDA:
            expected = ABILITY_DIZZYING_DANCE;
            break;
        case SPECIES_TRAPINCH:
            expected = ABILITY_SAND_TRAP;
            break;
        case SPECIES_VIBRAVA:
        case SPECIES_FLYGON:
            expected = ABILITY_SONIC_SANDRIDER;
            break;
        case SPECIES_CACNEA:
        case SPECIES_CACTURNE:
            expected = ABILITY_SANDSTALKER;
            break;
        case SPECIES_SWABLU:
        case SPECIES_ALTARIA:
        case SPECIES_ALTARIA_MEGA:
            expected = ABILITY_LIVING_CLOUD;
            break;
        case SPECIES_ZANGOOSE:
            expected = ABILITY_RIP_AND_TEAR;
            break;
        case SPECIES_SEVIPER:
            expected = ABILITY_NEUROTOXIC;
            break;
        case SPECIES_VOLBEAT:
            expected = ABILITY_SHINING_SIGNAL;
            break;
        case SPECIES_ILLUMISE:
            expected = ABILITY_STIM_SCENT;
            break;
        case SPECIES_BUDEW:
        case SPECIES_ROSELIA:
        case SPECIES_ROSERADE:
            expected = ABILITY_THORNS_EMBRACE;
            break;
        case SPECIES_GULPIN:
        case SPECIES_SWALOT:
            expected = ABILITY_TOXIC_GLUTTON;
            break;
        case SPECIES_CARVANHA:
        case SPECIES_SHARPEDO:
        case SPECIES_SHARPEDO_MEGA:
            expected = ABILITY_RAPID_N_RASH;
            break;
        case SPECIES_WAILMER:
        case SPECIES_WAILORD:
            expected = ABILITY_LORD_OF_THE_SEA;
            break;
        case SPECIES_NUMEL:
        case SPECIES_CAMERUPT:
        case SPECIES_CAMERUPT_MEGA:
            expected = ABILITY_BLAZING_CALDERA;
            break;
        case SPECIES_SKITTY:
        case SPECIES_DELCATTY:
            expected = ABILITY_LAP_OF_LUXURY;
            break;
        case SPECIES_SABLEYE:
        case SPECIES_SABLEYE_MEGA:
            expected = ABILITY_GEM_GREMLIN;
            break;
        case SPECIES_MAWILE:
        case SPECIES_MAWILE_MEGA:
            expected = ABILITY_TRAPJAW;
            break;
        case SPECIES_ARON:
        case SPECIES_LAIRON:
        case SPECIES_AGGRON:
        case SPECIES_AGGRON_MEGA:
            expected = ABILITY_ARMORED_TITAN;
            break;
        case SPECIES_MEDITITE:
        case SPECIES_MEDICHAM:
        case SPECIES_MEDICHAM_MEGA:
            expected = ABILITY_ASCENSION;
            break;
        case SPECIES_ELECTRIKE:
        case SPECIES_MANECTRIC:
        case SPECIES_MANECTRIC_MEGA:
            expected = ABILITY_AMPED_UP;
            break;
        case SPECIES_PLUSLE:
            expected = ABILITY_TRUE_ANODE;
            break;
        case SPECIES_MINUN:
            expected = ABILITY_TRUE_CATHODE;
            break;
        case SPECIES_NINCADA:
            expected = ABILITY_CONSTANT_MOLT;
            break;
        case SPECIES_SHEDINJA:
            expected = ABILITY_SACRED_GUARD;
            break;
        case SPECIES_NINJASK:
            expected = ABILITY_HYPERSONIC_WINGS;
            break;
        case SPECIES_WHISMUR:
        case SPECIES_LOUDRED:
        case SPECIES_EXPLOUD:
            expected = ABILITY_REVERBERATION;
            break;
        case SPECIES_MAKUHITA:
        case SPECIES_HARIYAMA:
            expected = ABILITY_SUMO_STRIKES;
            break;
        case SPECIES_NOSEPASS:
        case SPECIES_PROBOPASS:
            expected = ABILITY_SNOT_ROCKS;
            break;
        case SPECIES_RALTS:
        case SPECIES_KIRLIA:
        case SPECIES_GARDEVOIR:
        case SPECIES_GARDEVOIR_MEGA:
            expected = ABILITY_PROTECTIVE_POWER;
            break;
        case SPECIES_GALLADE:
        case SPECIES_GALLADE_MEGA:
            expected = ABILITY_GALLANT_GUARDIAN;
            break;
        case SPECIES_SURSKIT:
        case SPECIES_MASQUERAIN:
            expected = ABILITY_SWIFT_SKITTER;
            break;
        case SPECIES_SHROOMISH:
        case SPECIES_BRELOOM:
            expected = ABILITY_BLOOM_BOXER;
            break;
        case SPECIES_SLAKOTH:
        case SPECIES_SLAKING:
            expected = ABILITY_SIESTA_STRENGTH;
            break;
        case SPECIES_VIGOROTH:
            expected = ABILITY_HYPERENERGETIC;
            break;
        case SPECIES_LOTAD:
        case SPECIES_LOMBRE:
        case SPECIES_LUDICOLO:
            expected = ABILITY_AQUA_ARTISTE;
            break;
        case SPECIES_SEEDOT:
        case SPECIES_NUZLEAF:
        case SPECIES_SHIFTRY:
            expected = ABILITY_CANOPYS_SHADOW;
            break;
        case SPECIES_TAILLOW:
        case SPECIES_SWELLOW:
            expected = ABILITY_DIVE_BOMBER;
            break;
        case SPECIES_WINGULL:
        case SPECIES_PELIPPER:
            expected = ABILITY_GULP_UP;
            break;
        case SPECIES_ZIGZAGOON:
        case SPECIES_LINOONE:
            expected = ABILITY_SLIPSTREAM;
            break;
        case SPECIES_ZIGZAGOON_GALAR:
        case SPECIES_LINOONE_GALAR:
        case SPECIES_OBSTAGOON:
            expected = ABILITY_RAGEBAITER;
            break;
        case SPECIES_WURMPLE:
            expected = ABILITY_SILK_SPRAYER;
            break;
        case SPECIES_SILCOON:
        case SPECIES_CASCOON:
            expected = ABILITY_SILK_SHIELD;
            break;
        case SPECIES_BEAUTIFLY:
            expected = ABILITY_NECTAR_HOARDER;
            break;
        case SPECIES_DUSTOX:
            expected = ABILITY_TOXIC_DUST;
            break;
        case SPECIES_POOCHYENA:
        case SPECIES_MIGHTYENA:
            expected = ABILITY_FEROCIOUS_FANGS;
            break;
        case SPECIES_TREECKO:
        case SPECIES_GROVYLE:
        case SPECIES_SCEPTILE:
        case SPECIES_SCEPTILE_MEGA:
            expected = ABILITY_AFTERIMAGE_SLASH;
            break;
        case SPECIES_TORCHIC:
        case SPECIES_COMBUSKEN:
        case SPECIES_BLAZIKEN:
        case SPECIES_BLAZIKEN_MEGA:
            expected = ABILITY_CLAWS_ABLAZE;
            break;
        case SPECIES_MUDKIP:
        case SPECIES_MARSHTOMP:
        case SPECIES_SWAMPERT:
        case SPECIES_SWAMPERT_MEGA:
            expected = ABILITY_BOULDER_BREAKER;
            break;
        case SPECIES_RAIKOU:
            expected = ABILITY_THUNDER_RUNNER;
            break;
        case SPECIES_ENTEI:
            expected = ABILITY_ERUPTION_HERALD;
            break;
        case SPECIES_SUICUNE:
            expected = ABILITY_PURIFYING_NOMAD;
            break;
        case SPECIES_LARVITAR:
        case SPECIES_PUPITAR:
        case SPECIES_TYRANITAR:
        case SPECIES_TYRANITAR_MEGA:
            expected = ABILITY_MOUNTAIN_TITAN;
            break;
        case SPECIES_LUGIA:
            expected = ABILITY_40_DAY_STORM;
            break;
        case SPECIES_HO_OH:
            expected = ABILITY_GOLDEN_RAINBOW;
            break;
        case SPECIES_DELIBIRD:
            expected = ABILITY_NAUGHTY_OR_NICE;
            break;
        case SPECIES_MANTYKE:
        case SPECIES_MANTINE:
            expected = ABILITY_GRACEFUL_GLIDE;
            break;
        case SPECIES_SKARMORY:
        case SPECIES_SKARMORY_MEGA:
            expected = ABILITY_BLADED_WINGS;
            break;
        case SPECIES_HOUNDOUR:
        case SPECIES_HOUNDOOM:
        case SPECIES_HOUNDOOM_MEGA:
            expected = ABILITY_EMBLAZENED;
            break;
        case SPECIES_PHANPY:
        case SPECIES_DONPHAN:
            expected = ABILITY_UNSTOPPABLE_ROLL;
            break;
        case SPECIES_STANTLER:
        case SPECIES_WYRDEER:
            expected = ABILITY_FOREST_WEIRDING;
            break;
        case SPECIES_SMEARGLE:
            expected = ABILITY_COPYRIGHT_FRAUD;
            break;
        case SPECIES_MILTANK:
            expected = ABILITY_LON_LON_BRED;
            break;
        case SPECIES_SWINUB:
        case SPECIES_PILOSWINE:
        case SPECIES_MAMOSWINE:
            expected = ABILITY_ANCIENT_WOOL;
            break;
        case SPECIES_CORSOLA:
            expected = ABILITY_ALGAE_ADDICTION;
            break;
        case SPECIES_CORSOLA_GALAR:
        case SPECIES_CURSOLA:
            expected = ABILITY_ECOCOLLAPSE;
            break;
        case SPECIES_REMORAID:
            expected = ABILITY_CLEANING_STATION;
            break;
        case SPECIES_OCTILLERY:
            expected = ABILITY_OCTOCANNON;
            break;
        case SPECIES_TEDDIURSA:
        case SPECIES_URSARING:
        case SPECIES_URSALUNA:
            expected = ABILITY_BEAR_NECESSITIES;
            break;
        case SPECIES_URSALUNA_BLOODMOON:
            expected = ABILITY_LUNAR_REVIVAL;
            break;
        case SPECIES_DUNSPARCE:
        case SPECIES_DUDUNSPARCE_TWO_SEGMENT:
        case SPECIES_DUDUNSPARCE_THREE_SEGMENT:
            expected = ABILITY_GIGA_DRILL_BREAK;
            break;
        case SPECIES_GLIGAR:
        case SPECIES_GLISCOR:
            expected = ABILITY_FANGS_FROM_ABOVE;
            break;
        case SPECIES_SNUBBULL:
        case SPECIES_GRANBULL:
            expected = ABILITY_SCAREDY_MAW;
            break;
        case SPECIES_QWILFISH:
            expected = ABILITY_PRICKLY_DEFENSE;
            break;
        case SPECIES_QWILFISH_HISUI:
        case SPECIES_OVERQWIL:
            expected = ABILITY_BARBED_STRIKES;
            break;
        case SPECIES_SHUCKLE:
            expected = ABILITY_FORTIFICATION;
            break;
        case SPECIES_HERACROSS:
        case SPECIES_HERACROSS_MEGA:
            expected = ABILITY_HORN_LAUNCH;
            break;
        case SPECIES_SNEASEL:
        case SPECIES_WEAVILE:
            expected = ABILITY_ICY_ASSASSIN;
            break;
        case SPECIES_SNEASEL_HISUI:
        case SPECIES_SNEASLER:
            expected = ABILITY_HIGHLANDER;
            break;
        case SPECIES_SLUGMA:
        case SPECIES_MAGCARGO:
            expected = ABILITY_MAGMA_18000F;
            break;
        case SPECIES_MURKROW:
        case SPECIES_HONCHKROW:
            expected = ABILITY_DA_DONS_TAX;
            break;
        case SPECIES_MISDREAVUS:
        case SPECIES_MISMAGIUS:
            expected = ABILITY_UMBRAL_WITCH;
            break;
        case SPECIES_WYNAUT:
        case SPECIES_WOBBUFFET:
            expected = ABILITY_VERY_PUNCHABLE;
            break;
        case SPECIES_GIRAFARIG:
        case SPECIES_FARIGIRAF:
            expected = ABILITY_PSYSYNC;
            break;
        case SPECIES_PINECO:
            expected = ABILITY_HIGHLY_FLAMMABLE;
            break;
        case SPECIES_FORRETRESS:
            expected = ABILITY_RETURN_FIRE;
            break;
        case SPECIES_HOPPIP:
        case SPECIES_SKIPLOOM:
        case SPECIES_JUMPLUFF:
            expected = ABILITY_WINDBORNE;
            break;
        case SPECIES_AIPOM:
        case SPECIES_AMBIPOM:
            expected = ABILITY_MONKEY_BUSINESS;
            break;
        case SPECIES_SUNKERN:
        case SPECIES_SUNFLORA:
            expected = ABILITY_SOL_STRENGTH;
            break;
        case SPECIES_YANMA:
        case SPECIES_YANMEGA:
            expected = ABILITY_OMNIMOVEMENT;
            break;
        case SPECIES_WOOPER:
        case SPECIES_QUAGSIRE:
            expected = ABILITY_NO_THOUGHTS;
            break;
        case SPECIES_WOOPER_PALDEA:
        case SPECIES_CLODSIRE:
            expected = ABILITY_MUD_WALLOWING;
            break;
        case SPECIES_TOGEPI:
            expected = ABILITY_LUCKY_LIL_EGG;
            break;
        case SPECIES_TOGETIC:
        case SPECIES_TOGEKISS:
            expected = ABILITY_SERENE_SKIES;
            break;
        case SPECIES_NATU:
        case SPECIES_XATU:
            expected = ABILITY_GAZE_BEYOND;
            break;
        case SPECIES_MAREEP:
        case SPECIES_FLAAFFY:
        case SPECIES_AMPHAROS:
            expected = ABILITY_FURCHARGED;
            break;
        case SPECIES_AZURILL:
        case SPECIES_MARILL:
        case SPECIES_AZUMARILL:
            expected = ABILITY_HYPERBUOYANT;
            break;
        case SPECIES_BONSLY:
        case SPECIES_SUDOWOODO:
            expected = ABILITY_ACTUALLY_A_TREE;
            break;
        case SPECIES_CHIKORITA:
        case SPECIES_BAYLEEF:
        case SPECIES_MEGANIUM:
            expected = ABILITY_FLORAL_HEALING;
            break;
        case SPECIES_CYNDAQUIL:
        case SPECIES_QUILAVA:
        case SPECIES_TYPHLOSION:
            expected = ABILITY_VOLCANISM;
            break;
        case SPECIES_TYPHLOSION_HISUI:
            expected = ABILITY_SOULSCORCHER;
            break;
        case SPECIES_TOTODILE:
        case SPECIES_CROCONAW:
        case SPECIES_FERALIGATR:
            expected = ABILITY_SCALY_SCRAPPER;
            break;
        case SPECIES_SENTRET:
        case SPECIES_FURRET:
            expected = ABILITY_SPEEDY_SENTRY;
            break;
        case SPECIES_HOOTHOOT:
        case SPECIES_NOCTOWL:
            expected = ABILITY_DARKENED_SKIES;
            break;
        case SPECIES_LEDYBA:
        case SPECIES_LEDIAN:
            expected = ABILITY_PEOPLES_CHAMP;
            break;
        case SPECIES_SPINARAK:
        case SPECIES_ARIADOS:
            expected = ABILITY_MALIGNED_THREADS;
            break;
        case SPECIES_CHINCHOU:
        case SPECIES_LANTURN:
            expected = ABILITY_ABYSSAL_SHOCK;
            break;
        case SPECIES_VOLTORB:
        case SPECIES_ELECTRODE:
            expected = ABILITY_I_CHOOSE_YOU;
            break;
        case SPECIES_VOLTORB_HISUI:
        case SPECIES_ELECTRODE_HISUI:
            expected = ABILITY_AMPED_BLOOM;
            break;
        case SPECIES_EXEGGCUTE:
        case SPECIES_EXEGGUTOR:
            expected = ABILITY_GREAT_MINDS;
            break;
        case SPECIES_EXEGGUTOR_ALOLA:
            expected = ABILITY_GRAVITY_FALLS;
            break;
        case SPECIES_CUBONE:
        case SPECIES_MAROWAK:
            expected = ABILITY_BONE_COLLECTOR;
            break;
        case SPECIES_MAROWAK_ALOLA:
            expected = ABILITY_SHADOW_DANCER;
            break;
        case SPECIES_TYROGUE:
            expected = ABILITY_TRAINING_PUPIL;
            break;
        case SPECIES_HITMONLEE:
            expected = ABILITY_KICKING_MASTER;
            break;
        case SPECIES_HITMONCHAN:
            expected = ABILITY_PUNCHING_MASTER;
            break;
        case SPECIES_HITMONTOP:
            expected = ABILITY_BALANCE_MASTER;
            break;
        case SPECIES_LICKITUNG:
        case SPECIES_LICKILICKY:
            expected = ABILITY_TONGUE_LASH;
            break;
        case SPECIES_KOFFING:
        case SPECIES_WEEZING:
            expected = ABILITY_NOXIOUS_CLOUD;
            break;
        case SPECIES_WEEZING_GALAR:
            expected = ABILITY_AIR_PURIFIER;
            break;
        case SPECIES_RHYHORN:
        case SPECIES_RHYDON:
        case SPECIES_RHYPERIOR:
            expected = ABILITY_ROCKY_CARAPACE;
            break;
        case SPECIES_HAPPINY:
        case SPECIES_CHANSEY:
        case SPECIES_BLISSEY:
            expected = ABILITY_PURE_BLISS;
            break;
        case SPECIES_TANGELA:
        case SPECIES_TANGROWTH:
            expected = ABILITY_TANGLEVINES;
            break;
        case SPECIES_KANGASKHAN:
        case SPECIES_KANGASKHAN_MEGA:
            expected = ABILITY_DOUBLE_TEAMING;
            break;
        case SPECIES_HORSEA:
        case SPECIES_SEADRA:
        case SPECIES_KINGDRA:
            expected = ABILITY_TIDAL_RULER;
            break;
        case SPECIES_GOLDEEN:
        case SPECIES_SEAKING:
            expected = ABILITY_PIERCING_HORN;
            break;
        case SPECIES_STARYU:
        case SPECIES_STARMIE:
        case SPECIES_STARMIE_MEGA:
            expected = ABILITY_UNKNOWN_ORIGIN;
            break;
        case SPECIES_MIME_JR:
        case SPECIES_MR_MIME:
            expected = ABILITY_MIME_BOX;
            break;
        case SPECIES_MR_MIME_GALAR:
        case SPECIES_MR_RIME:
            expected = ABILITY_YAOI_ON_ICE;
            break;
        case SPECIES_SCYTHER:
        case SPECIES_SCIZOR:
        case SPECIES_SCIZOR_MEGA:
        case SPECIES_KLEAVOR:
            expected = ABILITY_DECAPITATOR;
            break;
        case SPECIES_SMOOCHUM:
        case SPECIES_JYNX:
            expected = ABILITY_SNOW_SIREN;
            break;
        case SPECIES_ELEKID:
        case SPECIES_ELECTABUZZ:
        case SPECIES_ELECTIVIRE:
            expected = ABILITY_FULLY_CHARGED;
            break;
        case SPECIES_MAGBY:
        case SPECIES_MAGMAR:
        case SPECIES_MAGMORTAR:
            expected = ABILITY_SCORCHING_BLAST;
            break;
        case SPECIES_PINSIR:
        case SPECIES_PINSIR_MEGA:
            expected = ABILITY_SPIKY_GRIP;
            break;
        case SPECIES_TAUROS:
        case SPECIES_TAUROS_PALDEA_COMBAT:
            expected = ABILITY_FURIOUS_CHARGE;
            break;
        case SPECIES_TAUROS_PALDEA_BLAZE:
            expected = ABILITY_BLAZE_HERITAGE;
            break;
        case SPECIES_TAUROS_PALDEA_AQUA:
            expected = ABILITY_AQUA_HERITAGE;
            break;
        case SPECIES_MAGIKARP:
            expected = ABILITY_SACRIFICIAL_CARP;
            break;
        case SPECIES_GYARADOS:
        case SPECIES_GYARADOS_MEGA:
            expected = ABILITY_MINDLESS_RAMPAGE;
            break;
        case SPECIES_LAPRAS:
        case SPECIES_LAPRAS_MEGA:
            expected = ABILITY_SEA_GUARDIAN;
            break;
        case SPECIES_DITTO:
            expected = ABILITY_TRUE_ADAPTATION;
            break;
        case SPECIES_PORYGON:
        case SPECIES_PORYGON2:
        case SPECIES_PORYGON_Z:
            expected = ABILITY_ENIGMA_CODE;
            break;
        case SPECIES_OMANYTE:
        case SPECIES_OMASTAR:
            expected = ABILITY_ANCIENT_HELIX;
            break;
        case SPECIES_KABUTO:
        case SPECIES_KABUTOPS:
            expected = ABILITY_HONED_HUNTER;
            break;
        case SPECIES_AERODACTYL:
        case SPECIES_AERODACTYL_MEGA:
            expected = ABILITY_AERIAL_TERROR;
            break;
        case SPECIES_SNORLAX:
        case SPECIES_SNORLAX_MEGA:
            expected = ABILITY_HANGER_ATTACK;
            break;
        case SPECIES_ARTICUNO:
            expected = ABILITY_ICEBORN;
            break;
        case SPECIES_ARTICUNO_GALAR:
            expected = ABILITY_FRIGID_STARE;
            break;
        case SPECIES_ZAPDOS:
            expected = ABILITY_SHOCKBORN;
            break;
        case SPECIES_ZAPDOS_GALAR:
            expected = ABILITY_RAPID_RUNNER;
            break;
        case SPECIES_MOLTRES:
            expected = ABILITY_FLAMEBORN;
            break;
        case SPECIES_MOLTRES_GALAR:
            expected = ABILITY_BLACKENED_WINGS;
            break;
        case SPECIES_DRATINI:
        case SPECIES_DRAGONAIR:
        case SPECIES_DRAGONITE:
        case SPECIES_DRAGONITE_MEGA:
            expected = ABILITY_GENTLE_SOUL;
            break;
        case SPECIES_MEWTWO:
        case SPECIES_MEWTWO_MEGA_X:
        case SPECIES_MEWTWO_MEGA_Y:
            expected = ABILITY_OVERWHELM;
            break;
        case SPECIES_MEW:
            expected = ABILITY_MUTUAL_ORIGIN;
            break;
        case SPECIES_EEVEE:
            expected = ABILITY_MULTIVOLVE;
            break;
        case SPECIES_JOLTEON:
            expected = ABILITY_HIGH_VOLTAGE;
            break;
        case SPECIES_VAPOREON:
            expected = ABILITY_AQUATIC_FORM;
            break;
        case SPECIES_FLAREON:
            expected = ABILITY_INNER_FURNACE;
            break;
        case SPECIES_LEAFEON:
            expected = ABILITY_PHOTOSYNTHETIC;
            break;
        case SPECIES_GLACEON:
            expected = ABILITY_FROSTED_FUR;
            break;
        case SPECIES_ESPEON:
            expected = ABILITY_PREDICTIVE_MIND;
            break;
        case SPECIES_UMBREON:
            expected = ABILITY_UMBRAL_THIRST;
            break;
        case SPECIES_SYLVEON:
            expected = ABILITY_RAINBOW_SKIES;
            break;
        case SPECIES_DROWZEE:
        case SPECIES_HYPNO:
            expected = ABILITY_HYPNOTIST;
            break;
        case SPECIES_KRABBY:
        case SPECIES_KINGLER:
        case SPECIES_KINGLER_MEGA:
            expected = ABILITY_BIG_MEATY_CLAWS;
            break;
        case SPECIES_ONIX:
        case SPECIES_STEELIX:
        case SPECIES_STEELIX_MEGA:
            expected = ABILITY_WEIGHTED_ASSAULT;
            break;
        case SPECIES_GASTLY:
        case SPECIES_HAUNTER:
        case SPECIES_GENGAR:
        case SPECIES_GENGAR_MEGA:
            expected = ABILITY_EVIL_TRICKSTER;
            break;
        case SPECIES_SHELLDER:
        case SPECIES_CLOYSTER:
            expected = ABILITY_SHELL_BURST;
            break;
        case SPECIES_GRIMER_ALOLA:
        case SPECIES_MUK_ALOLA:
            expected = ABILITY_CHEMICAL_ODDITY;
            break;
        case SPECIES_GRIMER:
        case SPECIES_MUK:
            expected = ABILITY_SICKENING_STENCH;
            break;
        case SPECIES_SEEL:
        case SPECIES_DEWGONG:
            expected = ABILITY_ADAPTIVE_BUILD;
            break;
        case SPECIES_DODUO:
        case SPECIES_DODRIO:
            expected = ABILITY_ROADRUNNIN;
            break;
        case SPECIES_FARFETCHD:
            expected = ABILITY_LEEK_MASTER;
            break;
        case SPECIES_FARFETCHD_GALAR:
        case SPECIES_SIRFETCHD:
            expected = ABILITY_NOBLESSE_OBLIGE;
            break;
        case SPECIES_MAGNEMITE:
        case SPECIES_MAGNETON:
        case SPECIES_MAGNEZONE:
            expected = ABILITY_MAGLEV_POLARITY;
            break;
        case SPECIES_SLOWPOKE_GALAR:
        case SPECIES_SLOWBRO_GALAR:
            expected = ABILITY_SPICED_DREAMS;
            break;
        case SPECIES_SLOWKING:
            expected = ABILITY_SEA_HERALD;
            break;
        case SPECIES_SLOWKING_GALAR:
            expected = ABILITY_VOODOO_STRENGTH;
            break;
        case SPECIES_CASTFORM_NORMAL:
        case SPECIES_CASTFORM_SUNNY:
        case SPECIES_CASTFORM_RAINY:
        case SPECIES_CASTFORM_SNOWY:
            expected = ABILITY_FICKLE_FORECASTS;
            break;
        case SPECIES_KECLEON:
            expected = ABILITY_HIGHLY_ADAPTIVE;
            break;
        case SPECIES_FROSLASS:
        case SPECIES_FROSLASS_MEGA:
            expected = ABILITY_FROSTFELT_HATRED;
            break;
        case SPECIES_SLOWPOKE:
        case SPECIES_SLOWBRO:
        case SPECIES_SLOWBRO_MEGA:
            expected = ABILITY_TOTAL_ZEN;
            break;
        case SPECIES_PONYTA:
        case SPECIES_RAPIDASH:
            expected = ABILITY_BLAZING_RUSH;
            break;
        case SPECIES_PONYTA_GALAR:
        case SPECIES_RAPIDASH_GALAR:
            expected = ABILITY_RAINBOW_RIDER;
            break;
        case SPECIES_SQUIRTLE:
        case SPECIES_WARTORTLE:
        case SPECIES_BLASTOISE:
        case SPECIES_BLASTOISE_MEGA:
            expected = ABILITY_SHELL_INVERSION;
            break;
        case SPECIES_CATERPIE:
        case SPECIES_METAPOD:
        case SPECIES_WEEDLE:
        case SPECIES_KAKUNA:
            expected = ABILITY_STICKY_SPRAY;
            break;
        case SPECIES_BUTTERFREE:
        case SPECIES_BUTTERFREE_MEGA:
            expected = ABILITY_PSISIGHT;
            break;
        case SPECIES_BEEDRILL:
        case SPECIES_BEEDRILL_MEGA:
            expected = ABILITY_VICIOUS_STINGS;
            break;
        case SPECIES_PIDGEY:
        case SPECIES_PIDGEOTTO:
        case SPECIES_PIDGEOT:
        case SPECIES_PIDGEOT_MEGA:
            expected = ABILITY_MACH_FLIGHT;
            break;
        case SPECIES_RATTATA:
        case SPECIES_RATICATE:
            expected = ABILITY_GNASHING_TEETH;
            break;
        case SPECIES_RATTATA_ALOLA:
        case SPECIES_RATICATE_ALOLA:
        case SPECIES_RATICATE_ALOLA_TOTEM:
            expected = ABILITY_INFINITE_STASH;
            break;
        case SPECIES_SPEAROW:
        case SPECIES_FEAROW:
            expected = ABILITY_PIERCING_BEAK;
            break;
        case SPECIES_ARBOK:
            expected = ABILITY_SERPENTS_RETORT;
            break;
        case SPECIES_PICHU:
        case SPECIES_PICHU_SPIKY_EARED:
        case SPECIES_PIKACHU:
        case SPECIES_PIKACHU_COSPLAY:
        case SPECIES_PIKACHU_ROCK_STAR:
        case SPECIES_PIKACHU_BELLE:
        case SPECIES_PIKACHU_POP_STAR:
        case SPECIES_PIKACHU_PHD:
        case SPECIES_PIKACHU_LIBRE:
        case SPECIES_PIKACHU_ORIGINAL:
        case SPECIES_PIKACHU_HOENN:
        case SPECIES_PIKACHU_SINNOH:
        case SPECIES_PIKACHU_UNOVA:
        case SPECIES_PIKACHU_KALOS:
        case SPECIES_PIKACHU_ALOLA:
        case SPECIES_PIKACHU_PARTNER:
        case SPECIES_PIKACHU_WORLD:
        case SPECIES_PIKACHU_STARTER:
        case SPECIES_RAICHU:
        case SPECIES_RAICHU_MEGA_X:
        case SPECIES_RAICHU_MEGA_Y:
            expected = ABILITY_PEAK_VOLTAGE;
            break;
        case SPECIES_SANDSHREW:
        case SPECIES_SANDSLASH:
            expected = ABILITY_DUST_TO_DUST;
            break;
        case SPECIES_SANDSHREW_ALOLA:
        case SPECIES_SANDSLASH_ALOLA:
            expected = ABILITY_FROZEN_SHRAPNEL;
            break;
        case SPECIES_NIDORAN_F:
        case SPECIES_NIDORINA:
        case SPECIES_NIDOQUEEN:
            expected = ABILITY_EARTHEN_MOTHER;
            break;
        case SPECIES_NIDORAN_M:
        case SPECIES_NIDORINO:
        case SPECIES_NIDOKING:
            expected = ABILITY_BATTLE_KING;
            break;
        case SPECIES_CLEFFA:
        case SPECIES_CLEFAIRY:
        case SPECIES_CLEFABLE:
        case SPECIES_CLEFABLE_MEGA:
            expected = ABILITY_MOON_ATTUNED;
            break;
        case SPECIES_VULPIX:
        case SPECIES_NINETALES:
            expected = ABILITY_NINE_TAIL_LEGEND;
            break;
        case SPECIES_VULPIX_ALOLA:
        case SPECIES_NINETALES_ALOLA:
            expected = ABILITY_AURORAL_HERALD;
            break;
        case SPECIES_IGGLYBUFF:
        case SPECIES_JIGGLYPUFF:
        case SPECIES_WIGGLYTUFF:
            expected = ABILITY_LULLING_MELODIES;
            break;
        case SPECIES_POLITOED:
            expected = ABILITY_DROPS_OF_GOD;
            break;
        case SPECIES_TENTACOOL:
        case SPECIES_TENTACRUEL:
            expected = ABILITY_ABYSSAL_EMBRACE;
            break;
        case SPECIES_GEODUDE:
        case SPECIES_GRAVELER:
        case SPECIES_GOLEM:
            expected = ABILITY_UNBROKEN_STONE;
            break;
        case SPECIES_GEODUDE_ALOLA:
        case SPECIES_GRAVELER_ALOLA:
        case SPECIES_GOLEM_ALOLA:
            expected = ABILITY_CONDUCTION_ZONE;
            break;
        case SPECIES_BELLSPROUT:
        case SPECIES_WEEPINBELL:
        case SPECIES_VICTREEBEL:
        case SPECIES_VICTREEBEL_MEGA:
            expected = ABILITY_SUCCULENT_TRAP;
            break;
        case SPECIES_MACHOP:
        case SPECIES_MACHOKE:
        case SPECIES_MACHAMP:
        case SPECIES_MACHAMP_MEGA:
            expected = ABILITY_TRUE_POWER;
            break;
        case SPECIES_ABRA:
        case SPECIES_KADABRA:
        case SPECIES_ALAKAZAM:
        case SPECIES_ALAKAZAM_MEGA:
            expected = ABILITY_MENTAL_MASTER;
            break;
        case SPECIES_POLIWAG:
        case SPECIES_POLIWHIRL:
        case SPECIES_POLIWRATH:
            expected = ABILITY_HYPNOTIC_PATTERN;
            break;
        case SPECIES_GROWLITHE:
        case SPECIES_ARCANINE:
            expected = ABILITY_GUARDIANS_GROWL;
            break;
        case SPECIES_GROWLITHE_HISUI:
        case SPECIES_ARCANINE_HISUI:
            expected = ABILITY_RELENTLESS_CHASE;
            break;
        case SPECIES_PSYDUCK:
        case SPECIES_GOLDUCK:
            expected = ABILITY_RIVER_ESPER;
            break;
        case SPECIES_MANKEY:
        case SPECIES_PRIMEAPE:
        case SPECIES_ANNIHILAPE:
            expected = ABILITY_FISTS_OF_FURY;
            break;
        case SPECIES_MEOWTH_ALOLA:
        case SPECIES_PERSIAN_ALOLA:
            expected = ABILITY_SADISTIC_STREAK;
            break;
        case SPECIES_MEOWTH_GALAR:
        case SPECIES_PERRSERKER:
            expected = ABILITY_SCRAP_BRAWLER;
            break;
        case SPECIES_MEOWTH:
        case SPECIES_PERSIAN:
            expected = ABILITY_SICKENING_GREED;
            break;
        case SPECIES_DIGLETT_ALOLA:
        case SPECIES_DUGTRIO_ALOLA:
            expected = ABILITY_GLORIOUS_MANE;
            break;
        case SPECIES_DIGLETT:
        case SPECIES_DUGTRIO:
            expected = ABILITY_TUNNEL_TROUBLE;
            break;
        case SPECIES_VENONAT:
        case SPECIES_VENOMOTH:
            expected = ABILITY_MEPHITIC_DUST;
            break;
        case SPECIES_PARAS:
        case SPECIES_PARASECT:
            expected = ABILITY_MUSHROOM_MADNESS;
            break;
        case SPECIES_BELLOSSOM:
            expected = ABILITY_ENDLESS_LUAU;
            break;
        case SPECIES_ODDISH:
        case SPECIES_GLOOM:
        case SPECIES_VILEPLUME:
            expected = ABILITY_SPORE_CLOUD;
            break;
        case SPECIES_ZUBAT:
        case SPECIES_GOLBAT:
        case SPECIES_CROBAT:
            expected = ABILITY_VAMPIRISM;
            break;
        case SPECIES_BELDUM:
        case SPECIES_METANG:
        case SPECIES_METAGROSS:
            expected = ABILITY_QUANTUM_THOUGHT;
            break;
        case SPECIES_SHUPPET:
        case SPECIES_BANETTE:
        case SPECIES_BANETTE_MEGA:
            expected = ABILITY_MASTER_PUPPETRY;
            break;
        case SPECIES_DUSKULL:
        case SPECIES_DUSCLOPS:
        case SPECIES_DUSKNOIR:
            expected = ABILITY_SOUL_STRIKES;
            break;
        case SPECIES_TROPIUS:
            expected = ABILITY_TALLY_ME_BANANA;
            break;
        case SPECIES_CHINGLING:
        case SPECIES_CHIMECHO:
        case SPECIES_CHIMECHO_MEGA:
            expected = ABILITY_BELLS_OF_DEATH;
            break;
        case SPECIES_ABSOL:
        case SPECIES_ABSOL_MEGA:
        case SPECIES_ABSOL_MEGA_Z:
            expected = ABILITY_CALAMITY_HERALD;
            break;
        case SPECIES_SNORUNT:
            expected = ABILITY_SHIVERING_MESS;
            break;
        case SPECIES_GLALIE:
        case SPECIES_GLALIE_MEGA:
            expected = ABILITY_FRIGID_FACE;
            break;
        case SPECIES_SPHEAL:
        case SPECIES_SEALEO:
        case SPECIES_WALREIN:
            expected = ABILITY_RUBBER_BLUBBER;
            break;
        case SPECIES_CLAMPERL:
            expected = ABILITY_PEARL_TRAP;
            break;
        case SPECIES_HUNTAIL:
            expected = ABILITY_ABYSSAL_JAWS;
            break;
        case SPECIES_GOREBYSS:
            expected = ABILITY_BEAUTY_BELOW;
            break;
        case SPECIES_RELICANTH:
            expected = ABILITY_TRUE_ANCIENT;
            break;
        case SPECIES_LUVDISC:
        case SPECIES_ALOMOMOLA:
            expected = ABILITY_MATCHMAKER;
            break;
        case SPECIES_BAGON:
        case SPECIES_SHELGON:
            expected = ABILITY_DREAMS_OF_FLIGHT;
            break;
        case SPECIES_SALAMENCE:
        case SPECIES_SALAMENCE_MEGA:
            expected = ABILITY_SKY_SOVEREIGN;
            break;
        case SPECIES_REGIROCK:
            expected = ABILITY_ANCIENT_RUBBLE;
            break;
        case SPECIES_REGICE:
            expected = ABILITY_PERMAFROST;
            break;
        case SPECIES_REGISTEEL:
            expected = ABILITY_RIGID_FRAME;
            break;
        case SPECIES_LATIAS:
        case SPECIES_LATIAS_MEGA:
        case SPECIES_LATIOS:
        case SPECIES_LATIOS_MEGA:
            expected = ABILITY_JETSTREAM_RIDER;
            break;
        case SPECIES_KYOGRE:
        case SPECIES_KYOGRE_PRIMAL:
            expected = ABILITY_TORRENTIAL_TIDE;
            break;
        case SPECIES_GROUDON:
        case SPECIES_GROUDON_PRIMAL:
            expected = ABILITY_DESSICATION;
            break;
        case SPECIES_RAYQUAZA:
        case SPECIES_RAYQUAZA_MEGA:
            expected = ABILITY_SKY_ADJUDICATOR;
            break;
        case SPECIES_JIRACHI:
            expected = ABILITY_WISH_GRANTED;
            break;
        case SPECIES_DEOXYS_NORMAL:
        case SPECIES_DEOXYS_ATTACK:
        case SPECIES_DEOXYS_DEFENSE:
        case SPECIES_DEOXYS_SPEED:
            expected = ABILITY_COSMIC_ENIGMA;
            break;
        case SPECIES_DEOXYS_COSMIC:
            expected = ABILITY_VOID_HORROR;
            break;
        default:
            break;
        }
        EXPECT_EQ(gSpeciesInfo[species].apexAbility, expected);
        if (species == SPECIES_NONE || IsSpeciesEnabled(species))
            EXPECT_EQ(GetSpeciesApexAbility(species), expected);
    }
}

TEST("Apex abilities replace normal slots only while the Meteorite is held")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_BULBASAUR; }
    PARAMETRIZE { species = SPECIES_IVYSAUR; }
    PARAMETRIZE { species = SPECIES_VENUSAUR; }
    PARAMETRIZE { species = SPECIES_VENUSAUR_MEGA; }
    PARAMETRIZE { species = SPECIES_CHARMANDER; }
    PARAMETRIZE { species = SPECIES_CHARMELEON; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; }
    PARAMETRIZE { species = SPECIES_CHARIZARD_MEGA_X; }
    PARAMETRIZE { species = SPECIES_CHARIZARD_MEGA_Y; }
    PARAMETRIZE { species = SPECIES_DIALGA; }
    PARAMETRIZE { species = SPECIES_DIALGA_ORIGIN; }
    PARAMETRIZE { species = SPECIES_CELEBI; }
    PARAMETRIZE { species = SPECIES_GIRATINA_ALTERED; }
    PARAMETRIZE { species = SPECIES_GIRATINA_ORIGIN; }
    PARAMETRIZE { species = SPECIES_PALKIA; }
    PARAMETRIZE { species = SPECIES_PALKIA_ORIGIN; }
    PARAMETRIZE { species = SPECIES_ARCEUS_NORMAL; }
    PARAMETRIZE { species = SPECIES_ARCEUS_GHOST; }
    PARAMETRIZE { species = SPECIES_SQUIRTLE; }
    PARAMETRIZE { species = SPECIES_CATERPIE; }
    PARAMETRIZE { species = SPECIES_BUTTERFREE; }
    PARAMETRIZE { species = SPECIES_BEEDRILL; }
    PARAMETRIZE { species = SPECIES_PIDGEY; }
    PARAMETRIZE { species = SPECIES_RATTATA; }
    PARAMETRIZE { species = SPECIES_RATTATA_ALOLA; }
    PARAMETRIZE { species = SPECIES_SPEAROW; }
    PARAMETRIZE { species = SPECIES_ARBOK; }
    PARAMETRIZE { species = SPECIES_PICHU; }
    PARAMETRIZE { species = SPECIES_SANDSHREW; }
    PARAMETRIZE { species = SPECIES_SANDSHREW_ALOLA; }
    PARAMETRIZE { species = SPECIES_NIDORAN_F; }
    PARAMETRIZE { species = SPECIES_NIDORINA; }
    PARAMETRIZE { species = SPECIES_NIDOQUEEN; }
    PARAMETRIZE { species = SPECIES_NIDORAN_M; }
    PARAMETRIZE { species = SPECIES_NIDORINO; }
    PARAMETRIZE { species = SPECIES_NIDOKING; }
    PARAMETRIZE { species = SPECIES_CLEFFA; }
    PARAMETRIZE { species = SPECIES_CLEFAIRY; }
    PARAMETRIZE { species = SPECIES_CLEFABLE; }
    PARAMETRIZE { species = SPECIES_CLEFABLE_MEGA; }
    PARAMETRIZE { species = SPECIES_IGGLYBUFF; }
    PARAMETRIZE { species = SPECIES_JIGGLYPUFF; }
    PARAMETRIZE { species = SPECIES_WIGGLYTUFF; }
    PARAMETRIZE { species = SPECIES_VULPIX_ALOLA; }
    PARAMETRIZE { species = SPECIES_NINETALES_ALOLA; }
    PARAMETRIZE { species = SPECIES_VULPIX; }
    PARAMETRIZE { species = SPECIES_NINETALES; }
    PARAMETRIZE { species = SPECIES_BELDUM; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    struct Pokemon mon;
    CreateMon(&mon, species, 50, 0, OTID_STRUCT_PLAYER_ID);
    u32 slot = GetMonData(&mon, MON_DATA_ABILITY_NUM);
    EXPECT_EQ(GetMonAbility(&mon), GetSpeciesAbility(species, slot));
    u32 item = ITEM_APEX_METEORITE;
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetMonAbility(&mon), GetSpeciesApexAbility(species));
    item = ITEM_NONE;
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetMonAbility(&mon), GetSpeciesAbility(species, slot));
}

TEST("Apex Meteorite is a protected nonconsumable held item using Meteorite art")
{
    EXPECT_EQ(GetItemImportance(ITEM_APEX_METEORITE), 1);
    EXPECT_EQ(GetItemPrice(ITEM_APEX_METEORITE), 0);
    EXPECT_EQ(GetItemPocket(ITEM_APEX_METEORITE), POCKET_ITEMS);
    EXPECT_EQ(GetItemHoldEffect(ITEM_APEX_METEORITE), HOLD_EFFECT_APEX_METEORITE);
    EXPECT_EQ((u32)gItemsInfo[ITEM_APEX_METEORITE].notConsumed, TRUE);
    EXPECT_EQ((u32)gItemsInfo[ITEM_APEX_METEORITE].flingPower, 0);
    EXPECT_EQ(gItemsInfo[ITEM_APEX_METEORITE].iconPic, gItemsInfo[ITEM_METEORITE].iconPic);
    EXPECT_EQ(gItemsInfo[ITEM_APEX_METEORITE].iconPalette, gItemsInfo[ITEM_METEORITE].iconPalette);
}
