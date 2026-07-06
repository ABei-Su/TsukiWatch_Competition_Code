#ifndef TOUCH_PANEL_H
#define TOUCH_PANEL_H

#include "tsuki_types.h"

TsukiStatus TouchPanel_Init(void);
TsukiStatus TouchPanel_Read(TsukiTouchPoint *point);
bool TouchPanel_IsPressed(void);

#endif