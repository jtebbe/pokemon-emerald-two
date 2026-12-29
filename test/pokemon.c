#include "global.h"
#include "battle.h"
#include "battle_script_commands.h"
#include "constants/battle_string_ids.h"
#include "load_save.h"
#include "malloc.h"
#include "new_game.h"
#include "pokemon_storage_system.h"
#include "caps.h"
#include "event_data.h"
#include "item.h"
#include "move_relearner.h"
#include "party_menu.h"
#include "pokemon.h"
#include "string_util.h"
#include "swsh_utils.h"
#include "test/overworld_script.h"
#include "test/test.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/move_relearner.h"

TEST("Catching with a full party completes after cancelling either party menu or choosing a replacement")
{
    u32 selection;
    PARAMETRIZE { selection = PARTY_SIZE; }     // SwSh cancel
    PARAMETRIZE { selection = PARTY_SIZE + 1; } // Classic cancel
    PARAMETRIZE { selection = 2; }              // Confirmed swap

    static const u8 script[] = { B_SCR_OP_GIVECAUGHTMON, 0, 0, 0, 0, B_SCR_OP_PRINTFROMTABLE };
    struct BattleStruct *savedBattle = gBattleStruct;
    const u8 *savedScript = gBattlescriptCurrInstr;
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    EXPECT(gBattleStruct != NULL);
    SetSaveBlocksPointers(0);
    ClearSav1();
    ClearSav2();
    ResetPokemonStorageSystem();
    gBattleTypeFlags = 0;
    gBattlersCount = 2;
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPartyIndexes[1] = 0;
    gAbsentBattlerFlags = 0;
    gBattleMons[1].hp = 1;
    gPlayerPartyCount = PARTY_SIZE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
        CreateMon(&gPlayerParty[i], SPECIES_SWELLOW, 45, 20, FALSE, 0, OT_ID_PRESET, 1);
    CreateMon(&gEnemyParty[0], SPECIES_KOFFING, 17, 20, FALSE, 0, OT_ID_PRESET, 1);
    SetMonData(&gEnemyParty[0], MON_DATA_NICKNAME, COMPOUND_STRING("Smog"));

    gBattlescriptCurrInstr = script;
    gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_NO_MESSSAGE_SKIP;
    gBattleCommunication[MULTIUSE_STATE] = GIVECAUGHTMON_HANDLE_CHOSEN_MON;
    gSelectedMonPartyId = PARTY_SIZE;
    gBattleControllerExecFlags = 1;
    gBattleScriptingCommandsTable[B_SCR_OP_GIVECAUGHTMON]();
    EXPECT_EQ(gBattleCommunication[MULTIUSE_STATE], GIVECAUGHTMON_HANDLE_CHOSEN_MON);

    gSelectedMonPartyId = selection;
    gBattleControllerExecFlags = 0;
    gBattleScriptingCommandsTable[B_SCR_OP_GIVECAUGHTMON]();
    EXPECT_EQ(gBattleCommunication[MULTIUSE_STATE], GIVECAUGHTMON_GIVE_AND_SHOW_MSG);
    gBattleScriptingCommandsTable[B_SCR_OP_GIVECAUGHTMON]();
    EXPECT(gBattlescriptCurrInstr == &script[5]);
    EXPECT_EQ(gBattleCommunication[MULTIUSE_STATE], GIVECAUGHTMON_CHECK_PARTY_SIZE);
    EXPECT_EQ(gPlayerPartyCount, PARTY_SIZE);
    EXPECT_EQ(GetBoxMonDataAt(0, 1, MON_DATA_SPECIES), SPECIES_NONE);
    for (u32 i = 0; i < PARTY_SIZE; i++)
        EXPECT_EQ(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES), i == selection ? SPECIES_KOFFING : SPECIES_SWELLOW);
    if (selection < PARTY_SIZE)
    {
        EXPECT_EQ(gBattleCommunication[MULTISTRING_CHOOSER], B_MSG_SWAPPED_INTO_PARTY);
        EXPECT_EQ(GetBoxMonDataAt(0, 0, MON_DATA_SPECIES), SPECIES_SWELLOW);
    }
    else
    {
        u8 name[POKEMON_NAME_LENGTH + 1];
        EXPECT_EQ(gBattleCommunication[MULTISTRING_CHOOSER], B_MSG_SENT_SOMEONES_PC);
        EXPECT_EQ(GetBoxMonDataAt(0, 0, MON_DATA_SPECIES), SPECIES_KOFFING);
        GetBoxMonData(GetBoxedMonPtr(0, 0), MON_DATA_NICKNAME, name);
        EXPECT_EQ(StringCompare(name, COMPOUND_STRING("Smog")), 0);
    }

    Free(gBattleStruct);
    gBattleStruct = savedBattle;
    gBattlescriptCurrInstr = savedScript;
    ResetPokemonStorageSystem();
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    gPlayerPartyCount = 0;
}

TEST("Nature independent from Hidden Nature")
{
    u32 i, j, nature = 0, hiddenNature = 0;
    struct Pokemon mon;
    for (i = 0; i < NUM_NATURES; i++)
    {
        for (j = 0; j < NUM_NATURES; j++)
        {
            PARAMETRIZE { nature = i; hiddenNature = j; }
        }
    }
    CreateMonWithNature(&mon, SPECIES_WOBBUFFET, 100, 0, nature);
    SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &hiddenNature);
    EXPECT_EQ(GetNature(&mon), nature);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_HIDDEN_NATURE), hiddenNature);
}

TEST("Terastallization type defaults to primary or secondary type")
{
    u32 i;
    enum Type teraType;
    struct Pokemon mon;
    for (i = 0; i < 128; i++) PARAMETRIZE {}
    CreateMon(&mon, SPECIES_PIDGEY, 100, 0, FALSE, 0, OT_ID_PRESET, 0);
    teraType = GetMonData(&mon, MON_DATA_TERA_TYPE);
    EXPECT(teraType == GetSpeciesType(SPECIES_PIDGEY, 0)
        || teraType == GetSpeciesType(SPECIES_PIDGEY, 1));
}

