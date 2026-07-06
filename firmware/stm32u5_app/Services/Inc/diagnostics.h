#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include "tsuki_types.h"

void Diagnostics_Init(void);
const TsukiDiagReport *Diagnostics_Report(void);
void Diagnostics_RunQuick(bool ble_connected);
uint16_t Diagnostics_Pack(uint8_t *out, uint16_t out_len);

#endif