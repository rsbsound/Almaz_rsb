#include "mod_sim800.h"

// ---------------- низкий уровень ----------------
const char* urlee  = "http://api.redut-cb.ru:8080/ords/myurl/newalm/EE";

 String gimei;
 int gdbm;
 int grssi;


void ModSIM800::_log(const String& s) {
    if (_verbose) Serial.println(s);
}

String ModSIM800::sendAT(const String& cmd, uint32_t timeout) {
    while (_s.available()) _s.read();     // очистить вход
    _lastResp = "";

    _s.println(cmd);

    uint32_t t0 = millis();
    while (millis() - t0 < timeout) {
        while (_s.available()) _lastResp += (char)_s.read();
        if (_lastResp.indexOf("DOWNLOAD") != -1 ||
            _lastResp.indexOf("OK") != -1 ||
            _lastResp.indexOf("ERROR") != -1) break;
    }
    _lastResp.trim();
    return _lastResp;
}


bool ModSIM800::restartModem() {
    // 1. Жив ли модем?
    bool alive = false;
    uint32_t t0 = millis();
    while (millis() - t0 < 2000) {
        if (sendAT("AT", 500).indexOf("OK") != -1) { alive = true; break; }
    }

    if (alive) {
        // 2. Живой: мягкий перезапуск командой
        sendAT("AT+CFUN=1,1", 3000);          // модем сам перезагружается
        Serial.println(F("Мягкий рестарт (CFUN)"));
    } else {
        // 3. Молчит: жёсткий сброс ногой
        Serial.println(F("Модем молчит — жёсткий сброс"));
        pinMode(_rst, OUTPUT);
        digitalWrite(_rst, LOW);
        delay(2000);                            // >105 мс из даташита
        pinMode(_rst, INPUT);                  // отпускаем — дальше внутренняя подтяжка модема
    }

    // 4. В обоих случаях ждём, пока модем отзовётся
    t0 = millis();
    while (millis() - t0 < 20000) {
        if (sendAT("AT", 500).indexOf("OK") != -1) return true;
    }
    return false;   // не ожил даже после резета — дальше питание/железо
}
// ---------------- инициализация ----------------

String ModSIM800::stageName(SIM800Stage st) {
    switch (st) {
        case SIM_OK:        return F("OK: инициализация пройдена");
        case SIM_ERR_RESET: return F("Модем не отвечает на AT после ресета "
                                     "(питание / проводка TX-RX / пин RESET)");
        case SIM_ERR_CPIN:  return F("SIM не готова (не вставлена, плохой контакт, "
                                     "PIN или SIM умерла)");
        case SIM_ERR_CREG:  return F("Не зарегистрирован в сети (нет сигнала, "
                                     "антенна, блокировка оператора)");
        default:            return F("Неизвестная ошибка");
    }
}

SIM800Stage ModSIM800::init(bool verbose) {
    _verbose = verbose;

    // --- Этап 1: ресет ---
    _log(F("[1/4] Ресет модема..."));
// digitalWrite(_rst, LOW);
// pinMode(_rst, OUTPUT);     // настроили и сразу прижали
// delay(2000);
// digitalWrite(_rst, HIGH);
// pinMode(_rst, INPUT);      // отпустили — дальше линия живёт по своей подтяжке

//       delay(10000);
restartModem();
    // --- Этап 2: жив ли модем ---
    _log(F("[2/4] Проверка связи AT..."));
    bool alive = false;
    for (uint8_t i = 0; i < 15 && !alive; i++) {
        String r = sendAT("AT", 600);
        if (r.indexOf("OK") != -1) alive = true;
        else {
          _log(String(F("      попытка ")) + String(i + 1) + F(": нет ответа"));
            delay(400);
        }
    }
    if (!alive) return SIM_ERR_RESET;

    sendAT("ATE0");        // эхо выключить
    sendAT("AT+CMEE=2");   // ошибки текстом — полезно в логах
    _log(F("      модем отвечает"));
     imei(); 
     _log(String(F("IMEI:        "))+String(gimei));
    // --- Этап 3: готовность SIM ---
   _log(F("[3/4] Проверка SIM..."));
bool simReady = false;
String r;
for (uint8_t i = 0; i < 20 && !simReady; i++) {
    r = sendAT("AT+CPIN?", 600);

    if (r.indexOf("READY") != -1) {
        simReady = true;
        break;
    }

    if (r.indexOf("OK") == -1) {
        // Модем вообще не ответил нормально — значит ещё грузится,
        // это не приговор симке, просто ждём дальше
        delay(500);
        continue;
    }

    // Модем ответил OK, но с ошибкой — разбираем код
    if (r.indexOf("+CME ERROR: 14") != -1 ||
        r.indexOf("SIM busy") != -1) {
        // 14 = SIM busy: симка ещё инициализируется, ждём и переспрашиваем
        delay(500);
        continue;
    }

    if (r.indexOf("+CME ERROR") != -1) {
        // Другая CME-ошибка: даём модему ещё пару попыток проснуться,
        // вдруг это тоже временное состояние при загрузке
        static uint8_t cmeSeen = 0;   // лучше счётчик вынести из static — см. ниже
        cmeSeen++;
        if (cmeSeen < 3) { delay(1000); continue; }
        // Настоящая проблема с SIM
        _log(String(F("      ответ: ")) + r);
        return SIM_ERR_CPIN;
    }
}
if (!simReady) {
    _log(String(F("      последний ответ: ")) + r);
    return SIM_ERR_CPIN;
}
_log(F("      SIM готова"));
    // --- Этап 4: регистрация в сети ---
    _log(F("[4/4] Регистрация в сети..."));
    sendAT("AT+COPS=3,0");
    int creg = -1;
    uint32_t t0 = millis();
    while (millis() - t0 < 15000) {
        creg = registration();
        if (creg == 1 || creg == 5) break;
        delay(500);
    }
    if (creg == 1)      _log(F("      зарегистрирован (домашняя сеть)"));
    else if (creg == 5) _log(F("      зарегистрирован (роуминг)"));
    else {
        _log(String(F("      статус CREG=")) + String(creg));
        return SIM_ERR_CREG;
    }

    return SIM_OK;
}