TEST("Terastallization type can be set to any type except TYPE_NONE")
{
    u32 i;
    enum Type teraType;
    struct Pokemon mon;
    for (i = 1; i < NUMBER_OF_MON_TYPES; i++)
    {
        PARAMETRIZE { teraType = i; }
    }
    CreateMon(&mon, SPECIES_WOBBUFFET, 100, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonData(&mon, MON_DATA_TERA_TYPE, &teraType);
    EXPECT_EQ(teraType, GetMonData(&mon, MON_DATA_TERA_TYPE));
}

TEST("Terastallization type is reset to the default types when setting Tera Type back to TYPE_NONE")
{
    u32 i;
    enum Type teraType, typeNone;
    struct Pokemon mon;
    for (i = 1; i < NUMBER_OF_MON_TYPES; i++)
    {
        PARAMETRIZE { teraType = i; typeNone = TYPE_NONE; }
    }
    CreateMon(&mon, SPECIES_PIDGEY, 100, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonData(&mon, MON_DATA_TERA_TYPE, &teraType);
    EXPECT_EQ(teraType, GetMonData(&mon, MON_DATA_TERA_TYPE));
    if (typeNone == TYPE_NONE)
        typeNone = GetTeraTypeFromPersonality(&mon);
    SetMonData(&mon, MON_DATA_TERA_TYPE, &typeNone);
    typeNone = GetMonData(&mon, MON_DATA_TERA_TYPE);
    EXPECT(typeNone == GetSpeciesType(SPECIES_PIDGEY, 0)
        || typeNone == GetSpeciesType(SPECIES_PIDGEY, 1));
}

TEST("Shininess independent from PID and OTID")
{
    u32 pid, otId, data;
    bool32 isShiny;
    struct Pokemon mon;
    PARAMETRIZE { pid = 0; otId = 0; }
    CreateMon(&mon, SPECIES_WOBBUFFET, 100, 0, TRUE, pid, OT_ID_PRESET, otId);
    isShiny = IsMonShiny(&mon);
    data = !isShiny;
    SetMonData(&mon, MON_DATA_IS_SHINY, &data);
    EXPECT_EQ(pid, GetMonData(&mon, MON_DATA_PERSONALITY));
    EXPECT_EQ(otId, GetMonData(&mon, MON_DATA_OT_ID));
    EXPECT_EQ(!isShiny, GetMonData(&mon, MON_DATA_IS_SHINY));
}

TEST("Status1 round-trips through BoxPokemon")
{
    u32 status1;
    struct Pokemon mon1, mon2;
    PARAMETRIZE { status1 = STATUS1_NONE; }
    PARAMETRIZE { status1 = STATUS1_SLEEP_TURN(1); }
    PARAMETRIZE { status1 = STATUS1_SLEEP_TURN(2); }
    PARAMETRIZE { status1 = STATUS1_SLEEP_TURN(3); }
    PARAMETRIZE { status1 = STATUS1_SLEEP_TURN(4); }
    PARAMETRIZE { status1 = STATUS1_SLEEP_TURN(5); }
    PARAMETRIZE { status1 = STATUS1_POISON; }
    PARAMETRIZE { status1 = STATUS1_BURN; }
    PARAMETRIZE { status1 = STATUS1_FREEZE; }
    PARAMETRIZE { status1 = STATUS1_PARALYSIS; }
    PARAMETRIZE { status1 = STATUS1_TOXIC_POISON; }
    PARAMETRIZE { status1 = STATUS1_FROSTBITE; }
    CreateMon(&mon1, SPECIES_WOBBUFFET, 100, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonData(&mon1, MON_DATA_STATUS, &status1);
    BoxMonToMon(&mon1.box, &mon2);
    EXPECT_EQ(GetMonData(&mon2, MON_DATA_STATUS), status1);
}

TEST("givemon [simple]")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_WOBBUFFET, 100;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_LEVEL), 100);
}

TEST("givemon respects perfectIVCount")
{
    ZeroPlayerPartyMons();
    u32 perfectIVs[6] = {0};

    ASSUME(gSpeciesInfo[SPECIES_MEW].perfectIVCount == 3);
    ASSUME(gSpeciesInfo[SPECIES_CELEBI].perfectIVCount == 3);
    ASSUME(gSpeciesInfo[SPECIES_JIRACHI].perfectIVCount == 3);
    ASSUME(gSpeciesInfo[SPECIES_MANAPHY].perfectIVCount == 3);
    ASSUME(gSpeciesInfo[SPECIES_VICTINI].perfectIVCount == 3);
    ASSUME(gSpeciesInfo[SPECIES_DIANCIE].perfectIVCount == 3);

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_MEW, 100;
        givemon SPECIES_CELEBI, 100;
        givemon SPECIES_JIRACHI, 100;
        givemon SPECIES_MANAPHY, 100;
        givemon SPECIES_VICTINI, 100;
        givemon SPECIES_DIANCIE, 100;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_MEW);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_CELEBI);
    EXPECT_EQ(GetMonData(&gPlayerParty[2], MON_DATA_SPECIES), SPECIES_JIRACHI);
    EXPECT_EQ(GetMonData(&gPlayerParty[3], MON_DATA_SPECIES), SPECIES_MANAPHY);
    EXPECT_EQ(GetMonData(&gPlayerParty[4], MON_DATA_SPECIES), SPECIES_VICTINI);
    EXPECT_EQ(GetMonData(&gPlayerParty[5], MON_DATA_SPECIES), SPECIES_DIANCIE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[2], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[3], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[4], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[5], MON_DATA_LEVEL), 100);
    for (u32 j = 0; j < 6; j++)
    {
        for (u32 k = 0; k < NUM_STATS; k++)
        {
            if (GetMonData(&gPlayerParty[j], MON_DATA_HP_IV + k) == MAX_PER_STAT_IVS)
                perfectIVs[j]++;
        }
        EXPECT_GE(perfectIVs[j], 3);
    }
}

TEST("givemon respects FORM_CHANGE_ITEM_HOLD")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_ARCEUS_NORMAL, 100, item=ITEM_ZAP_PLATE;
        givemon SPECIES_ARCEUS_GRASS, 100, item=ITEM_ZAP_PLATE;
        givemon SPECIES_ARCEUS_ELECTRIC, 100, item=ITEM_ZAP_PLATE;
        givemon SPECIES_GIRATINA_ORIGIN, 100, item=ITEM_POTION;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_ARCEUS_ELECTRIC);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_ARCEUS_ELECTRIC);
    EXPECT_EQ(GetMonData(&gPlayerParty[2], MON_DATA_SPECIES), SPECIES_ARCEUS_ELECTRIC);
    EXPECT_EQ(GetMonData(&gPlayerParty[3], MON_DATA_SPECIES), SPECIES_GIRATINA_ALTERED);
}

TEST("givemon [moves]")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_WOBBUFFET, 100, move1=MOVE_SCRATCH, move2=MOVE_SPLASH, move3=MOVE_NONE;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE1), MOVE_SCRATCH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE2), MOVE_SPLASH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE3), MOVE_NONE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE4), MOVE_NONE);
}

