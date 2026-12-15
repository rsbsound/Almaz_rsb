#include "mod_tm.h"
#include "mod_eeprom.h"
#include "Config.h"
#include <EEPROM.h>

static OneWire ow(TM_PIN);

// static const uint64_t EMPTY_KEY = 0xFFFFFFFFFFFFFFFFULL;

// #define KEYS_MAX         16
// #define KEYS_EEPROM_ADDR 101
#define TM_MODE_TM    0
#define TM_MODE_NC    1
#define TM_MODE_NO    2
#define TM_MODE_PULSE 3

uint8_t g_mode = TM_MODE_TM;
// --- новое: дребезг входа для режимов 1-3 ---
static bool g_raw = HIGH;
static bool g_stable = HIGH;
static unsigned long g_rawChangeTs = 0;
static bool g_pressed = false;   // фаза импульса в режиме 3

// --- новое: статус ---
static bool g_state = false;
static unsigned long g_stateTs = 0;


static bool g_keyPresent = false;
static uint64_t g_lastKeyId = 0;
static unsigned long g_debounceStart = 0;
static const unsigned long DEBOUNCE_HOLD_MS = 300;

static TmResult g_result = {TM_NONE, 0, 0};

void tm_init() {
  g_mode = TMloadMode();
  pinMode(TM_PIN, INPUT_PULLUP);
  g_keyPresent = false;
  g_lastKeyId = 0;
  g_debounceStart = 0;
  g_result = {TM_NONE, 0, 0};

   // новое: вход и статус
  g_raw = g_stable = digitalRead(TM_PIN);
  g_rawChangeTs = millis();
  g_pressed = false;

  if (g_mode == TM_MODE_NC)      g_state = (g_stable == LOW);
  else if (g_mode == TM_MODE_NO) g_state = (g_stable == HIGH);
  else                           g_state = false;
  g_stateTs = millis();
}

TmStatus  tm_handle(unsigned long now) {
  // ---------- РЕЖИМЫ 1 и 2: уровень = состояние ----------
  if (g_mode == TM_MODE_NC || g_mode == TM_MODE_NO) {
    bool level = pinStable(now);
    setState(g_mode == TM_MODE_NC ? (level == LOW) : (level == HIGH), now);
  }

   // ---------- РЕЖИМ 3: полный цикл замкнуто -> разомкнуто ----------
  else if (g_mode == TM_MODE_PULSE) {
    bool level = pinStable(now);
    if (!g_pressed && level == LOW) {
      g_pressed = true;          // сомкнулось (дождались дребезга)
    } else if (g_pressed && level == HIGH) {
      g_pressed = false;         // разомкнулось (дождались дребезга)
      setState(!g_state, now);   // полный цикл -> меняем статус
    }
  }

  // ---------- РЕЖИМ 0: ваш код без изменений ----------
  else {
   uint8_t buf[8];
    ow.reset_search();
    int r = ow.search(buf);
    bool isKeyPresent = (r != 0);

    if (isKeyPresent) {
      g_debounceStart = 0;

      uint8_t crc = OneWire::crc8(buf, 7);
      if (buf[7] != crc) {
        g_result.event = TM_CRC_ERROR;
        g_result.id = 0;
        g_result.ts = now;
        g_result.authorized = false;
        g_keyPresent = true;
      } else {
        uint64_t keyId = 0;
        for (int i = 0; i < 8; ++i) {
          keyId |= ((uint64_t)buf[i]) << (i * 8);
        }

        if (keyId == g_lastKeyId) {
          g_result.event = TM_NONE;
          g_result.id = keyId;
          g_result.ts = now;
          g_result.authorized = keys_check(keyId);
          g_keyPresent = true;
        } else {
          g_lastKeyId = keyId;
          g_result.event = TM_READ_OK;
          g_result.id = keyId;
          g_result.ts = now;
          g_result.authorized = keys_check(keyId);
          g_keyPresent = true;

          if (g_result.authorized) setState(!g_state, now); // свой ключ -> статус
        }
      }
    } else {
      if (g_keyPresent) {
        if (g_debounceStart == 0) {
          g_debounceStart = now;
        }
        if (now - g_debounceStart < DEBOUNCE_HOLD_MS) {
          g_result.event = TM_BOUNCE_WAIT;
          g_result.id = g_lastKeyId;
          g_result.ts = now;
          g_result.authorized = false;
          // g_keyPresent НЕ сбрасываем
          return tm_status();
        }
        g_debounceStart = 0;
        g_lastKeyId = 0;
        g_keyPresent = false;
      }
      g_result.event = TM_NO_DEVICE;
      g_result.id = 0;
      g_result.ts = now;
      g_result.authorized = false;
    }
  }

  return tm_status();

}
TmStatus tm_status() {
  TmStatus s;
  s.mode = g_mode;
  s.state = g_state;
  s.ts = g_stateTs;
  return s;
}
TmResult tm_read() {
  return g_result;
}
static void setState(bool s, unsigned long now) {
  if (s == g_state) return;
  g_state = s;
  g_stateTs = now;
}

// новое: антидребезг уровня
static bool pinStable(unsigned long now) {
  bool raw = digitalRead(TM_PIN);
  if (raw != g_raw) {
    g_raw = raw;
    g_rawChangeTs = now;
  } else if (g_stable != raw && (now - g_rawChangeTs >= DEBOUNCE_HOLD_MS)) {
    g_stable = raw;
  }
  return g_stable;
}








