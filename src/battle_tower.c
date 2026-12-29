#include "global.h"
#include "frontier_pics.h"
#include "frontier_facility.h"
#include "bxpy.h"
#include "trainer_pools.h"
#include "battle_tower.h"
#include "apprentice.h"
#include "event_data.h"
#include "battle_setup.h"
#include "overworld.h"
#include "random.h"
#include "text.h"
#include "main.h"
#include "international_string_util.h"
#include "battle.h"
#include "frontier_util.h"
#include "strings.h"
#include "recorded_battle.h"
#include "easy_chat.h"
#include "line_break.h"
#include "gym_leader_rematch.h"
#include "battle_transition.h"
#include "trainer_see.h"
#include "new_game.h"
#include "string_util.h"
#include "data.h"
#include "link.h"
#include "field_message_box.h"
#include "field_weather.h"
#include "palette.h"
#include "tv.h"
#include "battle_factory.h"
#include "random.h"
#include "constants/abilities.h"
#include "constants/apprentice.h"
#include "constants/battle_ai.h"
#include "constants/battle_dome.h"
#include "constants/battle_frontier.h"
#include "constants/battle_frontier_custom_mons.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_tower.h"
#include "constants/battle_partner.h"
#include "constants/frontier_util.h"
#include "constants/items.h"
#include "constants/trainers.h"
#include "constants/event_objects.h"
#include "constants/moves.h"
#include "test/battle.h"
#include "test/test_runner_battle.h"

// EWRAM vars.

// IWRAM common
COMMON_DATA u16 gFrontierTempParty[MAX_FRONTIER_PARTY_SIZE] = {0};

// This file's functions.
static void InitTowerChallenge(void);
static void GetTowerData(void);
static void SetTowerData(void);
static void SetNextFacilityOpponent(void);
static void SetTowerBattleWon(void);
static void AwardBattleTowerRibbons(void);
static void SaveTowerChallenge(void);
static void GetOpponentIntroSpeech(void);
static void BattleTowerNop1(void);
static void BattleTowerNop2(void);
static void LoadMultiPartnerCandidatesData(void);
static void ShowPartnerCandidateMessage(void);
static void SetMultiPartnerGfx(void);
static void SetTowerInterviewData(void);
static void ValidateBattleTowerRecordChecksums(void);
static void SaveCurrentWinStreak(void);
static void ValidateApprenticesChecksums(void);
static void CopyEReaderTrainerFarewellMessage(void);
static void ClearBattleTowerRecord(struct EmeraldBattleTowerRecord *record);
static void FillTrainerParty(u16 trainerId, u8 firstMonId, u8 monCount, u8 level);
static void FillFactoryFrontierTrainerParty(u16 trainerId, u8 firstMonId);
static u32 GenerateFacilityMonPersonality(const struct TrainerMon *fmon);
static bool32 IsBattleArenaBannedMoveEffect(enum BattleMoveEffects effect);
#if FREE_BATTLE_TOWER_E_READER == FALSE
static void SetEReaderTrainerChecksum(struct BattleTowerEReaderTrainer *ereaderTrainer);
#endif //FREE_BATTLE_TOWER_E_READER

#include "draft_house.h"
#include "data/battle_frontier/frontiermons.h"

const u8 gTowerMaleFacilityClasses[30] =
{
    FACILITY_CLASS_RUIN_MANIAC,
    FACILITY_CLASS_TUBER_M,
    FACILITY_CLASS_COOLTRAINER_M,
    FACILITY_CLASS_RICH_BOY,
    FACILITY_CLASS_POKEMANIAC,
    FACILITY_CLASS_SWIMMER_M,
    FACILITY_CLASS_BLACK_BELT,
    FACILITY_CLASS_GUITARIST,
    FACILITY_CLASS_KINDLER,
    FACILITY_CLASS_CAMPER,
    FACILITY_CLASS_BUG_MANIAC,
    FACILITY_CLASS_PSYCHIC_M,
    FACILITY_CLASS_GENTLEMAN,
    FACILITY_CLASS_SCHOOL_KID_M,
    FACILITY_CLASS_POKEFAN_M,
    FACILITY_CLASS_EXPERT_M,
    FACILITY_CLASS_YOUNGSTER,
    FACILITY_CLASS_FISHERMAN,
    FACILITY_CLASS_CYCLING_TRIATHLETE_M,
    FACILITY_CLASS_RUNNING_TRIATHLETE_M,
    FACILITY_CLASS_SWIMMING_TRIATHLETE_M,
    FACILITY_CLASS_DRAGON_TAMER,
    FACILITY_CLASS_BIRD_KEEPER,
    FACILITY_CLASS_NINJA_BOY,
    FACILITY_CLASS_SAILOR,
    FACILITY_CLASS_COLLECTOR,
    FACILITY_CLASS_PKMN_BREEDER_M,
    FACILITY_CLASS_PKMN_RANGER_M,
    FACILITY_CLASS_BUG_CATCHER,
    FACILITY_CLASS_HIKER
};

const u8 gTowerFemaleFacilityClasses[20] =
{
    FACILITY_CLASS_AROMA_LADY,
    FACILITY_CLASS_TUBER_F,
    FACILITY_CLASS_COOLTRAINER_F,
    FACILITY_CLASS_HEX_MANIAC,
    FACILITY_CLASS_LADY,
    FACILITY_CLASS_BEAUTY,
    FACILITY_CLASS_PSYCHIC_F,
    FACILITY_CLASS_SCHOOL_KID_F,
    FACILITY_CLASS_POKEFAN_F,
    FACILITY_CLASS_EXPERT_F,
    FACILITY_CLASS_CYCLING_TRIATHLETE_F,
    FACILITY_CLASS_RUNNING_TRIATHLETE_F,
    FACILITY_CLASS_SWIMMING_TRIATHLETE_F,
    FACILITY_CLASS_BATTLE_GIRL,
    FACILITY_CLASS_PARASOL_LADY,
    FACILITY_CLASS_SWIMMER_F,
    FACILITY_CLASS_PICNICKER,
    FACILITY_CLASS_PKMN_BREEDER_F,
    FACILITY_CLASS_PKMN_RANGER_F,
    FACILITY_CLASS_LASS
};

const u16 gTowerMaleTrainerGfxIds[30] =
{
    OBJ_EVENT_GFX_HIKER,
    OBJ_EVENT_GFX_TUBER_M,
    OBJ_EVENT_GFX_MAN_3,
    OBJ_EVENT_GFX_RICH_BOY,
    OBJ_EVENT_GFX_MANIAC,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M,
    OBJ_EVENT_GFX_BLACK_BELT,
    OBJ_EVENT_GFX_MAN_5,
    OBJ_EVENT_GFX_MAN_5,
    OBJ_EVENT_GFX_CAMPER,
    OBJ_EVENT_GFX_MANIAC,
    OBJ_EVENT_GFX_PSYCHIC_M,
    OBJ_EVENT_GFX_GENTLEMAN,
    OBJ_EVENT_GFX_SCHOOL_KID_M,
    OBJ_EVENT_GFX_POKEFAN_M,
    OBJ_EVENT_GFX_EXPERT_M,
    OBJ_EVENT_GFX_YOUNGSTER,
    OBJ_EVENT_GFX_FISHERMAN,
    OBJ_EVENT_GFX_CYCLING_TRIATHLETE_M,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M,
    OBJ_EVENT_GFX_MAN_3,
    OBJ_EVENT_GFX_MAN_5,
    OBJ_EVENT_GFX_NINJA_BOY,
    OBJ_EVENT_GFX_SAILOR,
    OBJ_EVENT_GFX_MANIAC,
    OBJ_EVENT_GFX_MAN_4,
    OBJ_EVENT_GFX_CAMPER,
    OBJ_EVENT_GFX_BUG_CATCHER,
    OBJ_EVENT_GFX_HIKER
};

const u16 gTowerFemaleTrainerGfxIds[20] =
{
    OBJ_EVENT_GFX_WOMAN_2,
    OBJ_EVENT_GFX_TUBER_F,
    OBJ_EVENT_GFX_WOMAN_5,
    OBJ_EVENT_GFX_HEX_MANIAC,
    OBJ_EVENT_GFX_WOMAN_2,
    OBJ_EVENT_GFX_BEAUTY,
    OBJ_EVENT_GFX_LASS,
    OBJ_EVENT_GFX_GIRL_3,
    OBJ_EVENT_GFX_POKEFAN_F,
    OBJ_EVENT_GFX_EXPERT_F,
    OBJ_EVENT_GFX_CYCLING_TRIATHLETE_F,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F,
    OBJ_EVENT_GFX_GIRL_3,
    OBJ_EVENT_GFX_WOMAN_5,
    OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F,
    OBJ_EVENT_GFX_PICNICKER,
    OBJ_EVENT_GFX_WOMAN_2,
    OBJ_EVENT_GFX_PICNICKER,
    OBJ_EVENT_GFX_LASS
};

// Excludes the unused RS_FACILITY_CLASS_BOARDER_1 and _2
static const u8 sRubyFacilityClassToEmerald[RS_FACILITY_CLASSES_COUNT - 2][2] =
{
    {RS_FACILITY_CLASS_AQUA_LEADER_ARCHIE, FACILITY_CLASS_AQUA_LEADER_ARCHIE},
    {RS_FACILITY_CLASS_AQUA_GRUNT_M, FACILITY_CLASS_AQUA_GRUNT_M},
    {RS_FACILITY_CLASS_AQUA_GRUNT_F, FACILITY_CLASS_AQUA_GRUNT_F},
    {RS_FACILITY_CLASS_AROMA_LADY, FACILITY_CLASS_AROMA_LADY},
    {RS_FACILITY_CLASS_RUIN_MANIAC, FACILITY_CLASS_RUIN_MANIAC},
    {RS_FACILITY_CLASS_INTERVIEWER, FACILITY_CLASS_INTERVIEWER},
    {RS_FACILITY_CLASS_TUBER_F, FACILITY_CLASS_TUBER_F},
    {RS_FACILITY_CLASS_TUBER_M, FACILITY_CLASS_TUBER_M},
    {RS_FACILITY_CLASS_COOLTRAINER_M, FACILITY_CLASS_COOLTRAINER_M},
    {RS_FACILITY_CLASS_COOLTRAINER_F, FACILITY_CLASS_COOLTRAINER_F},
    {RS_FACILITY_CLASS_HEX_MANIAC, FACILITY_CLASS_HEX_MANIAC},
    {RS_FACILITY_CLASS_LADY, FACILITY_CLASS_LADY},
    {RS_FACILITY_CLASS_BEAUTY, FACILITY_CLASS_BEAUTY},
    {RS_FACILITY_CLASS_RICH_BOY, FACILITY_CLASS_RICH_BOY},
    {RS_FACILITY_CLASS_POKEMANIAC, FACILITY_CLASS_POKEMANIAC},
    {RS_FACILITY_CLASS_SWIMMER_M, FACILITY_CLASS_SWIMMER_M},
    {RS_FACILITY_CLASS_BLACK_BELT, FACILITY_CLASS_BLACK_BELT},
    {RS_FACILITY_CLASS_GUITARIST, FACILITY_CLASS_GUITARIST},
    {RS_FACILITY_CLASS_KINDLER, FACILITY_CLASS_KINDLER},
    {RS_FACILITY_CLASS_CAMPER, FACILITY_CLASS_CAMPER},
    {RS_FACILITY_CLASS_BUG_MANIAC, FACILITY_CLASS_BUG_MANIAC},
    {RS_FACILITY_CLASS_PSYCHIC_M, FACILITY_CLASS_PSYCHIC_M},
    {RS_FACILITY_CLASS_PSYCHIC_F, FACILITY_CLASS_PSYCHIC_F},
    {RS_FACILITY_CLASS_GENTLEMAN, FACILITY_CLASS_GENTLEMAN},
    {RS_FACILITY_CLASS_ELITE_FOUR_M, FACILITY_CLASS_ELITE_FOUR_SIDNEY},
    {RS_FACILITY_CLASS_ELITE_FOUR_F, FACILITY_CLASS_ELITE_FOUR_PHOEBE},
    {RS_FACILITY_CLASS_LEADER_F, FACILITY_CLASS_LEADER_ROXANNE},
    {RS_FACILITY_CLASS_LEADER_M, FACILITY_CLASS_LEADER_BRAWLY},
    {RS_FACILITY_CLASS_LEADER_MF, FACILITY_CLASS_LEADER_TATE_AND_LIZA},
    {RS_FACILITY_CLASS_SCHOOL_KID_M, FACILITY_CLASS_SCHOOL_KID_M},
    {RS_FACILITY_CLASS_SCHOOL_KID_F, FACILITY_CLASS_SCHOOL_KID_F},
    {RS_FACILITY_CLASS_SR_AND_JR, FACILITY_CLASS_SR_AND_JR},
    {RS_FACILITY_CLASS_POKEFAN_M, FACILITY_CLASS_POKEFAN_M},
    {RS_FACILITY_CLASS_POKEFAN_F, FACILITY_CLASS_POKEFAN_F},
    {RS_FACILITY_CLASS_EXPERT_M, FACILITY_CLASS_EXPERT_M},
    {RS_FACILITY_CLASS_EXPERT_F, FACILITY_CLASS_EXPERT_F},
    {RS_FACILITY_CLASS_YOUNGSTER, FACILITY_CLASS_YOUNGSTER},
    {RS_FACILITY_CLASS_CHAMPION, FACILITY_CLASS_CHAMPION_WALLACE},
    {RS_FACILITY_CLASS_FISHERMAN, FACILITY_CLASS_FISHERMAN},
    {RS_FACILITY_CLASS_CYCLING_TRIATHLETE_M, FACILITY_CLASS_CYCLING_TRIATHLETE_M},
    {RS_FACILITY_CLASS_CYCLING_TRIATHLETE_F, FACILITY_CLASS_CYCLING_TRIATHLETE_F},
    {RS_FACILITY_CLASS_RUNNING_TRIATHLETE_M, FACILITY_CLASS_RUNNING_TRIATHLETE_M},
    {RS_FACILITY_CLASS_RUNNING_TRIATHLETE_F, FACILITY_CLASS_RUNNING_TRIATHLETE_F},
    {RS_FACILITY_CLASS_SWIMMING_TRIATHLETE_M, FACILITY_CLASS_SWIMMING_TRIATHLETE_M},
    {RS_FACILITY_CLASS_SWIMMING_TRIATHLETE_F, FACILITY_CLASS_SWIMMING_TRIATHLETE_F},
    {RS_FACILITY_CLASS_DRAGON_TAMER, FACILITY_CLASS_DRAGON_TAMER},
    {RS_FACILITY_CLASS_BIRD_KEEPER, FACILITY_CLASS_BIRD_KEEPER},
    {RS_FACILITY_CLASS_NINJA_BOY, FACILITY_CLASS_NINJA_BOY},
    {RS_FACILITY_CLASS_BATTLE_GIRL, FACILITY_CLASS_BATTLE_GIRL},
    {RS_FACILITY_CLASS_PARASOL_LADY, FACILITY_CLASS_PARASOL_LADY},
    {RS_FACILITY_CLASS_SWIMMER_F, FACILITY_CLASS_SWIMMER_F},
    {RS_FACILITY_CLASS_PICNICKER, FACILITY_CLASS_PICNICKER},
    {RS_FACILITY_CLASS_TWINS, FACILITY_CLASS_TWINS},
    {RS_FACILITY_CLASS_SAILOR, FACILITY_CLASS_SAILOR},
    {RS_FACILITY_CLASS_COLLECTOR, FACILITY_CLASS_COLLECTOR},
    {RS_FACILITY_CLASS_WALLY, FACILITY_CLASS_WALLY},
    {RS_FACILITY_CLASS_BRENDAN_1, FACILITY_CLASS_BRENDAN},
    {RS_FACILITY_CLASS_BRENDAN_2, FACILITY_CLASS_BRENDAN_2},
    {RS_FACILITY_CLASS_BRENDAN_3, FACILITY_CLASS_BRENDAN_3},
    {RS_FACILITY_CLASS_MAY_1, FACILITY_CLASS_MAY},
    {RS_FACILITY_CLASS_MAY_2, FACILITY_CLASS_MAY_2},
    {RS_FACILITY_CLASS_MAY_3, FACILITY_CLASS_MAY_3},
    {RS_FACILITY_CLASS_PKMN_BREEDER_M, FACILITY_CLASS_PKMN_BREEDER_M},
    {RS_FACILITY_CLASS_PKMN_BREEDER_F, FACILITY_CLASS_PKMN_BREEDER_F},
    {RS_FACILITY_CLASS_PKMN_RANGER_M, FACILITY_CLASS_PKMN_RANGER_M},
    {RS_FACILITY_CLASS_PKMN_RANGER_F, FACILITY_CLASS_PKMN_RANGER_F},
    {RS_FACILITY_CLASS_MAGMA_LEADER, FACILITY_CLASS_MAGMA_LEADER_MAXIE},
    {RS_FACILITY_CLASS_MAGMA_GRUNT_M, FACILITY_CLASS_MAGMA_GRUNT_M},
    {RS_FACILITY_CLASS_MAGMA_GRUNT_F, FACILITY_CLASS_MAGMA_GRUNT_F},
    {RS_FACILITY_CLASS_LASS, FACILITY_CLASS_LASS},
    {RS_FACILITY_CLASS_BUG_CATCHER, FACILITY_CLASS_BUG_CATCHER},
    {RS_FACILITY_CLASS_HIKER, FACILITY_CLASS_HIKER},
    {RS_FACILITY_CLASS_YOUNG_COUPLE, FACILITY_CLASS_YOUNG_COUPLE},
    {RS_FACILITY_CLASS_OLD_COUPLE, FACILITY_CLASS_OLD_COUPLE},
    {RS_FACILITY_CLASS_SIS_AND_BRO, FACILITY_CLASS_SIS_AND_BRO},
};