TEST("givemon [all]")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_WOBBUFFET, 100, item=ITEM_LEFTOVERS, ball=ITEM_MASTER_BALL, nature=NATURE_BOLD, abilityNum=2, gender=MON_MALE, hpEv=1, atkEv=2, defEv=3, speedEv=4, spAtkEv=5, spDefEv=6, hpIv=7, atkIv=8, defIv=9, speedIv=10, spAtkIv=11, spDefIv=12, move1=MOVE_SCRATCH, move2=MOVE_SPLASH, move3=MOVE_CELEBRATE, move4=MOVE_EXPLOSION, shinyMode=SHINY_MODE_ALWAYS, teraType=TYPE_FIRE;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_POKEBALL), BALL_MASTER);
    EXPECT_EQ(GetNature(&gPlayerParty[0]), NATURE_BOLD);
    EXPECT_EQ(GetMonAbility(&gPlayerParty[0]), GetSpeciesAbility(SPECIES_WOBBUFFET, 2));
    EXPECT_EQ(GetMonGender(&gPlayerParty[0]), MON_MALE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HP_EV), 1);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_ATK_EV), 2);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_DEF_EV), 3);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPEED_EV), 4);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPATK_EV), 5);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPDEF_EV), 6);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HP_IV), 7);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_ATK_IV), 8);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_DEF_IV), 9);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPEED_IV), 10);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPATK_IV), 11);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPDEF_IV), 12);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE1), MOVE_SCRATCH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE2), MOVE_SPLASH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE3), MOVE_CELEBRATE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE4), MOVE_EXPLOSION);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY), TRUE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_TERA_TYPE), TYPE_FIRE);
}

TEST("givemon [vars]")
{
    ZeroPlayerPartyMons();

    VarSet(VAR_TEMP_C, SPECIES_WOBBUFFET);
    VarSet(VAR_TEMP_D, 100);
    VarSet(VAR_0x8000, ITEM_LEFTOVERS);
    VarSet(VAR_0x8001, ITEM_MASTER_BALL);
    VarSet(VAR_0x8002, NATURE_BOLD);
    VarSet(VAR_0x8003, 2);
    VarSet(VAR_0x8004, MON_MALE);
    VarSet(VAR_0x8005, 1);
    VarSet(VAR_0x8006, 2);
    VarSet(VAR_0x8007, 3);
    VarSet(VAR_0x8008, 4);
    VarSet(VAR_0x8009, 5);
    VarSet(VAR_0x800A, 6);
    VarSet(VAR_0x800B, 7);
    VarSet(VAR_TEMP_0, 8);
    VarSet(VAR_TEMP_1, 9);
    VarSet(VAR_TEMP_2, 10);
    VarSet(VAR_TEMP_3, 11);
    VarSet(VAR_TEMP_4, 12);
    VarSet(VAR_TEMP_5, MOVE_SCRATCH);
    VarSet(VAR_TEMP_6, MOVE_SPLASH);
    VarSet(VAR_TEMP_7, MOVE_CELEBRATE);
    VarSet(VAR_TEMP_8, MOVE_EXPLOSION);
    VarSet(VAR_TEMP_9, SHINY_MODE_ALWAYS);
    VarSet(VAR_TEMP_A, TRUE);
    VarSet(VAR_TEMP_B, TYPE_FIRE);
    VarSet(VAR_TEMP_E, 7);

    RUN_OVERWORLD_SCRIPT(
        givemon VAR_TEMP_C, VAR_TEMP_D, item=VAR_0x8000, ball=VAR_0x8001, nature=VAR_0x8002, abilityNum=VAR_0x8003, gender=VAR_0x8004, hpEv=VAR_0x8005, atkEv=VAR_0x8006, defEv=VAR_0x8007, speedEv=VAR_0x8008, spAtkEv=VAR_0x8009, spDefEv=VAR_0x800A, hpIv=VAR_0x800B, atkIv=VAR_TEMP_0, defIv=VAR_TEMP_1, speedIv=VAR_TEMP_2, spAtkIv=VAR_TEMP_3, spDefIv=VAR_TEMP_4, move1=VAR_TEMP_5, move2=VAR_TEMP_6, move3=VAR_TEMP_7, move4=VAR_TEMP_8, shinyMode=VAR_TEMP_9, teraType=VAR_TEMP_B;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HELD_ITEM), ITEM_LEFTOVERS);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_POKEBALL), BALL_MASTER);
    EXPECT_EQ(GetNature(&gPlayerParty[0]), NATURE_BOLD);
    EXPECT_EQ(GetMonAbility(&gPlayerParty[0]), GetSpeciesAbility(SPECIES_WOBBUFFET, 2));
    EXPECT_EQ(GetMonGender(&gPlayerParty[0]), MON_MALE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HP_EV), 1);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_ATK_EV), 2);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_DEF_EV), 3);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPEED_EV), 4);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPATK_EV), 5);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPDEF_EV), 6);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_HP_IV), 7);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_ATK_IV), 8);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_DEF_IV), 9);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPEED_IV), 10);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPATK_IV), 11);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPDEF_IV), 12);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE1), MOVE_SCRATCH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE2), MOVE_SPLASH);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE3), MOVE_CELEBRATE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MOVE4), MOVE_EXPLOSION);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_IS_SHINY), TRUE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_TERA_TYPE), TYPE_FIRE);
}

TEST("checkteratype/setteratype work")
{
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 100, 0, FALSE, 0, OT_ID_PRESET, 0);

    RUN_OVERWORLD_SCRIPT(
        checkteratype 0;
    );
    EXPECT(VarGet(VAR_RESULT) == TYPE_PSYCHIC);

    RUN_OVERWORLD_SCRIPT(
        setteratype TYPE_FIRE, 0;
        checkteratype 0;
    );
    EXPECT(VarGet(VAR_RESULT) == TYPE_FIRE);
}

TEST("createmon [simple]")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        createmon 1, 0, SPECIES_WOBBUFFET, 100;
        createmon 1, 1, SPECIES_WYNAUT, 10;
    );

    EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetMonData(&gEnemyParty[0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(GetMonData(&gEnemyParty[1], MON_DATA_SPECIES), SPECIES_WYNAUT);
    EXPECT_EQ(GetMonData(&gEnemyParty[1], MON_DATA_LEVEL), 10);
}

TEST("Toxtricity can relearn Overdrive after level 44")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};
    u32 numMoves, i;
    bool32 foundOverdrive = FALSE;

    CreateMon(&gPlayerParty[0], SPECIES_TOXTRICITY, 55, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_TACKLE, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SCRATCH, 1);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SPLASH, 2);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_CELEBRATE, 3);

    numMoves = GetRelearnerLevelUpMoves(&gPlayerParty[0], moves);
    for (i = 0; i < numMoves; i++)
    {
        if (moves[i] == MOVE_OVERDRIVE)
            foundOverdrive = TRUE;
    }

    EXPECT_EQ(foundOverdrive, TRUE);
}