// ---------------- данные ----------------

String ModSIM800::_firstDigits(uint8_t len) {
    const String& r = _lastResp;
    if ((int)r.length() < len) return "";
    for (int i = 0; i <= (int)r.length() - (int)len; i++) {
        bool digits = true;
        for (uint8_t j = 0; j < len; j++)
            if (!isDigit(r[i + j])) { digits = false; break; }
        if (digits) return r.substring(i, i + len);
    }
    return "";
}

void ModSIM800::imei() {
    sendAT("AT+GSN", 800);
    gimei = _firstDigits(15);

}



String ModSIM800::operatorName() {
    for (uint8_t i = 0; i < 3; i++) {
        String r = sendAT("AT+COPS?", 3000);
        int a = r.indexOf('"');
        int b = r.indexOf('"', a + 1);
        if (a != -1 && b != -1) return r.substring(a + 1, b);
        delay(500);
    }
    return "";
}


int ModSIM800::signalDBM() {
    String r = sendAT("AT+CSQ", 800);
    int p = r.indexOf("+CSQ:");
    if (p == -1) return -1;  
    grssi= r.substring(p + 5).toInt();
    if (grssi < 0 || grssi == 99) return -1;
    gdbm=-113 + 2 * grssi;
    return gdbm;
}

int ModSIM800::registration() {
    String r = sendAT("AT+CREG?", 800);
    int p = r.indexOf("+CREG:");
    if (p == -1) return -1;
    int comma = r.indexOf(',', p);
    if (comma == -1) return -1;
    return r.substring(comma + 1).toInt();
}

// bool ModSIM800::isRegistered() {
//     int s = registration();
//     return (s == 1 || s == 5);
// }

bool ModSIM800::gprsInit(const String& apn, const String& user, const String& pass) {
    // bearer 1 = GPRS
    sendAT("AT+SAPBR=3,1,\"CONTYPE\",\"GPRS\"", 2000);
    sendAT("AT+SAPBR=3,1,\"APN\",\"" + apn + "\"", 2000);
    if (user.length()) sendAT("AT+SAPBR=3,1,\"USER\",\"" + user + "\"", 2000);
    if (pass.length()) sendAT("AT+SAPBR=3,1,\"PWD\",\"" + pass + "\"", 2000);

    // Уже открыт? Если нет — открываем (это может занять до 30 с)
    if (sendAT("AT+SAPBR=2,1", 2000).indexOf(",1") != -1) return true;

    sendAT("AT+SAPBR=1,1", 2000);
    for (uint8_t i = 0; i < 20; i++) {
        String r = sendAT("AT+SAPBR=2,1", 2000);
        if (r.indexOf(",1") != -1 && r.indexOf(",4") == -1 &&
            r.indexOf(",3") == -1) return true;   // 1 = подключён
        if (r.indexOf(",3") != -1) {              // 3 = ошибка закрытия, перезапускаем
            sendAT("AT+SAPBR=0,1", 2000);
            sendAT("AT+SAPBR=1,1", 2000);
        }
        delay(1000);
    }
    return false;
}