#define PARTNER_TEXTS(name)                                             \
    BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Intro,      \
    BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon1,       \
    BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon2Ask,    \
    BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Accept,     \
    BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Reject

static const u8 *const sPartnerApprenticeTexts1[] =
{
    PARTNER_TEXTS(Apprentice1)
};

static const u8 *const sPartnerApprenticeTexts2[] =
{
    PARTNER_TEXTS(Apprentice2)
};

static const u8 *const sPartnerApprenticeTexts3[] =
{
    PARTNER_TEXTS(Apprentice3)
};

static const u8 *const sPartnerApprenticeTexts4[] =
{
    PARTNER_TEXTS(Apprentice4)
};

static const u8 *const sPartnerApprenticeTexts5[] =
{
    PARTNER_TEXTS(Apprentice5)
};

static const u8 *const sPartnerApprenticeTexts6[] =
{
     PARTNER_TEXTS(Apprentice6)
};

static const u8 *const sPartnerApprenticeTexts7[] =
{
     PARTNER_TEXTS(Apprentice7)
};

static const u8 *const sPartnerApprenticeTexts8[] =
{
     PARTNER_TEXTS(Apprentice8)
};

static const u8 *const sPartnerApprenticeTexts9[] =
{
     PARTNER_TEXTS(Apprentice9)
};

static const u8 *const sPartnerApprenticeTexts10[] =
{
     PARTNER_TEXTS(Apprentice10)
};

static const u8 *const sPartnerApprenticeTexts11[] =
{
     PARTNER_TEXTS(Apprentice11)
};

static const u8 *const sPartnerApprenticeTexts12[] =
{
     PARTNER_TEXTS(Apprentice12)
};

static const u8 *const sPartnerApprenticeTexts13[] =
{
     PARTNER_TEXTS(Apprentice13)
};

static const u8 *const sPartnerApprenticeTexts14[] =
{
     PARTNER_TEXTS(Apprentice14)
};

static const u8 *const sPartnerApprenticeTexts15[] =
{
     PARTNER_TEXTS(Apprentice15)
};

static const u8 *const sPartnerApprenticeTexts16[] =
{
     PARTNER_TEXTS(Apprentice16)
};

static const u8 *const sPartnerTextsLass[] =
{
    PARTNER_TEXTS(Lass)
};

static const u8 *const sPartnerTextsYoungster[] =
{
    PARTNER_TEXTS(Youngster)
};

static const u8 *const sPartnerTextsHiker[] =
{
    PARTNER_TEXTS(Hiker)
};

static const u8 *const sPartnerTextsBeauty[] =
{
    PARTNER_TEXTS(Beauty)
};

static const u8 *const sPartnerTextsFisherman[] =
{
    PARTNER_TEXTS(Fisherman)
};

static const u8 *const sPartnerTextsLady[] =
{
    PARTNER_TEXTS(Lady)
};

static const u8 *const sPartnerTextsCyclingTriathleteF[] =
{
    PARTNER_TEXTS(CyclingTriathleteF)
};

static const u8 *const sPartnerTextsBugCatcher[] =
{
    PARTNER_TEXTS(BugCatcher)
};

static const u8 *const sPartnerTextsSchoolKidM[] =
{
    PARTNER_TEXTS(SchoolKidM)
};

static const u8 *const sPartnerTextsRichBoy[] =
{
    PARTNER_TEXTS(RichBoy)
};

static const u8 *const sPartnerTextsBlackBelt[] =
{
    PARTNER_TEXTS(BlackBelt)
};

static const u8 *const sPartnerTextsTuberF[] =
{
    PARTNER_TEXTS(TuberF)
};

static const u8 *const sPartnerTextsHexManiac[] =
{
    PARTNER_TEXTS(HexManiac)
};

static const u8 *const sPartnerTextsPkmnBreederM[] =
{
    PARTNER_TEXTS(PkmnBreederM)
};

static const u8 *const sPartnerTextsRunningTriathleteF[] =
{
    PARTNER_TEXTS(RunningTriathleteF)
};

static const u8 *const sPartnerTextsRunningTriathleteM[] =
{
    PARTNER_TEXTS(RunningTriathleteM)
};

static const u8 *const sPartnerTextsBattleGirl[] =
{
    PARTNER_TEXTS(BattleGirl)
};

static const u8 *const sPartnerTextsCyclingTriathleteM[] =
{
    PARTNER_TEXTS(CyclingTriathleteM)
};

static const u8 *const sPartnerTextsTuberM[] =
{
    PARTNER_TEXTS(TuberM)
};

static const u8 *const sPartnerTextsGuitarist[] =
{
    PARTNER_TEXTS(Guitarist)
};

static const u8 *const sPartnerTextsGentleman[] =
{
    PARTNER_TEXTS(Gentleman)
};

static const u8 *const sPartnerTextsPokefanM[] =
{
    PARTNER_TEXTS(PokefanM)
};

static const u8 *const sPartnerTextsExpertM[] =
{
    PARTNER_TEXTS(ExpertM)
};

static const u8 *const sPartnerTextsExpertF[] =
{
    PARTNER_TEXTS(ExpertF)
};

static const u8 *const sPartnerTextsDragonTamer[] =
{
    PARTNER_TEXTS(DragonTamer)
};

static const u8 *const sPartnerTextsBirdKeeper[] =
{
    PARTNER_TEXTS(BirdKeeper)
};

static const u8 *const sPartnerTextsNinjaBoy[] =
{
    PARTNER_TEXTS(NinjaBoy)
};

static const u8 *const sPartnerTextsParasolLady[] =
{
    PARTNER_TEXTS(ParasolLady)
};

static const u8 *const sPartnerTextsBugManiac[] =
{
    PARTNER_TEXTS(BugManiac)
};

static const u8 *const sPartnerTextsSailor[] =
{
    PARTNER_TEXTS(Sailor)
};

static const u8 *const sPartnerTextsCollector[] =
{
    PARTNER_TEXTS(Collector)
};

static const u8 *const sPartnerTextsPkmnRangerM[] =
{
    PARTNER_TEXTS(PkmnRangerM)
};

static const u8 *const sPartnerTextsPkmnRangerF[] =
{
    PARTNER_TEXTS(PkmnRangerF)
};

static const u8 *const sPartnerTextsAromaLady[] =
{
    PARTNER_TEXTS(AromaLady)
};

static const u8 *const sPartnerTextsRuinManiac[] =
{
    PARTNER_TEXTS(RuinManiac)
};

static const u8 *const sPartnerTextsCoolTrainerM[] =
{
    PARTNER_TEXTS(CoolTrainerM)
};

static const u8 *const sPartnerTextsCoolTrainerF[] =
{
    PARTNER_TEXTS(CoolTrainerF)
};

static const u8 *const sPartnerTextsPokemaniac[] =
{
    PARTNER_TEXTS(Pokemaniac)
};

static const u8 *const sPartnerTextsKindler[] =
{
    PARTNER_TEXTS(Kindler)
};

static const u8 *const sPartnerTextsCamper[] =
{
    PARTNER_TEXTS(Camper)
};

static const u8 *const sPartnerTextsPicnicker[] =
{
    PARTNER_TEXTS(Picnicker)
};

static const u8 *const sPartnerTextsPsychicM[] =
{
    PARTNER_TEXTS(PsychicM)
};

static const u8 *const sPartnerTextsPsychicF[] =
{
    PARTNER_TEXTS(PsychicF)
};

static const u8 *const sPartnerTextsSchoolKidF[] =
{
    PARTNER_TEXTS(SchoolKidF)
};

static const u8 *const sPartnerTextsPkmnBreederF[] =
{
    PARTNER_TEXTS(PkmnBreederF)
};

static const u8 *const sPartnerTextsPokefanF[] =
{
    PARTNER_TEXTS(PokefanF)
};

static const u8 *const sPartnerTextsSwimmerF[] =
{
    PARTNER_TEXTS(SwimmerF)
};

static const u8 *const sPartnerTextsSwimmingTriathleteM[] =
{
    PARTNER_TEXTS(SwimmingTriathleteM)
};

static const u8 *const sPartnerTextsSwimmingTriathleteF[] =
{
    PARTNER_TEXTS(SwimmingTriathleteF)
};

static const u8 *const sPartnerTextsSwimmerM[] =
{
    PARTNER_TEXTS(SwimmerM)
};

struct
{
    u32 facilityClass;
    const u8 *const *strings;
} static const sPartnerTrainerTextTables[] =
{
    {FACILITY_CLASS_LASS,                  sPartnerTextsLass},
    {FACILITY_CLASS_YOUNGSTER,             sPartnerTextsYoungster},
    {FACILITY_CLASS_HIKER,                 sPartnerTextsHiker},
    {FACILITY_CLASS_BEAUTY,                sPartnerTextsBeauty},
    {FACILITY_CLASS_FISHERMAN,             sPartnerTextsFisherman},
    {FACILITY_CLASS_LADY,                  sPartnerTextsLady},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_F,  sPartnerTextsCyclingTriathleteF},
    {FACILITY_CLASS_BUG_CATCHER,           sPartnerTextsBugCatcher},
    {FACILITY_CLASS_SCHOOL_KID_M,          sPartnerTextsSchoolKidM},
    {FACILITY_CLASS_RICH_BOY,              sPartnerTextsRichBoy},
    {FACILITY_CLASS_BLACK_BELT,            sPartnerTextsBlackBelt},
    {FACILITY_CLASS_TUBER_F,               sPartnerTextsTuberF},
    {FACILITY_CLASS_HEX_MANIAC,            sPartnerTextsHexManiac},
    {FACILITY_CLASS_PKMN_BREEDER_M,        sPartnerTextsPkmnBreederM},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_F,  sPartnerTextsRunningTriathleteF},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_M,  sPartnerTextsRunningTriathleteM},
    {FACILITY_CLASS_BATTLE_GIRL,           sPartnerTextsBattleGirl},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_M,  sPartnerTextsCyclingTriathleteM},
    {FACILITY_CLASS_TUBER_M,               sPartnerTextsTuberM},
    {FACILITY_CLASS_GUITARIST,             sPartnerTextsGuitarist},
    {FACILITY_CLASS_GENTLEMAN,             sPartnerTextsGentleman},
    {FACILITY_CLASS_POKEFAN_M,             sPartnerTextsPokefanM},
    {FACILITY_CLASS_EXPERT_M,              sPartnerTextsExpertM},
    {FACILITY_CLASS_EXPERT_F,              sPartnerTextsExpertF},
    {FACILITY_CLASS_DRAGON_TAMER,          sPartnerTextsDragonTamer},
    {FACILITY_CLASS_BIRD_KEEPER,           sPartnerTextsBirdKeeper},
    {FACILITY_CLASS_NINJA_BOY,             sPartnerTextsNinjaBoy},
    {FACILITY_CLASS_PARASOL_LADY,          sPartnerTextsParasolLady},
    {FACILITY_CLASS_BUG_MANIAC,            sPartnerTextsBugManiac},
    {FACILITY_CLASS_SAILOR,                sPartnerTextsSailor},
    {FACILITY_CLASS_COLLECTOR,             sPartnerTextsCollector},
    {FACILITY_CLASS_PKMN_RANGER_M,         sPartnerTextsPkmnRangerM},
    {FACILITY_CLASS_PKMN_RANGER_F,         sPartnerTextsPkmnRangerF},
    {FACILITY_CLASS_AROMA_LADY,            sPartnerTextsAromaLady},
    {FACILITY_CLASS_RUIN_MANIAC,           sPartnerTextsRuinManiac},
    {FACILITY_CLASS_COOLTRAINER_M,         sPartnerTextsCoolTrainerM},
    {FACILITY_CLASS_COOLTRAINER_F,         sPartnerTextsCoolTrainerF},
    {FACILITY_CLASS_POKEMANIAC,            sPartnerTextsPokemaniac},
    {FACILITY_CLASS_KINDLER,               sPartnerTextsKindler},
    {FACILITY_CLASS_CAMPER,                sPartnerTextsCamper},
    {FACILITY_CLASS_PICNICKER,             sPartnerTextsPicnicker},
    {FACILITY_CLASS_PSYCHIC_M,             sPartnerTextsPsychicM},
    {FACILITY_CLASS_PSYCHIC_F,             sPartnerTextsPsychicF},
    {FACILITY_CLASS_SCHOOL_KID_F,          sPartnerTextsSchoolKidF},
    {FACILITY_CLASS_PKMN_BREEDER_F,        sPartnerTextsPkmnBreederF},
    {FACILITY_CLASS_POKEFAN_F,             sPartnerTextsPokefanF},
    {FACILITY_CLASS_SWIMMER_F,             sPartnerTextsSwimmerF},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_M, sPartnerTextsSwimmingTriathleteM},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_F, sPartnerTextsSwimmingTriathleteF},
    {FACILITY_CLASS_SWIMMER_M,             sPartnerTextsSwimmerM}
};

static const u8 *const *const sPartnerApprenticeTextTables[NUM_APPRENTICES] =
{
    sPartnerApprenticeTexts1,
    sPartnerApprenticeTexts2,
    sPartnerApprenticeTexts3,
    sPartnerApprenticeTexts4,
    sPartnerApprenticeTexts5,
    sPartnerApprenticeTexts6,
    sPartnerApprenticeTexts7,
    sPartnerApprenticeTexts8,
    sPartnerApprenticeTexts9,
    sPartnerApprenticeTexts10,
    sPartnerApprenticeTexts11,
    sPartnerApprenticeTexts12,
    sPartnerApprenticeTexts13,
    sPartnerApprenticeTexts14,
    sPartnerApprenticeTexts15,
    sPartnerApprenticeTexts16
};


#include "data/partner_parties.h"
const struct Trainer gBattlePartners[DIFFICULTY_COUNT][PARTNER_COUNT] =
{
#include "data/battle_partners.h"
};

static void (*const sBattleTowerFuncs[])(void) =
{
    [BATTLE_TOWER_FUNC_INIT]                = InitTowerChallenge,
    [BATTLE_TOWER_FUNC_GET_DATA]            = GetTowerData,
    [BATTLE_TOWER_FUNC_SET_DATA]            = SetTowerData,
    [BATTLE_TOWER_FUNC_SET_OPPONENT]        = SetNextFacilityOpponent,
    [BATTLE_TOWER_FUNC_SET_BATTLE_WON]      = SetTowerBattleWon,
    [BATTLE_TOWER_FUNC_GIVE_RIBBONS]        = AwardBattleTowerRibbons,
    [BATTLE_TOWER_FUNC_SAVE]                = SaveTowerChallenge,
    [BATTLE_TOWER_FUNC_GET_OPPONENT_INTRO]  = GetOpponentIntroSpeech,
    [BATTLE_TOWER_FUNC_NOP]                 = BattleTowerNop1,
    [BATTLE_TOWER_FUNC_NOP2]                = BattleTowerNop2,
    [BATTLE_TOWER_FUNC_LOAD_PARTNERS]       = LoadMultiPartnerCandidatesData,
    [BATTLE_TOWER_FUNC_PARTNER_MSG]         = ShowPartnerCandidateMessage,
    [BATTLE_TOWER_FUNC_SET_PARTNER_GFX]     = SetMultiPartnerGfx,
    [BATTLE_TOWER_FUNC_SET_INTERVIEW_DATA]  = SetTowerInterviewData,
};

