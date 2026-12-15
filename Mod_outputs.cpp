#include "mod_outputs.h"
#include "Config.h"

// const int PIN_LAMP  = 10;
// const int PIN_SIREN = 8;
// const int PIN_PCN   = 9;

// --- ПЦН ---
static bool g_pcn_state = false;

// --- Сирена ---
static bool g_siren_active = false;
static bool g_siren_hasTimer = false;
static unsigned long g_siren_until = 0;

// --- Лампа ---
static bool g_lamp_state = false;          // текущее состояние (для мигания)
static bool g_lamp_blinkActive = false;    // мигает ли сейчас
static unsigned long g_lamp_next = 0;      // когда переключиться
static unsigned long g_lamp_period = 0;    // период мигания

void outputs_init() {
  pinMode(PIN_LAMP, OUTPUT);
  pinMode(PIN_SIREN, OUTPUT);
  pinMode(PIN_PCN, OUTPUT);

  digitalWrite(PIN_LAMP, LOW);
  digitalWrite(PIN_SIREN, LOW);
  digitalWrite(PIN_PCN, LOW);

  g_pcn_state = false;
  g_siren_active = false;
  g_siren_hasTimer = false;
  g_lamp_state = false;
  g_lamp_blinkActive = false;
}

// === ПЦН ===
void pcn_set(bool on) {
  g_pcn_state = on;
  digitalWrite(PIN_PCN, on ? HIGH : LOW);
}

// === Сирена: 0 = выкл, >0 = вкл на время ===
void siren_control(unsigned long durationMs) {
  if (durationMs == 0) {
    // Выключить
    g_siren_active = false;
    g_siren_hasTimer = false;
    digitalWrite(PIN_SIREN, LOW);
    return;
  }

  // Включить на время
  g_siren_active = true;
  g_siren_hasTimer = true;
  g_siren_until = millis() + durationMs;
  digitalWrite(PIN_SIREN, HIGH);
}

// === Лампа: 0=выкл, 1=вкл, >=100=мигать с периодом ===
void lamp_control(unsigned long mode) {
  if (mode == 0) {
    // Выключить
    g_lamp_blinkActive = false;
    g_lamp_state = false;
    digitalWrite(PIN_LAMP, LOW);
    return;
  }

  if (mode == 1) {
    // Включить постоянно
    g_lamp_blinkActive = false;
    g_lamp_state = true;
    digitalWrite(PIN_LAMP, HIGH);
    return;
  }

  if (mode >= 100) {
    // Мигать с заданным периодом (мс)
    g_lamp_blinkActive = true;
    g_lamp_period = mode;
    g_lamp_next = millis();
    // состояние переключится в outputs_handle
    return;
  }

  // Любое другое значение считаем как 0 (выкл)
  lamp_control(0);
}

// === Главный цикл (неблокирующий) ===
void outputs_handle(unsigned long now) {
  // Сирена: автовыключение по таймеру
  if (g_siren_active && g_siren_hasTimer && now >= g_siren_until) {
    g_siren_active = false;
    g_siren_hasTimer = false;
    digitalWrite(PIN_SIREN, LOW);
  }

  // Лампа: мигание
  if (g_lamp_blinkActive && now >= g_lamp_next) {
    bool next = !g_lamp_state;
    g_lamp_state = next;
    digitalWrite(PIN_LAMP, next ? HIGH : LOW);
    g_lamp_next += g_lamp_period;
  }
}