// ---------------- HTTP POST ----------------

bool ModSIM800::_httpOpen() {
    sendAT("AT+HTTPTERM", 500);          // закрыть, если был открыт — ошибки не страшны
    String r = sendAT("AT+HTTPINIT", 1000);
    if (r.indexOf("OK") == -1) return false;
    sendAT("AT+HTTPPARA=\"CID\",1", 1000);
    return true;
}

void ModSIM800::_httpClose() {
    sendAT("AT+HTTPTERM", 500);
}
// Коды ошибок httpPost:
//  -1 = HTTPINIT не прошёл (HTTP-стек не запустился)
//  -2 = HTTPDATA не дал DOWNLOAD (модем не принимает тело)
//  -3 = нет ответа +HTTPACTION за 15 с
//  -4 = не удалось разобрать код из +HTTPACTION
//  >= 0 = реальный HTTP-код сервера
int ModSIM800::httpPost(const String& url, const String& jsonBody) {
    
    if (!_httpOpen()) {
        _log(String(F("httpPost: сбой на HTTPINIT")));
        return -1;
    }
    sendAT("AT+HTTPPARA=\"URL\",\"" + url + "\"", 1000);
    sendAT("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 1000);


    String r = sendAT("AT+HTTPDATA=" + String(jsonBody.length()) + ",1000", 1000);
    if (r.indexOf("DOWNLOAD") == -1) {
        _log(String(F("httpPost: сбой на HTTPDATA, ответ: ")) + r);
        _httpClose();
        return -2;
    }
    _s.print(jsonBody);
    delay(100);
    // 1) ждём OK на саму команду
    sendAT("AT+HTTPACTION=1", 500);
    // 2) ждём уведомление +HTTPACTION: до 15 секунд
    r = "";
    uint32_t t0 = millis();
    int p=0;
   while (millis() - t0 < 10000) {
    while (_s.available()) r += (char)_s.read();
    p = r.indexOf("+HTTPACTION:");
    if ((p != -1)&& (r.indexOf("\r\n", p) != -1)) break;
    
}
    if (p == -1) {
        _log(String(F("httpPost: уведомления HTTPACTION нет за 15 с, накоплено: ")) + r);
        _httpClose();
        return -3;   // теперь -3 — честное «модем молчал»
    }
// _log(String(F("Ответ: ")) + r);
    int c1 = r.indexOf(',', p);
    int c2 = r.indexOf(',', c1 + 1);
    int code = (c1 != -1 && c2 != -1) ? r.substring(c1 + 1, c2).toInt() : -4;

    String body = sendAT("AT+HTTPREAD=0,300", 2000);
    _log(String(F("Ответ сервера: ")) + body);
    _httpClose();
    return code;
}
// Коды ошибок httpPost:
//  -1 = HTTPINIT не прошёл (HTTP-стек не запустился)
//  -2 = HTTPDATA не дал DOWNLOAD (модем не принимает тело)
//  -3 = нет ответа +HTTPACTION за 15 с
//  -4 = не удалось разобрать код из +HTTPACTION
//  >= 0 = реальный HTTP-код сервера
// int ModSIM800::httpPost_ee() {
//     String body = "{\"imei\":\"" + gimei +
//                   "\",\"CMD\":\"GetEE\"}";
//     String& jsonBody;
//     jsonBody=body;              
//     if (!_httpOpen()) {
//         _log(String(F("httpPost: сбой на HTTPINIT")));
//         return -1;
//     }
//     sendAT("AT+HTTPPARA=\"URL\",\"" + urlee + "\"", 1000);
//     sendAT("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 1000);


//     String r = sendAT("AT+HTTPDATA=" + String(jsonBody.length()) + ",1000", 1000);
//     if (r.indexOf("DOWNLOAD") == -1) {
//         _log(String(F("httpPost: сбой на HTTPDATA, ответ: ")) + r);
//         _httpClose();
//         return -2;
//     }
//     _s.print(jsonBody);
//     delay(100);
//     // 1) ждём OK на саму команду
//     sendAT("AT+HTTPACTION=1", 500);
//     // 2) ждём уведомление +HTTPACTION: до 15 секунд
//     r = "";
//     uint32_t t0 = millis();
//     int p=0;
//    while (millis() - t0 < 10000) {
//     while (_s.available()) r += (char)_s.read();
//     p = r.indexOf("+HTTPACTION:");
//     if ((p != -1)&& (r.indexOf("\r\n", p) != -1)) break;
    
// }
//     if (p == -1) {
//         _log(String(F("httpPost: уведомления HTTPACTION нет за 15 с, накоплено: ")) + r);
//         _httpClose();
//         return -3;   // теперь -3 — честное «модем молчал»
//     }
// _log(String(F("Ответ: ")) + r);
//     int c1 = r.indexOf(',', p);
//     int c2 = r.indexOf(',', c1 + 1);
//     int code = (c1 != -1 && c2 != -1) ? r.substring(c1 + 1, c2).toInt() : -4;

//     String body = sendAT("AT+HTTPREAD=0,300", 2000);
//     _log(String(F("Ответ сервера: ")) + body);
//     _httpClose();
//     return code;
// }


// // --- CRC16 ---
// uint16_t crc16_update(uint16_t crc, uint8_t b) {
//     crc ^= b;
//     for (uint8_t i = 0; i < 8; i++)
//         crc = (crc >> 1) ^ (0xA001 & -(crc & 1));
//     return crc;
// }

// bool fetchFirmware() {
//     // 0. PDP-контекст (если ещё не поднят)
//     if (sendAT("AT+SAPBR=3,1,\"APN\",\"internet\"", 1000).indexOf("OK") == -1)
//         return false;
//     if (sendAT("AT+SAPBR=1,1", 8000).indexOf("OK") == -1)
//         return false;
//     // проверить, что он реально открылся
//     String br = sendAT("AT+SAPBR=2,1", 2000);
//     if (br.indexOf(",1,") == -1) return false;

//     // 1. HTTP-сессия
//     sendAT("AT+HTTPTERM", 500);                  // на случай «уже инициализирован»
//     if (sendAT("AT+HTTPINIT", 2000).indexOf("OK") == -1) return false;
//     sendAT("AT+HTTPPARA=\"CID\",1", 500);
//     sendAT(String("AT+HTTPPARA=\"URL\",\"http://ваш-хост/ords/schema/fw/fw_images/1\""), 500);

//     // 2. GET и сразу длина ответа
//     sendAT("AT+HTTPACTION=0", 500);              // команда уходит быстро
//     String act;
//     uint32_t t0 = millis();
//     while (millis() - t0 < 20000) {              // ждём URC с результатом
//         String line = _s.readStringUntil('\n');
//         if (line.indexOf("+HTTPACTION:") != -1) { act = line; break; }
//     }
//     if (act == "") return false;
//     // +HTTPACTION: 0,200,1026
//     int p1 = act.indexOf(',');
//     int p2 = act.indexOf(',', p1 + 1);
//     int p3 = act.indexOf(',', p2 + 1);
//     int status = act.substring(p1 + 1, p2).toInt();
//     int total  = act.substring(p2 + 1, p3).toInt();
//     if (status != 200) { sendAT("AT+HTTPTERM", 500); return false; }

//     // 3. Читаем тело кусками и пишем в EEPROM
//     uint16_t addr = 0;
//     uint16_t crc  = 0xFFFF;
//     uint8_t  tail[2];
//     while (addr < (uint16_t)total) {
//         int want = min(300, (int)total - (int)addr);

//         String hr = sendAT(String("AT+HTTPREAD=0,") + want, 5000);
//         int h = hr.indexOf("+HTTPREAD:");
//         if (h == -1) break;
//         int n = hr.substring(h + 10, hr.indexOf('\r', h)).toInt();
//         if (n <= 0) break;

//         // после заголовка модем вываливает ровно n байт сырых данных
//         uint8_t buf[300];
//         if (!readN(buf, n, 3000)) { sendAT("AT+HTTPTERM", 500); return false; }

//         for (int i = 0; i < n && addr < (uint16_t)total; i++) {
//             if (addr >= total - 2) {                 // последние 2 байта — это CRC
//                 tail[addr - (total - 2)] = buf[i];
//             } else {
//                 EEPROM.update(addr, buf[i]);
//                 if (EEPROM.read(addr) != buf[i]) {   // ячейка сдохла
//                     sendAT("AT+HTTPTERM", 500);
//                     return false;
//                 }
//             }
//             crc = crc16_update(crc, buf[i]);         // CRC считаем по 1024 байтам
//             addr++;
//         }
//     }

//     // 4. Сверка CRC (обратите внимание: стартовое 0xFFFF, данные без CRC)
//     sendAT("AT+HTTPTERM", 500);
//     sendAT("AT+SAPBR=0,1", 5000);                    // PDP закрываем — экономим
//     uint16_t expect = tail[0] | (tail[1] << 8);
//     if (crc != expect) return false;

//     return true;
// }