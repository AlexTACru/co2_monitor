#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <Network.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <NetworkClientSecure.h>
#include <WiFiClientSecure.h>
#include <Update.h>

#include "secrets.h"
#include "SensorManager.h"
#include "WebServerManager.h"
#include "TelegramManager.h"



SensorManager sensorManager;
WebServerManager webManager(sensorManager, WIFI_SSID, WIFI_PASSWORD);
TelegramManager tgManager(sensorManager, BOT_TOKEN, CHAT_ID, TG_REPORT_INTERVAL_MIN);

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== Запуск монитора CO2 (ESP32-C3) ===");

    sensorManager.begin();
    webManager.begin();
    tgManager.begin();
}

void loop() {
    if (sensorManager.update()) {
        auto current = sensorManager.getCurrent();
        Serial.printf("CO2: %u ppm | Temp: %.1f C | Hum: %.1f%%\n",
                      current.co2, current.temp, current.hum);
    }

    tgManager.update();
    delay(10);
}
