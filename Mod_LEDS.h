#ifndef MOD_LEDS_H
#define MOD_LEDS_H

#include <Arduino.h>

// ID светодиодов — так удобнее, чем «магические числа»
enum LedId {
  LED1 = 4,
  LED2 = 5,
  LED3 = 6,
  LED4 = 3,
  LED5 = 2,
  LED6 = 1,
  LED7 = 0,
  // добавь остальные по необходимости
  LED_COUNT = 7
};

// Инициализация модуля (настройка пинов)
void leds_init();

void ledOFF(int led);
void ledON(int led);
void ledblinkON(int led);

// Установить светодиод в фиксированное состояние (ВКЛ/ВЫКЛ)
void leds_off();
// Отменяет моргание для этого светодиода
void leds_set(LedId id, bool state);

// Запустить моргание светодиода с заданным периодом (в мс)
// Например, periodMs = 1000 — мигание 1 раз в секунду
void leds_start_blink(LedId id, unsigned long periodMs);

// Остановить моргание и установить финальное состояние
void leds_stop_blink(LedId id, bool finalState);

// Главный цикл модуля: обрабатывает моргание и пишет в регистр только при изменении
void leds_handle();

#endif // MOD_LEDS_H
