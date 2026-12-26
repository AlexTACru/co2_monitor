#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* ==================== ЦВЕТ И ПАМЯТЬ ==================== */
#define LV_COLOR_DEPTH 16
/* Меняем порядок байт для корректных цветов по шине SPI */
#define LV_COLOR_16_SWAP 1

/* Выделяем 36 КБ под внутренний пул объектов LVGL (оптимально для ESP32-C3 + Wi-Fi) */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (36U * 1024U)

/* ==================== СИСТЕМНЫЕ НАСТРОЙКИ ==================== */
#define LV_DISP_DEF_REFR_PERIOD 30
#define LV_INDEV_DEF_READ_PERIOD 30

/* Используем системный millis() из Arduino вместо ручного вызова lv_tick_inc */
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

#define LV_DPI_DEF 130

/* ==================== ОТРИСОВКА И ШРИФТЫ ==================== */
#define LV_DRAW_COMPLEX 1
#define LV_SHADOW_CACHE_SIZE 0
#define LV_CIRCLE_CACHE_SIZE 4

/* Включаем сглаженные шрифты Montserrat для крупных цифр CO2 и мелких подписей */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_36 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Поддержка кириллицы (если захотите писать «Углекислый газ» или «Влажность») */
#define LV_FONT_FMT_TXT_LARGE 1
#define LV_USE_FONT_COMPRESSED 1

/* ==================== ВИДЖЕТЫ ==================== */
#define LV_USE_ARC        1  /* Круговая шкала по краю экрана */
#define LV_USE_BAR        1  /* Полоски прогресса */
#define LV_USE_LABEL      1  /* Текст и цифры */
#define LV_USE_LINE       1  /* Линии-разделители */
#define LV_USE_CHART      1  /* Мини-график тренда CO2 на экране */
#define LV_USE_IMG        1

/* Отключаем лишние тяжелые виджеты для экономии флеш-памяти и RAM */
#define LV_USE_BTN        0
#define LV_USE_BTNMATRIX  0
#define LV_USE_CANVAS     0
#define LV_USE_CHECKBOX   0
#define LV_USE_DROPDOWN   0
#define LV_USE_ROLLER     0
#define LV_USE_SLIDER     0
#define LV_USE_SWITCH     0
#define LV_USE_TEXTAREA   0
#define LV_USE_TABLE      0
#define LV_USE_ANIMIMG    0
#define LV_USE_CALENDAR   0
#define LV_USE_COLORWHEEL 0
#define LV_USE_IMGBTN     0
#define LV_USE_KEYBOARD   0
#define LV_USE_LED        0
#define LV_USE_LIST       0
#define LV_USE_MENU       0
#define LV_USE_METER      1  /* Спидометр со стрелкой (на случай кастомного циферблата) */
#define LV_USE_MSGBOX     0
#define LV_USE_SPAN       0
#define LV_USE_SPINBOX    0
#define LV_USE_SPINNER    0
#define LV_USE_TABVIEW    0
#define LV_USE_TILEVIEW   0
#define LV_USE_WIN        0

/* ==================== ТЕМЫ И ЛОГИ ==================== */
#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1 /* Темная тема по умолчанию */

#define LV_USE_LOG 0 /* Отключаем логи LVGL для экономии памяти */

#endif /* LV_CONF_H */
