#pragma once

#include "display/dt_local.h"
#include "display/dt_pages.h"
#include "display/espnow_data.h"

#if defined(DISPLAY_TYPE_DIYLESS3) || defined(DISPLAY_TYPE_GUITION)
#include "display/dt_st7701.h"
#include "display/dt_ui.h"
#endif

struct
{
    bool on = true;
    bool to_save = false;
    uint32_t last_touch = 0;
    uint32_t last_save = 0;
    uint32_t last_collect = 0;
    uint32_t timeout_ms = 30000;
    uint32_t save_time_ms = 3000;
    uint32_t splash_time_ms = 3000;
    int brightness = BACKLIGHT_DEFAULT;
} display;

const char* net_ip_text = "";
const char* temperatureUnit = "°C";
static bool otaPageShown = false;

#if defined(DISPLAY_TEMP_AHT20)
// AHT20 sensor
typedef struct
{
    float temperature;
    float humidity;
    float offset;
    int period;
    int snd_period;
    uint32_t last_read;
    uint32_t last_snd;
    bool read;
    bool found;
    uint32_t timestamp;
} SensorAHTX;

  SensorAHTX SensorAHT20 = {
    .temperature = 0.0f,
    .humidity = 0.0f,
    .offset = 0.0f,
    .period = 10000,
    .snd_period = 60000,
    .last_read = 0,
    .last_snd = 0,
    .read = false,
    .found = false,
    .timestamp = 0
  };

// AHT20 sensor update
static void update_aht20()
{
    sensors_event_t humidity, temp;

    if (aht20.getEvent(&humidity, &temp))
    {
        SensorAHT20.temperature = temp.temperature;
        SensorAHT20.humidity = humidity.relative_humidity;
        SensorAHT20.timestamp = espnow_therm.common.unixTime;

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
        statusTemperature = SensorAHT20.temperature + SensorAHT20.offset;
        statusHumidity = SensorAHT20.humidity;
        statusDataValid = true;
#endif

        Serial.printf("AHT20 temperature: %.2f, humidity: %.2f%%, offset: %.2f\n", SensorAHT20.temperature, SensorAHT20.humidity, SensorAHT20.offset);
    }
}
#endif

// Display functions
static void displayOn()
{
    display.on = true;
    setBacklight(display.brightness);
}

static void displayOff()
{
    display.on = false;
    offBacklight();
}

// Callbacks - Events
static void heating_enable_cb(lv_event_t *e)
{
    if (lv_event_get_indev(e) == NULL) return;

    g_pages[pageIndex(DisplayPage::HEATING)].enabled = lv_obj_has_state((lv_obj_t *)lv_event_get_target(e), LV_STATE_CHECKED);
    display.to_save = true;
}

static void heating_turbo_cb(lv_event_t *e)
{
    if (lv_event_get_indev(e) == NULL) return;

    g_pages[pageIndex(DisplayPage::HEATING)].turbo = lv_obj_has_state((lv_obj_t *)lv_event_get_target(e), LV_STATE_CHECKED);
    display.to_save = true;
}

static void dhw_enable_cb(lv_event_t *e)
{
    if (lv_event_get_indev(e) == NULL) return;

    g_pages[pageIndex(DisplayPage::DHW)].enabled = lv_obj_has_state((lv_obj_t *)lv_event_get_target(e), LV_STATE_CHECKED);
    display.to_save = true;
}

static void display_language_cb(lv_event_t *e)
{
    if (lv_event_get_indev(e) == NULL) return;

    g_last.current.language = static_cast<Language>((static_cast<uint8_t>(g_last.common.language) + 1) % 7);
    display.to_save = true;
}

static void display_timeout_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_VALUE_CHANGED)
    {
        if(lv_event_get_indev(e) == NULL) return; 

        g_pages[pageIndex(DisplayPage::DISP)].currentValue = lv_slider_get_value((lv_obj_t *)lv_event_get_target(e));
        display.timeout_ms = g_pages[pageIndex(DisplayPage::DISP)].currentValue * 1000;
        display.to_save = true;
    }
}

