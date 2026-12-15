#ifndef Config_H
#define Config_H
#include <Arduino.h>
/////////PIN //////////////////////////////

static const int PIN_SR_CLK  = 6;
static const int PIN_SIREN = 7;
static const int PIN_SR_LATCH = 8;
static const int PIN_LAMP  = 9;
static const int TM_PIN =10;
static const int PIN_PCN   = 11;
static const int PIN_SR_EN = 12;
static const int Statusled_pin =13;
static const int ZONE_COUNT = 8;
static const int CH_pin[ZONE_COUNT] = {00, A2, A1, A0, A7, A5, A4, A6};
static const int PIN_SR_DATA = A3;





//////////////Config Variable//////////////////////
// Конфигурация типов зон — ровно 3 байта
const uint8_t CH_isNC_mask    = 0b11111111; // зоны  — NC
const uint8_t CH_isNO_mask    = 0b00000000; // зона  — NO
const uint8_t CH_isResist_mask = 0b00000000; //зона  — RESIST

// uint16_t object_num = 0;
// unsigned long autotest = 15; //Minute
// uint8_t Sirena_dalay =2; //Minute
// unsigned long SIM_Number =0;




#endif //Config_H