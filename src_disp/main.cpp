#include <Arduino.h>
#include <WiFi.h>
#include <MycilaTaskManager.h>

#if !defined(ARDUINO_ARCH_ESP32)
  #error Wrong board. Supported boards: ESP32
#endif

#include "displayLocal.h"
#include "espnowLocal.h"
#include "ota.h"

// Task managers
Mycila::TaskManager displayTaskManager("Display");
Mycila::TaskManager espnowTaskManager("Espnow");
Mycila::TaskManager otaTaskManager("OTA");

void stopEspnowTask()
{
    Serial.println("OTA: Stopping ESP-NOW task");
    espnowTaskManager.pause();
}

void setup()
{
    Serial.begin(115200);
    delay(500);
    Serial.println("\n--- ESP32-S3 initializing ---");

    // Display hardware initialization
    Serial.println("Display init.");
    const auto display_init_result = display_init();

    if (display_init_result != DisplayInitResult::OK)
    {
        Serial.print("Display initialization failed, reason = ");
        Serial.println(displayInitResultToString(display_init_result));
        return;
    }

    // Display initialization
    Serial.println("Display task init.");
    initDisplay();

    // ESP-NOW initialization
    Serial.println("Esp-now task init.");
    initEspnow();

    // OTA initialization
    Serial.println("OTA task init.");
    initOtaTask();

    // Display task
    displayTaskManager.newTask("Display", [](void*) {displayLoop();}).setInterval(DISPLAYTASK_INTERVAL);

    // ESP-NOW task
    espnowTaskManager.newTask("Espnow", [](void*) {espnowLoop();}).setInterval(50);

    // OTA task
    otaTaskManager.newTask("OTA", [](void*) {otaLoop(); }).setInterval(100);
    
    // Start Display task manager on CPU0
    if (!displayTaskManager.asyncStart(8192, 5, 0, 10, false))
    {
        Serial.println("Failed to start Display task manager!");
        abort();
    }
    Serial.println("Display task started.");

    // Start ESP-NOW task manager on CPU1
    if (!espnowTaskManager.asyncStart(4096, 3, 1, 10, false))
    {
        Serial.println("Failed to start Esp-now task manager!");
        abort();
    }
    Serial.println("Esp-now task started.");

    // Start OTA task manager on CPU1
    if (!otaTaskManager.asyncStart(4096, 3, 1, 10, false))
    {
        Serial.println("Failed to start OTA task manager!");
        abort();
    }
    Serial.println("OTA task started.");

    Serial.println("--- ESP32-S3 initialized ---\n");
}

void loop()
{
    vTaskDelete(NULL);
}