// Callback - ARC
static void arc_released_cb(lv_event_t *e)
{
    if (displayGrayscaleMode) return;

    if (lv_event_get_indev(e) == NULL) return;

    lv_obj_t *arc = (lv_obj_t *)lv_event_get_target(e);
    int value = lv_arc_get_value(arc);

    switch (currentPage)
    {
        // HEATING
        case DisplayPage::HEATING:
        {
            g_pages[pageIndex(DisplayPage::HEATING)].arcValue = value;
            display.to_save = true;
            break;
        }

        // DHW
        case DisplayPage::DHW:
        {
            g_pages[pageIndex(DisplayPage::DHW)].arcValue = value;
            display.to_save = true;
            break;
        }

        // DISPLAY
        case DisplayPage::DISP:
        {
            setBacklight(value);
            g_pages[pageIndex(DisplayPage::DISP)].arcValue = value;
            display.brightness = value;
            display.to_save = true;
            break;
        }

        default:
            break;
    }
}

// Data mining
static void collectPageValues()
{
    // ---- COMMON ----

    espnow_settings.unitSys = espnow_therm.common.unitSys;
    temperatureUnit = (espnow_settings.unitSys == 0) ? "°C" : "°F";

    g_last.current.language = espnow_therm.common.language;
    g_last.current.netConnected = espnow_therm.common.netConnected;

    espnow_settings.netIp[0] = espnow_therm.common.netIp[0];
    espnow_settings.netIp[1] = espnow_therm.common.netIp[1];
    espnow_settings.netIp[2] = espnow_therm.common.netIp[2];
    espnow_settings.netIp[3] = espnow_therm.common.netIp[3];

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    if (espnow_therm.common.data != DATA_NOT_VALID)
    {
        SensorAHT20.offset = espnow_therm.common.data / 10.0f;
    }
#endif

    static String ipText;

    if (g_last.current.netConnected)
    {
        ipText =
            String(espnow_settings.netIp[0]) + "." +
            String(espnow_settings.netIp[1]) + "." +
            String(espnow_settings.netIp[2]) + "." +
            String(espnow_settings.netIp[3]);
        net_ip_text = ipText.c_str();
    }
    else
    {
        net_ip_text = "";
    }

    g_last.current.mqttConnected = espnow_therm.common.mqttConnected;
    g_last.current.openthermConnected = espnow_therm.common.openthermConnected;
    g_last.current.flame = espnow_therm.common.flame;

    g_last.current.unixTime = espnow_therm.common.unixTime;

    // ---- HEATING ----
    {
        auto& page = g_pages[pageIndex(DisplayPage::HEATING)];

        page.arcValue = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].arcValue;
        page.arcMinValue = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].arcMinValue;
        page.arcMaxValue = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].arcMaxValue;
        page.currentValue = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].currentValue;
        page.enabled = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].enabled;
        page.turbo = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].turbo;
        page.active = espnow_therm.pages[pageIndex(DisplayPage::HEATING)].active;