static const u32 sWinStreakFlags[][2] =
{
    {STREAK_TOWER_SINGLES_50,     STREAK_TOWER_SINGLES_OPEN},
    {STREAK_TOWER_DOUBLES_50,     STREAK_TOWER_DOUBLES_OPEN},
    {STREAK_TOWER_MULTIS_50,      STREAK_TOWER_MULTIS_OPEN},
    {STREAK_TOWER_LINK_MULTIS_50, STREAK_TOWER_LINK_MULTIS_OPEN},
};

static const u32 sWinStreakMasks[][2] =
{
    {~(STREAK_TOWER_SINGLES_50),     ~(STREAK_TOWER_SINGLES_OPEN)},
    {~(STREAK_TOWER_DOUBLES_50),     ~(STREAK_TOWER_DOUBLES_OPEN)},
    {~(STREAK_TOWER_MULTIS_50),      ~(STREAK_TOWER_MULTIS_OPEN)},
    {~(STREAK_TOWER_LINK_MULTIS_50), ~(STREAK_TOWER_LINK_MULTIS_OPEN)},
};

// The challenge number at which an Apprentice can appear, depending on how many of their questions were answered
static const u8 sApprenticeChallengeThreshold[MAX_APPRENTICE_QUESTIONS] =
{
    1, 2, 3, 4, 5, 8, 9, 10, 11, 12
};

// Unknown, unused data
static const u16 sUnused[] = { 179, 141, 200, 183 };

static const u16 sRecordTrainerSpeechWon[] =
{
    EC_WORD_YAY, EC_WORD_YAY, EC_WORD_EXCL_EXCL, EC_WORD_I_VE, EC_WORD_WON, EC_WORD_EXCL_EXCL
};

static const u16 sRecordTrainerSpeechLost[] =
{
    EC_WORD_TOO, EC_WORD_BAD, EC_WORD_ELLIPSIS, EC_WORD_WE, EC_WORD_LOST, EC_WORD_ELLIPSIS
};

// code
void CallBattleTowerFunc(void)
{
    if (gSpecialVar_0x8004 < ARRAY_COUNT(sBattleTowerFuncs) && sBattleTowerFuncs[gSpecialVar_0x8004])
        sBattleTowerFuncs[gSpecialVar_0x8004]();
}

static void InitTowerChallenge(void)
{
    u32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_SAVING;
    gSaveBlock2Ptr->frontier.curChallengeBattleNum = 0;
    gSaveBlock2Ptr->frontier.progress[FRONTIER_FACILITY_TOWER].stage = 0;
    ResetFrontierTrainerIds();
    if (!(gSaveBlock2Ptr->frontier.winStreakActiveFlags & sWinStreakFlags[battleMode][lvlMode]))
        gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] = 0;

    ValidateBattleTowerRecordChecksums();
    SetDynamicWarp(0, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, WARP_ID_NONE);
    TRAINER_BATTLE_PARAM.opponentA = 0;
}

static void GetTowerData(void)
{
    u32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    switch (gSpecialVar_0x8005)
    {
    case 0:
        break;
    case TOWER_DATA_WIN_STREAK:
        gSpecialVar_Result = GetCurrentBattleTowerWinStreak(lvlMode, battleMode);
        break;
    case TOWER_DATA_BEST_WIN_STREAK:
        gSpecialVar_Result = max(GetCurrentBattleTowerWinStreak(lvlMode, battleMode),
                                 gSaveBlock2Ptr->frontier.towerRecordWinStreaks[battleMode][lvlMode]);
        break;
    case TOWER_DATA_WIN_STREAK_ACTIVE:
        gSpecialVar_Result = ((gSaveBlock2Ptr->frontier.winStreakActiveFlags & sWinStreakFlags[battleMode][lvlMode]) != 0);
        break;
    case TOWER_DATA_LVL_MODE:
        gSaveBlock2Ptr->frontier.towerLvlMode = gSaveBlock2Ptr->frontier.lvlMode;
        break;
    }
}

static void SetTowerData(void)
{
    u32 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    switch (gSpecialVar_0x8005)
    {
    case 0:
        break;
    case TOWER_DATA_WIN_STREAK:
        gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] = gSpecialVar_0x8006;
        break;
    case TOWER_DATA_WIN_STREAK_ACTIVE:
        if (gSpecialVar_0x8006)
            gSaveBlock2Ptr->frontier.winStreakActiveFlags |= sWinStreakFlags[battleMode][lvlMode];
        else
            gSaveBlock2Ptr->frontier.winStreakActiveFlags &= sWinStreakMasks[battleMode][lvlMode];
        break;
    case TOWER_DATA_LVL_MODE:
        gSaveBlock2Ptr->frontier.towerLvlMode = gSaveBlock2Ptr->frontier.lvlMode;
        break;
    }
}

static void SetTowerBattleWon(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_EREADER)
        ClearEReaderTrainer(&gSaveBlock2Ptr->frontier.ereaderTrainer);
#endif //FREE_BATTLE_TOWER_E_READER

    gSaveBlock2Ptr->frontier.curChallengeBattleNum++;
    SaveCurrentWinStreak();
    gSpecialVar_Result = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
}


static void SetNextFacilityOpponent(void)
{
    u16 id;
    u32 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    if (battleMode == FRONTIER_MODE_MULTIS || battleMode == FRONTIER_MODE_LINK_MULTIS)
    {
        id = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
        TRAINER_BATTLE_PARAM.opponentA = gSaveBlock2Ptr->frontier.trainerIds[id * 2];
        TRAINER_BATTLE_PARAM.opponentB = gSaveBlock2Ptr->frontier.trainerIds[id * 2 + 1];
        // Anabel takes the first seat. Her partner keeps the other seat and
        // independently builds three legal picks for this desk.
        if (GetFrontierBrainStatus() != FRONTIER_BRAIN_NOT_READY)
            TRAINER_BATTLE_PARAM.opponentA = TRAINER_FRONTIER_BRAIN;
        SetBattleFacilityTrainerGfxId(TRAINER_BATTLE_PARAM.opponentA, 0);
        SetBattleFacilityTrainerGfxId(TRAINER_BATTLE_PARAM.opponentB, 1);
    }
    else
    {
        s32 i;
        while (1)
        {
            id = GetRandomFrontierTrainerId();

            // Ensure trainer wasn't previously fought in this challenge.
            for (i = 0; i < gSaveBlock2Ptr->frontier.curChallengeBattleNum; i++)
            {
                if (gSaveBlock2Ptr->frontier.trainerIds[i] == id)
                    break;
            }
            if (i == gSaveBlock2Ptr->frontier.curChallengeBattleNum)
                break;
        }

        TRAINER_BATTLE_PARAM.opponentA = id;
        SetBattleFacilityTrainerGfxId(TRAINER_BATTLE_PARAM.opponentA, 0);
        if (gSaveBlock2Ptr->frontier.curChallengeBattleNum + 1 < TOWER_MATCHES_PER_CHALLENGE)
            gSaveBlock2Ptr->frontier.trainerIds[gSaveBlock2Ptr->frontier.curChallengeBattleNum] = TRAINER_BATTLE_PARAM.opponentA;
    }
}

// Trainer identity chooses a style. Difficulty comes from set points,
// independent of the order of the trainers in the file.
u16 GetRandomFrontierTrainerId(void)
{
    return DrawFrontierOpponent(VarGet(VAR_FRONTIER_FACILITY), NULL, 0);
}

void SetBattleFacilityTrainerGfxId(u16 trainerId, u8 tempVarId)
{
    if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        SetFrontierBrainObjEventGfx_2();
        return;
    }
    u16 var = tempVarId == 1 ? VAR_OBJ_GFX_ID_1 : tempVarId == 15 ? VAR_OBJ_GFX_ID_E : VAR_OBJ_GFX_ID_0;
    VarSet(var, GetBattleFacilityTrainerGfxId(trainerId));
}

void SetEReaderTrainerGfxId(void)
{
    SetBattleFacilityTrainerGfxId(TRAINER_EREADER, 0);
}

static u16 GetFacilityClassGraphics(u32 facilityClass)
{
    for (u32 i = 0; i < ARRAY_COUNT(gTowerMaleFacilityClasses); i++)
        if (gTowerMaleFacilityClasses[i] == facilityClass)
            return gTowerMaleTrainerGfxIds[i];
    for (u32 i = 0; i < ARRAY_COUNT(gTowerFemaleFacilityClasses); i++)
        if (gTowerFemaleFacilityClasses[i] == facilityClass)
            return gTowerFemaleTrainerGfxIds[i];
    return OBJ_EVENT_GFX_BOY_1;
}

static u8 FacilityClassForPic(u32 pic)
{
    for (u32 i = 0; i < FACILITY_CLASSES_COUNT; i++)
        if (gFacilityClassToPicIndex[i] == pic)
            return i;
    return FACILITY_CLASS_YOUNGSTER;
}

u16 GetFrontierFacilityTrainerGraphics(const struct Trainer *trainer)
{
    if (trainer->trainerPic >= FRONTIER_PIC_FIRST && trainer->trainerPic <= FRONTIER_PIC_LAST)
        return FRONTIER_GFX_FIRST + trainer->trainerPic - FRONTIER_PIC_FIRST;
    switch (trainer->trainerPic)
    {
    case TRAINER_PIC_LEADER_ROXANNE: return OBJ_EVENT_GFX_ROXANNE;
    case TRAINER_PIC_LEADER_BRAWLY: return OBJ_EVENT_GFX_BRAWLY;
    case TRAINER_PIC_LEADER_WATTSON: return OBJ_EVENT_GFX_WATTSON;
    case TRAINER_PIC_LEADER_FLANNERY: return OBJ_EVENT_GFX_FLANNERY;
    case TRAINER_PIC_LEADER_NORMAN: return OBJ_EVENT_GFX_NORMAN;
    case TRAINER_PIC_LEADER_WINONA: return OBJ_EVENT_GFX_WINONA;
    case TRAINER_PIC_LEADER_TATE_AND_LIZA: return OBJ_EVENT_GFX_TATE;
    case TRAINER_PIC_LEADER_JUAN: return OBJ_EVENT_GFX_JUAN;
    case TRAINER_PIC_ELITE_FOUR_SIDNEY: return OBJ_EVENT_GFX_SIDNEY;
    case TRAINER_PIC_ELITE_FOUR_PHOEBE: return OBJ_EVENT_GFX_PHOEBE;
    case TRAINER_PIC_ELITE_FOUR_GLACIA: return OBJ_EVENT_GFX_GLACIA;
    case TRAINER_PIC_ELITE_FOUR_DRAKE: return OBJ_EVENT_GFX_DRAKE;
    case TRAINER_PIC_CHAMPION_WALLACE: return OBJ_EVENT_GFX_WALLACE;
    case TRAINER_PIC_STEVEN: return OBJ_EVENT_GFX_STEVEN;
    case TRAINER_PIC_AQUA_LEADER_ARCHIE: return OBJ_EVENT_GFX_ARCHIE;
    case TRAINER_PIC_MAGMA_LEADER_MAXIE: return OBJ_EVENT_GFX_MAXIE;
    case TRAINER_PIC_PROF_BIRCH: return OBJ_EVENT_GFX_PROF_BIRCH;
    case TRAINER_PIC_WALLY: return OBJ_EVENT_GFX_WALLY;
    case TRAINER_PIC_MAY: return OBJ_EVENT_GFX_MAY_NORMAL;
    case TRAINER_PIC_BRENDAN: return OBJ_EVENT_GFX_BRENDAN_NORMAL;
    case TRAINER_PIC_SALON_MAIDEN_ANABEL: return OBJ_EVENT_GFX_ANABEL;
    case TRAINER_PIC_DOME_ACE_TUCKER: return OBJ_EVENT_GFX_TUCKER;
    case TRAINER_PIC_PALACE_MAVEN_SPENSER: return OBJ_EVENT_GFX_SPENSER;
    case TRAINER_PIC_ARENA_TYCOON_GRETA: return OBJ_EVENT_GFX_GRETA;
    case TRAINER_PIC_FACTORY_HEAD_NOLAND: return OBJ_EVENT_GFX_NOLAND;
    case TRAINER_PIC_PIKE_QUEEN_LUCY: return OBJ_EVENT_GFX_LUCY;
    case TRAINER_PIC_PYRAMID_KING_BRANDON: return OBJ_EVENT_GFX_BRANDON;
    default: return GetFacilityClassGraphics(FacilityClassForPic(trainer->trainerPic));
    }
}

u16 GetBattleFacilityTrainerGfxId(u16 trainerId)
{
    if (IsFrontierTrainerId(trainerId))
        return GetFrontierFacilityTrainerGraphics(GetFrontierOpponent(trainerId));
    return GetFacilityClassGraphics(GetFrontierTrainerFacilityClass(trainerId));
}

void PutNewBattleTowerRecord(struct EmeraldBattleTowerRecord *newRecordEm)
{
    u16 slotValues[6];
    u16 slotIds[6];
    s32 i, j, k;
    s32 slotsCount = 0;
    struct EmeraldBattleTowerRecord *newRecord = newRecordEm; // Needed to match.

    // Find a record slot of the same player and replace it.
    for (i = 0; i < BATTLE_TOWER_RECORD_COUNT; i++)
    {
        k = 0;
        for (j = 0; j < TRAINER_ID_LENGTH; j++)
        {
            if (gSaveBlock2Ptr->frontier.towerRecords[i].trainerId[j] != newRecord->trainerId[j])
                break;
        }
        if (j == TRAINER_ID_LENGTH)
        {
            for (k = 0; k < PLAYER_NAME_LENGTH; k++)
            {
            // Incorrect index being used
            #ifdef BUGFIX
                #define INDEX k
            #else
                #define INDEX j
            #endif
                if (gSaveBlock2Ptr->frontier.towerRecords[i].name[INDEX] != newRecord->name[INDEX])
                    break;
                if (newRecord->name[INDEX] == EOS)
                {
                    k = PLAYER_NAME_LENGTH;
                    break;
                }
            }
        }

        if (k == PLAYER_NAME_LENGTH)
            break;
    }
    if (i < BATTLE_TOWER_RECORD_COUNT)
    {
        gSaveBlock2Ptr->frontier.towerRecords[i] = *newRecord;
        return;
    }

    // Find an empty record slot.
    for (i = 0; i < BATTLE_TOWER_RECORD_COUNT; i++)
    {
        if (gSaveBlock2Ptr->frontier.towerRecords[i].winStreak == 0)
            break;
    }
    if (i < BATTLE_TOWER_RECORD_COUNT)
    {
        gSaveBlock2Ptr->frontier.towerRecords[i] = *newRecord;
        return;
    }

    // Find possible slots to replace the record.
    slotValues[0] = gSaveBlock2Ptr->frontier.towerRecords[0].winStreak;
    slotIds[0] = 0;
    slotsCount++;

    for (i = 1; i < BATTLE_TOWER_RECORD_COUNT; i++)
    {
        for (j = 0; j < slotsCount; j++)
        {
            if (gSaveBlock2Ptr->frontier.towerRecords[i].winStreak < slotValues[j])
            {
                j = 0;
                slotsCount = 1;
                slotValues[0] = gSaveBlock2Ptr->frontier.towerRecords[i].winStreak;
                slotIds[0] = i;
                break;
            }
            else if (gSaveBlock2Ptr->frontier.towerRecords[i].winStreak > slotValues[j])
            {
                break;
            }
        }

        if (j == slotsCount)
        {
            slotValues[slotsCount] = gSaveBlock2Ptr->frontier.towerRecords[i].winStreak;
            slotIds[slotsCount] = i;
            slotsCount++;
        }
    }

    i = Random() % slotsCount;
    gSaveBlock2Ptr->frontier.towerRecords[slotIds[i]] = *newRecord;
}

u8 GetFrontierTrainerFrontSpriteId(u16 trainerId)
{

#if FREE_BATTLE_TOWER_E_READER == FALSE
    if (trainerId == TRAINER_EREADER)
    {
        return gFacilityClassToPicIndex[gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass];
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
#else
    if (trainerId == TRAINER_FRONTIER_BRAIN)
#endif //FREE_BATTLE_TOWER_E_READER
    {
        return GetFrontierBrainTrainerPicIndex();
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        return GetFrontierOpponent(trainerId)->trainerPic;
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        return gFacilityClassToPicIndex[gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].facilityClass];
    }
    else
    {
        return gFacilityClassToPicIndex[gApprentices[gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id].facilityClass];
    }
}

