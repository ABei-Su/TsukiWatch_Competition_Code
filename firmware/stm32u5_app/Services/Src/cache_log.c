#include "cache_log.h"
#include "tsuki_config.h"
#include <string.h>

static TsukiSensorFrame s_ring[TSUKI_CACHE_RECORDS];
static uint16_t s_head;
static uint16_t s_tail;
static uint16_t s_count;

void CacheLog_Init(void)
{
    s_head = 0;
    s_tail = 0;
    s_count = 0;
    memset(s_ring, 0, sizeof(s_ring));
}

TsukiStatus CacheLog_Push(const TsukiSensorFrame *frame)
{
    if (!frame) return TSUKI_E_BAD_ARG;
    s_ring[s_head] = *frame;
    s_head = (uint16_t)((s_head + 1u) % TSUKI_CACHE_RECORDS);
    if (s_count < TSUKI_CACHE_RECORDS) {
        s_count++;
    } else {
        s_tail = (uint16_t)((s_tail + 1u) % TSUKI_CACHE_RECORDS);
    }
    return TSUKI_OK;
}

bool CacheLog_HasPending(void)
{
    return s_count > 0u;
}

TsukiStatus CacheLog_Pop(TsukiSensorFrame *frame)
{
    if (!frame) return TSUKI_E_BAD_ARG;
    if (s_count == 0u) return TSUKI_E_NOT_READY;
    *frame = s_ring[s_tail];
    s_tail = (uint16_t)((s_tail + 1u) % TSUKI_CACHE_RECORDS);
    s_count--;
    return TSUKI_OK;
}

void CacheLog_Clear(void)
{
    s_head = 0;
    s_tail = 0;
    s_count = 0;
}

