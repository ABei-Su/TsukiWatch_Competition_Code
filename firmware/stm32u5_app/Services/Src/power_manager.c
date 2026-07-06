#include "power_manager.h"
#include "hal_port.h"
#include "secure_nfc_power.h"
#include "tsuki_config.h"

void PowerManager_Init(void)
{
    (void)Bq25186_Init();
}

void PowerManager_Update(TsukiDeviceStatus *status)
{
    if (!status) return;
    status->uptime_ms = TsukiHal_Millis();
    int16_t mv = 0;
    uint8_t pct = 0;
    if (Bq25186_ReadBattery(&mv, &pct) == TSUKI_OK) {
        status->battery_mv = mv;
        status->battery_percent = pct;
    }
}

void PowerManager_SleepIfAllowed(const TsukiDeviceStatus *status)
{
    if (!status) return;
    if (status->mode == TSUKI_MODE_LOW_POWER || status->mode == TSUKI_MODE_OFFLINE_CACHE) {
        TsukiHal_EnterStop2(TSUKI_SAMPLE_PERIOD_MS);
    }
}

