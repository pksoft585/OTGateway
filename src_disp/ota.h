#pragma once

#include <Arduino.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <WiFi.h>
#include <DNSServer.h>
#include <esp_wifi.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include "../lib/WebServerHandlers/UpgradeHandler.h"

#include "ota_page.h"

inline DNSServer otaDnsServer;
constexpr uint8_t OTA_DNS_PORT = 53;
bool otaDnsRunning = false;

// Defined in main.cpp
extern void stopEspnowTask();

// OTA server
inline AsyncWebServer otaServer(80);

// OTA task flags
inline std::atomic<bool> otaStartRequested{false};
inline std::atomic<bool> otaRestartRequested{false};
inline std::atomic<bool> otaUploadActive{false};
inline std::atomic<bool> otaFailedState{false};
inline std::atomic<uint32_t> otaRestartAt{0};

// OTA displayMode
inline std::atomic<bool> otaDisplayMode{false};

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
                    otaFailedState.store(true);
                    Serial.printf("OTA: Firmware update failed, status=%u, error=%s\n", static_cast<unsigned>(fwResult.status), fwResult.error.c_str());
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

    // Android captive portal detection
    otaServer.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    otaServer.on("/gen_204", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    // Apple captive portal detection
    otaServer.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    otaServer.on("/library/test/success.html", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    // Windows captive portal detection
    otaServer.on("/connecttest.txt", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    otaServer.on("/ncsi.txt", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    otaServer.onNotFound([](AsyncWebServerRequest *request)
    {
        request->redirect("http://" + WiFi.softAPIP().toString() + "/");
    });

    otaServer.begin();
    Serial.println("OTA: HTTP server started");
}

// OTA AP
inline bool startOtaAccessPoint()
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
    // WPA2-Personal
    apConfig.ap.authmode = WIFI_AUTH_WPA2_PSK;
    apConfig.ap.pmf_cfg.required = false;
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

    Serial.print("OTA: AP started, IP: ");
    Serial.println(WiFi.softAPIP());

    otaDnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    otaDnsRunning = otaDnsServer.start(OTA_DNS_PORT, "*", WiFi.softAPIP());

    initOtaServer();

    return true;
}

// OTA task loop
inline void otaLoop()
{
    if (otaDnsRunning)
    {
        otaDnsServer.processNextRequest();
    }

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