/*    
        Serial.printf("  >>> HEATING Raw - arcVal: %d, min: %d, max: %d, curVal: %d, en: %d, turbo: %d, act: %d\n",
            page.arcValue,
            page.arcMinValue,
            page.arcMaxValue,
            page.currentValue,
            page.enabled ? 1 : 0,
            page.turbo ? 1 : 0,
            page.active ? 1 : 0
        );
*/    
    }

    // ---- DHW ----
    {
        auto& page = g_pages[pageIndex(DisplayPage::DHW)];

        page.arcValue = espnow_therm.pages[pageIndex(DisplayPage::DHW)].arcValue;
        page.arcMinValue = espnow_therm.pages[pageIndex(DisplayPage::DHW)].arcMinValue;
        page.arcMaxValue = espnow_therm.pages[pageIndex(DisplayPage::DHW)].arcMaxValue;
        page.currentValue = espnow_therm.pages[pageIndex(DisplayPage::DHW)].currentValue;
        page.enabled = espnow_therm.pages[pageIndex(DisplayPage::DHW)].enabled;
        page.active = espnow_therm.pages[pageIndex(DisplayPage::DHW)].active;
/*    
        Serial.printf("  >>> DHW Raw - arcVal: %d, min: %d, max: %d, curVal: %d, en: %d, act: %d\n",
            page.arcValue,
            page.arcMinValue,
            page.arcMaxValue,
            page.currentValue,
            page.enabled ? 1 : 0,
            page.active ? 1 : 0
        );
*/    
    }

    // ---- DISPLAY ----
    {
        auto& page = g_pages[pageIndex(DisplayPage::DISP)];

        page.arcValue = espnow_therm.pages[pageIndex(DisplayPage::DISP)].arcValue;
        display.brightness = page.arcValue;
        page.arcMinValue = 0;
        page.arcMaxValue = 100;
        page.currentValue = espnow_therm.pages[pageIndex(DisplayPage::DISP)].currentValue;
        page.enabled = true;
        page.active = true;
        display.timeout_ms = page.currentValue * 1000;
/*    
        Serial.printf("  >>> DISP Raw - arcVal: %d, min: %d, max: %d, curVal: %d\n",
            page.arcValue,
            page.arcMinValue,
            page.arcMaxValue,
            page.currentValue
        );
*/    
    }
}

static void collectDisplayValues()
{
        espnow_disp.heatingTarget = g_pages[pageIndex(DisplayPage::HEATING)].arcValue;
        espnow_disp.dhwTarget = g_pages[pageIndex(DisplayPage::DHW)].arcValue;
        espnow_disp.backlightTarget = g_pages[pageIndex(DisplayPage::DISP)].arcValue;
        espnow_disp.heatingEnabled = g_pages[pageIndex(DisplayPage::HEATING)].enabled;
        espnow_disp.heatingTurbo = g_pages[pageIndex(DisplayPage::HEATING)].turbo;
        espnow_disp.dhwEnabled = g_pages[pageIndex(DisplayPage::DHW)].enabled;
        espnow_disp.language = g_last.common.language;
        espnow_disp.dispTimeout = g_pages[pageIndex(DisplayPage::DISP)].currentValue * 1000;
        espnow_disp.data = DATA_NOT_VALID;

/*    
    Serial.printf("  >>> Display data - HeatTgt: %d, HeatEn: %d, HeatTu: %d, DhwTgt: %d, DhwEn: %d, BackTgt: %d, DisTim: %d, Lng: %d, data: %d\n",
        espnow_disp.heatingTarget,
        espnow_disp.heatingEnabled ? 1 : 0,
        espnow_disp.heatingTurbo ? 1 : 0,
        espnow_disp.dhwTarget,
        espnow_disp.dhwEnabled ? 1 : 0,
        espnow_disp.backlightTarget,
        espnow_disp.dispTimeout,
        espnow_disp.language,
        espnow_disp.data
    );
*/    
}

// Display initialization
void initDisplay()
{
    temperatureUnit = (espnow_settings.unitSys == 0) ? "°C" : "°F";

#if defined(DISPLAY_TEMP_AHT20)
    SensorAHT20.found = dt_aht20;
    SensorAHT20.read = SensorAHT20.found;
#endif

#if defined(DISPLAY_SPLASH_SCREEN)
    vTaskDelay(pdMS_TO_TICKS(display.splash_time_ms));
#endif

    displayGrayscaleMode = !espnow.paired;
    if (espnow.received == 0)
    {
        defaultPageValues();
        collectPageValues();
    }
    else
    {
        espnow.received = 0;
        collectPageValues();
    }
    createUI();
    renderPage(currentPage);
    updateUI();
    lv_timer_handler();
    lv_refr_now(NULL);
    display.last_touch = millis();
    touch.blocked = false;
    touch.wait_release = true;
    espnow_temp.id = 1;
    setBacklight(BACKLIGHT_DEFAULT);
    display.on = true;
}

