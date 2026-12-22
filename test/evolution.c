#include "global.h"
#include "move.h"
#include "pokemon.h"
#include "test/test.h"

TEST("Calicadean starter forms share their base species graphics and evolve within their region")
{
    static const struct {
        enum Species base;
        enum Species form;
        enum Species evolution;
        u8 level;
    } forms[] = {
        {SPECIES_PIPLUP, SPECIES_PIPLUP_CALICADEAN, SPECIES_PRINPLUP_CALICADEAN, 16},
        {SPECIES_PRINPLUP, SPECIES_PRINPLUP_CALICADEAN, SPECIES_EMPOLEON_CALICADEAN, 36},
        {SPECIES_EMPOLEON, SPECIES_EMPOLEON_CALICADEAN, SPECIES_NONE, 100},
        {SPECIES_LITTEN, SPECIES_LITTEN_CALICADEAN, SPECIES_TORRACAT_CALICADEAN, 17},
        {SPECIES_TORRACAT, SPECIES_TORRACAT_CALICADEAN, SPECIES_INCINEROAR_CALICADEAN, 34},
        {SPECIES_INCINEROAR, SPECIES_INCINEROAR_CALICADEAN, SPECIES_NONE, 100},
        {SPECIES_SNIVY, SPECIES_SNIVY_CALICADEAN, SPECIES_SERVINE_CALICADEAN, 17},
        {SPECIES_SERVINE, SPECIES_SERVINE_CALICADEAN, SPECIES_SERPERIOR_CALICADEAN, 36},
        {SPECIES_SERPERIOR, SPECIES_SERPERIOR_CALICADEAN, SPECIES_NONE, 100},
    };

    for (u32 i = 0; i < ARRAY_COUNT(forms); i++)
    {
        enum Species base = forms[i].base;
        enum Species form = forms[i].form;
        struct Pokemon mon;
        bool32 canStop;
        EXPECT_EQ(GetBaseSpecies(form), base);
        EXPECT(IsSpeciesForeignRegionalForm(form, REGION_HOENN));
        EXPECT(!IsSpeciesForeignRegionalForm(form, REGION_CALICADEA));
        EXPECT_EQ(GetRegionalFormByRegion(base, REGION_CALICADEA), form);
        EXPECT_EQ(SpeciesToNationalPokedexNum(form), SpeciesToNationalPokedexNum(base));
        EXPECT(gSpeciesInfo[form].frontPic == gSpeciesInfo[base].frontPic);
        EXPECT(gSpeciesInfo[form].backPic == gSpeciesInfo[base].backPic);
        EXPECT(gSpeciesInfo[form].levelUpLearnset == gSpeciesInfo[base].levelUpLearnset);
        CreateMon(&mon, form, forms[i].level, 0, OTID_STRUCT_PRESET(0));
        EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), forms[i].evolution);
    }
}

TEST("Former friendship evolutions require level five rather than evolving early")
{
    const struct { enum Species from; enum Species to; } evolutions[] = {
        {SPECIES_PICHU, SPECIES_PIKACHU},
        {SPECIES_CLEFFA, SPECIES_CLEFAIRY},
        {SPECIES_IGGLYBUFF, SPECIES_JIGGLYPUFF},
        {SPECIES_GOLBAT, SPECIES_CROBAT},
        {SPECIES_CHANSEY, SPECIES_BLISSEY},
        {SPECIES_TOGEPI, SPECIES_TOGETIC},
        {SPECIES_AZURILL, SPECIES_MARILL},
        {SPECIES_BUNEARY, SPECIES_LOPUNNY},
        {SPECIES_WOOBAT, SPECIES_SWOOBAT},
        {SPECIES_SWADLOON, SPECIES_LEAVANNY},
    };
    struct Pokemon mon;
    bool32 canStop;
    for (u32 i = 0; i < ARRAY_COUNT(evolutions); i++)
    {
        CreateMon(&mon, evolutions[i].from, 4, 0, OTID_STRUCT_PRESET(0));
        EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);
        CreateMon(&mon, evolutions[i].from, 5, 0, OTID_STRUCT_PRESET(0));
        EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), evolutions[i].to);
    }
}

TEST("Level five evolution still respects Everstone")
{
    struct Pokemon mon;
    bool32 canStop;
    enum Item item = ITEM_EVERSTONE;
    CreateMon(&mon, SPECIES_PICHU, 5, 0, OTID_STRUCT_PRESET(0));
    SetMonData(&mon, MON_DATA_HELD_ITEM, &item);
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);
}

TEST("Luvdisc evolves into Alomomola starting at level 31")
{
    struct Pokemon mon;
    bool32 canStop;
    CreateMon(&mon, SPECIES_LUVDISC, 30, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_NONE);
    CreateMon(&mon, SPECIES_LUVDISC, 31, 0, OTID_STRUCT_PRESET(0));
    EXPECT_EQ(GetEvolutionTargetSpecies(&mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO), SPECIES_ALOMOMOLA);
}

TEST("Eevee retains its time and Fairy move evolution conditions at level five")
{
    const struct Evolution *evolutions = GetSpeciesEvolutions(SPECIES_EEVEE);
    u32 count = 0;
    for (u32 i = 0; evolutions[i].method != EVOLUTIONS_END; i++)
    {
        enum Species target = evolutions[i].targetSpecies;
        if (target != SPECIES_ESPEON && target != SPECIES_UMBREON && target != SPECIES_SYLVEON)
            continue;
        EXPECT_EQ(evolutions[i].method, EVO_LEVEL);
        EXPECT_EQ(evolutions[i].param, 5);
        EXPECT(evolutions[i].params != NULL);
        EXPECT_EQ(evolutions[i].params[0].condition,
                  target == SPECIES_SYLVEON ? IF_KNOWS_MOVE_TYPE : target == SPECIES_ESPEON ? IF_NOT_TIME : IF_TIME);
        EXPECT_EQ(evolutions[i].params[1].condition, CONDITIONS_END);
        count++;
    }
    EXPECT_EQ(count, 3);
}

TEST("Pika Papow and Veevee Volley have fixed power without friendship effects")
{
    EXPECT_EQ(GetMovePower(MOVE_PIKA_PAPOW), 100);
    EXPECT_EQ(GetMovePower(MOVE_VEEVEE_VOLLEY), 100);
    EXPECT_EQ(GetMoveEffect(MOVE_PIKA_PAPOW), EFFECT_HIT);
    EXPECT_EQ(GetMoveEffect(MOVE_VEEVEE_VOLLEY), EFFECT_HIT);
}
