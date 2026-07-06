#ifndef LIS2DW12_H
#define LIS2DW12_H

#include "tsuki_types.h"

TsukiStatus Lis2dw12_Init(void);
TsukiStatus Lis2dw12_ReadAccel(TsukiAccelSample *sample);
TsukiStatus Lis2dw12_SetLowPower(bool enable);

#endif

