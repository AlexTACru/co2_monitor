#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2CScd4x.h>
#include <vector>
#include <time.h>

struct AirSample {
    uint32_t timestamp;
    uint16_t co2;
    float temp;
    float hum;
};

class SensorManager {
private:
    SensirionI2CScd4x _scd4x;
    uint32_t _lastReadMs = 0;
    uint32_t _lastLogMs  = 0;

    static constexpr uint32_t READ_INTERVAL_MS = 5000;   // Опрос раз в 5 сек
    static constexpr uint32_t LOG_INTERVAL_MS  = 120000; // Запись в график раз в 2 мин
    static constexpr size_t   MAX_HISTORY      = 720;    // 720 * 2 мин = 24 часа

    AirSample _current{0, 0, 0.0f, 0.0f};
    bool _hasValidData = false;
    std::vector<AirSample> _history;

public:
    void begin() {
        _history.reserve(MAX_HISTORY);

        Wire.begin(6, 7);
        _scd4x.begin(Wire);

        uint16_t error = _scd4x.stopPeriodicMeasurement();
        delay(500);

        error = _scd4x.startPeriodicMeasurement();
        if (error != 0) {
            Serial.printf("[SCD40] Ошибка запуска: %u\n", error);
        } else {
            Serial.println("[SCD40] Датчик успешно запущен");
        }
    }

    bool update() {
        uint32_t now = millis();
        if (now - _lastReadMs < READ_INTERVAL_MS) return false;
        _lastReadMs = now;

        bool dataReady = false;
        uint16_t error = _scd4x.getDataReadyFlag(dataReady);
        if (error != 0 || !dataReady) return false;

        uint16_t co2 = 0;
        float temp = 0.0f;
        float hum = 0.0f;
        error = _scd4x.readMeasurement(co2, temp, hum);

        if (error == 0 && co2 > 0) {
            time_t epochNow;
            time(&epochNow);

            _current = {static_cast<uint32_t>(epochNow), co2, temp, hum};
            _hasValidData = true;

            if (now - _lastLogMs >= LOG_INTERVAL_MS || _history.empty()) {
                _lastLogMs = now;
                if (_history.size() >= MAX_HISTORY) {
                    _history.erase(_history.begin());
                }
                _history.push_back(_current);
            }
            return true;
        }
        return false;
    }

    bool isReady() const { return _hasValidData; }
    AirSample getCurrent() const { return _current; }
    const std::vector<AirSample>& getHistory() const { return _history; }
};
