# AGENTS.md — CO₂ Air Quality Monitor (ESP32-C3 SuperMini)

> Системный контекст для ИИ-агентов (Junie, Cursor, Claude Code, DeepSeek, Copilot).
> Прочитай этот файл **полностью** перед любым изменением кода. Разделы
> **«НЕ ЛОМАТЬ»** и **«Pinout»** — жёсткие ограничения, а не рекомендации.

---

## 1. Обзор проекта

DIY-монитор качества воздуха: измеряет CO₂ (ppm), температуру и влажность,
отображает их на круглом IPS-экране и отдаёт в локальную веб-SPA по Wi-Fi.

| Компонент | Модель / параметры |
|---|---|
| MCU | **ESP32-C3 SuperMini** — RISC-V RV32IMC, 1 ядро, 160 MHz |
| RAM | 400 KB SRAM, линкеру доступно **327 680 B** (~320 KB) |
| Flash | **4 MB**, QIO, 80 MHz |
| USB | Встроенный **USB-Serial/JTAG (USB-CDC)** — внешнего UART-чипа нет |
| Датчик | **Sensirion SCD40** (NDIR CO₂ + T + RH), I²C, адрес `0x62` |
| Дисплей | **GC9A01** 1.28" IPS, 240×240, SPI + PWM-подсветка |

### Стек прошивки

- **PlatformIO** (`platform = espressif32` @ 8.0.0 → **Arduino-ESP32 core 3.3.x**), `framework = arduino`
- **C++17** (`-std=gnu++17`, `gnu++11` снят через `build_unflags`)
- `LovyanGFX` (^1.2.0, фактически 1.3.0) — низкоуровневый драйвер GC9A01
- `LVGL` **8.4.0** — графика/виджеты
- `Sensirion I2C SCD4x` **0.4.0** — драйвер датчика
- `ESPAsyncWebServer` 3.x (`esp32async/*`) + `AsyncTCP` 3.x
- `ArduinoJson` **v7** (`JsonDocument` — API v7, не v6!)
- `LittleFS` (`board_build.filesystem = littlefs`)

### Веб-фронтенд

`data/index.html` — **автономный single-file SPA** (чистый HTML/CSS/JS + Canvas 2D,
без сборки, без CDN, без внешних зависимостей). Тёмная тема, адаптив под мобильные.
При недоступности API автоматически включает **mock-режим** с синтетическими данными —
это позволяет отлаживать UI локально, просто открыв файл в браузере.

### Текущее состояние реализации

| Блок | Файл | Статус |
|---|---|---|
| Драйвер экрана + LVGL | `include/DisplayDriver.h` | ✅ готов |
| Драйвер датчика + история | `include/SensorManager.h` | ✅ готов |
| Wi-Fi / HTTP / API | `include/WebServerManager.h` | ✅ готов |
| Веб-интерфейс | `data/index.html` | ✅ готов |
| Сборка модулей в `main.cpp` | `src/main.cpp` | ✅ готов: `createUI()` + `sensorManager` + `webManager` + `updateUI()` |
| Ночное приглушение подсветки 23:00–07:00 | `src/main.cpp` → `updateBrightnessByTime()` | ✅ реализовано, неблокирующе |
| Таблица разделов | `platformio.ini` → `min_spiffs.csv` | ✅ 1.92 MB под прошивку (default.csv не влезал) |

---

## 2. Pinout (жёстко зафиксирован в коде)

Источник истины: `include/DisplayDriver.h` (SPI/Light), `include/SensorManager.h` (I2C).

| Функция | GPIO | Где задано | Примечание |
|---|---|---|---|
| I²C SDA | **6** | `Wire.begin(6, 7)` | SCD40 `0x62` |
| I²C SCL | **7** | `Wire.begin(6, 7)` | |
| SPI SCLK / SCK | **4** | `cfg.pin_sclk` | `SPI2_HOST`, mode 0 |
| SPI MOSI / SDA | **3** | `cfg.pin_mosi` | 3-wire SPI (`spi_3wire = true`) |
| SPI MISO | — | `cfg.pin_miso = -1` | у GC9A01 нет MISO |
| LCD DC | **0** | `cfg.pin_dc` | |
| LCD CS | **10** | `cfg.pin_cs` | |
| LCD RST | **1** | `cfg.pin_rst` | |
| LCD BLK (backlight) | **5** | `cfg.pin_bl` | PWM, 44 100 Hz, канал 0 |