enum TrainerClassID GetFrontierOpponentClass(u16 trainerId)
{
    enum TrainerClassID trainerClass = 0;
    enum DifficultyLevel difficulty = GetBattlePartnerDifficultyLevel(trainerId);

#if FREE_BATTLE_TOWER_E_READER == FALSE
    if (trainerId == TRAINER_EREADER)
    {
        trainerClass = gFacilityClassToTrainerClass[gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass];
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
#else
    if (trainerId == TRAINER_FRONTIER_BRAIN)
#endif //FREE_BATTLE_TOWER_E_READER
    {
        return GetFrontierBrainTrainerClass();
    }
    else if (trainerId > TRAINER_PARTNER(PARTNER_NONE))
    {
        trainerClass = gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].trainerClass;
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        trainerClass = GetFrontierOpponent(trainerId)->trainerClass;
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        trainerClass = gFacilityClassToTrainerClass[gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].facilityClass];
    }
    else
    {
        trainerClass = gFacilityClassToTrainerClass[gApprentices[gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id].facilityClass];
    }

    return trainerClass;
}

u8 GetFrontierTrainerFacilityClass(u16 trainerId)
{
    u8 facilityClass;

    if (trainerId == TRAINER_EREADER)
    {
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        facilityClass = gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass;
    #else
        facilityClass = 0;
    #endif //FREE_BATTLE_TOWER_E_READER
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        facilityClass = FacilityClassForPic(GetFrontierOpponent(trainerId)->trainerPic);
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        facilityClass = gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].facilityClass;
    }
    else
    {
        facilityClass = gApprentices[gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id].facilityClass;
    }

    return facilityClass;
}

void GetFrontierTrainerDisplayName(u8 *dst, u16 trainerId)
{
    const struct Trainer *trainer = GetFrontierOpponent(trainerId);
    if (trainer != NULL)
        StringCopy(dst, trainer->trainerName);
    else
        GetFrontierTrainerName(dst, trainerId);
}

void GetFrontierTrainerName(u8 *dst, u16 trainerId)
{
    s32 i = 0;
    enum DifficultyLevel difficulty = GetBattlePartnerDifficultyLevel(trainerId);

    if (trainerId == TRAINER_EREADER)
    {
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        for (i = 0; i < PLAYER_NAME_LENGTH; i++)
            dst[i] = gSaveBlock2Ptr->frontier.ereaderTrainer.name[i];
    #endif //FREE_BATTLE_TOWER_E_READER
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        CopyFrontierBrainTrainerName(dst);
        return;
    }
    else if (trainerId > TRAINER_PARTNER(PARTNER_NONE))
    {
        for (i = 0; gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].trainerName[i] != EOS; i++)
            dst[i] = gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].trainerName[i];
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        for (i = 0; i < PLAYER_NAME_LENGTH; i++)
            dst[i] = GetFrontierOpponent(trainerId)->trainerName[i];
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        struct EmeraldBattleTowerRecord *record = &gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND];
        TVShowConvertInternationalString(dst, record->name, record->language);
        return;
    }
    else
    {
        u8 id, language;

        struct Apprentice *apprentice = &gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE];
        id = apprentice->id;
        language = apprentice->language;
        TVShowConvertInternationalString(dst, GetApprenticeNameInLanguage(id, language), language);
        return;
    }

    dst[i] = EOS;
}

static bool8 IsFrontierTrainerFemale(u16 trainerId)
{
    u32 i;
    u8 facilityClass;

    if (trainerId == TRAINER_EREADER)
    {
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        facilityClass = gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass;
    #else
        facilityClass = 0;
    #endif //FREE_BATTLE_TOWER_E_READER
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        return IsFrontierBrainFemale();
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        return (GetFrontierOpponent(trainerId)->encounterMusic_gender & F_TRAINER_FEMALE) != 0;
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        facilityClass = gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].facilityClass;
    }
    else
    {
        facilityClass = gApprentices[gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id].facilityClass;
    }

    // Search female classes.
    for (i = 0; i < ARRAY_COUNT(gTowerFemaleFacilityClasses); i++)
    {
        if (gTowerFemaleFacilityClasses[i] == facilityClass)
            break;
    }
    if (i != ARRAY_COUNT(gTowerFemaleFacilityClasses))
        return TRUE;
    else
        return FALSE;
}

void FillFrontierTrainerParty(u8 monsCount)
{
    ZeroEnemyPartyMons();
    FillTrainerParty(TRAINER_BATTLE_PARAM.opponentA, 0, monsCount, GetFrontierEnemyMonLevel(gSaveBlock2Ptr->frontier.lvlMode));
}

void FillFrontierTrainersParties(u8 monsCount)
{
    u8 level = GetFrontierEnemyMonLevel(gSaveBlock2Ptr->frontier.lvlMode);
    ZeroEnemyPartyMons();
    FillTrainerParty(TRAINER_BATTLE_PARAM.opponentA, 0, monsCount, level);
    FillTrainerParty(TRAINER_BATTLE_PARAM.opponentB, MULTI_PARTY_SIZE, monsCount, level);
}


void CreateFacilityMon(const struct TrainerMon *fmon, u16 level, u8 fixedIV, u32 otID, u32 flags, struct Pokemon *dst)
{
    u8 ball = (fmon->ball == 0xFF) ? Random() % POKEBALL_COUNT : fmon->ball;
    u16 move;
    u32 personality, friendship, j;
    u32 hiddenNature = fmon->nature;
    enum Ability ability;

    personality = GenerateFacilityMonPersonality(fmon);
    CreateMon(dst, fmon->species, level, fixedIV, TRUE, personality, OT_ID_PRESET, otID);

    friendship = MAX_FRIENDSHIP;
    // Give the chosen Pokémon its specified moves.
    for (j = 0; j < MAX_MON_MOVES; j++)
    {
        move = fmon->moves[j];
        if (flags & FLAG_FRONTIER_MON_FACTORY && move == MOVE_RETURN)
            move = MOVE_FRUSTRATION;

        SetMonMoveSlot(dst, move, j);
        if (GetMoveEffect(move) == EFFECT_FRUSTRATION)
            friendship = 0;  // Frustration is more powerful the lower the pokemon's friendship is.
    }

    SetMonData(dst, MON_DATA_FRIENDSHIP, &friendship);
    if (!(flags & FLAG_FRONTIER_MON_NO_ITEM))
        SetMonData(dst, MON_DATA_HELD_ITEM, &fmon->heldItem);
    SetMonData(dst, MON_DATA_HIDDEN_NATURE, &hiddenNature);

    // try to set ability. Otherwise, random of non-hidden as per vanilla
    if (fmon->ability != ABILITY_NONE)
    {
        const struct SpeciesInfo *speciesInfo = &gSpeciesInfo[fmon->species];
        u32 maxAbilities = ARRAY_COUNT(speciesInfo->abilities);
        for (ability = 0; ability < maxAbilities; ++ability)
        {
            if (speciesInfo->abilities[ability] == fmon->ability)
                break;
        }
        if (ability >= maxAbilities)
            ability = 0;
        SetMonData(dst, MON_DATA_ABILITY_NUM, &ability);
    }

    if (fmon->ev != NULL)
    {
        SetMonData(dst, MON_DATA_HP_EV, &(fmon->ev[0]));
        SetMonData(dst, MON_DATA_ATK_EV, &(fmon->ev[1]));
        SetMonData(dst, MON_DATA_DEF_EV, &(fmon->ev[2]));
        SetMonData(dst, MON_DATA_SPATK_EV, &(fmon->ev[3]));
        SetMonData(dst, MON_DATA_SPDEF_EV, &(fmon->ev[4]));
        SetMonData(dst, MON_DATA_SPEED_EV, &(fmon->ev[5]));
    }

    if (fmon->hasFixedIv || fmon->iv)
        SetMonData(dst, MON_DATA_IVS, &(fmon->iv));

    if (RandomUniform(RNG_NONE, 1, 256) == 69)
    {
        bool32 data = TRUE;
        SetMonData(dst, MON_DATA_IS_SHINY, &data);
    }
    if (fmon->teraType)
    {
        enum Type data = fmon->teraType;
        if (fmon->teraDefense && fmon->teraFlex)
        {
            const enum Type options[] = {fmon->teraType, fmon->teraDefense, fmon->teraFlex};
            data = options[RandomUniform(RNG_FRONTIER_TERA, 0, ARRAY_COUNT(options) - 1)];
            dst->box.frontierTera = TRUE;
        }
        SetMonData(dst, MON_DATA_TERA_TYPE, &data);
    }

    if (ball != BALL_STRANGE)
        SetMonData(dst, MON_DATA_POKEBALL, &ball);
    CalculateMonStats(dst);
}

void CreateFacilityMonSeeded(const struct TrainerMon *set, u16 level, u8 fixedIV, u32 otId, u32 seed, struct Pokemon *mon)
{
    rng_value_t oldRng = PushRandomSeed(seed);
    CreateFacilityMon(set, level, fixedIV, otId, 0, mon);
    PopRandomSeed(oldRng);
}

static u32 GenerateFacilityMonPersonality(const struct TrainerMon *fmon)
{
    u32 personality = Random32();
    u32 personalityNature;
    u32 natureOffset;

    switch (fmon->gender)
    {
    case TRAINER_MON_MALE:
        personality = (personality & 0xFFFFFF00) | GeneratePersonalityForGender(MON_MALE, fmon->species);
        break;
    case TRAINER_MON_FEMALE:
        personality = (personality & 0xFFFFFF00) | GeneratePersonalityForGender(MON_FEMALE, fmon->species);
        break;
    case TRAINER_MON_RANDOM_GENDER:
        personality = (personality & 0xFFFFFF00) | (Random() & 0xFF);
        break;
    }

    personalityNature = GetNatureFromPersonality(personality);
    natureOffset = (fmon->nature + NUM_NATURES - personalityNature) % NUM_NATURES;
    personality += ((natureOffset * 21) % NUM_NATURES) << 8;
    return personality;
}

static bool32 IsBattleArenaBannedMoveEffect(enum BattleMoveEffects effect)
{
    switch (effect)
    {
    case EFFECT_TELEPORT:
    case EFFECT_HIT_ESCAPE:
    case EFFECT_PARTING_SHOT:
    case EFFECT_BATON_PASS:
    case EFFECT_CHILLY_RECEPTION:
    case EFFECT_SHED_TAIL:
        return TRUE;
    default:
        return FALSE;
    }
}

bool32 IsBattleArenaBannedTrainerMon(const struct TrainerMon *fmon)
{
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (IsBattleArenaBannedMoveEffect(GetMoveEffect(fmon->moves[i])))
            return TRUE;
    }

    return FALSE;
}

static void FillTrainerParty(u16 trainerId, u8 firstMonId, u8 monCount, u8 level)
{
    s32 i, j;
    u16 chosenMonIndices[FRONTIER_ROSTER_SIZE];
    u8 fixedIV = 0;
    u32 otID = 0;

    if (IsFrontierTrainerId(trainerId))
    {
        // Normal battle frontier trainer.
        fixedIV = MAX_PER_STAT_IVS;
    }
    else if (trainerId == TRAINER_EREADER)
    {
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        for (i = firstMonId; i < firstMonId + FRONTIER_PARTY_SIZE; i++)
            CreateBattleTowerMon(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.ereaderTrainer.party[i - firstMonId]);
    #endif //FREE_BATTLE_TOWER_E_READER
        return;
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        CreateFrontierBrainPokemon(monCount);
        return;
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        // Record mixed player.
        for (j = 0, i = firstMonId; i < firstMonId + min(monCount, FRONTIER_ROSTER_SIZE); j++, i++)
        {
            if (gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].party[j].species != SPECIES_NONE)
            {
                CreateBattleTowerMon_HandleLevel(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].party[j], TRUE);
            }
        }
        return;
    }
    else
    {
        // Apprentice.
        for (i = firstMonId; i < firstMonId + FRONTIER_PARTY_SIZE; i++)
            CreateApprenticeMon(&gEnemyParty[i], &gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE], i - firstMonId);
        return;
    }

    // Brandon uses his own roster above. Only floor trainers go without items.
    u32 flags = (gBattleTypeFlags & BATTLE_TYPE_PYRAMID) ? FLAG_FRONTIER_MON_NO_ITEM : 0;

    // Check both teams for duplicate species and held items in multi battles.
    i = 0;
    otID = Random32();
    while (i != monCount)
    {
        // The two Pike opponents share one team allowance. Tower Multi
        // trainers each receive their own allowance.
        u16 monId = firstMonId && VarGet(VAR_FRONTIER_FACILITY) != FRONTIER_FACILITY_TOWER
            ? ChooseFrontierSetWithLimit(trainerId, chosenMonIndices, i, 0)
            : ChooseFrontierTrainerSet(trainerId, chosenMonIndices, i);

        // Ensure this Pokémon species isn't a duplicate.
        for (j = 0; j < i + firstMonId; j++)
        {
            if (FrontierSameSpecies(GetMonData(&gEnemyParty[j], MON_DATA_SPECIES), gCustomBattleFrontierMons[monId].species))
                break;
        }
        if (j != i + firstMonId)
            continue;

        // Ensure this Pokemon's held item isn't a duplicate.
        for (j = 0; j < i + firstMonId; j++)
        {
            if (GetMonData(&gEnemyParty[j], MON_DATA_HELD_ITEM, NULL) != ITEM_NONE
             && GetMonData(&gEnemyParty[j], MON_DATA_HELD_ITEM, NULL) == gCustomBattleFrontierMons[monId].heldItem)
                break;
        }
        if (j != i + firstMonId)
            continue;

        if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_ARENA
         && IsBattleArenaBannedTrainerMon(&gCustomBattleFrontierMons[monId]))
            continue;

        chosenMonIndices[i] = monId;
        SetFrontierPreviewSet(firstMonId + i, monId);

        // Place the chosen Pokémon into the trainer's party.
        CreateFacilityMon(&gCustomBattleFrontierMons[monId], level, fixedIV, otID, flags, &gEnemyParty[i + firstMonId]);

        // The Pokémon was successfully added to the trainer's party, so it's safe to move on to
        // the next party slot.
        i++;
    }
}



static void FillFactoryTrainerParty(void)
{
    ZeroEnemyPartyMons();
    FillFactoryFrontierTrainerParty(TRAINER_BATTLE_PARAM.opponentA, 0);
}

static void FillFactoryFrontierTrainerParty(u16 trainerId, u8 firstMonId)
{
    u8 i;
    u8 fixedIV;

    if (IsFrontierTrainerId(trainerId))
    {
        u8 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
        u8 challengeNum = gSaveBlock2Ptr->frontier.factoryWinStreaks[battleMode][FRONTIER_LVL_50] / FACTORY_MATCHES_PER_CHALLENGE;
        if (gSaveBlock2Ptr->frontier.curChallengeBattleNum < FACTORY_MATCHES_PER_CHALLENGE - 1)
            fixedIV = GetFactoryMonFixedIV(challengeNum, FALSE);
        else
            fixedIV = GetFactoryMonFixedIV(challengeNum, TRUE); // Last trainer in challenge uses higher IVs
    }
    else if (trainerId == TRAINER_EREADER)
    {
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        for (i = firstMonId; i < firstMonId + FRONTIER_PARTY_SIZE; i++)
            CreateBattleTowerMon(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.ereaderTrainer.party[i - firstMonId]);
    #endif //FREE_BATTLE_TOWER_E_READER
        return;
    }
    else if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        FillFactoryBrainParty();
        return;
    }
    else
    {
        fixedIV = MAX_PER_STAT_IVS;
    }
    for (i = 0; i < FACTORY_TEAM_SIZE; i++)
        CreateFactoryOpponent(i, gFrontierTempParty[i], fixedIV);
}


static bool32 KeepFrontierWordCase(u16 word)
{
    switch (EC_GROUP(word))
    {
    case EC_GROUP_POKEMON:
    case EC_GROUP_POKEMON_NATIONAL:
    case EC_GROUP_MOVE_1:
    case EC_GROUP_MOVE_2:
        return TRUE;
    }

    switch (word)
    {
    case EC_WORD_POKEMON:
    case EC_WORD_POKENAV:
    case EC_WORD_POKEDEX:
    case EC_WORD_POKEBLOCK:
    case EC_WORD_PC:
    case EC_WORD_MC:
    case EC_WORD_MR:
    case EC_WORD_MRS:
    case EC_WORD_BATTLE_TOWER:
    case EC_WORD_BATTLE_ROOM:
    case EC_WORD_HALL_OF_FAME:
    case EC_WORD_SECRET_BASE:
    case EC_WORD_SP_ABILITY:
        return TRUE;
    }
    return FALSE;
}

