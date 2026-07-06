#ifndef CACHE_LOG_H
#define CACHE_LOG_H

#include "tsuki_types.h"
#include <stdbool.h>

void CacheLog_Init(void);
TsukiStatus CacheLog_Push(const TsukiSensorFrame *frame);
bool CacheLog_HasPending(void);
TsukiStatus CacheLog_Pop(TsukiSensorFrame *frame);
void CacheLog_Clear(void);

#endif