TEST("Custom level-up moves are offered at the intended level and can be relearned after evolution")
{
    u32 species, level, move = MOVE_NEEDLE_ONSLAUGHT;
    PARAMETRIZE { species = SPECIES_QWILFISH; level = 38; }
    PARAMETRIZE { species = SPECIES_QWILFISH_HISUI; level = 38; }
    PARAMETRIZE { species = SPECIES_NIDOKING; level = 38; }
    PARAMETRIZE { species = SPECIES_DRAPION; level = 42; }
    PARAMETRIZE { species = SPECIES_SEAKING; level = 33; move = MOVE_SEA_HORN; }
    PARAMETRIZE { species = SPECIES_MAROWAK_ALOLA; level = 39; move = MOVE_SOULTORCH_SWING; }

    struct Pokemon *mon = &gPlayerParty[0];
    CreateMon(mon, species, level - 1, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonMoveSlot(mon, MOVE_NONE, 3);
    EXPECT_EQ(MonTryLearningNewMoveAtLevel(mon, TRUE, level), move);
    EXPECT_EQ(MonTryLearningNewMoveAtLevel(mon, FALSE, level), MOVE_NONE);

    // A trainer may use an evolution stone after the normal learn level.
    CreateMon(mon, species, level + 1, 0, FALSE, 0, OT_ID_PRESET, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, MOVE_CELEBRATE, i);
    u16 moves[MAX_RELEARNER_MOVES];
    u32 count = GetRelearnerLevelUpMoves(mon, moves);
    u32 occurrences = 0;
    for (u32 i = 0; i < count; i++)
        occurrences += moves[i] == move;
    EXPECT_EQ(occurrences, 1);
}

TEST("Torterra and both Basculegion forms can recover their signature doubles options without breeding")
{
    u32 species, move;
    PARAMETRIZE { species = SPECIES_TORTERRA; move = MOVE_SHELL_SMASH; }
    PARAMETRIZE { species = SPECIES_BASCULEGION_M; move = MOVE_LAST_RESPECTS; }
    PARAMETRIZE { species = SPECIES_BASCULEGION_F; move = MOVE_LAST_RESPECTS; }

    struct Pokemon *mon = &gPlayerParty[0];
    CreateMon(mon, species, 50, 0, FALSE, 0, OT_ID_PRESET, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, MOVE_CELEBRATE, i);
    u16 moves[MAX_RELEARNER_MOVES];
    u32 count = GetRelearnerLevelUpMoves(mon, moves);
    u32 found = 0;
    for (u32 i = 0; i < count; i++)
        found += moves[i] == move;
    EXPECT_EQ(found, 1);
}

TEST("Toxtricity HGSS Pokédex level-up move pool includes Overdrive")
{
    u16 moves[MAX_LEVEL_UP_MOVES] = {0};
    u32 numMoves, i;
    bool32 foundOverdrive = FALSE;

    numMoves = GetLevelUpMovesBySpecies(SPECIES_TOXTRICITY, moves);
    for (i = 0; i < numMoves; i++)
    {
        if (moves[i] == MOVE_OVERDRIVE)
            foundOverdrive = TRUE;
    }

    EXPECT_EQ(foundOverdrive, TRUE);
}

/*TEST("Pokémon level up learnsets fit within MAX_LEVEL_UP_MOVES and MAX_RELEARNER_MOVES")
{
    KNOWN_FAILING;

    u32 j, count, species = 0;
    const struct LevelUpMove *learnset;

    for(j = 0; j < SPECIES_EGG; j++)
    {
        PARAMETRIZE { species = j; }
    }

    learnset = GetSpeciesLevelUpLearnset(species);
    count = 0;
    for (j = 0; learnset[j].move != LEVEL_UP_MOVE_END; j++)
        count++;
    EXPECT_LT(count, MAX_LEVEL_UP_MOVES);
    EXPECT_LT(count, MAX_RELEARNER_MOVES - 1); // - 1 because at least one move is already known
}*/

TEST("Optimised GetMonData")
{
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, 0, FALSE, 0, OT_ID_PRESET, 0x12345678);
    u32 exp = 0x123456;
    SetMonData(&gPlayerParty[0], MON_DATA_EXP, &exp);
    struct Benchmark optimised,
        vanilla = (struct Benchmark) { .ticks = 137 }; // From prior testing
    u32 expGet = 0;
    BENCHMARK(&optimised) { expGet = GetMonData(&gPlayerParty[0], MON_DATA_EXP); }
    EXPECT_EQ(exp, expGet);
    EXPECT_FASTER(optimised, vanilla);
}

TEST("Optimised SetMonData")
{
    CreateMon(&gPlayerParty[0], SPECIES_WOBBUFFET, 5, 0, FALSE, 0, OT_ID_PRESET, 0x12345678);
    u32 exp = 0x123456;
    struct Benchmark optimised,
        vanilla = (struct Benchmark) { .ticks = 205 }; // From prior testing
    BENCHMARK(&optimised) { SetMonData(&gPlayerParty[0], MON_DATA_EXP, &exp); }
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SANITY_IS_BAD_EGG), FALSE);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_EXP), exp);
    EXPECT_FASTER(optimised, vanilla);
}

//Sanity check for a CalculateMonStats refactor (could be deleted or improved)
TEST("CalculateMonStats")
{
    ZeroPlayerPartyMons();

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_WOBBUFFET, 100, item=ITEM_LEFTOVERS, ball=ITEM_MASTER_BALL, nature=NATURE_BOLD, abilityNum=2, gender=MON_MALE, hpEv=1, atkEv=2, defEv=3, speedEv=4, spAtkEv=5, spDefEv=6, hpIv=7, atkIv=8, defIv=9, speedIv=10, spAtkIv=11, spDefIv=12, move1=MOVE_SCRATCH, move2=MOVE_SPLASH, move3=MOVE_CELEBRATE, move4=MOVE_EXPLOSION, shinyMode=SHINY_MODE_ALWAYS, teraType=TYPE_FIRE;
    );

    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_MAX_HP), 497);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_ATK), 71);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_DEF), 143);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPEED), 82);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPATK), 83);
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPDEF), 134);

}