static bool32 IsFrontierPunctuation(u8 c)
{
    return c == CHAR_EXCL_MARK || c == CHAR_QUESTION_MARK || c == CHAR_ELLIPSIS || c == CHAR_PERIOD;
}

void FrontierSpeechToString(const u16 *words)
{
    // Easy Chat entries can be whole phrases. Case them before wrapping so
    // moving a word to the next line doesn't start a new sentence.
    u8 *dest = gStringVar4;
    bool32 sentenceStart = TRUE;
    for (u32 i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
    {
        u16 word = words[i];
        const u8 *text = GetEasyChatWordText(word);
        if (*text == EOS)
            continue;
        if (dest != gStringVar4 && !IsFrontierPunctuation(*text))
            *dest++ = CHAR_SPACE;

        bool32 keepCase = KeepFrontierWordCase(word);
        for (u32 j = 0; text[j] != EOS; j++)
        {
            u8 c = text[j];
            bool32 pronoun = c == CHAR_I && (j == 0 || text[j - 1] == CHAR_SPACE)
                          && (text[j + 1] == EOS || text[j + 1] == CHAR_SPACE || text[j + 1] == CHAR_SGL_QUOTE_RIGHT);
            if (!keepCase && !sentenceStart && !pronoun && c >= CHAR_A && c <= CHAR_Z)
                c += CHAR_a - CHAR_A;
            *dest++ = c;
            if (c != CHAR_SPACE)
                sentenceStart = IsFrontierPunctuation(c) && word != EC_WORD_MR && word != EC_WORD_MRS;
        }
    }
    *dest = EOS;
    BreakStringNaive(gStringVar4, 204, 2, FONT_NORMAL, SHOW_SCROLL_PROMPT);
}

static void GetOpponentIntroSpeech(void)
{
    u16 trainerId = gSpecialVar_0x8005 ? TRAINER_BATTLE_PARAM.opponentB : TRAINER_BATTLE_PARAM.opponentA;
    CopyFrontierTrainerText(FRONTIER_BEFORE_TEXT, trainerId);
}

// Keep the full rosters separate from the party backed up at registration.
// A new game of a series always starts from the same two teams.
static EWRAM_DATA struct
{
    struct Pokemon player[PARTY_SIZE];
    struct Pokemon opponent[PARTY_SIZE];
    u32 flags;
    u16 opponentA, opponentB, partner;
    u8 source[PARTY_SIZE];
    u8 selected[PARTY_SIZE];
    u8 facility, mode, type;
    struct FrontierScore score;
    bool8 active;
} sFrontierMatch = {0};

u32 FrontierBringSize(u32 facility, u32 mode)
{
    if (facility == FRONTIER_FACILITY_TOWER && (mode == FRONTIER_MODE_MULTIS || mode == FRONTIER_MODE_LINK_MULTIS))
        return MULTI_PARTY_SIZE;
    if (facility == FRONTIER_FACILITY_FACTORY)
        return 0;
    if (facility == FRONTIER_FACILITY_PYRAMID)
        return PYRAMID_ROSTER_SIZE;
    return FRONTIER_ROSTER_SIZE;
}

u32 FrontierPickSize(u32 facility, u32 mode, u32 available, bool32 brain)
{
    if (facility == FRONTIER_FACILITY_PIKE)
        return min(available, brain ? FRONTIER_DOUBLES_PARTY_SIZE : FRONTIER_PARTY_SIZE);
    if (facility == FRONTIER_FACILITY_TOWER && (mode == FRONTIER_MODE_MULTIS || mode == FRONTIER_MODE_LINK_MULTIS))
        return min(available, FRONTIER_MULTI_PARTY_SIZE);
    return min(available, FRONTIER_DOUBLES_PARTY_SIZE);
}

static bool32 IsFrontierSeries(u32 facility)
{
    return facility == FRONTIER_FACILITY_TOWER || facility == FRONTIER_FACILITY_DOME || facility == FRONTIER_FACILITY_PALACE;
}

enum FrontierMatchResult FrontierRecordGame(struct FrontierScore *score, u32 facility, u32 outcome)
{
    u32 target = IsFrontierSeries(facility) ? 2 : 1;
    if (outcome == B_OUTCOME_WON)
        score->player++;
    else if (outcome == B_OUTCOME_LOST || outcome == B_OUTCOME_FORFEITED)
        score->opponent++;
    else
        return FRONTIER_MATCH_ABORTED;

    if (score->player >= target)
        return FRONTIER_MATCH_WON;
    if (score->opponent >= target)
        return FRONTIER_MATCH_LOST;
    return FRONTIER_MATCH_NEXT_GAME;
}

// Called exactly once per resolved match, independently of game count.
void FrontierTrackMatch(u32 facility, enum FrontierMatchResult result, bool32 brain)
{
    if (facility >= NUM_FRONTIER_FACILITIES)
        return;
    struct FrontierProgress *progress = &gSaveBlock2Ptr->frontier.progress[facility];
    if (result == FRONTIER_MATCH_WON)
    {
        if (progress->matchesWon < UINT32_MAX)
            progress->matchesWon++;
        if (brain && progress->brainWins < UINT16_MAX)
            progress->brainWins++;
        if (progress->stage < UINT16_MAX)
            progress->stage++;
        progress->bestStage = max(progress->stage, progress->bestStage);
    }
    else if (result == FRONTIER_MATCH_LOST)
    {
        if (progress->matchesLost < UINT32_MAX)
            progress->matchesLost++;
        if (brain && progress->brainLosses < UINT16_MAX)
            progress->brainLosses++;
    }
}

void FrontierTrackClear(u32 facility, u32 points)
{
    if (facility >= NUM_FRONTIER_FACILITIES)
        return;
    struct FrontierProgress *progress = &gSaveBlock2Ptr->frontier.progress[facility];
    if (progress->clears < UINT16_MAX)
        progress->clears++;
    progress->bpEarned += min(points, UINT32_MAX - progress->bpEarned);
}

void FrontierAppendScore(u8 *text)
{
    if (sFrontierMatch.active && IsFrontierSeries(sFrontierMatch.facility))
    {
        u8 score[] = _(" 0-0");
        score[1] += sFrontierMatch.score.player;
        score[3] += sFrontierMatch.score.opponent;
        StringAppend(text, score);
    }
}

static void PrepareFrontierGame(void)
{
    u32 count = 0;
    u32 flags = sFrontierMatch.flags;
    u32 bring = sFrontierMatch.facility == FRONTIER_FACILITY_FACTORY
        ? FACTORY_TEAM_SIZE : FrontierBringSize(sFrontierMatch.facility, sFrontierMatch.mode);
    u32 pick;
    TRAINER_BATTLE_PARAM.opponentA = sFrontierMatch.opponentA;
    TRAINER_BATTLE_PARAM.opponentB = sFrontierMatch.opponentB;
    gPartnerTrainerId = sFrontierMatch.partner;
    gBattleScripting.specialTrainerBattleType = sFrontierMatch.type;
    memcpy(gEnemyParty, sFrontierMatch.opponent, sizeof(sFrontierMatch.opponent));
    ZeroPlayerPartyMons();
    for (u32 i = 0; i < bring; i++)
    {
        if (BXPY_IsValid(&sFrontierMatch.player[i]))
        {
            sFrontierMatch.source[count] = i;
            gPlayerParty[count++] = sFrontierMatch.player[i];
        }
    }
    if (flags & BATTLE_TYPE_INGAME_PARTNER)
        memcpy(&gPlayerParty[MULTI_PARTY_SIZE], &sFrontierMatch.player[MULTI_PARTY_SIZE], MULTI_PARTY_SIZE * sizeof(struct Pokemon));
    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();

    pick = FrontierPickSize(sFrontierMatch.facility, sFrontierMatch.mode, count,
                            sFrontierMatch.opponentA == TRAINER_FRONTIER_BRAIN);
    BXPY_InitFrontier(bring, pick, flags);
}

bool32 IsBXPYBattle(void)
{
    return sFrontierMatch.active || (gBattleTypeFlags & BATTLE_TYPE_PREPARED_FACILITY) || FlagGet(B_FLAG_BXPY);
}

static void Task_WaitForFrontierPreview(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    DestroyTask(taskId);
    PrepareFrontierGame();
}

static void FrontierStartPreview(u32 type)
{
    sFrontierMatch.active = TRUE;
    sFrontierMatch.score = (struct FrontierScore){0};
    sFrontierMatch.type = type;
    sFrontierMatch.facility = VarGet(VAR_FRONTIER_FACILITY);
    sFrontierMatch.mode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    if (sFrontierMatch.facility == FRONTIER_FACILITY_PIKE)
        sFrontierMatch.mode = FRONTIER_MODE_DOUBLES;
    sFrontierMatch.flags = gBattleTypeFlags;
    sFrontierMatch.opponentA = TRAINER_BATTLE_PARAM.opponentA;
    sFrontierMatch.opponentB = TRAINER_BATTLE_PARAM.opponentB;
    sFrontierMatch.partner = gPartnerTrainerId;
    memcpy(sFrontierMatch.player, gPlayerParty, sizeof(sFrontierMatch.player));
    memcpy(sFrontierMatch.opponent, gEnemyParty, sizeof(sFrontierMatch.opponent));
    // Later games return from an already black battle screen. Only the
    // initial preview needs the field's weather-aware fade.
    FadeScreen(FADE_TO_BLACK, 0);
    CreateTask(Task_WaitForFrontierPreview, 1);
}

void FrontierTrackSelection(const u8 *slots)
{
    memcpy(sFrontierMatch.selected, slots, sizeof(sFrontierMatch.selected));
}

static void RestoreFrontierRosters(bool32 played)
{
    // Pike and Pyramid carry damage, status, PP and held items between rooms.
    if (played && (sFrontierMatch.facility == FRONTIER_FACILITY_PIKE || sFrontierMatch.facility == FRONTIER_FACILITY_PYRAMID))
    {
        for (u32 i = 0; i < PARTY_SIZE; i++)
        {
            u32 slot = sFrontierMatch.selected[i];
            if (slot < PARTY_SIZE)
                sFrontierMatch.player[sFrontierMatch.source[slot]] = gPlayerParty[i];
        }
    }
    if (sFrontierMatch.flags & BATTLE_TYPE_INGAME_PARTNER)
    {
        ZeroPlayerPartyMons();
        memcpy(gPlayerParty, sFrontierMatch.player, MULTI_PARTY_SIZE * sizeof(struct Pokemon));
    }
    else
        memcpy(gPlayerParty, sFrontierMatch.player, sizeof(sFrontierMatch.player));
    memcpy(gEnemyParty, sFrontierMatch.opponent, sizeof(sFrontierMatch.opponent));
    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();
    sFrontierMatch.active = FALSE;
}

static void HandleSpecialTrainerBattleEnd(void)
{
    s32 i;

    if (sFrontierMatch.active)
    {
        gBattleScripting.specialTrainerBattleType = sFrontierMatch.type;
        enum FrontierMatchResult result = FrontierRecordGame(&sFrontierMatch.score, sFrontierMatch.facility, gBattleOutcome);
        FrontierTrackMatch(sFrontierMatch.facility, result, sFrontierMatch.opponentA == TRAINER_FRONTIER_BRAIN);
        if (result == FRONTIER_MATCH_NEXT_GAME)
        {
            PrepareFrontierGame();
            return;
        }
        RestoreFrontierRosters(TRUE);
    }

    switch (gBattleScripting.specialTrainerBattleType)
    {
    case SPECIAL_BATTLE_TOWER:
    case SPECIAL_BATTLE_DOME:
    case SPECIAL_BATTLE_PALACE:
    case SPECIAL_BATTLE_ARENA:
    case SPECIAL_BATTLE_FACTORY:
    case SPECIAL_BATTLE_PIKE_SINGLE:
    case SPECIAL_BATTLE_PIKE_DOUBLE:
    case SPECIAL_BATTLE_PYRAMID:
        if (gSaveBlock2Ptr->frontier.battlesCount < 0xFFFFFF)
        {
            gSaveBlock2Ptr->frontier.battlesCount++;
            if (gSaveBlock2Ptr->frontier.battlesCount % 20 == 0)
                UpdateGymLeaderRematch();
        }
        else
        {
            gSaveBlock2Ptr->frontier.battlesCount = 0xFFFFFF;
        }
        break;
    case SPECIAL_BATTLE_SECRET_BASE:
        for (i = 0; i < PARTY_SIZE; i++)
        {
            u16 itemBefore = GetMonData(GetSavedPlayerPartyMon(i), MON_DATA_HELD_ITEM);
            SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &itemBefore);
        }
        break;
    case SPECIAL_BATTLE_EREADER:
        CopyEReaderTrainerFarewellMessage();
        break;
    case SPECIAL_BATTLE_MULTI:
        for (i = 0; i < 3; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES))
                SavePlayerPartyMon(i, &gPlayerParty[i]);
        }
        break;
    }

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void FrontierPreviewExit(bool32 confirmed)
{
    if (!confirmed)
    {
        RestoreFrontierRosters(FALSE);
        gBattleTypeFlags = 0;
        gBattleOutcome = B_OUTCOME_FORFEITED;
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        return;
    }

    gBattleTypeFlags = sFrontierMatch.flags;
    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();
    gMain.savedCallback = HandleSpecialTrainerBattleEnd;
    // Preview has already faded to black and freed the field display.
    // Starting another overworld transition here would wait on field tasks.
    PlayMapChosenOrBattleBGM(0);
    SetMainCallback2(CB2_InitBattle);
}

static void Task_StartBattleAfterTransition(u8 taskId)
{
    if (IsBattleTransitionDone() == TRUE)
    {
        gMain.savedCallback = HandleSpecialTrainerBattleEnd;
        SetMainCallback2(CB2_InitBattle);
        DestroyTask(taskId);
    }
}