Параметры панели: 240×240, `offset_x/y = 0`, **`invert = true`** (обязательно для IPS GC9A01),
`rgb_order = false`, `readable = false`, `freq_write = 40 MHz`, `dma_channel = SPI_DMA_CH_AUTO`.

### Запрещённые GPIO (ESP32-C3)

| GPIO | Причина | Правило |
|---|---|---|
| **2, 8, 9** | strapping-пины (boot mode / flash voltage) | **никогда** не вешать периферию |
| **11–17** | подключены к встроенной SPI-flash | недоступны |
| **18, 19** | USB D− / D+ (USB-Serial/JTAG) | не занимать, иначе пропадёт `Serial` и прошивка по Type-C |
| 20, 21 | UART0 RX/TX | только если UART0 не нужен (у нас USB-CDC) |

> I²C специально вынесен на **6/7**, а не на «дефолтные» 8/9 — именно потому что 8/9 strapping.
> Также: `GPIO5` = **ADC2_CH0**, а ADC2 конфликтует с Wi-Fi — для аналоговых входов использовать ADC1 (GPIO0–4) и только при выключенном Wi-Fi.
> Свободные и безопасные пины для расширения: **GPIO 2/8/9 — нет**; реально свободны **GPIO 20, 21** и (с оговорками) **0, 1, 5**.

---

## 3. Правила сборки и известные грабли — **НЕ ЛОМАТЬ**

### 3.1 Обязательные флаги (`platformio.ini`)

```ini
build_unflags = -std=gnu++11
build_flags =
    -std=gnu++17
    -DARDUINO_USB_MODE=1            ; USB-Serial/JTAG вместо внешнего UART-чипа
    -DARDUINO_USB_CDC_ON_BOOT=1     ; Serial = USB-CDC, иначе порт молчит
    -DLV_CONF_INCLUDE_SIMPLE        ; lvgl находит include/lv_conf.h
    -I include
```

Без `ARDUINO_USB_MODE=1` + `ARDUINO_USB_CDC_ON_BOOT=1` **`Serial` не работает по Type-C**
(данные уходят в «несуществующий» UART0, монитор порта пуст).

### 3.2 LDF в Arduino-ESP32 v3.x

```ini
lib_ldf_mode = deep     ; строго БЕЗ плюса!
```

`deep+` ломает разрешение путей заголовков и приводит к падению линковки `WiFi` / `AsyncTCP`.
Дополнительно: в начале `src/main.cpp` **обязательно** сохранять явные include-ы

```cpp
#include <Arduino.h>
#include <FS.h>        // для LittleFS/AsyncWebServer
#include <Network.h>   // для WiFi/mDNS — без него падает линковка в core 3.x
```

Удаление или перестановка этих строк ниже `#include "DisplayDriver.h"` — типовая причина
`undefined reference` при сборке веб-модуля.

### 3.3 LVGL 8.4 (`include/lv_conf.h`)

