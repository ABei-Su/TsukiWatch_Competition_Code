#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include "tsuki_types.h"

void PowerManager_Init(void);
void PowerManager_Update(TsukiDeviceStatus *status);
void PowerManager_SleepIfAllowed(const TsukiDeviceStatus *status);

#endif

