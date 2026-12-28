#include "global.h"
#include "debug.h"
#include "field_weather.h"
#include "rtc.h"
#include "string_util.h"
#include "test/test.h"
#include "constants/layouts.h"
#include "constants/maps.h"
#include "constants/region_map_sections.h"
#include "constants/weather.h"

static bool32 IsDefaultDynamicWeather(u8 weather)
{
    switch (weather)
    {
    case WEATHER_SUNNY:
    case WEATHER_RAIN:
    case WEATHER_SNOW:
    case WEATHER_SANDSTORM:
    case WEATHER_VOLCANIC_ASH:
    case WEATHER_RAIN_THUNDERSTORM:
    case WEATHER_DROUGHT:
        return TRUE;
    default:
        return FALSE;
    }
}

static void SetTestDynamicWeatherMap(u32 days)
{
    gLocalTime.days = days;
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_LITTLEROOT_TOWN);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_LITTLEROOT_TOWN);
    gMapHeader.mapLayoutId = LAYOUT_LITTLEROOT_TOWN;
    gMapHeader.regionMapSectionId = MAPSEC_LITTLEROOT_TOWN;
}

TEST("Dynamic overworld weather resolves to a concrete weather")
{
    SetTestDynamicWeatherMap(12345);

    SetSavedWeather(WEATHER_DYNAMIC);

    EXPECT_NE(GetSavedWeather(), WEATHER_DYNAMIC);
    EXPECT(IsDefaultDynamicWeather(GetSavedWeather()));
}

TEST("Dynamic overworld weather is stable for the same map and day")
{
    u8 firstWeather;

    SetTestDynamicWeatherMap(54321);
    SetSavedWeather(WEATHER_DYNAMIC);
    firstWeather = GetSavedWeather();

    SetSavedWeather(WEATHER_NONE);
    SetSavedWeather(WEATHER_DYNAMIC);

    EXPECT_EQ(GetSavedWeather(), firstWeather);
}

TEST("Dynamic overworld weather resolves from the current map header")
{
    SetTestDynamicWeatherMap(67890);
    gMapHeader.weather = WEATHER_DYNAMIC;

    SetSavedWeatherFromCurrMapHeader();

    EXPECT_NE(GetSavedWeather(), WEATHER_DYNAMIC);
    EXPECT(IsDefaultDynamicWeather(GetSavedWeather()));
}

TEST("Dynamic overworld weather has a debug name")
{
    EXPECT_EQ(StringCompare(GetWeatherName(WEATHER_DYNAMIC), COMPOUND_STRING("Dynamic")), 0);
}
