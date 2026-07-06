#ifndef TSUKI_APP_H
#define TSUKI_APP_H

#include "tsuki_types.h"

void TsukiApp_Init(void);
void TsukiApp_Task(void);
const TsukiDeviceStatus *TsukiApp_Status(void);

#endif

