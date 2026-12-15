#ifndef MOD_INPUT_H
#define MOD_INPUT_H

#include <Arduino.h>

constexpr uint16_t RES_WINDOW_LOW = 370;
constexpr uint16_t RES_WINDOW_HIGH = 470;
constexpr uint16_t RES_WINDOW = 1000;

struct InputEventData {
  enum { EV_NONE, EV_ZONE_TRIGGER, EV_ZONE_RESTORE } type;
  int zoneId;
  uint32_t timestamp;
  uint32_t val;
};

void inputs_init();
bool inputs_handle(InputEventData &outEvent);

#endif
