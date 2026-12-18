#pragma once

#include <Arduino.h>
#include <atomic>
#include <cstring>
#include <WiFi.h>
#include <esp_wifi.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include "../lib/WebServerHandlers/UpgradeHandler.h"

#include "ota_page.h"

// Defined in main.cpp
extern void stopEspnowTask();

// OTA server
AsyncWebServer otaServer(80);

// OTA task flags
static std::atomic<bool> otaStartRequested{false};
static std::atomic<bool> otaRestartRequested{false};
static std::atomic<bool> otaUploadActive{false};
static std::atomic<bool> otaFailedState{false};
static std::atomic<uint32_t> otaRestartAt{0};

// OTA displayMode
static std::atomic_bool otaDisplayMode{false};

// Schedule device restart
inline void scheduleOtaRestart()
{
    otaRestartAt.store(millis() + 1500);
    otaRestartRequested.store(true);
}

// OTA web page handler
inline void handleOtaRoot(AsyncWebServerRequest *request)
{
    String html = FPSTR(OTA_PAGE);
    html.replace("__BUILD_VERSION__", BUILD_VERSION);

    request->send(200, "text/html; charset=utf-8", html);
}

// OTA server init
inline void initOtaServer()
{
    otaServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        handleOtaRoot(request);
    });

    auto *upgradeHandler = (new UpgradeHandler("/update"))
        ->setBeforeUpgradeCallback(
            [](AsyncWebServerRequest *request, UpgradeHandler::UpgradeType type) -> bool
            {
                otaFailedState.store(false);
                otaUploadActive.store(true);
                return true;
            }
        )
        ->setAfterUpgradeCallback(
            [](AsyncWebServerRequest *request,
               const UpgradeHandler::UpgradeResult& fwResult,
               const UpgradeHandler::UpgradeResult& fsResult)
            {
                otaUploadActive.store(false);
                if (fwResult.status == UpgradeHandler::UpgradeStatus::SUCCESS)
                {
                    if (request)
                    {
                        request->send(200, "text/plain", "OK");
                    }
                    Serial.println("OTA: Firmware update successful");
                    scheduleOtaRestart();
                }
                else
                {
                    Serial.printf("OTA: Firmware update failed, status=%u, error=%s\n", static_cast<unsigned>(fwResult.status), fwResult.error.c_str());
                    otaFailedState.store(true);
                    if (request)
                    {
                        String message = "Firmware update failed";
                        if (fwResult.error.length())
                        {
                            message += ": ";
                            message += fwResult.error;
                        }
                        request->send(500, "text/plain", message);
                    }
                }
            }
        );

    otaServer.addHandler(upgradeHandler);

    otaServer.on("/exit", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->send(200, "text/plain", "Restarting...");
        scheduleOtaRestart();
    });

    otaServer.onNotFound([](AsyncWebServerRequest *request)
    {
        request->send(404, "text/plain", "Not found");
    });

    otaServer.begin();

    Serial.println("OTA: HTTP server started");
}

// OTA AP
bool startOtaAccessPoint()
{
    Serial.println("OTA: Starting Wi-Fi AP");

    if (!WiFi.mode(WIFI_AP))
    {
        Serial.println("OTA: Wi-Fi mode failed");
        return false;
    }

    wifi_config_t apConfig = {};

    // SSID
    strlcpy(reinterpret_cast<char*>(apConfig.ap.ssid), UPDATE_SSID, sizeof(apConfig.ap.ssid));
    // Password
    strlcpy(reinterpret_cast<char*>(apConfig.ap.password), UPDATE_PASSWORD, sizeof(apConfig.ap.password));
    // WPA3-Personal
    apConfig.ap.authmode = WIFI_AUTH_WPA3_PSK;
    apConfig.ap.pmf_cfg.required = true;
    // AP settings
    apConfig.ap.channel = 1;
    apConfig.ap.ssid_hidden = 0;
    apConfig.ap.max_connection = 1;

    esp_err_t err = esp_wifi_set_config(WIFI_IF_AP, &apConfig);

    if (err != ESP_OK)
    {
        Serial.printf("OTA: AP configuration failed: %s\n", esp_err_to_name(err));
        return false;
    }

    wifi_config_t checkConfig = {};

    if (esp_wifi_get_config(WIFI_IF_AP, &checkConfig) == ESP_OK)
    {
        Serial.printf("OTA: AP authmode = %d (WPA3 = %d)\n", checkConfig.ap.authmode, WIFI_AUTH_WPA3_PSK);
    }

    Serial.print("OTA: AP started, IP: ");
    Serial.println(WiFi.softAPIP());

    initOtaServer();

    return true;
}

// OTA task loop
void otaLoop()
{
    if (otaRestartRequested.load())
    {
        if (static_cast<int32_t>(millis() - otaRestartAt.load()) >= 0)
        {
            Serial.println("OTA: Restarting device");
            esp_restart();
        }

        return;
    }

    if (!otaStartRequested.exchange(false))
    {
        return;
    }

    Serial.println("OTA: Start requested");

    stopEspnowTask();

    if (startOtaAccessPoint())
    {
        otaDisplayMode.store(true);
    }
}

// OTA task manager init
inline void initOtaTask()
{
    otaDisplayMode.store(false);
    otaStartRequested.store(false);
    otaRestartRequested.store(false);
    otaUploadActive.store(false);
    otaFailedState.store(false);
}

// Request OTA start
inline void otaRequestStart()
{
    Serial.println("OTA: Request received");
    otaStartRequested.store(true);
}

