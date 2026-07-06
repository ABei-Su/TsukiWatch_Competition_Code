#include "diagnostics.h"
#include "at24cxx.h"
#include "lis2dw12.h"
#include "max3010x.h"
#include "secure_nfc_power.h"
#include <string.h>

static TsukiDiagReport s_report;

void Diagnostics_Init(void)
{
    memset(&s_report, 0, sizeof(s_report));
    s_report.mcu_ok = true;
}

const TsukiDiagReport *Diagnostics_Report(void)
{
    return &s_report;
}

void Diagnostics_RunQuick(bool ble_connected)
{
    s_report.mcu_ok = true;
    s_report.lis2dw12_ok = (Lis2dw12_Init() == TSUKI_OK);
    s_report.max3010x_ok = (Max3010x_Init() == TSUKI_OK);
    s_report.stsafe_ok = (Stsafe_Init() == TSUKI_OK);
    s_report.st25dv_ok = (St25dv_Init() == TSUKI_OK);
    s_report.bq25186_ok = (Bq25186_Init() == TSUKI_OK);
    s_report.eeprom_ok = (At24cxx_Init() == TSUKI_OK);
    s_report.display_ok = true;
    s_report.touch_ok = true;
    s_report.ble_ok = ble_connected;
    s_report.error_flags = 0;
    if (!s_report.lis2dw12_ok) s_report.error_flags |= 0x0001u;
    if (!s_report.max3010x_ok) s_report.error_flags |= 0x0002u;
    if (!s_report.stsafe_ok) s_report.error_flags |= 0x0004u;
    if (!s_report.st25dv_ok) s_report.error_flags |= 0x0008u;
    if (!s_report.bq25186_ok) s_report.error_flags |= 0x0010u;
    if (!s_report.eeprom_ok) s_report.error_flags |= 0x0020u;
    if (!s_report.ble_ok) s_report.error_flags |= 0x0040u;
}

uint16_t Diagnostics_Pack(uint8_t *out, uint16_t out_len)
{
    if (!out || out_len < 12u) return 0;
    out[0] = s_report.mcu_ok;
    out[1] = s_report.lis2dw12_ok;
    out[2] = s_report.max3010x_ok;
    out[3] = s_report.stsafe_ok;
    out[4] = s_report.st25dv_ok;
    out[5] = s_report.bq25186_ok;
    out[6] = s_report.eeprom_ok;
    out[7] = s_report.display_ok;
    out[8] = s_report.touch_ok;
    out[9] = s_report.ble_ok;
    out[10] = (uint8_t)s_report.error_flags;
    out[11] = (uint8_t)(s_report.error_flags >> 8);
    return 12u;
}