void DoSpecialTrainerBattle(void)
{
    s32 i;

    gBattleScripting.specialTrainerBattleType = gSpecialVar_0x8004;
    switch (gSpecialVar_0x8004)
    {
    case SPECIAL_BATTLE_TOWER:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER;
        switch (VarGet(VAR_FRONTIER_BATTLE_MODE))
        {
        case FRONTIER_MODE_SINGLES:
        case FRONTIER_MODE_DOUBLES:
            FillFrontierTrainerParty(TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN ? FRONTIER_DOUBLES_PARTY_SIZE : FRONTIER_ROSTER_SIZE);
            gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
            break;
        case FRONTIER_MODE_MULTIS:
        case FRONTIER_MULTI_RESTRICTED:
            FillFrontierTrainersParties(MULTI_PARTY_SIZE);
            gPartnerTrainerId = gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID];
            FillPartnerParty(gPartnerTrainerId);
            gBattleTypeFlags |= BATTLE_TYPE_DOUBLE | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_MULTI | BATTLE_TYPE_TWO_OPPONENTS;
            break;
        }
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_SECRET_BASE:
        for (i = 0; i < PARTY_SIZE; i++)
        {
            u16 itemBefore = GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM);
            SetMonData(GetSavedPlayerPartyMon(i), MON_DATA_HELD_ITEM, &itemBefore);
        }
        CreateTask(Task_StartBattleAfterTransition, 1);
        PlayMapChosenOrBattleBGM(0);
        BattleTransition_StartOnField(GetSpecialBattleTransition(B_TRANSITION_GROUP_SECRET_BASE));
        break;
    case SPECIAL_BATTLE_EREADER:
    #if FREE_BATTLE_TOWER_E_READER == FALSE
        ZeroEnemyPartyMons();
        for (i = 0; i < (int)ARRAY_COUNT(gSaveBlock2Ptr->frontier.ereaderTrainer.party); i++)
            CreateBattleTowerMon(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.ereaderTrainer.party[i]);
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_EREADER_TRAINER;
        TRAINER_BATTLE_PARAM.opponentA = 0;
        CreateTask(Task_StartBattleAfterTransition, 1);
        PlayMapChosenOrBattleBGM(0);
        BattleTransition_StartOnField(GetSpecialBattleTransition(B_TRANSITION_GROUP_E_READER));
    #endif //FREE_BATTLE_TOWER_E_READER
        break;
    case SPECIAL_BATTLE_DOME:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOME | BATTLE_TYPE_DOUBLE;
        if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN)
            FillFrontierTrainerParty(FRONTIER_DOUBLES_PARTY_SIZE);
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_PALACE:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_PALACE;
        if (VarGet(VAR_FRONTIER_BATTLE_MODE) == FRONTIER_MODE_DOUBLES)
            gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
        FillFrontierTrainerParty(FRONTIER_PARTY_SIZE);
        CreateTask(Task_StartBattleAfterTransition, 1);
        PlayMapChosenOrBattleBGM(0);
        BattleTransition_StartOnField(GetSpecialBattleTransition(B_TRANSITION_GROUP_B_PALACE));
        break;
    case SPECIAL_BATTLE_ARENA:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_ARENA;
        FillFrontierTrainerParty(FRONTIER_PARTY_SIZE);
        CreateTask(Task_StartBattleAfterTransition, 1);
        PlayMapChosenOrBattleBGM(0);
        BattleTransition_StartOnField(GetSpecialBattleTransition(B_TRANSITION_GROUP_B_ARENA));
        break;
    case SPECIAL_BATTLE_FACTORY:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_FACTORY | BATTLE_TYPE_DOUBLE;
        FillFactoryTrainerParty();
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_PIKE_SINGLE:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_DOUBLE;
        FillFrontierTrainerParty(TRAINER_BATTLE_PARAM.opponentA == TRAINER_FRONTIER_BRAIN ? FRONTIER_DOUBLES_PARTY_SIZE : FRONTIER_ROSTER_SIZE);
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_PYRAMID:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_PYRAMID | BATTLE_TYPE_DOUBLE;
        FillFrontierTrainerParty(PYRAMID_ROSTER_SIZE);
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_PIKE_DOUBLE:
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS;
        FillFrontierTrainersParties(MULTI_PARTY_SIZE);
        FrontierStartPreview(gSpecialVar_0x8004);
        break;
    case SPECIAL_BATTLE_MULTI:
        if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_WILD) // Player + AI against wild mon
        {
            gBattleTypeFlags = BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
        }
        else if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_1) // Player + AI against one trainer
        {
            TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
        }
        else // MULTI_BATTLE_2_VS_2
        {
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
        }

        gPartnerTrainerId = VarGet(gSpecialVar_0x8006) + TRAINER_PARTNER(PARTNER_NONE);
        FillPartnerParty(gPartnerTrainerId);
        CreateTask(Task_StartBattleAfterTransition, 1);
        PlayMapChosenOrBattleBGM(0);
        if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_WILD)
            BattleTransition_StartOnField(GetWildBattleTransition());
        else
            BattleTransition_StartOnField(GetTrainerBattleTransition());

        if (gSpecialVar_0x8005 & MULTI_BATTLE_CHOOSE_MONS) // Skip mons restoring(done in the script)
            gBattleScripting.specialTrainerBattleType = 0xFF;
        break;
    }
}

static void SaveCurrentWinStreak(void)
{
    u8 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u8 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    u16 winStreak = GetCurrentBattleTowerWinStreak(lvlMode, battleMode);

    if (gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] < winStreak)
        gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] = winStreak;
}

static void SaveBattleTowerRecord(void)
{
    s32 i;
    u8 lvlMode, battleMode, class;
    struct EmeraldBattleTowerRecord *playerRecord = &gSaveBlock2Ptr->frontier.towerPlayer;

    ClearBattleTowerRecord(playerRecord);
    lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    if (gSaveBlock2Ptr->playerGender != MALE)
    {
        class = gTowerFemaleFacilityClasses[(gSaveBlock2Ptr->playerTrainerId[0] +
                                       gSaveBlock2Ptr->playerTrainerId[1] +
                                       gSaveBlock2Ptr->playerTrainerId[2] +
                                       gSaveBlock2Ptr->playerTrainerId[3]) % ARRAY_COUNT(gTowerFemaleFacilityClasses)];
    }
    else
    {
        class = gTowerMaleFacilityClasses[(gSaveBlock2Ptr->playerTrainerId[0] +
                                     gSaveBlock2Ptr->playerTrainerId[1] +
                                     gSaveBlock2Ptr->playerTrainerId[2] +
                                     gSaveBlock2Ptr->playerTrainerId[3]) % ARRAY_COUNT(gTowerMaleFacilityClasses)];
    }
    playerRecord->lvlMode = lvlMode;
    playerRecord->facilityClass = class;
    CopyTrainerId(playerRecord->trainerId, gSaveBlock2Ptr->playerTrainerId);
    StringCopy_PlayerName(playerRecord->name, gSaveBlock2Ptr->playerName);
    playerRecord->winStreak = GetCurrentBattleTowerWinStreak(lvlMode, battleMode);

    for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
    {
        playerRecord->greeting[i] = gSaveBlock1Ptr->easyChatBattleStart[i];
        playerRecord->speechWon[i] = gSaveBlock1Ptr->easyChatBattleWon[i];
        playerRecord->speechLost[i] = gSaveBlock1Ptr->easyChatBattleLost[i];
    }

    for (i = 0; i < (s32)FrontierBringSize(FRONTIER_FACILITY_TOWER, battleMode); i++)
    {
        u16 slot = gSaveBlock2Ptr->frontier.selectedPartyMons[i];
        if (slot != 0 && slot <= PARTY_SIZE)
            ConvertPokemonToBattleTowerPokemon(&gPlayerParty[slot - 1], &playerRecord->party[i]);
    }

    playerRecord->language = gGameLanguage;
    CalcEmeraldBattleTowerChecksum(&gSaveBlock2Ptr->frontier.towerPlayer);
    SaveCurrentWinStreak();
}

static void SaveTowerChallenge(void)
{
    u16 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u16 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    s32 challengeNum = (signed)(gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] / TOWER_MATCHES_PER_CHALLENGE);

    if (gSpecialVar_0x8005 == 0 && (challengeNum > 1 || gSaveBlock2Ptr->frontier.curChallengeBattleNum != 0))
        SaveBattleTowerRecord();

    ClearEnemyPartyAfterChallenge();
    gSaveBlock2Ptr->frontier.challengeStatus = gSpecialVar_0x8005;
    VarSet(VAR_TEMP_CHALLENGE_STATUS, 0);
    SaveGameFrontier();
}

static void BattleTowerNop1(void)
{

}

static void BattleTowerNop2(void)
{

}

static bool32 IsMultiPartnerSpeciesAvailable(u16 species)
{
    if (!FrontierSpeciesAllowed(FRONTIER_FACILITY_TOWER, VarGet(VAR_FRONTIER_BATTLE_MODE), species))
        return FALSE;
    for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
        if (FrontierSameSpecies(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES), species))
            return FALSE;
    return TRUE;
}

// The Salon offers six local Trainers, an Apprentice and a mixed record.
// Only the accepted roster needs to survive leaving the Salon.
enum { SALON_TRAINERS = 6, SALON_APPRENTICE = SALON_TRAINERS, SALON_FRIEND, SALON_CANDIDATES };
static EWRAM_DATA u16 sSalonRosters[SALON_CANDIDATES][MULTI_PARTY_SIZE] = {0};

// Use the same pass when qualifying a mixed record and building its offer.
// A record can contain more restricted species than the current desk allows.
static u32 GetSalonRecordIndices(const struct EmeraldBattleTowerRecord *record, u16 *indices)
{
    u32 count = 0;
    u32 remaining = FrontierRestrictedLimit(FRONTIER_FACILITY_TOWER, VarGet(VAR_FRONTIER_BATTLE_MODE));
    for (u32 j = 0; j < FRONTIER_ROSTER_SIZE; j++)
    {
        u16 species = record->party[j].species;
        if (!IsMultiPartnerSpeciesAvailable(species))
            continue;
        if (FrontierIsRestricted(species))
        {
            if (!remaining)
                continue;
            remaining--;
        }
        if (indices)
            indices[count] = j;
        count++;
    }
    return count;
}

// Filter before scoring. Rerolling a finished pick can loop forever if the
// only compatible partner for a strategy is already in the room.
static void ChooseSalonRoster(u32 candidate, u16 trainerId)
{
    u16 excluded[(SALON_TRAINERS + 1) * MULTI_PARTY_SIZE];
    u32 n = 0;
    for (u32 i = 0; i < MULTI_PARTY_SIZE; i++)
        excluded[n++] = SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES));
    for (u32 i = 0; i < candidate; i++)
        for (u32 j = 0; j < MULTI_PARTY_SIZE; j++)
            excluded[n++] = SpeciesToNationalPokedexNum(gCustomBattleFrontierMons[sSalonRosters[i][j]].species);
    u16 *roster = sSalonRosters[candidate];
    for (u32 slot = 0; slot < MULTI_PARTY_SIZE; slot++)
        roster[slot] = ChooseFrontierPartnerSet(trainerId, roster, slot, excluded, n);
}

static void LoadMultiPartnerCandidatesData(void)
{
    s32 i, j, k;
    u32 candidates[max(BATTLE_TOWER_RECORD_COUNT, APPRENTICE_COUNT)];
    s32 candidateCount;
    u16 trainerId;
    u32 lvlMode, battleMode;
    s32 challengeNum;
    struct ObjectEventTemplate *objEventTemplates;

    objEventTemplates = gSaveBlock1Ptr->objectEventTemplates;
    lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    challengeNum = gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode] / TOWER_MATCHES_PER_CHALLENGE;

    // Use the same rival, visitor and Gold unlock rules as the opponents.
    // Distinct field graphics keep the six offers easy to identify.
    u16 *ids = gSaveBlock2Ptr->frontier.trainerIds;
    u32 total = GetFrontierOpponentCount(FRONTIER_FACILITY_TOWER);
    for (j = 0; j < SALON_TRAINERS; j++)
    {
        u32 start = RandomUniform(RNG_NONE, 0, total - 1);
        for (u32 offset = 0; offset < total; offset++)
        {
            trainerId = GetFrontierOpponentId(FRONTIER_FACILITY_TOWER, (start + offset) % total);
            u16 graphics = GetBattleFacilityTrainerGfxId(trainerId);
            for (i = 0; i < j; i++)
                if (objEventTemplates[i + 1].graphicsId == graphics)
                    break;
            if (i == j)
            {
                ids[j] = trainerId;
                objEventTemplates[j + 1].graphicsId = graphics;
                break;
            }
        }
    }

    for (i = 0; i < SALON_TRAINERS; i++)
        ChooseSalonRoster(i, ids[i]);

    candidateCount = 0;
    ValidateApprenticesChecksums();
    for (i = 0; i < APPRENTICE_COUNT; i++)
    {
        if (gSaveBlock2Ptr->apprentices[i].lvlMode != 0
            && sApprenticeChallengeThreshold[gSaveBlock2Ptr->apprentices[i].numQuestions] / TOWER_MATCHES_PER_CHALLENGE <= challengeNum
            && gSaveBlock2Ptr->apprentices[i].lvlMode - 1 == lvlMode)
        {
            k = 0;
            u32 restricted = 0;
            for (j = 0; j < MULTI_PARTY_SIZE; j++)
            {
                u16 species = gSaveBlock2Ptr->apprentices[i].party[j].species;
                if (IsMultiPartnerSpeciesAvailable(species))
                    k++;
                restricted += FrontierIsRestricted(species);
            }
            if (k == MULTI_PARTY_SIZE && restricted <= FrontierRestrictedLimit(FRONTIER_FACILITY_TOWER, VarGet(VAR_FRONTIER_BATTLE_MODE)))
            {
                candidates[candidateCount] = i + TRAINER_RECORD_MIXING_APPRENTICE;
                candidateCount++;
            }
        }
    }
    if (candidateCount != 0)
    {
        gSaveBlock2Ptr->frontier.trainerIds[SALON_APPRENTICE] = candidates[Random() % candidateCount];
        objEventTemplates[7].graphicsId = GetBattleFacilityTrainerGfxId(gSaveBlock2Ptr->frontier.trainerIds[SALON_APPRENTICE]);
        FlagClear(FLAG_HIDE_BATTLE_TOWER_MULTI_BATTLE_PARTNER_ALT_1);
        for (j = 0; j < MULTI_PARTY_SIZE; j++)
            sSalonRosters[SALON_APPRENTICE][j] = j;
    }

    candidateCount = 0;
    for (i = 0; i < BATTLE_TOWER_RECORD_COUNT; i++)
    {
        u32 *record = (u32 *)(&gSaveBlock2Ptr->frontier.towerRecords[i]);
        u32 recordHasData = 0;
        u32 checksum = 0;
        for (j = 0; j < (sizeof(struct EmeraldBattleTowerRecord) - 4) / 4; j++) // - 4, because of the last field being the checksum itself.
        {
            recordHasData |= record[j];
            checksum += record[j];
        }

        if (gSaveBlock2Ptr->frontier.towerRecords[i].winStreak / TOWER_MATCHES_PER_CHALLENGE <= challengeNum
            && gSaveBlock2Ptr->frontier.towerRecords[i].lvlMode == lvlMode
            && recordHasData
            && gSaveBlock2Ptr->frontier.towerRecords[i].checksum == checksum)
        {
            k = GetSalonRecordIndices(&gSaveBlock2Ptr->frontier.towerRecords[i], NULL);
            if (k >= MULTI_PARTY_SIZE)
            {
                candidates[candidateCount] = i + TRAINER_RECORD_MIXING_FRIEND;
                candidateCount++;
            }
        }
    }
    if (candidateCount != 0)
    {
        gSaveBlock2Ptr->frontier.trainerIds[SALON_FRIEND] = candidates[Random() % candidateCount];
        objEventTemplates[8].graphicsId = GetBattleFacilityTrainerGfxId(gSaveBlock2Ptr->frontier.trainerIds[SALON_FRIEND]);
        FlagClear(FLAG_HIDE_BATTLE_TOWER_MULTI_BATTLE_PARTNER_ALT_2);
        u16 indices[FRONTIER_ROSTER_SIZE];
        u32 count = 0;
        const struct EmeraldBattleTowerRecord *record = &gSaveBlock2Ptr->frontier.towerRecords[gSaveBlock2Ptr->frontier.trainerIds[SALON_FRIEND] - TRAINER_RECORD_MIXING_FRIEND];
        count = GetSalonRecordIndices(record, indices);
        Shuffle(indices, count, sizeof(indices[0]));
        memcpy(sSalonRosters[SALON_FRIEND], indices, sizeof(sSalonRosters[SALON_FRIEND]));
    }
}

static void GetPotentialPartnerMoveAndSpecies(u16 trainerId, u16 monId)
{
    u16 move = MOVE_NONE;
    u16 species = 0;

    if (trainerId != TRAINER_EREADER)
    {
        if (IsFrontierTrainerId(trainerId))
        {
            move = gCustomBattleFrontierMons[monId].moves[0];
            species = gCustomBattleFrontierMons[monId].species;
        }
        else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
        {
            move = gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].party[monId].moves[0];
            species = gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].party[monId].species;
        }
        else
        {
            s32 i;

            move = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].party[monId].moves[0];
            species = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].party[monId].species;
            for (i = 0; i < PLAYER_NAME_LENGTH; i++)
                gStringVar3[i] = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].playerName[i];
            gStringVar3[i] = EOS;
            ConvertInternationalString(gStringVar3, gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].language);
        }
    }

    StringCopy(gStringVar1, GetMoveName(move));
    StringCopy(gStringVar2, GetSpeciesName(species));
}

