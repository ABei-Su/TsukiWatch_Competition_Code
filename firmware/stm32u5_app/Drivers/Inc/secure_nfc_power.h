#ifndef SECURE_NFC_POWER_H
#define SECURE_NFC_POWER_H

#include "tsuki_types.h"
#include <stddef.h>
#include <stdint.h>

TsukiStatus Stsafe_Init(void);
TsukiStatus Stsafe_Authenticate(uint8_t *digest, size_t digest_len);
TsukiStatus Stsafe_GetSerial(uint8_t *serial, size_t serial_len);
TsukiStatus St25dv_Init(void);
TsukiStatus St25dv_WriteNdefText(const char *text);
TsukiStatus St25dv_ReadMailbox(uint8_t *data, size_t *len);
TsukiStatus Bq25186_Init(void);
TsukiStatus Bq25186_ReadBattery(int16_t *mv, uint8_t *percent);
TsukiStatus Bq25186_ReadPowerInfo(TsukiPowerInfo *info);
TsukiStatus Bq25186_SetShipMode(bool enable);

#endif