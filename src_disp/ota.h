#pragma once

#include <Arduino.h>
#include <atomic>
#include <cstring>
#include <WiFi.h>
#include <esp_wifi.h>
#include <Update.h>
#include <ESPAsyncWebServer.h>
 
// Defined in main.cpp
extern void stopEspnowTask();

// OTA server
AsyncWebServer otaServer(80);

// OTA task flags
static std::atomic_bool otaStartRequested{false};
static std::atomic_bool otaRestartRequested{false};
static std::atomic<uint32_t> otaRestartAt{0};

// Upload state
static bool otaUploadError = false;
static bool otaUploadFinished = false;
static bool otaUploadStarted = false;

// OTA DisplayMode
static std::atomic_bool otaDisplayMode{false};

// Schedule device restart
inline void scheduleOtaRestart()
{
    otaRestartAt.store(millis() + 1500);
    otaRestartRequested.store(true);
}

// OTA web page
inline void handleOtaRoot(AsyncWebServerRequest *request)
{
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>OTGateway Update</title>
<style>
body {
    font-family: Arial, sans-serif;
    background: #f2f2f2;
    margin: 0;
    padding: 25px;
}
.container {
    max-width: 420px;
    margin: 30px auto;
    padding: 25px;
    background: white;
    border-radius: 12px;
    box-shadow: 0 2px 10px #0002;
}
h2 { text-align: center; }
.version {
    text-align: center;
    color: #666;
    margin-bottom: 25px;
}
input[type=file] {
    width: 100%;
    margin: 15px 0 25px;
}
button {
    width: 100%;
    padding: 13px;
    margin-top: 10px;
    border: 0;
    border-radius: 6px;
    color: white;
    background: #1565c0;
    font-size: 16px;
    cursor: pointer;
}
button:disabled {
    opacity: 0.6;
    cursor: wait;
}
#status {
    text-align: center;
    margin-top: 15px;
    font-weight: bold;
}
</style>
</head>
<body>
<div class="container">
    <h2>OTGateway Update</h2>
    <div class="version">Firmware: )rawliteral";

    html += BUILD_VERSION;

    html += R"rawliteral(</div>

    <form id="uploadForm">
        <input type="file" id="firmware" accept=".bin" required>
        <button type="submit" id="updateButton">Update</button>
    </form>

    <button onclick="location.href='/exit'">Exit</button>
    <div id="status"></div>
</div>

<script>
const form = document.getElementById('uploadForm');
const updateButton = document.getElementById('updateButton');
const statusText = document.getElementById('status');

form.addEventListener('submit', async function(event) {
    event.preventDefault();

    const file = document.getElementById('firmware').files[0];

    if (!file || !file.name.toLowerCase().endsWith('.bin')) {
        statusText.textContent = 'Select a firmware .bin file';
        statusText.style.color = 'red';
        return;
    }

    updateButton.disabled = true;
    updateButton.textContent = 'Updating...';
    statusText.textContent = '';

    const data = new FormData();
    data.append('firmware', file, file.name);

    try {
        const response = await fetch('/update', {
            method: 'POST',
            body: data
        });

        const result = await response.text();

        if (response.ok) {
            updateButton.textContent = 'OK';
            updateButton.style.background = 'green';
            statusText.textContent = 'Update successful. Restarting...';
            statusText.style.color = 'green';
        } else {
            throw new Error(result);
        }
    } catch (error) {
        updateButton.disabled = false;
        updateButton.textContent = 'Error';
        updateButton.style.background = 'red';
        statusText.textContent = error.message || 'Update failed';
        statusText.style.color = 'red';
    }
});
</script>
</body>
</html>
)rawliteral";

    request->send(200, "text/html; charset=utf-8", html);
}

// OTA upload handler
inline void handleOtaUpload(
    AsyncWebServerRequest *request,
    String filename,
    size_t index,
    uint8_t *data,
    size_t len,
    bool final)
{
    if (index == 0)
    {
        otaUploadError = false;
        otaUploadFinished = false;
        otaUploadStarted = false;

        Serial.printf("OTA: Upload started: %s\n", filename.c_str());

        if (!filename.endsWith(".bin"))
        {
            Serial.println("OTA: Invalid file extension");
            otaUploadError = true;
            return;
        }

        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
        {
            Serial.printf("OTA: Update.begin failed: %s\n", Update.errorString());
            otaUploadError = true;
            return;
        }

        otaUploadStarted = true;
    }

    if (otaUploadError || !otaUploadStarted)
    {
        return;
    }

    if (len > 0)
    {
        const size_t written = Update.write(data, len);

        if (written != len)
        {
            Serial.printf("OTA: Write failed: %s\n", Update.errorString());
            otaUploadError = true;
        }
    }

    if (final)
    {
        if (!otaUploadError && Update.end(true))
        {
            Serial.printf("OTA: Upload finished, size: %u bytes\n", static_cast<unsigned int>(index + len));
            otaUploadFinished = true;
        }
        else
        {
            if (!otaUploadError)
            {
                Serial.printf("OTA: Update failed: %s\n", Update.errorString());
            }

            Update.abort();
            otaUploadError = true;
        }

        otaUploadStarted = false;
    }
}

// OTA HTTP routes
inline void initOtaServer()
{
    otaServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        handleOtaRoot(request);
    });

    otaServer.on("/update", HTTP_POST,
        [](AsyncWebServerRequest *request)
        {
            if (otaUploadFinished && !otaUploadError)
            {
                request->send(200, "text/plain", "OK");
                scheduleOtaRestart();
            }
            else
            {
                request->send(500, "text/plain", "Firmware update failed");
            }
        },
        [](AsyncWebServerRequest *request,
           String filename,
           size_t index,
           uint8_t *data,
           size_t len,
           bool final)
        {
            handleOtaUpload(request, filename, index, data, len, final);
        }
    );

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

// Initialize OTA task manager
inline void initOtaTask()
{
    otaDisplayMode.store(false);
    otaStartRequested.store(false);
    otaRestartRequested.store(false);
}

// Request OTA start
inline void otaRequestStart()
{
    Serial.println("OTA: Request received");
    otaStartRequested.store(true);
}

