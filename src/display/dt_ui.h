#pragma once

#include <lvgl.h>
#include <cstdio>
#include "dt_local.h"
#include "dt_pages.h"

#if defined(DISPLAY_TYPE_DIYLESS3)
#include "dt_diyless3.h"
#endif

#if defined(DISPLAY_TYPE_GUITION)
#include "dt_guition.h"
#endif

#if defined(DISPLAY_REMOTE)
#include "ota.h"
#include <esp_system.h>

extern volatile bool displayGrayscaleMode;
extern uint8_t current_scan_channel;
#endif

// LVGL Fonts
LV_FONT_DECLARE(mdi_24);
LV_FONT_DECLARE(lv_font_chinese_20);
LV_FONT_DECLARE(lv_font_chinese_24);
LV_FONT_DECLARE(lv_font_montserrat_20_ext);
LV_FONT_DECLARE(lv_font_montserrat_24_ext);

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
LV_FONT_DECLARE(mdi_status_48);
#endif

// LVGL Colors
static lv_color_t gray_color    = lv_color_hex(0x808080);
static lv_color_t arc_color     = lv_color_hex(0x292929);
static lv_color_t heat_color    = lv_color_hex(0xFF6F22);
static lv_color_t dhw_color     = lv_color_hex(0x2095F6);
static lv_color_t disp_color    = lv_color_hex(0x1B5E20);
static lv_color_t slider_color  = lv_color_hex(0x404040);
static lv_color_t error_color   = lv_palette_main(LV_PALETTE_RED);

// LVGL objects
#if defined(DISPLAY_REMOTE)
struct UIObjects_ota
{
    lv_obj_t *title = nullptr;
    lv_obj_t *qr = nullptr;
    lv_obj_t *info = nullptr;
    lv_obj_t *btn = nullptr;
};

static UIObjects_ota ui_ota;
#endif

struct UIObjects
{
    lv_obj_t* screen = nullptr;

    lv_obj_t *root = nullptr;

    lv_obj_t *icon_flame = nullptr;
    lv_obj_t *icon_wifi = nullptr;
    lv_obj_t *icon_opentherm = nullptr;
    lv_obj_t *icon_mqtt = nullptr;
    lv_obj_t *time = nullptr;

    lv_obj_t* arc = nullptr;

    lv_obj_t* setpoint = nullptr;
    lv_obj_t* current = nullptr;
    lv_obj_t* action = nullptr;
    lv_obj_t* info = nullptr;

    lv_obj_t* btn_main1 = nullptr;
    lv_obj_t* btn_main2 = nullptr;

    lv_obj_t* btn_main1_label = nullptr;
    lv_obj_t* btn_main2_label = nullptr;

    lv_obj_t* btn_next = nullptr;
    lv_obj_t* btn_prev = nullptr;

    lv_obj_t* slider = nullptr;

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    lv_obj_t* statusTempIcon = nullptr;
    lv_obj_t* statusTemp = nullptr;
    lv_obj_t* statusDivider = nullptr;
    lv_obj_t* statusHumidityIcon = nullptr;
    lv_obj_t* statusHumidity = nullptr;
#endif
};

static UIObjects ui;

static lv_style_t style_btn_off;
static lv_style_t style_btn_on;

static inline void setVisible(lv_obj_t* obj, bool visible)
{
    if (!obj)
    {
        return;
    }

    if (visible)
    {
        lv_obj_set_hidden(obj, false);
    }
    else
    {
        lv_obj_set_hidden(obj, true);
    }
}

// Forward declarations
static void heating_enable_cb(lv_event_t *e);
static void heating_turbo_cb(lv_event_t *e);
static void dhw_enable_cb(lv_event_t *e);
static void display_language_cb(lv_event_t *e);
static void display_timeout_cb(lv_event_t *e);
static void page_prev_cb(lv_event_t *e);
static void page_next_cb(lv_event_t *e);
static void arc_value_changed_cb(lv_event_t *e);
static void arc_released_cb(lv_event_t *e);
static void btn_main1_cb(lv_event_t *e);
static void btn_main2_cb(lv_event_t *e);

#if defined(DISPLAY_REMOTE)
static void ota_long_pressed_cb(lv_event_t *e);
static void ota_exit_cb(lv_event_t *e);
#endif

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
static void status_page_clicked_cb(lv_event_t *e);
#endif

// UI creation
void initStyles()
{
    // ---- BUTTON OFF ----
    lv_style_init(&style_btn_off);
    lv_style_set_bg_opa(&style_btn_off, LV_OPA_TRANSP);
    lv_style_set_border_width(&style_btn_off, 2);
    lv_style_set_border_color(&style_btn_off, gray_color);
    lv_style_set_text_color(&style_btn_off, lv_color_white());
    lv_style_set_radius(&style_btn_off, 10);

    // ---- BUTTON ON ----
    lv_style_init(&style_btn_on);
    lv_style_set_bg_opa(&style_btn_on, LV_OPA_COVER);
    lv_style_set_bg_color(&style_btn_on, gray_color);
    lv_style_set_border_width(&style_btn_on, 2);
    lv_style_set_border_color(&style_btn_on, lv_color_white());
    lv_style_set_text_color(&style_btn_on, lv_color_white());
    lv_style_set_radius(&style_btn_on, 10);
}

