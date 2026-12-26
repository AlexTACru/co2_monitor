#pragma once

#include <Arduino.h>
#include <FastBot2.h>
#include <StringUtils.h>
#include "SensorManager.h"

class TelegramManager {
private:
    FastBot2 _bot;
    SensorManager& _sensor;
    int64_t _chatId;
    uint32_t _intervalMs;
    uint32_t _lastReportMs = 0;
    uint32_t _lastAlertMs  = 0;
    bool _alertActive      = false;
    bool _sslWarmedUp      = false;

    String formatReport(const AirSample& s, const char* title) {
        const char* status = "🟢 Свежий воздух";
        if (s.co2 >= 1200) status = "🔴 Душно! Пора проветрить";
        else if (s.co2 >= 800) status = "🟡 Умеренно";

        char buf[256];
        snprintf(buf, sizeof(buf),
            "%s\n\n"
            "Статус: %s\n"
            "💨 CO₂: %u ppm\n"
            "🌡 Температура: %.1f °C\n"
            "💧 Влажность: %.0f %%",
            title, status, s.co2, s.temp, s.hum
        );
        return String(buf);
    }

    // Отправка сообщения: сохраняем текст и ID в локальные переменные до конца отправки
    bool sendWithMenu(const String& text, const String& targetChatId) {
        fb::Message msg;
        msg.text = text;
        msg.chatID = targetChatId; // Передаём ID строго как строку (su::Text), без 32-битного усечения!

        fb::Menu menu;
        menu.addButton("📊 Статус");
        menu.addButton("🔄 Меню");
        menu.resize = true;
        msg.setMenu(menu);

        fb::Result res = _bot.sendMessage(msg);
        if (res.isError()) {
            Serial.print("[TG] Ошибка отправки! Ответ: ");
            Serial.println(res);
            return false;
        }
        return true;
    }

public:
    TelegramManager(SensorManager& sensor, const char* token, int64_t chatId, uint32_t intervalMin)
        : _sensor(sensor), _chatId(chatId), _intervalMs(intervalMin * 60000UL) {
        _bot.setToken(token);
    }

    void begin() {
        _bot.setTimeout(5000);
        _bot.setPollMode(fb::Poll::Sync, 3000); // Опрос раз в 3 сек (держит единый TLS-сокет)
        _bot.skipUpdates();

        _bot.onUpdate([this](fb::Update& u) {
            if (!u.isMessage()) return;

            String text = u.message().text();
            su::Value incomingChatId = u.message().chat().id();

            if (text == "/start" || text == "🔄 Меню") {
                String welcome = "👋 Монитор CO₂ на связи!\n"
                                 "Плановые отчёты приходят автоматически, а при превышении 1200 ppm придёт тревога.\n\n"
                                 "Нажми «📊 Статус» внизу, чтобы узнать показатели прямо сейчас.";
                sendWithMenu(welcome, incomingChatId);
            }
            else if (text == "/status" || text == "📊 Статус") {
                if (_sensor.isReady()) {
                    sendWithMenu(formatReport(_sensor.getCurrent(), "📊 Текущие показания:"), incomingChatId);
                } else {
                    sendWithMenu("⏳ Датчик прогревается, попробуй через 5 секунд.", incomingChatId);
                }
            }
        });
    }

    void update() {
        _bot.tick();

        if (!_sensor.isReady() || WiFi.status() != WL_CONNECTED) return;

        uint32_t now = millis();
        auto cur = _sensor.getCurrent();

        // 1. Автоматический плановый отчёт (первый через 20 сек после старта, далее по интервалу)
        if (now > 20000 && (_lastReportMs == 0 || (now - _lastReportMs >= _intervalMs))) {
            String chatStr = String(_chatId);
            String reportText = formatReport(cur, "🕒 Плановый отчёт");
            Serial.printf("[TG] Отправка планового отчёта на ID: %s\n", chatStr.c_str());

            if (sendWithMenu(reportText, chatStr)) {
                _lastReportMs = now;
                Serial.println("[TG] Плановый отчёт доставлен!");
            } else {
                _lastReportMs = now - _intervalMs + 15000;
                Serial.println("[TG] Сбой при отправке, повтор через 15 сек...");
            }
        }

        // 2. Автоматическое предупреждение при духоте (>= 1200 ppm)
        if (cur.co2 >= 1200) {
            if (!_alertActive && (now - _lastAlertMs >= 1800000UL || _lastAlertMs == 0)) {
                String chatStr = String(_chatId);
                String alertText = formatReport(cur, "⚠️ Высокий уровень CO₂!");
                if (sendWithMenu(alertText, chatStr)) {
                    _alertActive = true;
                    _lastAlertMs = now;
                    Serial.println("[TG] Тревога доставлена!");
                }
            }
        } else if (cur.co2 < 900) {
            _alertActive = false;
        }
    }
};
