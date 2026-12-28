#include "global.h"
#include "event_data.h"
#include "field_specials.h"
#include "pokeball.h"
#include "pokemon.h"
#include "test/test.h"

TEST("Sootopolis ball service changes the selected party mon's ball")
{
    u32 ball = BALL_POKE;

    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_POKEBALL, &ball);

    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = BALL_CHERISH;
    ScriptSetSelectedPartyMonBall();

    EXPECT_EQ(gSpecialVar_Result, 1);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_POKEBALL), BALL_CHERISH);
}

TEST("Sootopolis ball service does not charge for a no-op ball change")
{
    u32 ball = BALL_LUXURY;

    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_POKEBALL, &ball);

    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = BALL_LUXURY;
    ScriptSetSelectedPartyMonBall();

    EXPECT_EQ(gSpecialVar_Result, 2);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_POKEBALL), BALL_LUXURY);
}

TEST("Sootopolis shiny service makes the selected party mon shiny")
{
    bool32 isShiny = FALSE;

    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY, &isShiny);

    gSpecialVar_0x8004 = 0;
    ScriptMakeSelectedPartyMonShiny();

    EXPECT_EQ(gSpecialVar_Result, 1);
    EXPECT(GetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY));
}

TEST("Sootopolis shiny service does not charge for an already shiny mon")
{
    bool32 isShiny = TRUE;

    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 50, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY, &isShiny);

    gSpecialVar_0x8004 = 0;
    ScriptMakeSelectedPartyMonShiny();

    EXPECT_EQ(gSpecialVar_Result, 2);
    EXPECT(GetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY));
}
