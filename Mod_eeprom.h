#ifndef MOD_EEPROM_H
#define MOD_PROM_H

#include <Arduino.h>
#include <EEPROM.h>

//////adresses/////////////////////////
static const uint16_t TMMODE_ADDR =100;  //0-TM mode 1-NC mode 2-NO mode  3-Pulse mode
static const uint16_t TMKEYS_EEPROM_ADDR =101;


static const uint16_t TMKEYS_MAX  =       16;


static const uint64_t EMPTY_KEY = 0xFFFFFFFFFFFFFFFFULL;
void StartEEprogram_test();



uint8_t TMloadMode() ;
void eeTM_Reset();
bool keys_add(uint64_t id);
uint64_t key_read(uint8_t idx);
uint8_t keys_count();
bool keys_check(uint64_t id);

#endif
