#include "mod_eeprom.h"
#include <Arduino.h>
#include <EEPROM.h>

void StartEEprogram_test(){
  if (TMloadMode()!=0){EEPROM.put(TMMODE_ADDR, 0);}
  
}



uint8_t TMloadMode() {
  uint8_t m;
  //По дефаулту режим ключа
  m=0;
  EEPROM.get(TMMODE_ADDR, m);
  if (m > 3) m = 0;
  return m;
}

void eeTM_Reset(){
  for (uint8_t i = 0; i < TMKEYS_MAX; ++i) {
    EEPROM.put(TMKEYS_EEPROM_ADDR + i * sizeof(uint64_t), EMPTY_KEY);
  }
};

bool keys_add(uint64_t id) {
  if (id == 0 || id == EMPTY_KEY) return false;

  for (uint8_t i = 0; i < TMKEYS_MAX; ++i) {
    uint64_t slot = key_read(i);

    if (slot == id)        return true;  // уже записан — не дублируем
    if (slot == EMPTY_KEY) {            // конец списка — пишем сюда
      EEPROM.put(TMKEYS_EEPROM_ADDR + i * sizeof(uint64_t), id);
      return true;
    }
  }
  return false;  // все 16 заняты
}

uint64_t key_read(uint8_t idx) {
  uint64_t val = 0;
  EEPROM.get(TMKEYS_EEPROM_ADDR + idx * sizeof(uint64_t), val);
  return val;
}

uint8_t keys_count() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < TMKEYS_MAX; ++i) {
    if (key_read(i) == EMPTY_KEY) break;
    ++n;
  }
  return n;
}

bool keys_check(uint64_t id) {
  if (id == 0 || id == EMPTY_KEY) return false;

  for (uint8_t i = 0; i < TMKEYS_MAX; ++i) {
    uint64_t slot = key_read(i);

    if (slot == EMPTY_KEY) break;   // упёрлись в конец списка — ключа нет
    if (slot == id)        return true;  // найден
  }
  return false;
}