#ifndef MOD_TM_H
#define MOD_TM_H

#include <Arduino.h>
#include <OneWire.h>

// #define TM_PIN 10

enum TmEvent {
  TM_NONE = 0,
  TM_READ_OK,      // ключ прочитан, событие выдано
  TM_NO_DEVICE,    // ключа нет (и мы уже вышли из состояния «был ключ»)
  TM_CRC_ERROR,    // плохой контакт/CRC
  TM_BOUNCE_WAIT   // ждём, пока ключ уберут и пройдёт 500 мс
};
// Статус прибора: что сейчас, когда и в каком режиме
struct TmStatus {
  uint8_t mode;
  bool state;
  unsigned long ts;
};

struct TmResult {
  TmEvent event;
  uint64_t id;
  unsigned long ts;
  bool authorized;   // ключ есть в EEPROM
};

void tm_init();
TmStatus tm_handle(unsigned long now);
TmResult tm_read();  
static bool pinStable(unsigned long now);
TmStatus tm_status();
static void setState(bool s, unsigned long now);

#endif
