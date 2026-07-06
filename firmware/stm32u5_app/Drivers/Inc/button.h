#ifndef BUTTON_H
#define BUTTON_H

#include "tsuki_types.h"

void Button_Init(void);
TsukiButtonEvent Button_Task(void);
bool Button_IsDown(void);

#endif