void createUI()
{
    lv_obj_t *scr = lv_screen_active();

    lv_obj_clean(scr);

    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);

    lv_obj_set_scrollable(scr, false);
    lv_obj_set_scroll_on_focus(scr, false);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);

    initStyles();

    ui.root = lv_obj_create(scr);
    lv_obj_set_size(ui.root, DISP_WIDTH, DISP_HEIGHT);
    lv_obj_set_pos(ui.root, 0, 0);

    lv_obj_set_scrollable(ui.root, false);
    lv_obj_set_scroll_on_focus(ui.root, false);

    lv_obj_set_style_border_width(ui.root, 0, 0);
    lv_obj_set_style_radius(ui.root, 0, 0);
    lv_obj_set_style_bg_color(ui.root, lv_color_black(), 0);
    lv_obj_set_style_pad_all(ui.root, 0, 0);

    // ---- NETWORK ----
    ui.icon_wifi = lv_label_create(ui.root);
    lv_label_set_text(ui.icon_wifi, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(ui.icon_wifi, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(ui.icon_wifi, gray_color, 0);
    lv_obj_align(ui.icon_wifi, LV_ALIGN_TOP_RIGHT, -9, 4);

    // ---- OT ----
    ui.icon_opentherm = lv_label_create(ui.root);
    lv_label_set_text(ui.icon_opentherm, "O");
    lv_obj_set_style_text_font(ui.icon_opentherm, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(ui.icon_opentherm, gray_color, 0);
    lv_obj_align(ui.icon_opentherm, LV_ALIGN_TOP_RIGHT, -37, 4);

    // ---- MQTT ----
    ui.icon_mqtt = lv_label_create(ui.root);
    lv_label_set_text(ui.icon_mqtt, "M");
    lv_obj_set_style_text_font(ui.icon_mqtt, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(ui.icon_mqtt, gray_color, 0);
    lv_obj_align(ui.icon_mqtt, LV_ALIGN_TOP_RIGHT, -57, 4);

    // ---- FLAME ----
    ui.icon_flame = lv_label_create(ui.root);
    lv_obj_set_style_text_font(ui.icon_flame, &mdi_24, 0);
    lv_obj_align(ui.icon_flame, LV_ALIGN_CENTER, 0, 120);
    lv_obj_set_hidden(ui.icon_flame, true);

    // ---- TIME ----
    ui.time = lv_label_create(ui.root);
    lv_label_set_text(ui.time, "--:--");
    lv_obj_set_style_text_font(ui.time, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(ui.time, lv_color_white(), 0);
    lv_obj_align(ui.time, LV_ALIGN_TOP_LEFT, 4, 4);

#if defined(DISPLAY_REMOTE)
    lv_obj_add_flag(ui.time, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.time, ota_long_pressed_cb, LV_EVENT_LONG_PRESSED, nullptr);
#endif

    // ---- STATUS PAGE ----
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    ui.statusTempIcon = lv_label_create(ui.root);
    lv_label_set_text(ui.statusTempIcon, "\U000F050F");
    lv_obj_set_style_text_font(ui.statusTempIcon, &mdi_status_48, 0);
    lv_obj_set_style_text_color(ui.statusTempIcon, heat_color, 0);
    lv_obj_align(ui.statusTempIcon, LV_ALIGN_CENTER, -105, -35);

    ui.statusTemp = lv_label_create(ui.root);
    lv_label_set_text(ui.statusTemp, "--.-");
    lv_obj_set_style_text_font(ui.statusTemp, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(ui.statusTemp, lv_color_white(), 0);
    lv_obj_align(ui.statusTemp, LV_ALIGN_CENTER, 30, -35);

    ui.statusDivider = lv_obj_create(ui.root);
    lv_obj_set_size(ui.statusDivider, 240, 2);
    lv_obj_align(ui.statusDivider, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(ui.statusDivider, gray_color, 0);
    lv_obj_set_style_bg_opa(ui.statusDivider, LV_OPA_50, 0);
    lv_obj_set_style_border_width(ui.statusDivider, 0, 0);
    lv_obj_set_style_radius(ui.statusDivider, 0, 0);

    ui.statusHumidityIcon = lv_label_create(ui.root);
    lv_label_set_text(ui.statusHumidityIcon, "\U000F058E");
    lv_obj_set_style_text_font(ui.statusHumidityIcon, &mdi_status_48, 0);
    lv_obj_set_style_text_color(ui.statusHumidityIcon, dhw_color, 0);
    lv_obj_align(ui.statusHumidityIcon, LV_ALIGN_CENTER, -105, 105);

    ui.statusHumidity = lv_label_create(ui.root);
    lv_label_set_text(ui.statusHumidity, "--%");
    lv_obj_set_style_text_font(ui.statusHumidity, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(ui.statusHumidity, lv_color_white(), 0);
    lv_obj_align(ui.statusHumidity, LV_ALIGN_CENTER, 30, 105);

    setVisible(ui.statusTempIcon, false);
    setVisible(ui.statusTemp, false);
    setVisible(ui.statusDivider, false);
    setVisible(ui.statusHumidityIcon, false);
    setVisible(ui.statusHumidity, false);

    lv_obj_add_flag(ui.root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui.root, status_page_clicked_cb, LV_EVENT_CLICKED, nullptr);
#endif

    // ---- ARC ----
    ui.arc = lv_arc_create(ui.root);
    lv_obj_set_size(ui.arc, (DISP_WIDTH * 7) / 8, (DISP_HEIGHT * 7) / 8);
    lv_obj_align(ui.arc, LV_ALIGN_CENTER, 0, -20);
    lv_arc_set_bg_angles(ui.arc, 135, 45);
    lv_obj_set_style_arc_width(ui.arc, 24, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ui.arc, arc_color, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ui.arc, 24, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ui.arc, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_adv_hittest(ui.arc, true);
    lv_obj_set_style_pad_all(ui.arc, 0, LV_PART_KNOB);

    // ---- ACTION ----
    ui.action = lv_label_create(ui.root);
    lv_label_set_text(ui.action, "");
    lv_obj_set_style_text_font(ui.action, &lv_font_montserrat_24_ext, 0);
    lv_obj_align(ui.action, LV_ALIGN_CENTER, 0, -120);

    // ---- SETPOINT ----
    ui.setpoint = lv_label_create(ui.root);
    lv_label_set_text(ui.setpoint, "--.-°");
    lv_obj_set_style_text_font(ui.setpoint, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(ui.setpoint, lv_color_white(), 0);
    lv_obj_align(ui.setpoint, LV_ALIGN_CENTER, 0, -20);

    // ---- CURRENT ----
    ui.current = lv_label_create(ui.root);
    lv_label_set_text(ui.current, "--.-°");
    lv_obj_align(ui.current, LV_ALIGN_CENTER, 0, 60);

    // ---- INFO ----
    ui.info = lv_label_create(ui.root);
    lv_label_set_text(ui.info, "");
    lv_obj_set_style_text_font(ui.info, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(ui.info, gray_color, 0);
    lv_obj_align(ui.info, LV_ALIGN_BOTTOM_LEFT, 80, -20);

    // ---- BUTTON MAIN1 ----
    ui.btn_main1 = lv_button_create(ui.root);
    lv_obj_set_size(ui.btn_main1, 100, 50);
    lv_obj_align(ui.btn_main1, LV_ALIGN_BOTTOM_RIGHT, -120, -5);
    lv_obj_set_checkable(ui.btn_main1, true);

    lv_obj_add_style(ui.btn_main1, &style_btn_off, LV_PART_MAIN);
    lv_obj_add_style(ui.btn_main1, &style_btn_on, LV_STATE_CHECKED);

    ui.btn_main1_label = lv_label_create(ui.btn_main1);
    lv_obj_set_style_text_font(ui.btn_main1_label, &lv_font_montserrat_20_ext, 0);
    lv_obj_center(ui.btn_main1_label);

    // ---- BUTTON MAIN2 ----
    ui.btn_main2 = lv_button_create(ui.root);
    lv_obj_set_size(ui.btn_main2, 100, 50);
    lv_obj_align(ui.btn_main2, LV_ALIGN_BOTTOM_RIGHT, -230, -5);
    lv_obj_set_checkable(ui.btn_main2, true);

    lv_obj_add_style(ui.btn_main2, &style_btn_off, LV_PART_MAIN);
    lv_obj_add_style(ui.btn_main2, &style_btn_on, LV_STATE_CHECKED);

    ui.btn_main2_label = lv_label_create(ui.btn_main2);
    lv_obj_set_style_text_font(ui.btn_main2_label, &lv_font_montserrat_20_ext, 0);
    lv_obj_center(ui.btn_main2_label);

    // ---- PREV ----
    ui.btn_prev = lv_button_create(ui.root);
    lv_obj_set_size(ui.btn_prev, 54, 54);
    lv_obj_align(ui.btn_prev, LV_ALIGN_BOTTOM_LEFT, 1, -5);
    lv_obj_set_style_bg_opa(ui.btn_prev, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ui.btn_prev, 2, 0);
    lv_obj_set_style_border_color(ui.btn_prev, gray_color, 0);
    lv_obj_set_style_radius(ui.btn_prev, 27, 0);

    {
        lv_obj_t *lbl = lv_label_create(ui.btn_prev);
        lv_label_set_text(lbl, LV_SYMBOL_LEFT);
        lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
        lv_obj_center(lbl);
    }

    // ---- NEXT ----
    ui.btn_next = lv_button_create(ui.root);
    lv_obj_set_size(ui.btn_next, 54, 54);
    lv_obj_align(ui.btn_next, LV_ALIGN_BOTTOM_RIGHT, -1, -5);
    lv_obj_set_style_bg_opa(ui.btn_next, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ui.btn_next, 2, 0);
    lv_obj_set_style_border_color(ui.btn_next, gray_color, 0);
    lv_obj_set_style_radius(ui.btn_next, 27, 0);

    {
        lv_obj_t *lbl = lv_label_create(ui.btn_next);
        lv_label_set_text(lbl, LV_SYMBOL_RIGHT);
        lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
        lv_obj_center(lbl);
    }

    // ---- SLIDER ----
    ui.slider  = lv_slider_create(ui.root);
    lv_obj_set_size(ui.slider, 200, 12);
    lv_obj_align(ui.slider, LV_ALIGN_CENTER, 0, 128);
    lv_slider_set_range(ui.slider, 0, 120);
    lv_obj_set_style_bg_color(ui.slider, slider_color, LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui.slider, lv_color_white(), LV_PART_KNOB);

    // ---- Callbacks ----
    // ---- ARC ----
    lv_obj_add_event_cb(ui.arc, arc_value_changed_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(ui.arc, arc_released_cb, LV_EVENT_RELEASED, nullptr);

    // ---- BUTTON MAIN1 ----
    lv_obj_add_event_cb(ui.btn_main1, btn_main1_cb, LV_EVENT_CLICKED, nullptr);

    // ---- BUTTON MAIN2 ----
    lv_obj_add_event_cb(ui.btn_main2, btn_main2_cb, LV_EVENT_CLICKED, nullptr);

    // ---- PREV ----
    lv_obj_add_event_cb(ui.btn_prev, page_prev_cb, LV_EVENT_CLICKED, nullptr);

    // ---- NEXT ----
    lv_obj_add_event_cb(ui.btn_next, page_next_cb, LV_EVENT_CLICKED, nullptr);

    // ---- SLIDER ----
    lv_obj_add_event_cb(ui.slider, display_timeout_cb, LV_EVENT_VALUE_CHANGED, nullptr);

    // ---- INITIAL VALUES ----
    g_last.common.language = g_last.current.language;
}

#if defined(DISPLAY_REMOTE)
    void showOtaPage()
    {
        lv_obj_t *scr = lv_screen_active();
        lv_obj_clean(scr);

        lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

        const Language lang = g_last.common.language;

        // ---- TITLE ----
        ui_ota.title = lv_label_create(scr);
        lv_label_set_text(ui_ota.title, tr(lang, DisplayText::UPDATE));
        lv_obj_set_style_text_font(ui_ota.title, &lv_font_montserrat_36, 0);
        lv_obj_set_style_text_color(ui_ota.title, lv_color_white(), 0);
        lv_obj_align(ui_ota.title, LV_ALIGN_TOP_MID, 0, 18);

        // ---- QR CODE ----
        ui_ota.qr = lv_qrcode_create(scr);
        lv_qrcode_set_size(ui_ota.qr, 250);
        lv_qrcode_set_dark_color(ui_ota.qr, lv_color_black());
        lv_qrcode_set_light_color(ui_ota.qr, lv_color_white());
        lv_qrcode_set_quiet_zone(ui_ota.qr, true);

        char wifiData[256];
        snprintf(wifiData, sizeof(wifiData), "WIFI:T:WPA;S:%s;P:%s;;", UPDATE_SSID, UPDATE_PASSWORD);
        lv_qrcode_set_data(ui_ota.qr, wifiData);

        lv_obj_align(ui_ota.qr, LV_ALIGN_CENTER, 0, -25);

        // ---- WI-FI CREDENTIALS ----
        ui_ota.info = lv_label_create(scr);
        lv_label_set_text_fmt(ui_ota.info, "%s | %s", UPDATE_SSID, UPDATE_PASSWORD);
        lv_obj_set_style_text_font(ui_ota.info, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(ui_ota.info, lv_color_white(), 0);
        lv_obj_set_style_text_align(ui_ota.info, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(ui_ota.info, LV_ALIGN_BOTTOM_MID, 0, -100);

        // ---- EXIT BUTTON ----
        ui_ota.btn = lv_button_create(scr);
        lv_obj_set_size(ui_ota.btn, 140, 48);
        lv_obj_align(ui_ota.btn, LV_ALIGN_BOTTOM_MID, 0, -18);
        lv_obj_set_style_bg_color(ui_ota.btn, disp_color, 0);
        lv_obj_set_style_border_color(ui_ota.btn, lv_color_white(), 0);
        lv_obj_set_style_border_width(ui_ota.btn, 2, 0);
        lv_obj_t *label = lv_label_create(ui_ota.btn);
        lv_label_set_text(label, tr(lang, DisplayText::EXIT));
        lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
        lv_obj_center(label);
        lv_obj_add_event_cb(ui_ota.btn, ota_exit_cb, LV_EVENT_CLICKED, nullptr);

        lv_timer_handler();
        lv_refr_now(NULL);
    }

    static void ota_exit_cb(lv_event_t *e)
    {
        lv_obj_t *scr = lv_screen_active();
        lv_obj_clean(scr);
        setBacklight(0);

        esp_restart();
    }
#endif

// Pages
// Visibility flags
enum PageFlags : uint16_t
{
    PF_NONE            = 0,
    PF_ARC             = 1 << 0,
    PF_SETPOINT        = 1 << 1,
    PF_CURRENT         = 1 << 2,
    PF_ACTION          = 1 << 3,
    PF_BTN_MAIN1       = 1 << 4,
    PF_BTN_MAIN2       = 1 << 5,
    PF_BTN_NEXT        = 1 << 6,
    PF_BTN_PREV        = 1 << 7,
    PF_SLIDER          = 1 << 8,
    PF_INFO            = 1 << 9,
};

// Static page layout
struct PageLayout
{
    uint16_t flags = PF_NONE;

    lv_color_t color = gray_color;

    const char* flameIcon = "";

    // Static texts
    DisplayText actionText = DisplayText::NONE;

    DisplayText btnMain1Text = DisplayText::NONE;
    DisplayText btnMain2Text = DisplayText::NONE;

    // Navigation
    DisplayPage nextPage = DisplayPage::HEATING;
    DisplayPage prevPage = DisplayPage::HEATING;

    // Event callbacks
    lv_event_cb_t btnMain1Callback = nullptr;
    lv_event_cb_t btnMain2Callback = nullptr;
    lv_event_cb_t sliderCallback = nullptr;
};

// Static page layouts
static const PageLayout PAGE_LAYOUTS[] =
{
    // HEATING
    {
        .flags =
            PF_ARC |
            PF_SETPOINT |
            PF_CURRENT |
            PF_ACTION |
            PF_BTN_MAIN1 |
            PF_BTN_MAIN2 |
            PF_BTN_NEXT |
            PF_BTN_PREV,

        .color = heat_color,

        .flameIcon = "\xF3\xB0\x88\xB8",

        .actionText = DisplayText::HEAT_ACTION,

        .btnMain1Text = DisplayText::HEAT,
        .btnMain2Text = DisplayText::TURBO,

        .nextPage = DisplayPage::DHW,
        .prevPage = DisplayPage::DISP,

        .btnMain1Callback = heating_enable_cb,
        .btnMain2Callback = heating_turbo_cb
    },

    // DHW
    {
        .flags =
            PF_ARC |
            PF_SETPOINT |
            PF_CURRENT |
            PF_ACTION |
            PF_BTN_MAIN1 |
            PF_BTN_NEXT |
            PF_BTN_PREV,

        .color = dhw_color,

        .flameIcon = "\xF3\xB0\x88\xB8",

        .actionText = DisplayText::DHW_ACTION,

        .btnMain1Text = DisplayText::DHW,
        .btnMain2Text = DisplayText::NONE,

        .nextPage = DisplayPage::DISP,
        .prevPage = DisplayPage::HEATING,

        .btnMain1Callback = dhw_enable_cb
    },

    // DISPLAY
    {
        .flags =
            PF_ARC |
            PF_SETPOINT |
            PF_CURRENT |
            PF_ACTION |
            PF_BTN_MAIN1 |
            PF_SLIDER |
            PF_INFO |
            PF_BTN_NEXT |
            PF_BTN_PREV,

        .color = disp_color,

        .flameIcon = "",

        .actionText = DisplayText::BRIGHTNESS,

        .btnMain1Text = DisplayText::EN,
        .btnMain2Text = DisplayText::NONE,

        .nextPage = DisplayPage::HEATING,
        .prevPage = DisplayPage::DHW,

        .btnMain1Callback = display_language_cb,
        .sliderCallback = display_timeout_cb
    }

    // STATUS
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    ,{
        .flags = PF_NONE,
        .color = heat_color,
        .flameIcon = ""
    }
#endif
};

// IP, temp. unit
extern const char* net_ip_text;
extern const char* temperatureUnit;

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
static void updateStatusPage()
{
    if (!statusPageActive) return;

    if (statusDataValid)
    {
        int temp10 = (int)roundf(statusTemperature * 10.0f);
        int decimal = temp10 % 10;
        if (decimal < 0) decimal = -decimal;
        lv_label_set_text_fmt(ui.statusTemp, "%d.%d%s", temp10 / 10, decimal, temperatureUnit);
        int humidity = (int)roundf(statusHumidity);
        lv_label_set_text_fmt(ui.statusHumidity, "%d%%", humidity);
    }
    else
    {
        lv_label_set_text_fmt(ui.statusTemp, "--.-%s", temperatureUnit);
        lv_label_set_text(ui.statusHumidity, "--%");
    }
}
#endif

// Render Page layout
void renderPage(DisplayPage page)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
        && page != DisplayPage::STATUS
#endif
    )
    {
        page = DisplayPage::HEATING;
    }
#endif

    currentPage = page;

    const PageLayout& layout = PAGE_LAYOUTS[pageIndex(page)];
    PageValues& vals = g_pages[pageIndex(page)];

    // ---- VISIBILITY ----
    setVisible(ui.arc,        layout.flags & PF_ARC);
    setVisible(ui.setpoint,   layout.flags & PF_SETPOINT);
    setVisible(ui.current,    layout.flags & PF_CURRENT);
    setVisible(ui.btn_main1,  layout.flags & PF_BTN_MAIN1);
    setVisible(ui.btn_main2,  layout.flags & PF_BTN_MAIN2);
    setVisible(ui.btn_prev,   layout.flags & PF_BTN_PREV);
    setVisible(ui.btn_next,   layout.flags & PF_BTN_NEXT);
    setVisible(ui.slider,     layout.flags & PF_SLIDER);
    setVisible(ui.info,       layout.flags & PF_INFO);

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    const bool statusPage = (page == DisplayPage::STATUS);

    setVisible(ui.action, !statusPage);
    setVisible(ui.statusTempIcon, statusPage);
    setVisible(ui.statusTemp, statusPage);
    setVisible(ui.statusDivider, statusPage);
    setVisible(ui.statusHumidityIcon, statusPage);
    setVisible(ui.statusHumidity, statusPage);
    if (statusPage)
    {
        setVisible(ui.icon_flame, false);
        lv_obj_align(ui.time, LV_ALIGN_TOP_MID, 0, 10);
        if (displayGrayscaleMode)
        {
            lv_obj_set_style_text_font(ui.time, &lv_font_montserrat_24, 0);
        }
        else
        {
            lv_obj_set_style_text_font(ui.time, &lv_font_montserrat_48, 0);
        }
    }
    else
    {
        setVisible(ui.icon_flame, g_last.common.flame);
        lv_obj_set_style_text_font(ui.time, &lv_font_montserrat_20, 0);
        lv_obj_align(ui.time, LV_ALIGN_TOP_LEFT, 4, 4);
    }
#endif

    lv_style_set_bg_color(&style_btn_on, layout.color);
    lv_obj_report_style_change(&style_btn_on);

    // ---- ARC ----
    if (layout.flags & PF_ARC)
    {
        lv_arc_set_range(ui.arc, vals.arcMinValue, vals.arcMaxValue);
        lv_arc_set_value(ui.arc, vals.arcValue);
        lv_obj_set_style_arc_color(ui.arc, layout.color, LV_PART_INDICATOR);
    }

    // ---- FLAME ----
    lv_label_set_text(ui.icon_flame, layout.flameIcon);
    lv_obj_set_style_text_color(ui.icon_flame, layout.color, 0);

    // ---- ACTION ----
    if (layout.flags & PF_ACTION)
    {
#if defined(DISPLAY_REMOTE)
        if (displayGrayscaleMode)
        {
            lv_label_set_text(ui.action, tr(g_last.common.language, DisplayText::CONNECTING));
            setVisible(ui.action, !statusPage);
        }
        else
#endif
        {
            lv_label_set_text(ui.action, tr(g_last.common.language, layout.actionText));
            setVisible(ui.action, vals.active);
        }
        lv_obj_set_style_text_color(ui.action, layout.color, 0);
    }

    // ---- SETPOINT ----
    if (layout.flags & PF_SETPOINT)
    {
        switch (page)
        {
            case DisplayPage::HEATING:
                lv_label_set_text_fmt(ui.setpoint,"%d.%d%s", vals.arcValue / 10, abs(vals.arcValue % 10), temperatureUnit);
                break;

            case DisplayPage::DHW:
                lv_label_set_text_fmt(ui.setpoint, "%d%s", vals.arcValue, temperatureUnit);
                break;

            case DisplayPage::DISP:
                lv_label_set_text_fmt(ui.setpoint, "%d%%", vals.arcValue);
                break;

            default:
                break;
        }
    }

    // ---- CURRENT ----
    if (layout.flags & PF_CURRENT)
    {
#if defined(DISPLAY_REMOTE)
        if (displayGrayscaleMode)
        {
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
            if (statusPage)
            {
                lv_label_set_text_fmt(ui.time, "%s%d", tr(g_last.common.language, DisplayText::CHANNEL), current_scan_channel);
            }
            else
#endif            
            {
                lv_obj_set_style_text_font(ui.current, &lv_font_montserrat_24_ext, 0);
                lv_label_set_text_fmt(ui.current, "%s%d", tr(g_last.common.language, DisplayText::CHANNEL), current_scan_channel);
            }
        }
        else
#endif
        {
            switch (page)
            {
                case DisplayPage::HEATING:
                case DisplayPage::DHW:
                {
                    lv_obj_set_style_text_font(ui.current, &lv_font_montserrat_36, 0);
                    lv_label_set_text_fmt(ui.current, "%d.%d%s", vals.currentValue / 10, abs(vals.currentValue % 10), temperatureUnit);
                    break;
                }

                case DisplayPage::DISP:
                {
                    lv_obj_set_style_text_font(ui.current, &lv_font_montserrat_24_ext, 0);
                    lv_label_set_text_fmt(ui.current, "%s: %ds", tr(g_last.common.language, DisplayText::TIMEOUT), vals.currentValue);
                    break;
                }

                default:
                    break;
            }
        }    
        lv_obj_set_style_text_color(ui.current, layout.color, 0);
    }

    // ---- BUTTON MAIN1 ----
    if (layout.flags & PF_BTN_MAIN1)
    {
        if (page == DisplayPage::DISP)
        {
            lv_obj_add_state(ui.btn_main1, LV_STATE_CHECKED);
            lv_label_set_text(ui.btn_main1_label, tr(g_last.common.language, lt(g_last.common.language)));
        }
        else
        {
            if (vals.enabled)
            {
                lv_obj_add_state(ui.btn_main1, LV_STATE_CHECKED);
                lv_label_set_text(ui.btn_main1_label, tr(g_last.common.language, layout.btnMain1Text));
            }
            else
            {
                lv_obj_clear_state(ui.btn_main1, LV_STATE_CHECKED);
                lv_label_set_text(ui.btn_main1_label, tr(g_last.common.language, layout.btnMain1Text));
            }
        }
    }

    // ---- BUTTON MAIN2 ----
    if (layout.flags & PF_BTN_MAIN2)
    {
        if (vals.turbo)
        {
            lv_obj_add_state(ui.btn_main2, LV_STATE_CHECKED);
        }
        else
        {
            lv_obj_clear_state(ui.btn_main2, LV_STATE_CHECKED);
        }
        lv_label_set_text(ui.btn_main2_label, tr(g_last.common.language, layout.btnMain2Text));
    }

    // ---- SLIDER ----
    if (layout.flags & PF_SLIDER)
    {
        lv_slider_set_range(ui.slider, 0, 120);
        lv_slider_set_value(ui.slider, vals.currentValue, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(ui.slider, layout.color, LV_PART_INDICATOR);
    }

#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode)
    {
        lv_label_set_text(ui.time, "--:--");
        lv_label_set_text(ui.icon_wifi, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(ui.time, gray_color, 0);
        lv_obj_set_style_text_color(ui.icon_wifi, gray_color, 0);
        lv_obj_set_style_text_color(ui.icon_opentherm, gray_color, 0);
        lv_obj_set_style_text_color(ui.icon_mqtt, gray_color, 0);
        setVisible(ui.setpoint, false);
        lv_obj_add_state(ui.btn_prev, LV_STATE_DISABLED);
        lv_obj_add_state(ui.btn_next, LV_STATE_DISABLED);
        lv_obj_add_state(ui.btn_main1, LV_STATE_DISABLED);
        lv_obj_add_state(ui.btn_main2, LV_STATE_DISABLED);
        lv_obj_add_state(ui.arc, LV_STATE_DISABLED);
    }
    else
    {
        lv_obj_set_style_text_color(ui.time, statusPage ? gray_color : lv_color_white(), 0);
        lv_obj_clear_state(ui.btn_prev, LV_STATE_DISABLED);
        lv_obj_clear_state(ui.btn_next, LV_STATE_DISABLED);
        lv_obj_clear_state(ui.btn_main1, LV_STATE_DISABLED);
        lv_obj_clear_state(ui.btn_main2, LV_STATE_DISABLED);
        lv_obj_clear_state(ui.arc, LV_STATE_DISABLED);
    }
#endif

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    statusPageActive = (page == DisplayPage::STATUS);
#endif
}

// UI Update
void updateUI()
{
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
    updateStatusPage();
#endif

#if defined(DISPLAY_REMOTE)
    static bool lastDisconnected = false;
    static uint8_t lastScanChannel = 0;

    if (lastDisconnected != displayGrayscaleMode)
    {
        lastDisconnected = displayGrayscaleMode;
        lastScanChannel = 0;

#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
        if (!statusPageActive)
#endif
        {
            renderPage(DisplayPage::HEATING);
        }
    }

    if (displayGrayscaleMode && lastScanChannel != current_scan_channel)
    {
        lastScanChannel = current_scan_channel;
        if (statusPageActive)
        {
            lv_label_set_text_fmt(ui.time, "%s%d", tr(g_last.common.language, DisplayText::CHANNEL), current_scan_channel);
        }
        else
        {
            lv_label_set_text_fmt(ui.current, "%s%d", tr(g_last.common.language, DisplayText::CHANNEL), current_scan_channel);
        }
    }
#endif

    const uint8_t idx = pageIndex(currentPage);

    PageValues& vals = g_pages[idx];
    PageValues& last = g_last.pages[idx];

    // ---- Language ----
    if (g_last.common.language != g_last.current.language)
    {
        g_last.common.language = g_last.current.language;
        renderPage(currentPage);
    }

    // ---- NETWORK ----
    static uint8_t lastNetType = 1;
    if (g_last.common.netConnected != g_last.current.netConnected)
    {
        g_last.common.netConnected = g_last.current.netConnected;
        if (g_last.common.netConnected > 0)
        {
            lastNetType = g_last.common.netConnected;
        }
        lv_label_set_text(ui.icon_wifi,
            lastNetType == 2 ? "E" : LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(ui.icon_wifi,
            g_last.common.netConnected
                ? lv_color_white()
                : gray_color,
            0);
        lv_label_set_text(ui.info, net_ip_text);
    }

    // ---- MQTT ----
    if (g_last.common.mqttConnected != g_last.current.mqttConnected)
    {
        g_last.common.mqttConnected = g_last.current.mqttConnected;
        lv_obj_set_style_text_color(ui.icon_mqtt,
            g_last.common.mqttConnected
                ? lv_color_white()
                : gray_color,
            0);
    }

    // ---- OPENTHERM ----
    if (g_last.common.openthermConnected != g_last.current.openthermConnected)
    {
        g_last.common.openthermConnected = g_last.current.openthermConnected;
        lv_obj_set_style_text_color(ui.icon_opentherm,
            g_last.common.openthermConnected
                ? lv_color_white()
                : gray_color,
            0);
    }

    // ---- FLAME ----
    if (g_last.common.flame != g_last.current.flame)
    {
        g_last.common.flame = g_last.current.flame;
        setVisible(ui.icon_flame, g_last.common.flame);
    }

    // ---- TIME ----
    if (g_last.common.unixTime != g_last.current.unixTime)
    {
        g_last.common.unixTime = g_last.current.unixTime;
        const uint32_t timeValue = g_last.common.unixTime;
        const uint8_t hour = timeValue / 60;
        const uint8_t minute = timeValue % 60;
        char buf[6];
        snprintf(buf, sizeof(buf), "%02u:%02u", hour, minute);
        lv_label_set_text(ui.time, buf);
    }

    // ---- ARC RANGE ----
    if ((last.arcMinValue != vals.arcMinValue) || (last.arcMaxValue != vals.arcMaxValue))
    {
        last.arcMinValue = vals.arcMinValue;
        last.arcMaxValue = vals.arcMaxValue;
        lv_arc_set_range(ui.arc, last.arcMinValue,  last.arcMaxValue);
    }

    // ---- ARC VALUE ----
    if (last.arcValue != vals.arcValue)
    {
        last.arcValue = vals.arcValue;
        lv_arc_set_value(ui.arc, last.arcValue);

        switch (currentPage)
        {
            // HEATING
            case DisplayPage::HEATING:
            {
                lv_label_set_text_fmt(ui.setpoint, "%d.%d%s", last.arcValue / 10, abs(last.arcValue % 10), temperatureUnit);
                break;
            }

            // DHW
            case DisplayPage::DHW:
            {
                lv_label_set_text_fmt(ui.setpoint, "%d%s", last.arcValue, temperatureUnit);
                break;
            }

            // DISPLAY
            case DisplayPage::DISP:
            {
                lv_label_set_text_fmt(ui.setpoint, "%d%%", last.arcValue);
                break;
            }

            default:
                break;
        }
    }

#if defined(DISPLAY_REMOTE)
    if (!displayGrayscaleMode)
#endif
    {
        // ---- CURRENT ----
        if (last.currentValue != vals.currentValue)
        {
            last.currentValue = vals.currentValue;
            switch (currentPage)
            {
                // DISPLAY
                case DisplayPage::DISP:
                {
                    lv_slider_set_value(ui.slider, last.currentValue, LV_ANIM_OFF);
                    lv_label_set_text_fmt(ui.current, "%s: %ds", tr(g_last.common.language, DisplayText::TIMEOUT), last.currentValue);
                    break;
                }

                // HEATING, DHW TEMP
                default:
                {
                    lv_label_set_text_fmt(ui.current, "%d.%d%s", last.currentValue / 10, abs(last.currentValue % 10),  temperatureUnit);
                    break;
                }
            }
        }

        // ---- ACTION ----
        if (last.active != vals.active)
        {
            last.active = vals.active;
            setVisible(ui.action, last.active);
        }

        // ---- ENABLED ----
        if (last.enabled != vals.enabled)
        {
            last.enabled = vals.enabled;
            if (last.enabled)
            {
                lv_obj_add_state(ui.btn_main1, LV_STATE_CHECKED);
            }
            else
            {
                lv_obj_clear_state(ui.btn_main1, LV_STATE_CHECKED);
            }
        }
    }    

    // ---- TURBO ----
    if (last.turbo != vals.turbo)
    {
        last.turbo = vals.turbo;
        if (last.turbo)
        {
            lv_obj_add_state(ui.btn_main2, LV_STATE_CHECKED);
        }
        else
        {
            lv_obj_clear_state(ui.btn_main2, LV_STATE_CHECKED);
        }
    }
}

// Callbacks - Page navigation
static void page_prev_cb(lv_event_t *e)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode) return;
#endif

    const PageLayout& layout = PAGE_LAYOUTS[pageIndex(currentPage)];
    renderPage(layout.prevPage);
}

static void page_next_cb(lv_event_t *e)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode) return;
#endif

    const PageLayout& layout = PAGE_LAYOUTS[pageIndex(currentPage)];
    renderPage(layout.nextPage);
}

// Callback - ARC
static void arc_value_changed_cb(lv_event_t *e)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode) return;
#endif

    lv_obj_t *arc = (lv_obj_t *)lv_event_get_target(e);
    int value = lv_arc_get_value(arc);

    switch (currentPage)
    {
        // HEATING
        case DisplayPage::HEATING:
        {
            float temp = value / 10.0f;
            char buf[16];
            snprintf(buf, sizeof(buf), "%.1f%s", temp, temperatureUnit);
            lv_label_set_text(ui.setpoint, buf);
            break;
        }

        // DHW
        case DisplayPage::DHW:
        {
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%s", value, temperatureUnit);
            lv_label_set_text(ui.setpoint, buf);
            break;
        }

        // DISPLAY
        case DisplayPage::DISP:
        {
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%%", value);
            lv_label_set_text(ui.setpoint, buf);
            break;
        }

        default:
            break;
    }
}

// Callbacks - Main buttons
static void btn_main1_cb(lv_event_t *e)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode) return;
#endif

    const PageLayout& layout = PAGE_LAYOUTS[pageIndex(currentPage)];
    if (layout.btnMain1Callback)
    {
        layout.btnMain1Callback(e);
    }
}

static void btn_main2_cb(lv_event_t *e)
{
#if defined(DISPLAY_REMOTE)
    if (displayGrayscaleMode) return;
#endif

    const PageLayout& layout = PAGE_LAYOUTS[pageIndex(currentPage)];
    if (layout.btnMain2Callback)
    {
        layout.btnMain2Callback(e);
    }
}

// Callbacks - Time Long press
#if defined(DISPLAY_REMOTE)
static void ota_long_pressed_cb(lv_event_t *e)
{
    Serial.println("OTA: Long press detected");
    otaRequestStart();
}
#endif

// Callbacks - Status page touch
#if defined(DISPLAY_TEMP_AHT20) && defined(DISPLAY_REMOTE)
static void status_page_clicked_cb(lv_event_t *e)
{
    if (!statusPageActive) return;
    renderPage(DisplayPage::HEATING);
}
#endif