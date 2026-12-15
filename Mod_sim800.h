#ifndef MOD_SIM800_H
#define MOD_SIM800_H

#include <Arduino.h>
#include <SoftwareSerial.h>

extern  String gimei;
extern  int gdbm;
extern  int grssi;
// Коды этапов инициализации
enum SIM800Stage : int8_t {
    SIM_OK              = 0,   // всё прошло
    SIM_ERR_RESET       = -1,  // нет связи после ресета (AT не отвечает)
    SIM_ERR_CPIN        = -2,  // SIM не готова (нет SIM, PIN, плохой контакт)
    SIM_ERR_CREG        = -3,  // не зарегистрировался в сети за отведённое время
    SIM_ERR_UNKNOWN     = -4   // неожиданный ответ модема
};

class ModSIM800 {
public:
    ModSIM800(SoftwareSerial& s, uint8_t rstPin)
        : _s(s), _rst(rstPin) {}

    SIM800Stage init(bool verbose = true);   // инициализация с отчётом по этапам
    String      stageName(SIM800Stage st);   // текстовое описание этапа

    String sendAT(const String& cmd, uint32_t timeout = 1000);

    void imei();
    String operatorName();
    int    signalDBM();
    int    registration();
    bool restartModem();
    // bool   isRegistered();
    bool gprsInit(const String& apn,
                  const String& user = "",
                  const String& pass = "");
    // POST JSON. Возвращает HTTP-код ответа (200, 404...) или -1 при сбое
    int  httpPost(const String& url, const String& jsonBody);
private:
    SoftwareSerial& _s;
    uint8_t _rst;
    String _lastResp;
    bool   _verbose;

    void   _log(const String& s);
    String _firstDigits(uint8_t len);
        bool _httpOpen();
    void _httpClose();
};

#endif
