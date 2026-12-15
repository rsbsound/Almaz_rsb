#include "Config.h"
#include "mod_leds.h"


// Целевое состояние всех светодиодов (1 бит = 1 светодиод)
static uint8_t targetLEDState = 0;

// Что реально записано в регистр (для оптимизации записи)
static uint8_t lastWrittenState = 0xFF; // начальное «неизвестное»

// Внутренние данные для моргания
static unsigned long blinkTimer[LED_COUNT] = {0};      // время последнего переключения
static bool blinkActive[LED_COUNT] = {false};          // флаг: моргает ли сейчас
static unsigned long blinkPeriod[LED_COUNT] = {0};     // период моргания для каждого
static bool blinkCurrentState[LED_COUNT] = {false};   // текущее логическое состояние при моргании

void leds_init() {
  pinMode(PIN_SR_DATA, OUTPUT);
  pinMode(PIN_SR_CLK, OUTPUT);
  pinMode(PIN_SR_LATCH, OUTPUT);
  pinMode(PIN_SR_EN, OUTPUT);

  // Принудительно записать начальное состояние, чтобы не было «мусора» на 
  digitalWrite(PIN_SR_EN, LOW);
  digitalWrite(PIN_SR_LATCH, LOW);
  shiftOut(PIN_SR_DATA, PIN_SR_CLK, MSBFIRST, targetLEDState);
  digitalWrite(PIN_SR_LATCH, HIGH);
  lastWrittenState = targetLEDState;
}

void ledOFF(int led){
switch (led) {
        case 1: leds_set(LED1, false);  break;
        case 2: leds_set(LED2, false);  break;
        case 3: leds_set(LED3, false);  break;
        case 4: leds_set(LED4, false);  break;
        case 5: leds_set(LED5, false);  break;
        case 6: leds_set(LED6, false);  break;
        case 7: leds_set(LED7, false);  break;
        };

};
void ledON(int led){
 switch (led) {
        case 1: leds_set(LED1, true);  break;
        case 2: leds_set(LED2, true);  break;
        case 3: leds_set(LED3, true); break;
        case 4: leds_set(LED4, true);  break;
        case 5: leds_set(LED5, true);  break;
        case 6: leds_set(LED6, true);  break;
        case 7: leds_set(LED7, true);  break;
        }
};
void leds_off() {
  // Сбрасываем моргание для всех светодиодов
  for (int i = 0; i < LED_COUNT; i++) { 
  blinkActive[i] = false;
  blinkTimer[i] = 0;
  blinkPeriod[i] = 0;
  }
  targetLEDState=0b00000000;

}
void leds_set(LedId id, bool state) {
  if (id >= LED_COUNT) return;

  // Сбрасываем моргание для этого светодиода
 
  blinkActive[id] = false;
  blinkTimer[id] = 0;
  blinkPeriod[id] = 0;

  if (state) {
    bitSet(targetLEDState, id);
  } else {
    bitClear(targetLEDState, id);
  }
  // Состояние изменилось — запись в регистр произойдёт в leds_handle()
}
void ledblinkON(int led){
switch (led) {
       case 1: leds_start_blink(LED1, 500); break;
       case 2: leds_start_blink(LED2, 500); break;
       case 3: leds_start_blink(LED3, 500); break;
       case 4: leds_start_blink(LED4, 500); break;
       case 5: leds_start_blink(LED5, 500); break;
       case 6: leds_start_blink(LED6, 500); break;
       case 7: leds_start_blink(LED7, 500); break;
      };
};





void leds_start_blink(LedId id, unsigned long periodMs) {
  if (id >= LED_COUNT || periodMs == 0) return;

  blinkActive[id] = true;
  blinkPeriod[id] = periodMs;
  blinkTimer[id] = millis();
  blinkCurrentState[id] = true; // начинаем с ВКЛ

  bitSet(targetLEDState, id);   // сразу включаем
  // Запись в регистр — в leds_handle()
}

void leds_stop_blink(LedId id, bool finalState) {
  if (id >= LED_COUNT) return;

  blinkActive[id] = false;
  blinkTimer[id] = 0;

  if (finalState) {
    bitSet(targetLEDState, id);
  } else {
    bitClear(targetLEDState, id);
  }
}

void leds_handle() {
  unsigned long now = millis();

  // 1. Обработка моргания
  for (int i = 0; i < LED_COUNT; i++) {
    if (blinkActive[i]) {
      unsigned long halfPeriod = blinkPeriod[i] / 2;
      if (now - blinkTimer[i] >= halfPeriod) {
        blinkTimer[i] = now;
        blinkCurrentState[i] = !blinkCurrentState[i];

        // Обновляем целевой бит
        bitWrite(targetLEDState, i, blinkCurrentState[i] ? 1 : 0);
      }
    }
  }

  // 2. Запись в регистр только если состояние реально изменилось
  if (targetLEDState != lastWrittenState) {
    digitalWrite(PIN_SR_LATCH, LOW);
    shiftOut(PIN_SR_DATA, PIN_SR_CLK, MSBFIRST, targetLEDState);
    digitalWrite(PIN_SR_LATCH, HIGH);

    lastWrittenState = targetLEDState;
  }
}
