#ifndef BLE_BRIDGE_H
#define BLE_BRIDGE_H

#include "tsuki_protocol.h"
#include "tsuki_types.h"
#include <stdbool.h>

void BleBridge_Init(void);
void BleBridge_Task(void);
bool BleBridge_IsConnected(void);
TsukiStatus BleBridge_Send(TsukiPacketType type, const uint8_t *payload, uint16_t len);
bool BleBridge_ReadFrame(TsukiFrame *frame);

#endif

