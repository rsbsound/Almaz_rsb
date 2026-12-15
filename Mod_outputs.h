#ifndef MOD_OUTPUTS_H
#define MOD_OUTPUTS_H

#include <Arduino.h>

// ID выходов (для порядка, но в новых функциях мы их не используем напрямую)
enum OutputId {
  OUT_LAMP  = 0,
  OUT_SIREN = 1,
  OUT_PCN   = 2
};

void outputs_init();
void outputs_handle(unsigned long now);

// ПЦН: только вкл/выкл
void pcn_set(bool on);

// Сирена: 
//   durationMs == 0  -> выключить
//   durationMs > 0    -> включить на это время (автовыключение)
//   (опционально можно добавить отдельный force_on без таймера, если нужно)
void siren_control(unsigned long durationMs);

// Лампа:
//   mode == 0      -> выключить
//   mode == 1      -> включить постоянно
//   mode >= 100    -> мигать с периодом = mode (мс)
//   (любое другое значение трактуем как 0)
void lamp_control(unsigned long mode);

#endif
