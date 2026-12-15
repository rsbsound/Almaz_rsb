//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Управление светодиодами модуль Mod_LEDS
// leds_set(LED1, true); Включить диод
// leds_set(LED1, false); Выключить диод
// leds_off(); Выключить все диоды
// leds_start_blink(LED4, 500); Моргаем диодом с частотой
// leds_stop_blink(LED4, false); Выключаем моргание и устанавливаем статус



/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Чтение пинов входных модуль mod_input
//InputEventData evt;
//   if (inputs_handle(evt)) {
//     Serial.print(evt.type);
//      Serial.print(' ');
//       Serial.print(evt.zoneId);
//        Serial.print(' ');
//        Serial.print(evt.val);
//        Serial.print(' ');
//         Serial.println(evt.timestamp);
//   }
//  if (evt.type==InputEventData::EV_ZONE_RESTORE){
//       ledON(evt.zoneId);
//      };
//      if (evt.type==InputEventData::EV_ZONE_TRIGGER){
//       ledOFF(evt.zoneId);
//      };




static const uint16_t TMMODE_ADDR =100;  //0-TM mode 1-NC mode 2-NO mode  3-Pulse mode
static const uint16_t TMKEYS_EEPROM_ADDR =101;   // по 228 включительно
