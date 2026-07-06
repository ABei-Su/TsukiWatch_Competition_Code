#ifndef MAX3010X_H
#define MAX3010X_H

#include "tsuki_types.h"

TsukiStatus Max3010x_Init(void);
TsukiStatus Max3010x_Read(TsukiPpgSample *sample);
TsukiStatus Max3010x_SetLedCurrent(uint8_t red_ma_x10, uint8_t ir_ma_x10, uint8_t green_ma_x10);
TsukiStatus Max3010x_Shutdown(bool enable);

#endif

