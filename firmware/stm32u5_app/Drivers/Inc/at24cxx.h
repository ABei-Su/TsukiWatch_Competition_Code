#ifndef AT24CXX_H
#define AT24CXX_H

#include "tsuki_types.h"
#include <stddef.h>
#include <stdint.h>

TsukiStatus At24cxx_Init(void);
TsukiStatus At24cxx_Read(uint16_t addr, uint8_t *data, size_t len);
TsukiStatus At24cxx_Write(uint16_t addr, const uint8_t *data, size_t len);
TsukiStatus At24cxx_SaveSettings(uint8_t brightness, uint16_t sample_period_ms, uint8_t flags);
TsukiStatus At24cxx_LoadSettings(uint8_t *brightness, uint16_t *sample_period_ms, uint8_t *flags);

#endif