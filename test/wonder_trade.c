#include "global.h"
#include "event_data.h"
#include "move.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "wonder_trade.h"
#include "test/test.h"
#include "constants/flags.h"
#include "constants/party_menu.h"
#include "constants/region_map_sections.h"

extern bool16 PrepareSelectedTradeMon(void);

TEST("Wonder Trade rejects invalid selections, Eggs and fused Pokemon without borrowing the lead")
{
    CreateMon(&gPlayerParty[0], SPECIES_TREECKO, 5, 20, FALSE, 0, OT_ID_PLAYER_ID, 0);
    struct Pokemon lead = gPlayerParty[0];
    gSpecialVar_0x8004 = 0xFFFF;
    gSpecialVar_0x8005 = PARTY_NOTHING_CHOSEN;
    EXPECT(!PrepareSelectedTradeMon());
    gSpecialVar_0x8005 = PC_MON_CHOSEN;
    gSpecialVar_MonBoxId = 256;
    gSpecialVar_MonBoxPos = 0;
    EXPECT(!PrepareSelectedTradeMon());
    gSpecialVar_MonBoxId = 0;
    gSpecialVar_MonBoxPos = IN_BOX_COUNT;
    EXPECT(!PrepareSelectedTradeMon());
    gSpecialVar_0x8005 = 2;
    ZeroMonData(&gPlayerParty[2]);
    EXPECT(!PrepareSelectedTradeMon());
    CreateMon(&gPlayerParty[2], SPECIES_KYUREM_BLACK, 80, 20, FALSE, 0, OT_ID_PLAYER_ID, 0);
    EXPECT(!PrepareSelectedTradeMon());
    CreateMon(&gPlayerParty[2], SPECIES_MUDKIP, 5, 20, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gPlayerParty[2].box.isEgg = TRUE;
    EXPECT(!PrepareSelectedTradeMon());
    gPlayerParty[2].box.isEgg = FALSE;
    EXPECT(PrepareSelectedTradeMon());
    EXPECT_EQ(memcmp(&lead, &gPlayerParty[0], sizeof(lead)), 0);
}

TEST("Wonder Trade handles level 1, regular and maximum level offers before becoming Champion")
{
    static const u16 offers[] = {SPECIES_TREECKO, SPECIES_WAILORD, SPECIES_ARCEUS};
    static const u8 levels[] = {1, 35, MAX_LEVEL};
    bool32 highExp = FALSE;
    SeedRng(42);
    FlagClear(FLAG_IS_CHAMPION);
    gSpecialVar_0x8005 = 2;
    for (u32 i = 0; i < ARRAY_COUNT(offers); i++)
    {
        CreateMon(&gPlayerParty[2], offers[i], levels[i], 20, FALSE, 0, OT_ID_PLAYER_ID, 0);
        for (u32 j = 0; j < 8; j++)
        {
            CreateWonderTradePokemon();
            struct Pokemon *mon = &gEnemyParty[0];
            u32 species = GetMonData(mon, MON_DATA_SPECIES);
            EXPECT(species > SPECIES_NONE && species < NUM_SPECIES && species != offers[i]);
            const struct SpeciesInfo *info = &gSpeciesInfo[species];
            EXPECT(!info->isRestrictedLegendary && !info->isSubLegendary && !info->isMythical);
            EXPECT(!info->isUltraBeast && !info->isParadox && !info->isWonderTradeBanned);
            EXPECT(!info->cannotBeTraded && !info->isMegaEvolution && !info->isGigantamax);
            EXPECT_EQ(GetMonData(mon, MON_DATA_MET_LOCATION), METLOC_IN_GAME_TRADE);
            EXPECT_NE(GetAbilityBySpecies(species, mon->box.abilityNum), ABILITY_NONE);
            EXPECT_EQ(mon->level, GetLevelFromMonExp(mon));
            EXPECT(mon->level >= 1 && mon->level <= levels[i]);
            if (GetMonData(mon, MON_DATA_EXP) > 65535)
                highExp = TRUE;
            u32 perfect = 0;
            for (u32 stat = 0; stat < NUM_STATS; stat++)
                perfect += GetMonData(mon, MON_DATA_HP_IV + stat) == MAX_PER_STAT_IVS;
            EXPECT(perfect >= WT_NUM_PERFECT_IVS);
            struct Pokemon expected = *mon;
            GiveMonInitialMoveset(&expected);
            EXPECT_NE(GetMonData(mon, MON_DATA_MOVE1), MOVE_NONE);
            for (u32 slot = 0; slot < MAX_MON_MOVES; slot++)
            {
                u32 move = GetMonData(mon, MON_DATA_MOVE1 + slot);
                EXPECT_EQ(move, GetMonData(&expected, MON_DATA_MOVE1 + slot));
                if (move != MOVE_NONE)
                    EXPECT_EQ(GetMonData(mon, MON_DATA_PP1 + slot), GetMovePP(move));
            }
        }
    }
    EXPECT(highExp);
}
