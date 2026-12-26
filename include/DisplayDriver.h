#pragma once

#include <LovyanGFX.hpp>
#include <lvgl.h>

/* Конфигурация аппаратного драйвера LovyanGFX под ESP32-C3 SuperMini + GC9A01 */
class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_GC9A01 _panel_instance;
    lgfx::Bus_SPI      _bus_instance;
    lgfx::Light_PWM    _light_instance;

public:
    LGFX(void) {
        { // Настройка шины SPI
            auto cfg = _bus_instance.config();
            cfg.spi_host   = SPI2_HOST;     // Для ESP32-C3 используется SPI2_HOST
            cfg.spi_mode   = 0;
            cfg.freq_write = 40000000;      // 40 МГц на запись
            cfg.freq_read  = 16000000;
            cfg.spi_3wire  = true;          // У GC9A01 нет пина MISO (только MOSI)
            cfg.use_lock   = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;

            cfg.pin_sclk = 4;               // SCL / SCK -> GPIO 4
            cfg.pin_mosi = 3;               // SDA / MOSI -> GPIO 3
            cfg.pin_miso = -1;              // Не используется
            cfg.pin_dc   = 0;               // DC -> GPIO 0

            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }

        { // Настройка матрицы экрана 240x240
            auto cfg = _panel_instance.config();
            cfg.pin_cs           = 10;      // CS -> GPIO 10
            cfg.pin_rst          = 1;       // RES / RST -> GPIO 1
            cfg.pin_busy         = -1;

            cfg.panel_width      = 240;
            cfg.panel_height     = 240;
            cfg.offset_x         = 0;
            cfg.offset_y         = 0;
            cfg.offset_rotation  = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits  = 1;
            cfg.readable         = false;
            cfg.invert           = true;    // Для IPS-матриц GC9A01 инверсия должна быть true
            cfg.rgb_order        = false;
            cfg.dlen_16bit       = false;
            cfg.bus_shared       = false;

            _panel_instance.config(cfg);
        }

        { // Настройка ШИМ-подсветки (для ночного приглушения яркости)
            auto cfg = _light_instance.config();
            cfg.pin_bl      = 5;            // BLK -> GPIO 5
            cfg.invert      = false;
            cfg.freq        = 44100;
            cfg.pwm_channel = 0;

            _light_instance.config(cfg);
            _panel_instance.setLight(&_light_instance);
        }

        setPanel(&_panel_instance);
    }
};

/* Глобальный объект экрана и буферы LVGL */
static LGFX tft;
static constexpr uint32_t SCREEN_WIDTH  = 240;
static constexpr uint32_t SCREEN_HEIGHT = 240;
static constexpr uint32_t BUFFER_LINES  = 20; // Буфер на 20 строк (~9.6 КБ RAM)

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[SCREEN_WIDTH * BUFFER_LINES];

/* Callback-функция, через которую LVGL отправляет готовые пиксели на экран */
static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.writePixels((lgfx::rgb565_t *)&color_p->full, w * h);
    tft.endWrite();

    lv_disp_flush_ready(disp);
}

/* Функция инициализации экрана и LVGL (вызывается в setup()) */
inline void initDisplay() {
    tft.init();
    tft.setRotation(0);       // При необходимости повернуть на 90/180/270 градусов (0..3)
    tft.setBrightness(200);   // Яркость подсветки 0..255

    lv_init();
    lv_disp_draw_buf_init(&draw_buf, buf1, nullptr, SCREEN_WIDTH * BUFFER_LINES);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = SCREEN_WIDTH;
    disp_drv.ver_res  = SCREEN_HEIGHT;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
}