// Display loop
void displayLoop()
{
    uint32_t current_time = millis();

#if defined(TOUCH_TYPE_GT911)
    touch.dev->read();
    touch.pressed = touch.dev->isTouched;
    if (touch.pressed)
    {
        touch.x = touch.dev->points[0].x;
        touch.y = touch.dev->points[0].y;
    }
#endif

#if defined(TOUCH_TYPE_FT6X36)
    touch.pressed = touch.dev->touched();
    if (touch.pressed)
    {
        auto p = touch.dev->getPoint();
        touch.x = p.x;
        touch.y = p.y;
    }
#endif

#if defined(TOUCH_TYPE_CST816)
    touch.pressed = touch.dev->available();
    if (touch.pressed)
    {
        touch.x = touch.dev->x;
        touch.y = touch.dev->y;
    }
#endif

    if (touch.pressed && !touch.last_state)
    {
        if (!display.on && !otaUploadActive.load())
        {
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
            currentPage = DisplayPage::STATUS;
#else
            if (currentPage == DisplayPage::DISP)
            {
                currentPage = DisplayPage::HEATING;
            }
#endif
            renderPage(currentPage);
            display.last_touch = current_time;
            touch.wait_release = true;
            updateUI();
            lv_timer_handler();
            lv_refr_now(NULL);
            displayOn();
            touch.last_state = touch.pressed;
            return;
        }

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
        if (statusPageActive)
        {
            renderPage(DisplayPage::HEATING);
            display.last_touch = current_time;
            touch.wait_release = true;
            updateUI();
            lv_timer_handler();
            lv_refr_now(NULL);
            touch.last_state = touch.pressed;
        }
#endif

        display.last_touch = current_time;
    }
    touch.last_state = touch.pressed;

    if (otaDisplayMode.load())
    {
        if (!otaPageShown)
        {
            showOtaPage();
            otaPageShown = true;
            setDisplayGrayscale(false);
            setBacklight(display.brightness);
            lv_timer_handler();
            lv_timer_handler();
            return;
        }

        if (otaUploadActive.load())
        {
            if (display.on)
            {
                displayOff();
            }    
            return;
        }

        if (otaFailedState.exchange(false))
        {
            lv_obj_set_style_bg_color(ui_ota.btn, error_color, 0);
            lv_timer_handler();
            lv_timer_handler();
            displayOn();
            return;
        }

        lv_timer_handler();
        return;
    }

#if defined(DISPLAY_TEMP_AHT20)
    if (SensorAHT20.read)
    {
        if ((current_time - SensorAHT20.last_read) > SensorAHT20.period)
        {
            SensorAHT20.last_read = current_time;
            update_aht20();
        }
        if (((current_time - SensorAHT20.last_snd) > SensorAHT20.snd_period) || ((espnow.paired and espnow.firstPairing) && (SensorAHT20.timestamp != 0)))
        {
            espnow.firstPairing = false;
            SensorAHT20.last_snd = current_time;
            if (espnow.to_sent == 0)
            {
                espnow_temp.localTemperature = (int)roundf(SensorAHT20.temperature * 10.0f);
                espnow_temp.localHumidity = (int)roundf(SensorAHT20.humidity);
                espnow_temp.timestamp = SensorAHT20.timestamp;
                espnow_temp.data = DATA_NOT_VALID;
                espnow.to_sent = 2;
            }
        }
    }
#endif

    if (displayGrayscaleMode != !espnow.paired)
    {
        displayGrayscaleMode = !espnow.paired;
        setDisplayGrayscale(displayGrayscaleMode);
        if (!display.on)
        {
            display.last_touch = current_time;
            touch.wait_release = true;

            displayOn();
            return;
        }
    }

    if (espnow.received > 0)
    {
        espnow.received = 0;
        collectPageValues();
    }

    if ((current_time - display.last_save) > display.save_time_ms)
    {
        display.last_save = current_time;
        if (display.to_save && (espnow.to_sent == 0))
        {
            collectDisplayValues();
            espnow.to_sent = 1;
            display.to_save = false;
        }
    }

    if (display.timeout_ms != 0)
    {
        if (!displayGrayscaleMode && display.on && (current_time - display.last_touch > display.timeout_ms))
        {
            displayOff();
        }
    }

    if (!display.on) return;

    updateUI();
    lv_timer_handler();
}
