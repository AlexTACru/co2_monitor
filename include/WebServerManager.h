#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include "SensorManager.h"

class WebServerManager {
private:
    AsyncWebServer _server{80};
    SensorManager& _sensor;
    const char* _ssid;
    const char* _password;

public:
    WebServerManager(SensorManager& sensor, const char* ssid, const char* password)
        : _sensor(sensor), _ssid(ssid), _password(password) {}

    void begin() {
        if (!LittleFS.begin(true)) {
            Serial.println("[FS] Ошибка монтирования LittleFS");
        }

        WiFi.mode(WIFI_STA);
        WiFi.begin(_ssid, _password);
        Serial.printf("[WiFi] Подключение к %s", _ssid);

        uint8_t attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 30) {
            delay(500);
            Serial.print(".");
            attempts++;
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("\n[WiFi] Подключено! IP: %s\n", WiFi.localIP().toString().c_str());

            if (MDNS.begin("co2")) {
                Serial.println("[mDNS] Доступно по адресу: http://co2.local");
            }

            // Синхронизация времени по NTP (часовой пояс UTC+5 для Екатеринбурга/Челябинска)
            configTime(5 * 3600, 0, "pool.ntp.org", "time.nist.gov");
        } else {
            Serial.println("\n[WiFi] Не удалось подключиться, работаем автономно");
        }

        setupRoutes();
        _server.begin();
    }

    void setupRoutes() {
        // Отдача главной веб-страницы из памяти LittleFS (если уже загружена)
        _server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
            if (LittleFS.exists("/index.html")) {
                request->send(LittleFS, "/index.html", "text/html");
            } else {
                request->send(200, "text/plain; charset=utf-8",
                    "ESP32-C3 CO2 Monitor работает! Загрузите index.html в LittleFS (Upload Filesystem Image).");
            }
        });

        // API: текущие показания
        _server.on("/api/current", HTTP_GET, [this](AsyncWebServerRequest* request) {
            JsonDocument doc;
            auto cur = _sensor.getCurrent();
            doc["ready"] = _sensor.isReady();
            doc["ts"]    = cur.timestamp;
            doc["co2"]   = cur.co2;
            doc["temp"]  = round(cur.temp * 10.0f) / 10.0f;
            doc["hum"]   = round(cur.hum * 10.0f) / 10.0f;

            String response;
            serializeJson(doc, response);
            request->send(200, "application/json", response);
        });

        // API: массив истории для графиков (компактный формат массивов для экономии трафика)
        _server.on("/api/history", HTTP_GET, [this](AsyncWebServerRequest* request) {
            const auto& hist = _sensor.getHistory();
            JsonDocument doc;
            JsonArray arr = doc.to<JsonArray>();

            for (const auto& item : hist) {
                JsonArray point = arr.add<JsonArray>();
                point.add(item.timestamp);
                point.add(item.co2);
                point.add(round(item.temp * 10.0f) / 10.0f);
                point.add(round(item.hum * 10.0f) / 10.0f);
            }

            String response;
            serializeJson(doc, response);
            request->send(200, "application/json", response);
        });
    }
};
