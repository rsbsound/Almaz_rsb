#include "mod_input.h"
#include "Config.h"

static uint8_t g_state[ZONE_COUNT] = {0};
static unsigned long g_timer[ZONE_COUNT] = {0};

static const unsigned long DEBOUNCE_MS = 200;
static const unsigned long POLL_INTERVAL_MS = 10;
static unsigned long g_lastPoll = 0;

void inputs_init() {
  for (int i = 0; i < ZONE_COUNT; i++) {
    pinMode(CH_pin[i], INPUT);
    g_state[i] = 0;
    g_timer[i] = millis();
  }
  g_lastPoll = millis();
}

static bool emitEvent(InputEventData &evt, int idx, uint8_t newState, unsigned long now, uint32_t val) {
  if (newState == g_state[idx]) {
   
    g_timer[idx] = now;
    return false;
  }
  if (now - g_timer[idx] < DEBOUNCE_MS) {
    return false;
  }
  
  g_timer[idx] = now;
  g_state[idx] = newState;
  evt.type = (newState == 1) ? InputEventData::EV_ZONE_TRIGGER
                             : InputEventData::EV_ZONE_RESTORE;
  //  Serial.println(newState);          
  //   Serial.println(evt.type);                 
  evt.zoneId = idx;
  evt.timestamp = now;
  evt.val = val;
  return true;
}

bool inputs_handle(InputEventData &outEvent) {
  unsigned long now = millis();
  if (now - g_lastPoll < POLL_INTERVAL_MS) {
    return false;
  }
  g_lastPoll = now;

  bool eventGenerated = false;

  // NC зоны: проверяем бит в маске
  for (int i = 1; i < ZONE_COUNT+1; i++) {
    if (!(CH_isNC_mask & (1 << i))) continue;
    uint16_t adc = analogRead(CH_pin[i]);  
    uint8_t newState = (adc >= RES_WINDOW) ? 1 : 0;
     
    if (emitEvent(outEvent, i, newState, now, adc)) eventGenerated = true;
  }

  // NO зоны
  for (int i = 1; i < ZONE_COUNT+1; i++) {
    if (!(CH_isNO_mask & (1 << i))) continue;
    uint16_t adc = analogRead(CH_pin[i]);  
    uint8_t newState = (adc >= RES_WINDOW) ? 0 : 1;
    if (emitEvent(outEvent, i, newState, now, adc)) eventGenerated = true;
  }

  //RESIST зоны
  for (int i = 1; i < ZONE_COUNT+1; i++) {
    if (!(CH_isResist_mask & (1 << i))) continue;

    uint16_t adc = analogRead(CH_pin[i]);

    if (adc >= RES_WINDOW_LOW && adc <= RES_WINDOW_HIGH) {
      if (emitEvent(outEvent, i, 0, now, adc)) eventGenerated = true;
    } else {
      if (emitEvent(outEvent, i, 1, now, adc)) eventGenerated = true;
    }
  }

  return eventGenerated;
}