TEST("Packed BoxPokemon preserves IVs, contest data, ribbons and form flags")
{
    struct BoxPokemon box;
    CreateBoxMon(&box, SPECIES_PIKACHU, 50, 0, FALSE, 0, OT_ID_PRESET, 0);
    u32 max = 0x3fffffff, four = 4, one = 1, value = 255;
    SetBoxMonData(&box, MON_DATA_IVS, &max);
    SetBoxMonData(&box, MON_DATA_SHEEN, &value);
    SetBoxMonData(&box, MON_DATA_COOL, &value);
    SetBoxMonData(&box, MON_DATA_BEAUTY, &value);
    for (u32 i = MON_DATA_COOL_RIBBON; i <= MON_DATA_TOUGH_RIBBON; i++)
        SetBoxMonData(&box, i, &four);
    for (u32 i = MON_DATA_CHAMPION_RIBBON; i <= MON_DATA_EFFORT_RIBBON; i++)
        SetBoxMonData(&box, i, &one);
    SetBoxMonData(&box, MON_DATA_MODERN_FATEFUL_ENCOUNTER, &one);
    SetBoxMonData(&box, MON_DATA_OT_GENDER, &one);
    UpdateMonPersonality(&box, 12345);
    EXPECT_EQ(sizeof(box), 72);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_IVS), max);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_SHEEN), value);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_COOL), value);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_BEAUTY), value);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_RIBBON_COUNT), 25);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_MODERN_FATEFUL_ENCOUNTER), one);
    EXPECT_EQ(GetBoxMonData(&box, MON_DATA_OT_GENDER), one);
}

TEST("Custom TM compatibility includes the revised recipients and respects form boundaries")
{
    EXPECT(CanLearnTeachableMove(SPECIES_SEAKING, MOVE_STORM_SACRIFICE));
    EXPECT(CanLearnTeachableMove(SPECIES_LANTURN, MOVE_STORM_SACRIFICE));
    EXPECT(CanLearnTeachableMove(SPECIES_LUMINEON, MOVE_STORM_SACRIFICE));
    EXPECT(!CanLearnTeachableMove(SPECIES_CASTFORM_NORMAL, MOVE_STORM_SACRIFICE));
    EXPECT(!CanLearnTeachableMove(SPECIES_CASTFORM_RAINY, MOVE_STORM_SACRIFICE));
    EXPECT(CanLearnTeachableMove(SPECIES_BEHEEYEM, MOVE_METEORIC_WRATH));
    EXPECT(CanLearnTeachableMove(SPECIES_CLAYDOL, MOVE_METEORIC_WRATH));
    EXPECT(CanLearnTeachableMove(SPECIES_BLAZIKEN, MOVE_CLOTHESLINE));
    EXPECT(CanLearnTeachableMove(SPECIES_INFERNAPE, MOVE_CLOTHESLINE));
    EXPECT(CanLearnTeachableMove(SPECIES_MIENSHAO, MOVE_CLOTHESLINE));
    EXPECT(CanLearnTeachableMove(SPECIES_SNEASLER, MOVE_CLOTHESLINE));
    EXPECT(CanLearnTeachableMove(SPECIES_MALAMAR, MOVE_VOID_BLAST));
    EXPECT(!CanLearnTeachableMove(SPECIES_INKAY, MOVE_VOID_BLAST));
    EXPECT(CanLearnTeachableMove(SPECIES_ZOROARK, MOVE_VOID_BLAST));
    EXPECT(!CanLearnTeachableMove(SPECIES_ZOROARK_HISUI, MOVE_VOID_BLAST));
    EXPECT(CanLearnTeachableMove(SPECIES_TOXTRICITY_AMPED, MOVE_ANGSTY_SCREAM));
    EXPECT(CanLearnTeachableMove(SPECIES_TOXTRICITY_LOW_KEY, MOVE_ANGSTY_SCREAM));
}

TEST("Custom TMs 256 through 274 respect evolution stages and regional forms")
{
    EXPECT(CanLearnTeachableMove(SPECIES_PONYTA_GALAR, MOVE_RIBBON_SNAP));
    EXPECT(!CanLearnTeachableMove(SPECIES_PONYTA, MOVE_RIBBON_SNAP));
    EXPECT(CanLearnTeachableMove(SPECIES_DROWZEE, MOVE_PSY_PALM));
    EXPECT(CanLearnTeachableMove(SPECIES_COFAGRIGUS, MOVE_STEEL_GLINT));
    EXPECT(CanLearnTeachableMove(SPECIES_MAROWAK_ALOLA, MOVE_UNNATURAL_TORCH));
    EXPECT(!CanLearnTeachableMove(SPECIES_MAROWAK, MOVE_UNNATURAL_TORCH));
    EXPECT(CanLearnTeachableMove(SPECIES_EELEKTRIK, MOVE_JUMP_START));
    EXPECT(!CanLearnTeachableMove(SPECIES_TYNAMO, MOVE_JUMP_START));
    EXPECT(CanLearnTeachableMove(SPECIES_GEODUDE_ALOLA, MOVE_JUMP_START));
    EXPECT(!CanLearnTeachableMove(SPECIES_GEODUDE, MOVE_JUMP_START));
    EXPECT(CanLearnTeachableMove(SPECIES_KINGLER, MOVE_BUBBLE_SHOT));
    EXPECT(CanLearnTeachableMove(SPECIES_TRAPINCH, MOVE_WYRM_FANG));
    EXPECT(CanLearnTeachableMove(SPECIES_ZOROARK_HISUI, MOVE_MOCKERY));
    EXPECT(CanLearnTeachableMove(SPECIES_TAUROS_PALDEA_BLAZE, MOVE_STAMPEDE));
    EXPECT(CanLearnTeachableMove(SPECIES_ELECTIVIRE, MOVE_KI_WAVE));
    EXPECT(CanLearnTeachableMove(SPECIES_SAMUROTT, MOVE_KI_WAVE));
    EXPECT(!CanLearnTeachableMove(SPECIES_SAMUROTT_HISUI, MOVE_KI_WAVE));
    EXPECT(CanLearnTeachableMove(SPECIES_FEAROW, MOVE_WING_SWEEP));
    EXPECT(!CanLearnTeachableMove(SPECIES_TALONFLAME, MOVE_WING_SWEEP));
    EXPECT(CanLearnTeachableMove(SPECIES_ARIADOS, MOVE_NEEDLE_ONSLAUGHT));
    EXPECT(CanLearnTeachableMove(SPECIES_FLYGON, MOVE_DUST_DEVIL));
    EXPECT(CanLearnTeachableMove(SPECIES_VIBRAVA, MOVE_DUST_DEVIL));
    EXPECT(!CanLearnTeachableMove(SPECIES_TRAPINCH, MOVE_DUST_DEVIL));
    EXPECT(CanLearnTeachableMove(SPECIES_GALVANTULA, MOVE_SILKFALL));
    EXPECT(CanLearnTeachableMove(SPECIES_ARCANINE_HISUI, MOVE_CINDER_SWEEP));
    EXPECT(!CanLearnTeachableMove(SPECIES_INCINEROAR, MOVE_CINDER_SWEEP));
    EXPECT(CanLearnTeachableMove(SPECIES_MEGANIUM, MOVE_POLLEN_DRIFT));
    EXPECT(CanLearnTeachableMove(SPECIES_DELIBIRD, MOVE_SNOWBALL_BARRAGE));
    EXPECT(CanLearnTeachableMove(SPECIES_GLIMMORA, MOVE_GEODE_BURST));
    EXPECT(CanLearnTeachableMove(SPECIES_RAPIDASH_GALAR, MOVE_PIXIE_BARRAGE));
    EXPECT(!CanLearnTeachableMove(SPECIES_RAPIDASH, MOVE_PIXIE_BARRAGE));
    EXPECT(CanLearnTeachableMove(SPECIES_TINKATON, MOVE_PIXIE_BARRAGE));
    EXPECT(CanLearnTeachableMove(SPECIES_CELEBI, MOVE_PIXIE_BARRAGE));
    EXPECT(CanLearnTeachableMove(SPECIES_VICTINI, MOVE_PIXIE_BARRAGE));
    EXPECT(CanLearnTeachableMove(SPECIES_MEW, MOVE_PIXIE_BARRAGE));
    EXPECT(!CanLearnTeachableMove(SPECIES_AZUMARILL, MOVE_PIXIE_BARRAGE));
}