| Параметр | Значение | Почему |
|---|---|---|
| `LV_COLOR_DEPTH` | 16 | RGB565 |
| `LV_COLOR_16_SWAP` | **1** | иначе цвета инвертированы по байтам на SPI |
| `LV_MEM_SIZE` | **36 KB** | компромисс RAM под Wi-Fi стек |
| Буфер отрисовки | **20 строк** (`240×20×2 B ≈ 9.6 KB`) | частичный, не full-frame |
| `LV_TICK_CUSTOM` | 1 → `millis()` | не нужен `lv_tick_inc()` вручную |
| `LV_DISP_DEF_REFR_PERIOD` | 30 ms | ~33 FPS максимум |
| Шрифты | Montserrat 12/14/16/20/28/36/**48** | 48 — крупное число CO₂; больше не добавлять |
| Виджеты | ВКЛ: `arc, bar, label, line, chart, img, meter` | остальные **выключены** ради Flash/RAM |

`LV_USE_LOG 0`. Не включать `canvas`, `table`, `textarea`, `keyboard`, `span` и т.п. без
пересчёта бюджета Flash (Montserrat 48 весит десятки KB).

### 3.4 API `SensirionI2CScd4x` 0.4.0

```cpp
uint16_t error = _scd4x.getDataReadyFlag(dataReady);   // ✅ верно
// _scd4x.getDataReadyStatus(...)  — ❌ такого метода в 0.4.0 НЕТ
```

Порядок инициализации: `stopPeriodicMeasurement()` → `delay(500)` → `startPeriodicMeasurement()`.
SCD40 требует ~500 ms после остановки. Периодический режим даёт данные раз в **5 с**.
`readMeasurement()` сбрасывает флаг готовности; если не читать — новых измерений не будет.
`setTemperatureOffset(2.0f)` (закомментирован) пишется в EEPROM датчика и применяется
**только после** `stopPeriodicMeasurement()`.

### 3.5 Header-only ловушка

`DisplayDriver.h` объявляет **`static`** глобалы (`LGFX tft;`, `buf1[240*20]`, `draw_buf`).
Это значит: один TU — один экземпляр. **Не включать `DisplayDriver.h` более чем в один
`.cpp`**, иначе получите две копии буфера (≈19 KB RAM) и два независимых LVGL-дисплея.

---

## 4. Архитектура и карта файлов

```
platformio.ini               конфиг сборки: флаги, LDF, lib_deps, FS=littlefs, partitions
include/lv_conf.h            конфиг LVGL (RAM/Flash-бюджет графики)
include/DisplayDriver.h      LGFX-класс GC9A01 + initDisplay() + flush-callback в LVGL
include/SensorManager.h      SCD40: опрос, валидация, кольцевая история, AirSample
include/WebServerManager.h   Wi-Fi STA + mDNS + NTP + LittleFS + HTTP-роуты
include/secrets.h.example    шаблон SSID/пароля (реальный secrets.h — в .gitignore)
src/main.cpp                 setup()/loop(): UI LVGL, опрос датчика, ночная подсветка
data/index.html              SPA: карточки, Canvas-график, tooltip, mock-режим
lib/, test/                  пустые (заглушки PlatformIO)
```

### Структура `src/main.cpp`

| Функция | Назначение |
|---|---|
| `createUI()` | статичная разметка: `arc_co2` 400–1800, число `label_co2`, подписи |
| `updateUI(AirSample)` | обновляет число, дугу и цвет по порогам 800/1200 (как в SPA) |
| `updateBrightnessByTime()` | ночное приглушение, вызов раз в 60 с из `loop()` |

### Контракты классов

```cpp
// SensorManager
void begin();                                  // Wire.begin(6,7), запуск SCD40
bool update();                                 // true = пришли новые данные (вызывать в loop)
bool isReady() const;                          // было ли хоть одно валидное измерение
AirSample getCurrent() const;                  // {timestamp, co2, temp, hum}
const std::vector<AirSample>& getHistory() const;

struct AirSample { uint32_t timestamp; uint16_t co2; float temp; float hum; };

// WebServerManager
WebServerManager(SensorManager& sensor, const char* ssid, const char* password);
void begin();     // LittleFS → WiFi STA (до 15 c) → mDNS "co2" → NTP → роуты → сервер :80
```

### Тайминги и память данных (значения из `SensorManager.h`)

| Параметр | Значение |
|---|---|
| `READ_INTERVAL_MS` | **5 000** — опрос датчика / опрос UI |
| `LOG_INTERVAL_MS` | **120 000** — запись точки в историю |
| `MAX_HISTORY` | **720** точек = **24 ч** при шаге 2 мин |
| Оценка RAM истории | `720 × 16 B ≈ 11.5 KB` + затраты `std::vector` |

> `_history.erase(_history.begin())` — O(n) сдвиг на каждой точке. При 720 элементах
> это терпимо, но при увеличении глубины переходить на фиксированный ring-buffer
> (`std::array<AirSample, N>` + head/count), без аллокаций в `loop()`.

---

## 5. HTTP API (контракт для фронтенда)

### `GET /api/current`

```json
{ "ready": true, "ts": 1732459800, "co2": 812, "temp": 23.4, "hum": 41.7 }
```

- `ready` — было ли валидное измерение (`false` → фронт не обновляет карточки);
- `ts` — Unix-время (секунды), **0 если NTP ещё не синхронизирован**;
- `temp`, `hum` округлены до 0.1 через `round(x*10)/10`.

### `GET /api/history`

Компактный формат — **массив кортежей**, не объектов (экономия трафика):

```json
[[1732459800, 812, 23.4, 41.7], [1732459680, 795, 23.3, 41.9]]
```

Порядок: `[timestamp, co2, temp, hum]`, от старых к новым, максимум 720 элементов.
Максимальный размер ответа ≈ 720 × ~28 B ≈ 20 KB.

### `GET /`

Отдаёт `data/index.html` из LittleFS. Если файл не загружен — plain-text заглушка
с напоминанием выполнить `pio run -t uploadfs`.

> **Ловушка ArduinoJson v7:** `JsonDocument doc;` — полиморфный контейнер без указания
> размера. НЕ возвращать `StaticJsonDocument<N>` / `DynamicJsonDocument(N)` (v6 API удалён).

---

## 6. Сеть, время, поведение UI

- **Wi-Fi**: STA, AP не поднимается. Подключение блокирующее, до 30 попыток × 500 ms
  (≤15 c) в `setup()`. При неудаче — автономная работа (экран жив, веб недоступен).
  Рекомендуется перевести на неблокирующий конечный автомат в `loop()` при рефакторинге.
- **mDNS**: `http://co2.local` (`MDNS.begin("co2")`).
- **NTP**: `configTime(5*3600, 0, "pool.ntp.org", "time.nist.gov")` — фиксированный **UTC+5**, без DST.
- **Порядок инициализации критичен**: `SensorManager::begin()` → `WebServerManager::begin()`
  (NTP). Если датчик начнёт писать историю раньше синхронизации времени, точки получат
  `timestamp == 0`; UI такие точки показывает как `--:--` (`ts < 100000`).
- **Ночное приглушение** 23:00–07:00 (`updateBrightnessByTime()` в `src/main.cpp`) — реализовано:
  проверка `time(nullptr)` раз в **60 с**, `localtime_r()` (мгновенно, без `getLocalTime()` и
  без `delay()`). Яркость: **200** днём → **20** ночью; `tft.setBrightness()` вызывается
  **только при смене состояния** день/ночь. Пока NTP не синхронизирован
  (`epoch < 1700000000`) яркость не трогается — остаётся дневная.

### Поведение SPA (`data/index.html`)

- Карточки: CO₂ (ppm), температура (°C), влажность (%).
- Пороги статуса: **< 800** «Свежий воздух» (зелёный) · **800–1199** «Пора проветрить» (жёлтый) · **≥ 1200** «Душно!» (красный). На графике CO₂ — пунктир порога **1000 ppm**.
- Табы метрик: `co2 | temp | hum`; диапазоны: **2 ч / 6 ч / 24 ч** (`rangeHours * 30` точек).
- Canvas корректно учитывает `devicePixelRatio`; интерактивный курсор + tooltip на `pointermove/pointerdown`.
- Опрос: `/api/current` каждые **5 с**, `/api/history` каждые **60 с**.
- **Mock-режим**: если `/api/history` упал — генерируются 720 синтетических точек
  (синусоиды), подпись «Демо-режим». Известный дефект: после первого сбоя `isMockMode = true`
  навсегда останавливает `fetchCurrent()`; при доработке — сбрасывать флаг при успешном запросе.

---

## 7. Команды (CLI)

```bash
pio run                    # компиляция (проверка перед коммитом — обязательно)
pio run -t upload          # прошивка firmware по USB-CDC
pio run -t uploadfs        # залить data/ в LittleFS (веб-интерфейс)
pio device monitor         # монитор, 115200 (USB-CDC: baud фактически не важен)
pio device list            # найти порт (/dev/cu.usbmodem* на macOS)
pio run -t clean           # чистая переборка
pio run -t erase           # стереть Flash (при «залипшем» boot/FS)
```

- Загрузка: 460 800 бод (из board-манифеста), `require_upload_port = true`.
- **`uploadfs` стирает весь раздел LittleFS** — все файлы берутся из `data/`.
- После любого изменения `data/index.html` нужен `uploadfs`, а не `upload`.
- **Смена таблицы разделов** (`board_build.partitions`) требует полного `pio run -t erase`
  перед прошивкой: смещение LittleFS меняется, старый образ FS окажется «не на месте».
- Первичная настройка: скопировать `include/secrets.h.example` → `include/secrets.h`
  и вписать SSID/пароль, иначе поднимется автономный режим без веба.
- Board id `esp32-c3-devkitm-1` используется как **обобщённый таргет C3** (у SuperMini нет
  отдельного board-манифеста); нумерация пинов задаётся **только в коде**, не в `platformio.ini`.

### Карта Flash (таблица разделов `min_spiffs.csv`, 4 MB)

| Раздел | Смещение | Размер |
|---|---|---|
| NVS | `0x9000` | 20 KB |
| otadata | `0xE000` | 8 KB |
| app0 | `0x10000` | **1.92 MB** (лимит прошивки) |
| app1 (OTA) | `0x1F0000` | 1.92 MB |
| LittleFS (subtype spiffs) | `0x3D0000` | **128 KB** |
| coredump | `0x3F0000` | 64 KB |

> **Почему не `default.csv`:** после подключения `WebServerManager` линкуются
> WiFi/lwIP/WPA/mbedTLS, и прошивка вырастает 604 KB → **1.42 MB**. `default.csv`
> (`app0` = 1.31 MB) даёт `Error: The program size is greater than maximum allowed`.
> `min_spiffs.csv` даёт 1.92 MB под приложение и 128 KB под LittleFS — для одного
> `index.html` (~15 KB) с запасом. Расширение FS — только вместе с пересчётом бюджета.
> **`uploadfs` и `upload` должны использовать одну и ту же таблицу разделов!**

### Бюджет ресурсов (замер на текущем билде)

```
RAM:   89 740 / 327 680 B  (27.4%)
Flash: 1 424 522 / 1 966 080 B (72.5%)
```

**Definition of Done для любой фичи:** `pio run` зелёный, RAM < 75 %, Flash < 90 %,
`loop()` без блокирующих `delay()`, дельта RAM/Flash указана в описании изменений.

---

## 8. Соглашения по коду

- **Header-only модули** в `include/` с `#pragma once` в первой строке. Логика — в
  `inline`-функциях или методах класса; отдельные `.cpp` не создавать без необходимости.
- **Неблокирующий `loop()`**: никаких `delay()` и `while`-ожиданий, кроме `setup()`.
  Тайминги — через `millis()` и безопасное для переполнения вычитание `uint32_t`:
  `if (now - _last >= INTERVAL)`.
- Публичные константы — `static constexpr` внутри класса; магические числа не оставлять.
- **RAM/Flash дисциплина**: не добавлять библиотеки, шрифты LVGL и виджеты без оценки
  стоимости; не создавать `String` в горячем пути; историю и буферы — статически.
- Комментарии и пользовательские строки — **по-русски** (UI и Serial-логи на русском).
  Идентификаторы — `camelCase` для методов/переменных, `PascalCase` для классов,
  `UPPER_SNAKE` для констант; приватные поля — с префиксом `_`.
- **Секреты**: SSID/пароль Wi-Fi не хранить в репозитории — `include/secrets.h`
  (уже в `.gitignore`) с `#define WIFI_SSID` / `#define WIFI_PASS`. Шаблон —
  `include/secrets.h.example`. В `main.cpp` подключение идёт через
  `#if __has_include("secrets.h")` + `#ifndef`-фолбэк, поэтому сборка работает и без
  файла (просто Wi-Fi не поднимется).
  В `.gitignore` также: `.pio/`, `.idea/`, `compile_commands.json`, `.env`.
- Перед изменением пинов/периферии — **сверить с разделом 2 и спросить человека**:
  часть GPIO физически занята flash/USB.

---

## 9. Быстрый чек-лист агента

1. Прочитал разделы 2 и 3? → иначе не трогай `platformio.ini` и `lv_conf.h`.
2. Меняешь `main.cpp`? → сохрани `#include <FS.h>` и `#include <Network.h>` вверху.
3. Добавляешь C++? → переиспользуй `_scd4x.getDataReadyFlag()` и `JsonDocument` (v7).
4. Меняешь UI SPA? → контракт `/api/history` = массив кортежей `[ts, co2, temp, hum]`.
5. Закончил? → `pio run`; для веба ещё `pio run -t uploadfs`.