// For multi battles in the Battle Tower, the player may choose a partner by talking to them
// These partners can be an NPC or a former/record-mixed Apprentice
// Show all three choices before committing the selected roster.
static void ShowPartnerCandidateMessage(void)
{
    s32 i, partnerId;
    s32 k = gSpecialVar_LastTalked - 2;
    s32 trainerId = gSaveBlock2Ptr->frontier.trainerIds[k];

    const struct FrontierDialogue *lines = GetFrontierDialogue(trainerId);
    if (lines != NULL)
    {
        switch (gSpecialVar_0x8005)
        {
        case PARTNER_MSGID_INTRO:
            GetFrontierTrainerDisplayName(gStringVar1, trainerId);
            StringCopy(gStringVar2, lines->offer);
            static const u8 offer[] = _("{STR_VAR_1}: {STR_VAR_2}");
            ShowFieldMessage(offer);
            return;
        case PARTNER_MSGID_MON1:
        case PARTNER_MSGID_MON2:
        case PARTNER_MSGID_MON3_ASK:
        {
            u32 index = gSpecialVar_0x8005 == PARTNER_MSGID_MON1 ? 0 : gSpecialVar_0x8005 == PARTNER_MSGID_MON2 ? 1 : 2;
            GetPotentialPartnerMoveAndSpecies(trainerId, sSalonRosters[k][index]);
            static const u8 introductions[][48] =
            {
                _("First up is {STR_VAR_2}\nwith {STR_VAR_1}."),
                _("Then there's {STR_VAR_2}\nwith {STR_VAR_1}."),
                _("And finally, {STR_VAR_2}\nwith {STR_VAR_1}.\pShall we team up?"),
            };
            ShowFieldMessage(introductions[index]);
            return;
        }
        case PARTNER_MSGID_REJECT:
            ShowFieldMessage(lines->decline);
            return;
        }
    }

    switch (gSpecialVar_0x8005)
    {
    case PARTNER_MSGID_INTRO:
        if (trainerId == TRAINER_EREADER)
            return;
        if (IsFrontierTrainerId(trainerId) || trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
        {
            GetFrontierTrainerDisplayName(gStringVar1, trainerId);
        }
        else
        {
            s32 i;
            for (i = 0; i < PLAYER_NAME_LENGTH; i++)
                gStringVar1[i] = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].playerName[i];
            gStringVar1[i] = EOS;
            ConvertInternationalString(gStringVar1, gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].language);
            ConvertIntToDecimalStringN(gStringVar2, gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].number, STR_CONV_MODE_LEFT_ALIGN, 3);
            GetFrontierTrainerName(gStringVar3, trainerId);
        }
        break;
    case PARTNER_MSGID_MON1:
        GetPotentialPartnerMoveAndSpecies(trainerId, sSalonRosters[k][0]);
        break;
    case PARTNER_MSGID_MON2:
    {
        static const u8 sSecondMon[] = _("{STR_VAR_2} with {STR_VAR_1},\nand…");
        GetPotentialPartnerMoveAndSpecies(trainerId, sSalonRosters[k][1]);
        ShowFieldMessage(sSecondMon);
        return;
    }
    case PARTNER_MSGID_MON3_ASK:
        GetPotentialPartnerMoveAndSpecies(trainerId, sSalonRosters[k][2]);
        break;
    case PARTNER_MSGID_ACCEPT:
        gPartnerTrainerId = trainerId;
        memcpy(&gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS], sSalonRosters[k], sizeof(sSalonRosters[k]));
        // The two special record slots are outside the opponent pool.
        u16 previous[1 + TOWER_MATCHES_PER_CHALLENGE * 2];
        u32 count = 0;
        if (IsFrontierTrainerId(trainerId))
            previous[count++] = trainerId;
        for (i = 0; i < TOWER_MATCHES_PER_CHALLENGE * 2; i++)
        {
            u16 id = DrawFrontierOpponent(FRONTIER_FACILITY_TOWER, previous, count);
            previous[count++] = id;
            gSaveBlock2Ptr->frontier.trainerIds[i] = id;
        }
        gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID] = trainerId;
        if (lines != NULL)
        {
            ShowFieldMessage(lines->accept);
            return;
        }
        break;
    case PARTNER_MSGID_REJECT:
        break;
    }

    if (trainerId == TRAINER_EREADER)
        return;

    if (IsFrontierTrainerId(trainerId) || trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        u8 cls = GetFrontierTrainerFacilityClass(trainerId);
        for (partnerId = 0; partnerId < ARRAY_COUNT(sPartnerTrainerTextTables); partnerId++)
            if (sPartnerTrainerTextTables[partnerId].facilityClass == cls)
                break;
        if (partnerId == ARRAY_COUNT(sPartnerTrainerTextTables))
            partnerId = 0;
        ShowFieldMessage(sPartnerTrainerTextTables[partnerId].strings[gSpecialVar_0x8005]);
    }
    // Trainer is a former/record-mixed Apprentice, do Apprentice message
    else
    {
        u8 apprenticeId = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].id;
        ShowFieldMessage(sPartnerApprenticeTextTables[apprenticeId][gSpecialVar_0x8005]);
    }
}



static void SetMultiPartnerGfx(void)
{
    // 0xF below means use VAR_OBJ_GFX_ID_E
    SetBattleFacilityTrainerGfxId(gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_ID], 0xF);
}

static void SetTowerInterviewData(void)
{
    s32 i;
    u8 text[32];

    if (VarGet(VAR_FRONTIER_BATTLE_MODE) != FRONTIER_MODE_SINGLES)
        return;

    GetFrontierTrainerName(text, TRAINER_BATTLE_PARAM.opponentA);
    StripExtCtrlCodes(text);
    StringCopy(gSaveBlock2Ptr->frontier.towerInterview.opponentName, text);
    GetBattleTowerTrainerLanguage(&gSaveBlock2Ptr->frontier.towerInterview.opponentLanguage, TRAINER_BATTLE_PARAM.opponentA);
    gSaveBlock2Ptr->frontier.towerInterview.opponentSpecies = GetMonData(GetBattlerMon(1), MON_DATA_SPECIES, NULL);
    gSaveBlock2Ptr->frontier.towerInterview.playerSpecies = GetMonData(GetBattlerMon(0), MON_DATA_SPECIES, NULL);
    for (i = 0; i < VANILLA_POKEMON_NAME_LENGTH + 1; i++)
        gSaveBlock2Ptr->frontier.towerInterview.opponentMonNickname[i] = gBattleMons[0].nickname[i];
    gSaveBlock2Ptr->frontier.towerBattleOutcome = gBattleOutcome;
}

static void ValidateBattleTowerRecordChecksums(void)
{
    s32 i, j;
    u32 *record = (u32 *)(&gSaveBlock2Ptr->frontier.towerPlayer);
    u32 checksum = 0;

    for (j = 0; j < (sizeof(struct EmeraldBattleTowerRecord) - 4) / 4; j++) // - 4, because of the last field being the checksum itself.
    {
        checksum += record[j];
    }
    if (gSaveBlock2Ptr->frontier.towerPlayer.checksum != checksum)
        ClearBattleTowerRecord(&gSaveBlock2Ptr->frontier.towerPlayer);

    for (i = 0; i < BATTLE_TOWER_RECORD_COUNT; i++)
    {
        record = (u32 *)(&gSaveBlock2Ptr->frontier.towerRecords[i]);
        checksum = 0;
        for (j = 0; j < (sizeof(struct EmeraldBattleTowerRecord) - 4) / 4; j++) // - 4, because of the last field being the checksum itself.
        {
            checksum += record[j];
        }
        if (gSaveBlock2Ptr->frontier.towerRecords[i].checksum != checksum)
            ClearBattleTowerRecord(&gSaveBlock2Ptr->frontier.towerRecords[i]);
    }
}

void CalcEmeraldBattleTowerChecksum(struct EmeraldBattleTowerRecord *record)
{
    u32 i;

    record->checksum = 0;
    for (i = 0; i < (sizeof(struct EmeraldBattleTowerRecord) - 4) / 4; i++) // - 4, because of the last field being the checksum itself.
        record->checksum += ((u32 *)record)[i];
}

void CalcRubyBattleTowerChecksum(struct RSBattleTowerRecord *record)
{
    u32 i;

    record->checksum = 0;
    for (i = 0; i < (sizeof(struct RSBattleTowerRecord) - 4) / 4; i++) // - 4, because of the last field being the checksum itself.
        record->checksum += ((u32 *)record)[i];
}

static void ClearBattleTowerRecord(struct EmeraldBattleTowerRecord *record)
{
    u32 i;

    for (i = 0; i < sizeof(struct EmeraldBattleTowerRecord) / 4; i++)
        ((u32 *)record)[i] = 0;
}

u16 GetCurrentBattleTowerWinStreak(u8 lvlMode, u8 battleMode)
{
    u16 winStreak = gSaveBlock2Ptr->frontier.towerWinStreaks[battleMode][lvlMode];

    if (winStreak > MAX_STREAK)
        return MAX_STREAK;
    else
        return winStreak;
}


struct RibbonCounter
{
    u8 partyIndex;
    u8 count;
};

static void AwardBattleTowerRibbons(void)
{
    s32 i;
    u32 partyIndex;
    struct RibbonCounter ribbons[FRONTIER_ROSTER_SIZE];
    u8 ribbonType = 0;
    u8 lvlMode = gSaveBlock2Ptr->frontier.lvlMode;
    u8 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);
    u8 monCount = FrontierBringSize(FRONTIER_FACILITY_TOWER, battleMode);

    if (lvlMode != FRONTIER_LVL_50)
        ribbonType = MON_DATA_VICTORY_RIBBON;
    else
        ribbonType = MON_DATA_WINNING_RIBBON;

    gSpecialVar_Result = FALSE;

    if (GetCurrentBattleTowerWinStreak(lvlMode, battleMode) >= 4 * TOWER_MATCHES_PER_CHALLENGE)
    {
        for (i = 0; i < monCount; i++)
        {
            partyIndex = gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1;
            ribbons[i].partyIndex = partyIndex;
            ribbons[i].count = 0;
            if (!GetMonData(GetSavedPlayerPartyMon(partyIndex), ribbonType))
            {
                gSpecialVar_Result = TRUE;
                SetMonData(GetSavedPlayerPartyMon(partyIndex), ribbonType, &gSpecialVar_Result);
                ribbons[i].count = GetRibbonCount(GetSavedPlayerPartyMon(partyIndex));
            }
        }
    }

    if (gSpecialVar_Result)
    {
        IncrementGameStat(GAME_STAT_RECEIVED_RIBBONS);
        for (i = 1; i < monCount; i++)
        {
            if (ribbons[i].count > ribbons[0].count)
            {
                struct RibbonCounter prevBest = ribbons[0];
                ribbons[0] = ribbons[i];
                ribbons[i] = prevBest;
            }
        }
        if (ribbons[0].count > NUM_CUTIES_RIBBONS)
        {
            TryPutSpotTheCutiesOnAir(GetSavedPlayerPartyMon(ribbons[0].partyIndex), ribbonType);
        }
    }
}

// This is a leftover debugging function that is used to populate the E-Reader
// trainer with the player's current data.
static void UNUSED FillEReaderTrainerWithPlayerData(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    struct BattleTowerEReaderTrainer *ereaderTrainer = &gSaveBlock2Ptr->frontier.ereaderTrainer;
    s32 i, j;

    if (gSaveBlock2Ptr->playerGender != MALE)
    {
        ereaderTrainer->facilityClass = gTowerFemaleFacilityClasses[(gSaveBlock2Ptr->playerTrainerId[0] + gSaveBlock2Ptr->playerTrainerId[1]
                                                        + gSaveBlock2Ptr->playerTrainerId[2] + gSaveBlock2Ptr->playerTrainerId[3]) % ARRAY_COUNT(gTowerFemaleFacilityClasses)];
    }
    else
    {
        ereaderTrainer->facilityClass = gTowerMaleFacilityClasses[(gSaveBlock2Ptr->playerTrainerId[0] + gSaveBlock2Ptr->playerTrainerId[1]
                                                        + gSaveBlock2Ptr->playerTrainerId[2] + gSaveBlock2Ptr->playerTrainerId[3]) % ARRAY_COUNT(gTowerMaleFacilityClasses)];
    }

    CopyTrainerId(ereaderTrainer->trainerId, gSaveBlock2Ptr->playerTrainerId);
    StringCopy_PlayerName(ereaderTrainer->name, gSaveBlock2Ptr->playerName);

    ereaderTrainer->winStreak = 1;

    j = 7;
    for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
    {
        ereaderTrainer->greeting[i] = gSaveBlock1Ptr->easyChatBattleStart[i];
        ereaderTrainer->farewellPlayerLost[i] = j;
        ereaderTrainer->farewellPlayerWon[i] = j + 6;
        j++;
    }

    for (i = 0; i < (int)ARRAY_COUNT(ereaderTrainer->party); i++)
        ConvertPokemonToBattleTowerPokemon(&gPlayerParty[i], &ereaderTrainer->party[i]);

    SetEReaderTrainerChecksum(ereaderTrainer);
#endif //FREE_BATTLE_TOWER_E_READER
}

u8 GetEreaderTrainerFrontSpriteId(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    return gFacilityClassToPicIndex[gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass];
#else
    return 0;
#endif //FREE_BATTLE_TOWER_E_READER
}

enum TrainerClassID GetEreaderTrainerClassId(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    return gFacilityClassToTrainerClass[gSaveBlock2Ptr->frontier.ereaderTrainer.facilityClass];
#else
    return 0;
#endif //FREE_BATTLE_TOWER_E_READER
}

void GetEreaderTrainerName(u8 *dst)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    s32 i;

    for (i = 0; i < 5; i++)
        dst[i] = gSaveBlock2Ptr->frontier.ereaderTrainer.name[i];

    dst[i] = EOS;
#else
    dst[0] = EOS;
#endif //FREE_BATTLE_TOWER_E_READER
}

// Checks if the saved E-Reader trainer is valid.
void ValidateEReaderTrainer(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    u32 i;
    u32 checksum;
    struct BattleTowerEReaderTrainer *ereaderTrainer;

    gSpecialVar_Result = FALSE;
    ereaderTrainer = &gSaveBlock2Ptr->frontier.ereaderTrainer;

    checksum = 0;
    for (i = 0; i < (sizeof(struct BattleTowerEReaderTrainer) - 4) / 4; i++) // - 4, because of the last field being the checksum itself.
        checksum |= ((u32 *)ereaderTrainer)[i];

    if (checksum == 0)
    {
        gSpecialVar_Result = TRUE;
        return;
    }

    checksum = 0;
    for (i = 0; i < (sizeof(struct BattleTowerEReaderTrainer) - 4) / 4; i++) // - 4, because of the last field being the checksum itself.
        checksum += ((u32 *)ereaderTrainer)[i];

    if (gSaveBlock2Ptr->frontier.ereaderTrainer.checksum != checksum)
    {
        ClearEReaderTrainer(&gSaveBlock2Ptr->frontier.ereaderTrainer);
        gSpecialVar_Result = TRUE;
    }
#else
    gSpecialVar_Result = FALSE;
#endif //FREE_BATTLE_TOWER_E_READER
}

#if FREE_BATTLE_TOWER_E_READER == FALSE
static void SetEReaderTrainerChecksum(struct BattleTowerEReaderTrainer *ereaderTrainer)
{
    s32 i;

    ereaderTrainer->checksum = 0;
    for (i = 0; i < (sizeof(struct BattleTowerEReaderTrainer) - 4) / 4; i++) // - 4, because of the last field being the checksum itself.
        ereaderTrainer->checksum += ((u32 *)ereaderTrainer)[i];
}
#endif //FREE_BATTLE_TOWER_E_READER

void ClearEReaderTrainer(struct BattleTowerEReaderTrainer *ereaderTrainer)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    u32 i;

    for (i = 0; i < (sizeof(struct BattleTowerEReaderTrainer)) / 4; i++)
        ((u32 *)ereaderTrainer)[i] = 0;
#endif //FREE_BATTLE_TOWER_E_READER
}

void CopyEReaderTrainerGreeting(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.greeting);
#endif //FREE_BATTLE_TOWER_E_READER
}

static void CopyEReaderTrainerFarewellMessage(void)
{
#if FREE_BATTLE_TOWER_E_READER == FALSE
    if (gBattleOutcome == B_OUTCOME_DREW)
        gStringVar4[0] = EOS;
    else if (gBattleOutcome == B_OUTCOME_WON)
        FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerWon);
    else
        FrontierSpeechToString(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerLost);
#endif //FREE_BATTLE_TOWER_E_READER
}

void TryHideBattleTowerReporter(void)
{
    if (gSaveBlock2Ptr->frontier.challengeStatus == CHALLENGE_STATUS_SAVING)
        HideBattleTowerReporter();
    if (FlagGet(FLAG_CANCEL_BATTLE_ROOM_CHALLENGE) == TRUE)
    {
        HideBattleTowerReporter();
        FlagClear(FLAG_CANCEL_BATTLE_ROOM_CHALLENGE);
    }
}

#define STEVEN_OTID 61226