TEST("Pixie Barrage is taught naturally at the intended levels and via TM274")
{
    u32 species, level;
    PARAMETRIZE { species = SPECIES_CLEFAIRY; level = 42; }
    PARAMETRIZE { species = SPECIES_TINKATON; level = 45; }
    PARAMETRIZE { species = SPECIES_GRANBULL; level = 47; }
    PARAMETRIZE { species = SPECIES_RAPIDASH_GALAR; level = 52; }
    PARAMETRIZE { species = SPECIES_DIANCIE; level = 60; }

    const struct LevelUpMove *move = GetSpeciesLevelUpLearnset(species);
    while (move->move != LEVEL_UP_MOVE_END && move->move != MOVE_PIXIE_BARRAGE)
        move++;
    EXPECT_EQ(move->move, MOVE_PIXIE_BARRAGE);
    EXPECT_EQ(move->level, level);
    EXPECT(CanLearnTeachableMove(species, MOVE_PIXIE_BARRAGE));
}

TEST("Wild catches retain a damaging move across status-heavy learnset intervals")
{
    static const struct
    {
        u16 species;
        u8 minLevel;
        u8 maxLevel;
    } cases[] =
    {
        {SPECIES_CLEFAIRY, 20, 25},
        {SPECIES_WEEPINBELL, 17, 23},
        {SPECIES_CLEFFA, 8, 8},
        {SPECIES_IGGLYBUFF, 5, 8},
        {SPECIES_SPOINK, 5, 6},
        {SPECIES_HUNTAIL, 10, 13},
        {SPECIES_GOREBYSS, 10, 10},
        {SPECIES_BURMY_PLANT, 4, 8},
        {SPECIES_BURMY_SANDY, 4, 9},
        {SPECIES_BURMY_TRASH, 4, 8},
        {SPECIES_BONSLY, 3, 3},
        {SPECIES_VANILLITE, 8, 11},
        {SPECIES_TOXTRICITY_AMPED, 28, 34},
    };
    struct Pokemon mon;
    u32 species = SPECIES_NONE, level = 0;
    bool32 canAttack = FALSE;

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        for (u32 lvl = cases[i].minLevel; lvl <= cases[i].maxLevel; lvl++)
        {
            PARAMETRIZE { species = cases[i].species; level = lvl; }
        }
    }

    CreateMon(&mon, species, level, 0, FALSE, 0, OT_ID_PRESET, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = GetMonData(&mon, MON_DATA_MOVE1 + i);
        if (move != MOVE_NONE && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS)
            canAttack = TRUE;
    }
    EXPECT(canAttack);
}

TEST("Consolidated learnsets preserve tutor and inherited egg move relearning")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};
    struct Pokemon *mon = &gPlayerParty[0];
    FlagSet(FLAG_BADGE06_GET);
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    CreateMon(mon, SPECIES_RAICHU, 50, 31, FALSE, 0, OT_ID_PRESET, 1);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, MOVE_NONE, i);
    EXPECT(CanLearnTeachableMove(SPECIES_RAICHU, MOVE_FAKE_OUT));
    EXPECT(!CanLearnTeachableMove(SPECIES_MAGIKARP, MOVE_FAKE_OUT));
    EXPECT(HasRelearnerTutorMoves(mon));
    EXPECT(HasRelearnerEggMoves(mon));
    for (u32 known = 0; known < 2; known++)
    {
        u32 tutor = 0, egg = 0;
        u32 count = GetRelearnerTutorMoves(mon, moves);
        for (u32 i = 0; i < count; i++)
            tutor += moves[i] == MOVE_FAKE_OUT;
        count = GetRelearnerEggMoves(mon, moves);
        for (u32 i = 0; i < count; i++)
            egg += moves[i] == MOVE_FAKE_OUT;
        EXPECT_EQ(tutor, 1 - known);
        EXPECT_EQ(egg, 1 - known);
        SetMonMoveSlot(mon, MOVE_FAKE_OUT, 0);
    }
}

TEST("Move relearner offers Weather Ball again after Rellor forgets it")
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 moves[MAX_RELEARNER_MOVES];
    CreateMon(mon, SPECIES_RELLOR, 7, 0, FALSE, 0, OT_ID_PRESET, 0);
    FlagSet(FLAG_BADGE06_GET);
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    SetMonMoveSlot(mon, MOVE_WEATHER_BALL, 0);

    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = 0;
    MoveDeleterForgetMove();
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_LEVEL_UP_MOVES, 0), MOVE_RELEARNER_LEVEL_UP_MOVES);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_LEVEL_UP_MOVES, 1), MOVE_RELEARNER_EGG_MOVES);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_EGG_MOVES, -1), MOVE_RELEARNER_LEVEL_UP_MOVES);
    u32 count = GetRelearnerEggMoves(mon, moves);
    u32 found = 0;
    for (u32 i = 0; i < count; i++)
        found += moves[i] == MOVE_WEATHER_BALL;
    EXPECT_EQ(found, 1);
    EXPECT_EQ(GiveMoveToBoxMon(&mon->box, MOVE_WEATHER_BALL), MOVE_WEATHER_BALL);
    EXPECT_EQ(GetRelearnerEggMoves(mon, moves), count - 1);
}

