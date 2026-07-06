#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H

#include "tsuki_types.h"

void DisplayUi_Init(void);
void DisplayUi_SetBrightness(uint8_t percent);
uint8_t DisplayUi_Brightness(void);
void DisplayUi_SetScreen(TsukiScreen screen);
void DisplayUi_NextScreen(void);
TsukiScreen DisplayUi_CurrentScreen(void);
void DisplayUi_UpdateData(const TsukiDeviceStatus *status, const TsukiSensorFrame *frame, const TsukiHealthMetrics *metrics, const TsukiPowerInfo *power, const TsukiDiagReport *diag);
void DisplayUi_HandleTouch(const TsukiTouchPoint *touch);
void DisplayUi_Render(bool force);

#endif