void FillPartnerParty(u16 trainerId)
{
    s32 i, j, k;
    u32 firstIdPart = 0, secondIdPart = 0, thirdIdPart = 0;
    u32 ivs, level, personality;
    u16 monId;
    u32 otID;
    u8 trainerName[(PLAYER_NAME_LENGTH * 3) + 1];
    s32 ball = -1;
    enum DifficultyLevel difficulty = GetBattlePartnerDifficultyLevel(trainerId);

    if (trainerId > TRAINER_PARTNER(PARTNER_NONE))
    {
        for (i = 0; i < 3; i++)
            ZeroMonData(&gPlayerParty[i + 3]);

        for (i = 0; i < 3 && i < gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].partySize; i++)
        {
            const struct TrainerMon *partyData = gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].party;
            const u8 *partnerName = gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].trainerName;

            for (k = 0; partnerName[k] != EOS && k < 3; k++)
            {
                if (k == 0)
                {
                    firstIdPart = partnerName[k];
                    secondIdPart = partnerName[k];
                    thirdIdPart = partnerName[k];
                }
                else if (k == 1)
                {
                    secondIdPart = partnerName[k];
                    thirdIdPart = partnerName[k];
                }
                else if (k == 2)
                {
                    thirdIdPart = partnerName[k];
                }
            }
            if (trainerId == TRAINER_PARTNER(PARTNER_STEVEN))
                otID = STEVEN_OTID;
            else
                otID = ((firstIdPart % 72) * 1000) + ((secondIdPart % 23) * 10) + (thirdIdPart % 37) % 65536;

            personality = Random32();
            if (partyData[i].gender == TRAINER_MON_MALE)
                personality = (personality & 0xFFFFFF00) | GeneratePersonalityForGender(MON_MALE, partyData[i].species);
            else if (partyData[i].gender == TRAINER_MON_FEMALE)
                personality = (personality & 0xFFFFFF00) | GeneratePersonalityForGender(MON_FEMALE, partyData[i].species);
            ModifyPersonalityForNature(&personality, partyData[i].nature);
            CreateMon(&gPlayerParty[i + 3], partyData[i].species, partyData[i].lvl, 0, TRUE, personality, OT_ID_PRESET, otID);
            j = partyData[i].isShiny;
            SetMonData(&gPlayerParty[i + 3], MON_DATA_IS_SHINY, &j);
            SetMonData(&gPlayerParty[i + 3], MON_DATA_HELD_ITEM, &partyData[i].heldItem);
            CustomTrainerPartyAssignMoves(&gPlayerParty[i + 3], &partyData[i]);

            SetMonData(&gPlayerParty[i + 3], MON_DATA_IVS, &(partyData[i].iv));
            if (partyData[i].ev != NULL)
            {
                SetMonData(&gPlayerParty[i + 3], MON_DATA_HP_EV, &(partyData[i].ev[0]));
                SetMonData(&gPlayerParty[i + 3], MON_DATA_ATK_EV, &(partyData[i].ev[1]));
                SetMonData(&gPlayerParty[i + 3], MON_DATA_DEF_EV, &(partyData[i].ev[2]));
                SetMonData(&gPlayerParty[i + 3], MON_DATA_SPATK_EV, &(partyData[i].ev[3]));
                SetMonData(&gPlayerParty[i + 3], MON_DATA_SPDEF_EV, &(partyData[i].ev[4]));
                SetMonData(&gPlayerParty[i + 3], MON_DATA_SPEED_EV, &(partyData[i].ev[5]));
            }
            if (partyData[i].ability != ABILITY_NONE)
            {
                const struct SpeciesInfo *speciesInfo = &gSpeciesInfo[partyData[i].species];
                u32 maxAbilities = ARRAY_COUNT(speciesInfo->abilities);
                for (j = 0; j < maxAbilities; j++)
                {
                    if (speciesInfo->abilities[j] == partyData[i].ability)
                        break;
                }
                if (j < maxAbilities)
                    SetMonData(&gPlayerParty[i + 3], MON_DATA_ABILITY_NUM, &j);
            }
            SetMonData(&gPlayerParty[i + 3], MON_DATA_FRIENDSHIP, &(partyData[i].friendship));
            if (partyData[i].ball != ITEM_NONE)
            {
                ball = partyData[i].ball;
                SetMonData(&gPlayerParty[i + 3], MON_DATA_POKEBALL, &ball);
            }
            if (partyData[i].nickname != NULL)
            {
                SetMonData(&gPlayerParty[i + 3], MON_DATA_NICKNAME, partyData[i].nickname);
            }
            CalculateMonStats(&gPlayerParty[i + 3]);

            StringCopy(trainerName, gBattlePartners[difficulty][trainerId - TRAINER_PARTNER(PARTNER_NONE)].trainerName);
            SetMonData(&gPlayerParty[i + 3], MON_DATA_OT_NAME, trainerName);
            j = gBattlePartners[difficulty][SanitizeTrainerId(trainerId - TRAINER_PARTNER(PARTNER_NONE))].encounterMusic_gender >> 7;
            SetMonData(&gPlayerParty[i + 3], MON_DATA_OT_GENDER, &j);
        }
    }
    else if (trainerId == TRAINER_EREADER)
    {
        // Scrapped, lol.
        trainerName[0] = gGameLanguage;
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        level = GetFrontierEnemyMonLevel(gSaveBlock2Ptr->frontier.lvlMode);
        ivs = MAX_PER_STAT_IVS;
        otID = Random32();
        for (i = 0; i < MULTI_PARTY_SIZE; i++)
        {
            monId = gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + i];
            SetFrontierPreviewSet(PARTY_SIZE + i, monId);
            CreateFacilityMon(&gCustomBattleFrontierMons[monId], level, ivs, otID, 0, &gPlayerParty[MULTI_PARTY_SIZE + i]);
            for (j = 0; j < PLAYER_NAME_LENGTH + 1; j++)
                trainerName[j] = GetFrontierOpponent(trainerId)->trainerName[j];
            SetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_OT_NAME, &trainerName);
            j = IsFrontierTrainerFemale(trainerId);
            SetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_OT_GENDER, &j);
        }
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        trainerId -= TRAINER_RECORD_MIXING_FRIEND;
        for (i = 0; i < MULTI_PARTY_SIZE; i++)
        {
            struct EmeraldBattleTowerRecord *record = &gSaveBlock2Ptr->frontier.towerRecords[trainerId];
            struct BattleTowerPokemon monData = record->party[gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + i]];
            StringCopy(trainerName, record->name);
            if (record->language == LANGUAGE_JAPANESE)
            {
                if (monData.nickname[0] != EXT_CTRL_CODE_BEGIN || monData.nickname[1] != EXT_CTRL_CODE_JPN)
                {
                    monData.nickname[5] = EOS;
                    ConvertInternationalString(monData.nickname, LANGUAGE_JAPANESE);
                }
            }
            else
            {
                if (monData.nickname[0] == EXT_CTRL_CODE_BEGIN && monData.nickname[1] == EXT_CTRL_CODE_JPN)
                    trainerName[5] = EOS;
            }
            CreateBattleTowerMon_HandleLevel(&gPlayerParty[MULTI_PARTY_SIZE + i], &monData, TRUE);
            SetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_OT_NAME, trainerName);
            j = IsFrontierTrainerFemale(trainerId + TRAINER_RECORD_MIXING_FRIEND);
            SetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_OT_GENDER, &j);
        }
    }
    else
    {
        trainerId -= TRAINER_RECORD_MIXING_APPRENTICE;
        for (i = 0; i < MULTI_PARTY_SIZE; i++)
        {
            CreateApprenticeMon(&gPlayerParty[MULTI_PARTY_SIZE + i], &gSaveBlock2Ptr->apprentices[trainerId], gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_MONS + i]);
            j = IsFrontierTrainerFemale(trainerId + TRAINER_RECORD_MIXING_APPRENTICE);
            SetMonData(&gPlayerParty[MULTI_PARTY_SIZE + i], MON_DATA_OT_GENDER, &j);
        }
    }
}

STATIC_ASSERT(sizeof(struct RSBattleTowerPokemon) == 44, RubyTowerMonSize);
STATIC_ASSERT(offsetof(struct BattleTowerPokemon, nickname) == 32, SharedTowerMonPrefix);

bool32 RubyBattleTowerRecordToEmerald(struct RSBattleTowerRecord *src, struct EmeraldBattleTowerRecord *dst)
{
    s32 i, validMons = 0;
    memset(dst, 0, sizeof(*dst));

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        if ((src->party[i].data[0] & 0xFFFF))
            validMons++;
    }

    if (validMons != FRONTIER_PARTY_SIZE)
    {
        return FALSE;
    }
    else
    {
        dst->lvlMode = src->lvlMode;
        dst->winStreak = src->winStreak;
        for (i = 0; i < ARRAY_COUNT(sRubyFacilityClassToEmerald); i++)
        {
            if (sRubyFacilityClassToEmerald[i][0] == src->facilityClass)
                break;
        }
        if (i != ARRAY_COUNT(sRubyFacilityClassToEmerald))
            dst->facilityClass = sRubyFacilityClassToEmerald[i][1];
        else
            dst->facilityClass = FACILITY_CLASS_YOUNGSTER;

        for (i = 0; i < PLAYER_NAME_LENGTH + 1; i++)
            dst->name[i] = src->name[i];
        for (i = 0; i < TRAINER_ID_LENGTH; i++)
            dst->trainerId[i] = src->trainerId[i];
        for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
            dst->greeting[i] = src->greeting[i];
        for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
            dst->speechWon[i] = sRecordTrainerSpeechWon[i];
        for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
            dst->speechLost[i] = sRecordTrainerSpeechLost[i];
        for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        {
            const struct RSBattleTowerPokemon *old = &src->party[i];
            struct BattleTowerPokemon *mon = &dst->party[i];
            memcpy(mon, old->data, sizeof(old->data));
            mon->abilityNum = old->data[6] >> 31;
            mon->nature = GetNatureFromPersonality(mon->personality);
            mon->teraType = TYPE_NONE;
            memcpy(mon->nickname, old->nickname, VANILLA_POKEMON_NAME_LENGTH);
            mon->nickname[VANILLA_POKEMON_NAME_LENGTH] = EOS;
            mon->friendship = old->friendship;
        }
        CalcEmeraldBattleTowerChecksum(dst);
        return TRUE;
    }
}

bool32 EmeraldBattleTowerRecordToRuby(struct EmeraldBattleTowerRecord *src, struct RSBattleTowerRecord *dst)
{
    s32 i, validMons = 0;
    memset(dst, 0, sizeof(*dst));

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        if (src->party[i].species)
            validMons++;
    }

    if (validMons != FRONTIER_PARTY_SIZE)
    {
        return FALSE;
    }
    else
    {
        dst->lvlMode = src->lvlMode;
        dst->winStreak = src->winStreak;
        for (i = 0; i < ARRAY_COUNT(sRubyFacilityClassToEmerald); i++)
        {
            if (sRubyFacilityClassToEmerald[i][1] == src->facilityClass)
                break;
        }
        if (i != ARRAY_COUNT(sRubyFacilityClassToEmerald))
            dst->facilityClass = sRubyFacilityClassToEmerald[i][0];
        else
            dst->facilityClass = RS_FACILITY_CLASS_YOUNGSTER;

        for (i = 0; i < PLAYER_NAME_LENGTH + 1; i++)
            dst->name[i] = src->name[i];
        for (i = 0; i < TRAINER_ID_LENGTH; i++)
            dst->trainerId[i] = src->trainerId[i];
        for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
            dst->greeting[i] = src->greeting[i];
        for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        {
            const struct BattleTowerPokemon *mon = &src->party[i];
            struct RSBattleTowerPokemon *old = &dst->party[i];
            memcpy(old->data, mon, sizeof(old->data));
            old->data[6] = (old->data[6] & 0x3FFFFFFF) | ((u32)(mon->abilityNum == 1) << 31);
            memcpy(old->nickname, mon->nickname, VANILLA_POKEMON_NAME_LENGTH);
            old->nickname[VANILLA_POKEMON_NAME_LENGTH] = EOS;
            old->friendship = mon->friendship;
        }

        CalcRubyBattleTowerChecksum(dst);
        return TRUE;
    }
}

void CalcApprenticeChecksum(struct Apprentice *apprentice)
{
    s32 i;

    apprentice->checksum = 0;
    for (i = 0; i < offsetof(struct Apprentice, checksum) / sizeof(u32); i++)
        apprentice->checksum += ((u32 *)apprentice)[i];
}

static void ClearApprentice(struct Apprentice *apprentice)
{
    s32 i;

    for (i = 0; i < sizeof(struct Apprentice) / sizeof(u32); i++)
        ((u32 *)apprentice)[i] = 0;
    ResetApprenticeStruct(apprentice);
}

static void ValidateApprenticesChecksums(void)
{
    s32 i, j;

    for (i = 0; i < APPRENTICE_COUNT; i++)
    {
        u32 *data = (u32 *) &gSaveBlock2Ptr->apprentices[i];
        u32 checksum = 0;
        for (j = 0; j < offsetof(struct Apprentice, checksum) / sizeof(u32); j++)
            checksum += data[j];
        if (gSaveBlock2Ptr->apprentices[i].checksum != checksum)
            ClearApprentice(&gSaveBlock2Ptr->apprentices[i]);
    }
}

void GetBattleTowerTrainerLanguage(u8 *dst, u16 trainerId)
{
    if (trainerId == TRAINER_EREADER)
    {
        *dst = gGameLanguage;
    }
    else if (IsFrontierTrainerId(trainerId))
    {
        *dst = gGameLanguage;
    }
    else if (trainerId < TRAINER_RECORD_MIXING_APPRENTICE)
    {
        *dst = gSaveBlock2Ptr->frontier.towerRecords[trainerId - TRAINER_RECORD_MIXING_FRIEND].language;
    }
    else
    {
        *dst = gSaveBlock2Ptr->apprentices[trainerId - TRAINER_RECORD_MIXING_APPRENTICE].language;
    }
}

u8 GetFrontierEnemyMonLevel(u8 lvlMode)
{
    return FRONTIER_MAX_LEVEL_50;
}

s32 GetHighestLevelInPlayerParty(void)
{
    s32 highestLevel = 0;
    s32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL)
            && GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG)
        {
            s32 level = GetMonData(&gPlayerParty[i], MON_DATA_LEVEL, NULL);
            if (level > highestLevel)
                highestLevel = level;
        }
    }

    return highestLevel;
}

u16 FacilityClassToGraphicsId(u8 facilityClass)
{
    u16 trainerObjectGfxId;
    u8 i;

    // Search male classes.
    for (i = 0; i < ARRAY_COUNT(gTowerMaleFacilityClasses); i++)
    {
        if (gTowerMaleFacilityClasses[i] == facilityClass)
            break;
    }
    if (i != ARRAY_COUNT(gTowerMaleFacilityClasses))
    {
        trainerObjectGfxId = gTowerMaleTrainerGfxIds[i];
        return trainerObjectGfxId;
    }

    // Search female classes.
    for (i = 0; i < ARRAY_COUNT(gTowerFemaleFacilityClasses); i++)
    {
        if (gTowerFemaleFacilityClasses[i] == facilityClass)
            break;
    }
    if (i != ARRAY_COUNT(gTowerFemaleFacilityClasses))
    {
        trainerObjectGfxId = gTowerFemaleTrainerGfxIds[i];
        return trainerObjectGfxId;
    }
    else
    {
        return OBJ_EVENT_GFX_BOY_1;
    }
}

bool32 ValidateBattleTowerRecord(u8 recordId) // unused
{
    s32 i;
    u32 *record = (u32 *)(&gSaveBlock2Ptr->frontier.towerRecords[recordId]);
    u32 checksum = 0;
    u32 hasData = 0;
    for (i = 0; i < offsetof(struct EmeraldBattleTowerRecord, checksum) / sizeof(u32); i++)
    {
        checksum += record[i];
        hasData |= record[i];
    }

    if (checksum == 0 && hasData == 0)
    {
        return FALSE;
    }
    else if (gSaveBlock2Ptr->frontier.towerRecords[recordId].checksum != checksum)
    {
        ClearBattleTowerRecord(&gSaveBlock2Ptr->frontier.towerRecords[recordId]);
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

void TrySetLinkBattleTowerEnemyPartyLevel(void)
{
    // The Tower already synchronized the level for preview. A high-level
    // reserve left on the bench must not change the opposing roster.
    if (gBattleTypeFlags & BATTLE_TYPE_TOWER_LINK_MULTI)
        return;
    if (!IsMultibattleTest())
    {
        if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK))
        {
            u8 enemyLevel = GetFrontierEnemyMonLevel(gSaveBlock2Ptr->frontier.lvlMode);

            for (u32 i = 0; i < PARTY_SIZE; i++)
            {
                u32 species = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES, NULL);
                if (species)
                {
                    SetMonData(&gEnemyParty[i], MON_DATA_EXP, &gExperienceTables[gSpeciesInfo[species].growthRate][enemyLevel]);
                    CalculateMonStats(&gEnemyParty[i]);
                }
            }
        }
    }
}