TEST("Super Candy works once up to the cap while Rare Candies stack")
{
    struct Pokemon *mon = &gPlayerParty[0];
    // Leave enough EXP to the cap that a fixed 30,000 EXP estimate would allow several.
    FlagSet(FLAG_DEFEATED_RIVAL_ROUTE103);
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_BADGE02_GET);
    FlagSet(FLAG_BADGE03_GET);
    FlagSet(FLAG_BADGE04_GET);
    FlagSet(FLAG_BADGE05_GET);
    CreateMon(mon, SPECIES_RELLOR, 5, 0, FALSE, 0, OT_ID_PRESET, 0);
    EXPECT_EQ(SwShGetMaxCandyCount(mon, ITEM_EXP_CANDY_XL, 5), 1);
    EXPECT_EQ(SwShGetMaxCandyCount(mon, ITEM_RARE_CANDY, 5), 5);
    EXPECT(!ExecuteTableBasedItemEffect(mon, ITEM_RARE_CANDY, 0, 0));
    EXPECT(!ExecuteTableBasedItemEffect(mon, ITEM_RARE_CANDY, 0, 0));
    EXPECT_EQ(GetMonData(mon, MON_DATA_LEVEL), 7);
    EXPECT(!ExecuteTableBasedItemEffect(mon, ITEM_EXP_CANDY_XL, 0, 0));
    EXPECT_EQ(GetMonData(mon, MON_DATA_LEVEL), GetCurrentLevelCap());
    EXPECT_EQ(SwShGetMaxCandyCount(mon, ITEM_EXP_CANDY_XL, 4), 0);
    EXPECT_EQ(SwShGetMaxCandyCount(mon, ITEM_RARE_CANDY, 3), 0);
    EXPECT(ExecuteTableBasedItemEffect(mon, ITEM_EXP_CANDY_XL, 0, 0));
}

TEST("Super Candy reports the levels gained and final level without EXP")
{
    StringCopy(gStringVar1, COMPOUND_STRING("Rellor"));
    SwShBufferCandyLevelUpMessage(ITEM_EXP_CANDY_XL, 1, 7, 40);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("Rellor grew 33 levels\nto Lv. 40!")), 0);
    SwShBufferCandyLevelUpMessage(ITEM_EXP_CANDY_XL, 1, 99, 100);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("Rellor grew 1 level\nto Lv. 100!")), 0);
    SwShBufferCandyLevelUpMessage(ITEM_RARE_CANDY, 3, 7, 10);
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("Rellor was elevated to\nLv. 10.")), 0);
}

TEST("Custom TM compatibility is reflected in the owned TM relearner")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};

    ClearBag();
    FlagClear(FLAG_IS_CHAMPION);
    FlagSet(FLAG_TM_IN_MENU);
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    CreateMon(&gPlayerParty[0], SPECIES_MALAMAR, 50, 0, FALSE, 0, OT_ID_PRESET, 0);
    EXPECT(AddBagItem(ITEM_TM_VOID_BLAST, 1));
    EXPECT(AddBagItem(ITEM_TM_STORM_SACRIFICE, 1));
    EXPECT_EQ(GetRelearnerTMMoves(&gPlayerParty[0], moves), 1);
    EXPECT_EQ(moves[0], MOVE_VOID_BLAST);
}

TEST("Machine pocket relearner includes the last TM and HM for a compatible Pokémon")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};
    ClearBag();
    FlagClear(FLAG_IS_CHAMPION);
    FlagSet(FLAG_TM_IN_MENU);
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    CreateMon(&gPlayerParty[0], SPECIES_MEW, 5, 0, FALSE, 0, OT_ID_PRESET, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(&gPlayerParty[0], MOVE_CELEBRATE, i);
    for (u32 i = 1; i <= NUM_ALL_MACHINES; i++)
        EXPECT(AddBagItem(GetTMHMItemId(i), 1));

    u32 count = GetRelearnerTMMoves(&gPlayerParty[0], moves);
    // Mew cannot learn Dragon Ascent. The list can be sorted alphabetically.
    EXPECT_EQ(count, NUM_ALL_MACHINES - 1);
    for (u32 i = 1; i <= NUM_ALL_MACHINES; i++)
    {
        u32 move = GetTMHMMoveId(i);
        bool32 found = FALSE;
        for (u32 j = 0; j < count; j++)
        {
            if (moves[j] == move)
            {
                found = TRUE;
                break;
            }
        }
        EXPECT_EQ(found, move != MOVE_DRAGON_ASCENT);
    }
}

static void VisitFortreeMoveRelearner(void)
{
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_FORTREE_CITY_HOUSE3);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_FORTREE_CITY_HOUSE3);
    gRelearnMode = RELEARN_MODE_SCRIPT;
}

TEST("Summary relearner only shows forgotten level-up moves through the current level before unlocks")
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 moves[MAX_RELEARNER_MOVES];
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    FlagClear(FLAG_BADGE06_GET);
    FlagClear(FLAG_TM_IN_MENU);
    ClearBag();
    EXPECT(AddBagItem(GetTMHMItemIdFromMoveId(MOVE_WEATHER_BALL), 1));
    CreateMon(mon, SPECIES_RELLOR, 7, 0, FALSE, 0, OT_ID_PRESET, 0);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_EGG_MOVES, 0), MOVE_RELEARNER_COUNT);
    EXPECT_EQ(GetRelearnerLevelUpMoves(mon, moves), 0);
    SetMonMoveSlot(mon, MOVE_NONE, 3);
    EXPECT_EQ(GetRelearnerLevelUpMoves(mon, moves), 1);
    EXPECT_EQ(moves[0], MOVE_STRUGGLE_BUG);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_LEVEL_UP_MOVES, 1), MOVE_RELEARNER_LEVEL_UP_MOVES);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_LEVEL_UP_MOVES, -1), MOVE_RELEARNER_LEVEL_UP_MOVES);
}

