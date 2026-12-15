#include "Config.h"
#include "mod_leds.h"
#include "mod_input.h"
#include "mod_outputs.h"
#include "mod_tm.h"
#include "mod_eeprom.h"

#include <SoftwareSerial.h>
#include "mod_sim800.h"


static bool tmprog = false;

InputEventData evt;
TmEvent etm;
TmStatus tms;

// String g_imei;

SoftwareSerial simSerial(2, 3);   // D2 = RX (к TX модуля), D3 = TX (к RX модуля)
ModSIM800 sim(simSerial, 5);      // RESET модуля -> D5
const char* APN     = "internet";                  // у вашего оператора свой
const char* SERVER  = "http://api.redut-cb.ru:8080/ords/myurl/newalm/Hi";
// Состояния автомата
enum PKPState {
  PKP_DISARMED,      // Снято с охраны 
  PKP_ARMED_PENDING,//зАДЕРЖКА ПОСТАНОВКИ ПОД ОХРАНУ
  PKP_ARMED,         // На охране 
  PKP_ALARM_PENDING,         // ЗАДЕРЖКА ТревогИ 
  PKP_ALARM,         // Тревога 
  PKP_DISARM_PENDING // Ожидание подтверждения снятия (ключ приложен, но ждём проверки/логики)
};

 static PKPState g_state = PKP_ARMED;
void Statusled(){
  if (g_state!=PKP_DISARMED){
    digitalWrite(Statusled_pin,LOW );
  } else {
     digitalWrite(Statusled_pin,HIGH );
  }

}



void setup() {
  // pinMode(Statusled_pin, OUTPUT);
  // StartEEprogram_test();
  // Serial.begin(9600);
  // leds_init();
  // inputs_init();
  // outputs_init();
  // tm_init();
  // // инициализация других модулей

  
  // if (tmprog){
  //    digitalWrite(Statusled_pin,HIGH );
  //    Serial.println("TM Writing mode");
  //    eeTM_Reset();
  //    Serial.println("Clear eeprom");
  //     digitalWrite(Statusled_pin,LOW );
  //     Serial.println("Wait key.....");
  // }else{
  //   uint8_t q=keys_count();
  //   Serial.println("TM WНайдено "+String(q)+" ключа");
  //   for (uint8_t w = 0; w < q; ++w) {
  //     Serial.println("TM ключ "+String(w+1));
  //     uint64_t id= key_read(w); 
  //     for (int i = 15; i >= 0; --i) {
  //             uint8_t d = (id >> (i * 4)) & 0xF;
  //             Serial.write(d < 10 ? '0' + d : 'A' + d - 10);
  //         }
  //     Serial.println(' ');
  //   }
  // }
 
    Serial.begin(9600);
    simSerial.begin(9600);
    Serial.println(F("=== SIM800: пошаговая инициализация ==="));

    SIM800Stage st = sim.init(true);   // true = печатать отчёт по этапам

    if (st != SIM_OK) {
        Serial.print(F("СБОЙ НА ЭТАПЕ "));
        Serial.print((int8_t)st);
        Serial.print(F(": "));
        Serial.println(sim.stageName(st));
        while (true);                  // встаём — дальше нет смысла
    }

    Serial.println(F("=== Инициализация успешна ==="));
    Serial.print(F("Оператор:    ")); Serial.println(sim.operatorName());
    Serial.print(F("Сигнал:      ")); Serial.print(sim.signalDBM()); Serial.println(F(" dBm"));
    if (!sim.gprsInit(APN)) {
        Serial.println(F("GPRS not connected"));
        while (true);
    }
    Serial.println(F("GPRS OK"));
}


void loop() { 

    Serial.print(F("CREG=")); Serial.print(sim.registration());
    Serial.print(F("  DBM=")); Serial.print(sim.signalDBM()); Serial.println(F(" dBm"));
    String body = "{\"imei\":\"" + String(gimei)+"\",\"dbm\":" + String(gdbm) + "}";
    Serial.println(String(F("POST: ")) + body);
    String url = String(SERVER) ;//+ F("i");
    int code = sim.httpPost(url, body);
    if (code == 200) {
        Serial.println(F("Отправлено OK"));
    } else {
        Serial.println(String(F("HTTP код: ")) + code);
    }
}
//   unsigned long now = millis();
    
//   TmStatus st = tm_handle(millis());
//   digitalWrite(Statusled_pin, st.state ? LOW : HIGH);
//   if (st.mode == 0) {
//     TmResult r = tm_read(); 
//     if (tmprog){
//                 digitalWrite(Statusled_pin,HIGH );
//                 if (r.event==TmEvent::TM_READ_OK){
//                     Serial.println("Key");
//                     Serial.print("0x");
//                     for (int i = 15; i >= 0; --i) {
//                        uint8_t d = (r.id >> (i * 4)) & 0xF;
//                        Serial.write(d < 10 ? '0' + d : 'A' + d - 10);
//                    }
//                     Serial.println(' ');
//                if (keys_add(r.id)) {
//                    Serial.println("Add key");
//                  }
//                   digitalWrite(Statusled_pin,LOW );
//                 }
//     }else{
// if (r.event == TM_READ_OK) {
//         Serial.println("Key");
//          Serial.print("0x");
//       for (int i = 15; i >= 0; --i) {
//           uint8_t d = (r.id >> (i * 4)) & 0xF;
//           Serial.write(d < 10 ? '0' + d : 'A' + d - 10);
//           }
//        Serial.println(' ');
//         Serial.println(String(r.authorized));
       
//     };
//     };
//   };
//  }





  // ... другие handle-функции ...
//Statusled();
//  if (inputs_handle(evt)) {
//    if (g_state==PKP_DISARMED){
//      if (evt.type==InputEventData::EV_ZONE_RESTORE){
//       ledON(evt.zoneId);
//      };
//      if (evt.type==InputEventData::EV_ZONE_TRIGGER){
//       ledOFF(evt.zoneId);
//      };
//    }else{
//      if (evt.type==InputEventData::EV_ZONE_RESTORE){
//        ledON(evt.zoneId);
//      };
//      if (evt.type==InputEventData::EV_ZONE_TRIGGER){
//       ledblinkON(evt.zoneId);
//      };
//    };
//   }




  // leds_handle();
  // outputs_handle(now);

  //  Serial.println(st.state);

  // }


//  tms=tm_handle(now);
//   if (tm.event==TmEvent::TM_READ_OK){
//        Serial.println("Key");
//          Serial.print("0x");
//       for (int i = 15; i >= 0; --i) {
//           uint8_t d = (tm.id >> (i * 4)) & 0xF;
//           Serial.write(d < 10 ? '0' + d : 'A' + d - 10);
//           }
//        Serial.println(' ');
//      }; 
//     //    if (tm.event==TmEvent::TM_BOUNCE_WAIT){
    //    Serial.println("TM_BOUNCE_WAIT");
    //     Serial.println(tm.ts);
    //  }; 
// 

//   while (countEvents() > 0) {
//     Event e = popEvent();
//     handleLogic(e);
//   }





// }
