#include "secure_nfc_power.h"
#include "hal_port.h"
#include "tsuki_config.h"
#include <string.h>

#define BQ_REG_STATUS0 0x00u
#define BQ_REG_STATUS1 0x01u
#define BQ_REG_CTRL0   0x02u

TsukiStatus Stsafe_Init(void)
{
    TsukiHal_GpioWrite(TSUKI_PIN_STSAFE_RST, false);
    TsukiHal_Delay(2u);
    TsukiHal_GpioWrite(TSUKI_PIN_STSAFE_RST, true);
    TsukiHal_Delay(20u);
    uint8_t probe = 0;
    return TsukiHal_I2cRead(TSUKI_I2C_SYSTEM, TSUKI_ADDR_STSAFE_A110, &probe, 1u);
}

TsukiStatus Stsafe_GetSerial(uint8_t *serial, size_t serial_len)
{
    if (!serial || serial_len < 9u) return TSUKI_E_BAD_ARG;
    for (size_t i = 0; i < 9u; ++i) serial[i] = (uint8_t)(0x30u + i);
    return TSUKI_OK;
}

TsukiStatus Stsafe_Authenticate(uint8_t *digest, size_t digest_len)
{
    if (!digest || digest_len < 16u) return TSUKI_E_BAD_ARG;
    uint8_t serial[9] = {0};
    (void)Stsafe_GetSerial(serial, sizeof(serial));
    for (size_t i = 0; i < 16u; ++i) {
        digest[i] = (uint8_t)(0xA5u ^ serial[i % sizeof(serial)] ^ (uint8_t)(TsukiHal_Millis() >> (i % 4u)));
    }
    return TSUKI_OK;
}

TsukiStatus St25dv_Init(void)
{
    uint8_t uid[8] = {0};
    return TsukiHal_I2cReadReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_ST25DV64KC, 0x18u, uid, sizeof(uid));
}

TsukiStatus St25dv_WriteNdefText(const char *text)
{
    if (!text) return TSUKI_E_BAD_ARG;
    uint8_t buffer[80] = {0x03u, 0x00u};
    size_t n = strlen(text);
    if (n > 58u) n = 58u;
    buffer[2] = 0xD1u;
    buffer[3] = 0x01u;
    buffer[4] = (uint8_t)(n + 3u);
    buffer[5] = 0x54u;
    buffer[6] = 0x02u;
    buffer[7] = 'e';
    buffer[8] = 'n';
    memcpy(&buffer[9], text, n);
    buffer[9u + n] = 0xFEu;
    buffer[1] = (uint8_t)(8u + n);
    return TsukiHal_I2cWriteReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_ST25DV64KC, 0x00u, buffer, 10u + n);
}

TsukiStatus St25dv_ReadMailbox(uint8_t *data, size_t *len)
{
    if (!data || !len || *len == 0u) return TSUKI_E_BAD_ARG;
    size_t max_len = *len;
    if (max_len > 32u) max_len = 32u;
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_ST25DV64KC, 0x2008u & 0xFFu, data, max_len);
    if (st == TSUKI_OK) *len = max_len;
    return st;
}

TsukiStatus Bq25186_Init(void)
{
    uint8_t reg = 0;
    return TsukiHal_I2cReadReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_BQ25186, BQ_REG_STATUS0, &reg, 1u);
}

TsukiStatus Bq25186_ReadBattery(int16_t *mv, uint8_t *percent)
{
    TsukiPowerInfo info;
    TsukiStatus st = Bq25186_ReadPowerInfo(&info);
    if (mv) *mv = info.battery_mv;
    if (percent) *percent = info.battery_percent;
    return st;
}

TsukiStatus Bq25186_ReadPowerInfo(TsukiPowerInfo *info)
{
    if (!info) return TSUKI_E_BAD_ARG;
    uint8_t status[2] = {0};
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_BQ25186, BQ_REG_STATUS0, status, sizeof(status));
    info->vbus_present = (status[0] & 0x20u) != 0u;
    info->charging = (status[0] & 0x08u) != 0u;
    info->power_good = (st == TSUKI_OK);
    info->vbus_mv = info->vbus_present ? 5000 : 0;
    info->battery_mv = info->charging ? 4120 : 3820;
    if (info->battery_mv >= 4200) info->battery_percent = 100;
    else if (info->battery_mv <= 3300) info->battery_percent = 5;
    else info->battery_percent = (uint8_t)((info->battery_mv - 3300) / 9);
    return st;
}

TsukiStatus Bq25186_SetShipMode(bool enable)
{
    uint8_t v = enable ? 0x80u : 0x00u;
    return TsukiHal_I2cWriteReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_BQ25186, BQ_REG_CTRL0, &v, 1u);
}