TEST("Summary relearner bookcase and Feather Badge unlock lists independently")
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 moves[MAX_RELEARNER_MOVES];
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    CreateMon(mon, SPECIES_RAICHU, 50, 0, FALSE, 0, OT_ID_PRESET, 0);
    for (u32 i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, MOVE_NONE, i);
    ClearBag();
    EXPECT(AddBagItem(GetTMHMItemIdFromMoveId(MOVE_THUNDERBOLT), 1));
    FlagClear(FLAG_BADGE06_GET);
    FlagSet(FLAG_TM_IN_MENU);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_LEVEL_UP_MOVES, 1), MOVE_RELEARNER_TM_MOVES);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_TM_MOVES, 1), MOVE_RELEARNER_LEVEL_UP_MOVES);
    EXPECT_EQ(GetRelearnerEggMoves(mon, moves), 0);
    EXPECT_EQ(GetRelearnerTutorMoves(mon, moves), 0);
    FlagSet(FLAG_BADGE06_GET);
    EXPECT(GetRelearnerEggMoves(mon, moves) > 0);
    EXPECT(GetRelearnerTutorMoves(mon, moves) > 0);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_EGG_MOVES, 1), MOVE_RELEARNER_TM_MOVES);
    FlagClear(FLAG_TM_IN_MENU);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_EGG_MOVES, 1), MOVE_RELEARNER_TUTOR_MOVES);
    EXPECT_EQ(SwShFindRelearnerState(mon, MOVE_RELEARNER_TM_MOVES, 0), MOVE_RELEARNER_TUTOR_MOVES);
    EXPECT_EQ(GetRelearnerTMMoves(mon, moves), 0);
}

TEST("Only the Fortree relearner bypasses the menu unlocks")
{
    FlagClear(FLAG_BADGE06_GET);
    FlagClear(FLAG_TM_IN_MENU);
    VisitFortreeMoveRelearner();
    for (u32 state = MOVE_RELEARNER_EGG_MOVES; state < MOVE_RELEARNER_COUNT; state++)
        EXPECT(CanUseMoveRelearnerCategory(state));
    gRelearnMode = RELEARN_MODE_PSS_PAGE_BATTLE_MOVES;
    for (u32 state = MOVE_RELEARNER_EGG_MOVES; state < MOVE_RELEARNER_COUNT; state++)
        EXPECT(!CanUseMoveRelearnerCategory(state));
    gRelearnMode = RELEARN_MODE_SCRIPT;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_FALLARBOR_TOWN_MOVE_RELEARNERS_HOUSE);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_FALLARBOR_TOWN_MOVE_RELEARNERS_HOUSE);
    EXPECT(CanUseMoveRelearnerCategory(MOVE_RELEARNER_LEVEL_UP_MOVES));
    for (u32 state = MOVE_RELEARNER_EGG_MOVES; state < MOVE_RELEARNER_COUNT; state++)
        EXPECT(!CanUseMoveRelearnerCategory(state));
}

TEST("Fortree move relearner can teach owned TMs before Champion without TMs in menu enabled")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};
    u32 numMoves, i;
    bool32 foundThunderbolt = FALSE;
    enum TMHMItemId item = GetTMHMItemIdFromMoveId(MOVE_THUNDERBOLT);

    ASSUME(item != ITEM_NONE);
    ASSUME(CanLearnTeachableMove(SPECIES_MEW, MOVE_THUNDERBOLT));

    ClearBag();
    FlagClear(FLAG_TM_IN_MENU);
    FlagClear(FLAG_IS_CHAMPION);
    VisitFortreeMoveRelearner();

    AddBagItem(item, 1);
    CreateMon(&gPlayerParty[0], SPECIES_MEW, 5, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_TACKLE, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SCRATCH, 1);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SPLASH, 2);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_CELEBRATE, 3);

    numMoves = GetRelearnerTMMoves(&gPlayerParty[0], moves);
    for (i = 0; i < numMoves; i++)
    {
        if (moves[i] == MOVE_THUNDERBOLT)
            foundThunderbolt = TRUE;
    }

    EXPECT(HasRelearnerTMMoves(&gPlayerParty[0]));
    EXPECT(foundThunderbolt);
}

TEST("Fortree move relearner can teach all compatible TMs after Champion")
{
    u16 moves[MAX_RELEARNER_MOVES] = {0};
    u32 numMoves, i;
    bool32 foundThunderbolt = FALSE;

    ASSUME(CanLearnTeachableMove(SPECIES_MEW, MOVE_THUNDERBOLT));

    ClearBag();
    FlagClear(FLAG_TM_IN_MENU);
    FlagSet(FLAG_IS_CHAMPION);
    VisitFortreeMoveRelearner();

    CreateMon(&gPlayerParty[0], SPECIES_MEW, 5, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_TACKLE, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SCRATCH, 1);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SPLASH, 2);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_CELEBRATE, 3);

    numMoves = GetRelearnerTMMoves(&gPlayerParty[0], moves);
    for (i = 0; i < numMoves; i++)
    {
        if (moves[i] == MOVE_THUNDERBOLT)
            foundThunderbolt = TRUE;
    }

    EXPECT(HasRelearnerTMMoves(&gPlayerParty[0]));
    EXPECT(foundThunderbolt);
}

TEST("TM move relearner follows the lab bookcase even for a Champion")
{
    enum TMHMItemId item = GetTMHMItemIdFromMoveId(MOVE_THUNDERBOLT);

    ASSUME(item != ITEM_NONE);
    ASSUME(CanLearnTeachableMove(SPECIES_MEW, MOVE_THUNDERBOLT));

    ClearBag();
    FlagClear(FLAG_TM_IN_MENU);
    FlagSet(FLAG_IS_CHAMPION);
    gRelearnMode = RELEARN_MODE_PARTY_MENU;

    AddBagItem(item, 1);
    CreateMon(&gPlayerParty[0], SPECIES_MEW, 5, 0, FALSE, 0, OT_ID_PRESET, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_TACKLE, 0);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SCRATCH, 1);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_SPLASH, 2);
    SetMonMoveSlot(&gPlayerParty[0], MOVE_CELEBRATE, 3);

    EXPECT(!HasRelearnerTMMoves(&gPlayerParty[0]));
    FlagSet(FLAG_TM_IN_MENU);
    EXPECT(HasRelearnerTMMoves(&gPlayerParty[0]));
    u16 moves[MAX_RELEARNER_MOVES];
    EXPECT_EQ(GetRelearnerTMMoves(&gPlayerParty[0], moves), 1);
    EXPECT_EQ(moves[0], MOVE_THUNDERBOLT);
    FlagClear(FLAG_TM_IN_MENU);
    EXPECT_EQ(GetRelearnerTMMoves(&gPlayerParty[0], moves), 0);
}
