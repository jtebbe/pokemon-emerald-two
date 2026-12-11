#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "event_scripts.h"
#include "pokemon.h"
#include "string_util.h"
#include "trainer_util.h"
#include "test/test.h"
#include "test/overworld_script.h"
#include "constants/premade.h"
#include "constants/opponents.h"
#include "constants/trainers.h"

// Read expectations from the editable sets, rather than requiring placeholder teams.
static const struct {
    const struct TrainerMon *party;
    u8 partySize;
} sExpectedPremadeParties[PREMADE_COUNT] = {
    #include "../src/data/premade.h"
};

TEST("Trainer nature adjustments avoid personality overflow and preserve gender bits")
{
    const u32 boundaries[] = {0, 1, 0x1000, UINT32_MAX - 1, UINT32_MAX};
    for (u32 i = 0; i < ARRAY_COUNT(boundaries); i++)
    {
        for (u32 nature = 0; nature < NUM_NATURES; nature++)
        {
            u32 personality = boundaries[i];
            ModifyPersonalityForNature(&personality, nature);
            EXPECT_EQ(GetNatureFromPersonality(personality), nature);
            EXPECT_EQ(personality & 0xFF, boundaries[i] & 0xFF);
        }
    }
}

TEST("Premade parties replace all six slots without trainer scaling or foreign ownership")
{
    u32 partyId = 0;
    for (u32 i = 0; i < PREMADE_COUNT; i++)
        PARAMETRIZE { partyId = i; }

    StringCopy(gSaveData.playerName, COMPOUND_STRING("Demo"));
    gSaveData.playerGender = FEMALE;
    gSaveData.optionsTrainerScaling = TRUE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreateMonWithStats(&gParties[B_TRAINER_PLAYER][i], SPECIES_PIKACHU, 100, 0, OTID_STRUCT_PLAYER_ID);
    gPartiesCount[B_TRAINER_PLAYER] = PARTY_SIZE;

    EXPECT(SetPlayerPremadeParty(partyId));
    u32 count = sExpectedPremadeParties[partyId].partySize;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], count);
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (i >= count)
        {
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_NONE);
            continue;
        }
        const struct TrainerMon *set = &sExpectedPremadeParties[partyId].party[i];
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), set->species);
        EXPECT_EQ(GetMonData(mon, MON_DATA_LEVEL), set->lvl);
        EXPECT_EQ(GetMonData(mon, MON_DATA_HP), GetMonData(mon, MON_DATA_MAX_HP));
        EXPECT_GT(GetMonData(mon, MON_DATA_HP), 0);
        EXPECT_EQ(GetMonData(mon, MON_DATA_HELD_ITEM), set->heldItem);
        EXPECT_EQ(GetNature(mon), (u32)set->nature);
        enum Type teraType = GetMonData(mon, MON_DATA_TERA_TYPE);
        EXPECT_EQ(teraType, set->teraType == TYPE_NONE ? TYPE_MYSTERY : (u32)set->teraType);
        for (u32 move = 0; move < MAX_MON_MOVES; move++)
            if (set->moves[move] != MOVE_NONE)
                EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1 + move), set->moves[move]);
        if (set->ev != NULL)
        {
            const u32 fields[] = {MON_DATA_HP_EV, MON_DATA_ATK_EV, MON_DATA_DEF_EV, MON_DATA_SPATK_EV, MON_DATA_SPDEF_EV, MON_DATA_SPEED_EV};
            for (u32 stat = 0; stat < ARRAY_COUNT(fields); stat++)
                EXPECT_EQ(GetMonData(mon, fields[stat]), set->ev[stat]);
        }
        EXPECT_EQ(GetMonData(mon, MON_DATA_OT_ID), READ_OTID_FROM_SAVE);
        EXPECT_EQ(GetMonData(mon, MON_DATA_OT_GENDER), FEMALE);
        u8 name[PLAYER_NAME_LENGTH + 1];
        GetMonData(mon, MON_DATA_OT_NAME, name);
        EXPECT_EQ(StringCompare(name, gSaveData.playerName), 0);
        EXPECT_NE(GetMonData(mon, MON_DATA_MOVE1), MOVE_NONE);
    }
}

TEST("An invalid premade ID leaves the player's party intact")
{
    CreateMonWithStats(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 20, 0, OTID_STRUCT_PLAYER_ID);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    EXPECT(!SetPlayerPremadeParty(PREMADE_COUNT));
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 20);
}

TEST("The premade special selects its party through VAR_0x8004")
{
    RUN_OVERWORLD_SCRIPT(
        setvar VAR_0x8004, PREMADE_VS_ALEXANDRE;
        specialvar VAR_RESULT, GivePlayerPremadeParty;
    );
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], sExpectedPremadeParties[PREMADE_VS_ALEXANDRE].partySize);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), sExpectedPremadeParties[PREMADE_VS_ALEXANDRE].party[0].species);
}

TEST("Repeatable no-intro trainer battles still queue a battle after the trainer has been defeated")
{
    bool32 defeated, repeatable;
    PARAMETRIZE { defeated = FALSE; repeatable = FALSE; }
    PARAMETRIZE { defeated = TRUE; repeatable = FALSE; }
    PARAMETRIZE { defeated = FALSE; repeatable = TRUE; }
    PARAMETRIZE { defeated = TRUE; repeatable = TRUE; }

    const u8 *script;
    if (repeatable)
        script = OVERWORLD_SCRIPT(
            trainerbattle_no_intro TRAINER_HERSCHEL, 0, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE;
        );
    else
        script = OVERWORLD_SCRIPT(
            trainerbattle_no_intro TRAINER_HERSCHEL, 0, isDouble=TRUE, continueScript=TRUE;
        );

    EXPECT(SetPlayerPremadeParty(PREMADE_VS_HERSCHEL));
    bool32 previouslyDefeated = HasTrainerBeenFought(TRAINER_HERSCHEL);
    bool32 previouslyLocked = ArePlayerFieldControlsLocked();
    bool32 previouslyEnabled = ScriptContext_IsEnabled();
    TrainerBattleParameter previousParameters = gTrainerBattleParameter;
    if (defeated)
        SetTrainerFlag(TRAINER_HERSCHEL);
    else
        ClearTrainerFlag(TRAINER_HERSCHEL);

    struct ScriptContext context = { .scriptPtr = script + TRAINERBATTLE_OPCODE_OFFSET };
    ConfigureTrainerBattle(&context);
    EXPECT_EQ((u32)TRAINER_BATTLE_PARAM.skipFlagCheck, repeatable);
    EXPECT_EQ(TRAINER_BATTLE_PARAM.rivalBattleFlags, 0);
    bool32 battleQueued = context.scriptPtr == EventSnippet_DoTrainerBattle;
    for (u32 i = 0; i < context.stackDepth; i++)
        battleQueued |= context.stack[i] == EventSnippet_DoTrainerBattle;
    EXPECT_EQ(battleQueued, !defeated || repeatable);

    if (previouslyDefeated)
        SetTrainerFlag(TRAINER_HERSCHEL);
    else
        ClearTrainerFlag(TRAINER_HERSCHEL);
    gTrainerBattleParameter = previousParameters;
    if (!previouslyEnabled)
        ScriptContext_Stop();
    if (!previouslyLocked)
        UnlockPlayerFieldControls();
}

