#ifndef ST7789_DISPLAY_H
#define ST7789_DISPLAY_H

#include "tsuki_types.h"
#include <stdint.h>

#define RGB565_BLACK   0x0000u
#define RGB565_WHITE   0xFFFFu
#define RGB565_RED     0xF800u
#define RGB565_GREEN   0x07E0u
#define RGB565_BLUE    0x001Fu
#define RGB565_CYAN    0x07FFu
#define RGB565_YELLOW  0xFFE0u
#define RGB565_ORANGE  0xFD20u
#define RGB565_GRAY    0x8410u
#define RGB565_NAVY    0x0010u

TsukiStatus St7789_Init(void);
void St7789_SetBrightness(uint8_t percent);
void St7789_Fill(uint16_t color);
void St7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void St7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void St7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void St7789_DrawText(uint16_t x, uint16_t y, const char *text, uint16_t fg, uint16_t bg, uint8_t scale);
void St7789_DrawNumber(uint16_t x, uint16_t y, int32_t value, uint16_t fg, uint16_t bg, uint8_t scale);

#endif