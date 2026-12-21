#pragma once

#include <stdint.h>
#include "dt_local.h"

constexpr uint8_t THERMOSTAT_PAGE_COUNT = 3;

// DiplayPage enum
enum class DisplayPage : uint8_t
{
    HEATING = 0,
    DHW,
    DISP,

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    STATUS,
#endif

    COUNT
};

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
static DisplayPage currentPage = DisplayPage::STATUS;
static bool statusPageActive = false;
#else
static DisplayPage currentPage = DisplayPage::HEATING;
#endif

static inline uint8_t pageIndex(DisplayPage page)
{
    return static_cast<uint8_t>(page);
}

// Runtime values for page
struct PageValues
{
    int arcValue = 0;
    int arcMinValue = 0;
    int arcMaxValue = 1000;

    int currentValue = 0;

    bool enabled = false;
    bool turbo = false;
    bool active = false;
};

// Common values
struct CommonValues
{
    uint8_t netConnected = 0; // 0 = none, 1 = WiFi, 2 = Ethernet
    bool mqttConnected = false;
    bool openthermConnected = false;
    bool flame = false;
    uint32_t unixTime = 0;
    Language language = Language::EN;
};

// Last rendered values
struct LastValues
{
    // Last rendered common values
    CommonValues common;

    // Current runtime values
    CommonValues current;

    // Last rendered page values
    PageValues pages[
        static_cast<uint8_t>(DisplayPage::COUNT)
    ];
};

static PageValues g_pages[
    static_cast<uint8_t>(DisplayPage::COUNT)
];

static LastValues g_last;

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
static float statusTemperature = 0.0f;
static float statusHumidity = 0.0f;
static bool statusDataValid = false;
#endif