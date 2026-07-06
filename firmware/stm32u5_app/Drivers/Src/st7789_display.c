#include "st7789_display.h"
#include "hal_port.h"
#include "tsuki_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ST7789_SWRESET 0x01u
#define ST7789_SLPOUT  0x11u
#define ST7789_COLMOD  0x3Au
#define ST7789_MADCTL  0x36u
#define ST7789_CASET   0x2Au
#define ST7789_RASET   0x2Bu
#define ST7789_RAMWR   0x2Cu
#define ST7789_INVON   0x21u
#define ST7789_NORON   0x13u
#define ST7789_DISPON  0x29u

static const uint8_t font5x7[][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
    {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};

static void lcd_select(bool en) { TsukiHal_GpioWrite(TSUKI_PIN_DISPLAY_CS, !en); }
static void lcd_dc(bool data) { TsukiHal_GpioWrite(TSUKI_PIN_DISPLAY_DC, data); }

static void lcd_cmd(uint8_t cmd)
{
    lcd_select(true);
    lcd_dc(false);
    (void)TsukiHal_SpiWrite(TSUKI_SPI_DISPLAY, &cmd, 1u);
    lcd_select(false);
}

static void lcd_data(const uint8_t *data, size_t len)
{
    if (!data || !len) return;
    lcd_select(true);
    lcd_dc(true);
    (void)TsukiHal_SpiWrite(TSUKI_SPI_DISPLAY, data, len);
    lcd_select(false);
}

static void lcd_data8(uint8_t v) { lcd_data(&v, 1u); }

static void lcd_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t x2 = x + w - 1u;
    uint16_t y2 = y + h - 1u;
    uint8_t buf[4];
    lcd_cmd(ST7789_CASET);
    buf[0] = (uint8_t)(x >> 8); buf[1] = (uint8_t)x; buf[2] = (uint8_t)(x2 >> 8); buf[3] = (uint8_t)x2;
    lcd_data(buf, 4u);
    lcd_cmd(ST7789_RASET);
    buf[0] = (uint8_t)(y >> 8); buf[1] = (uint8_t)y; buf[2] = (uint8_t)(y2 >> 8); buf[3] = (uint8_t)y2;
    lcd_data(buf, 4u);
    lcd_cmd(ST7789_RAMWR);
}

TsukiStatus St7789_Init(void)
{
    TsukiHal_GpioWrite(TSUKI_PIN_DISPLAY_CS, true);
    TsukiHal_GpioWrite(TSUKI_PIN_DISPLAY_RST, false);
    TsukiHal_Delay(20u);
    TsukiHal_GpioWrite(TSUKI_PIN_DISPLAY_RST, true);
    TsukiHal_Delay(120u);
    lcd_cmd(ST7789_SWRESET);
    TsukiHal_Delay(120u);
    lcd_cmd(ST7789_SLPOUT);
    TsukiHal_Delay(120u);
    lcd_cmd(ST7789_COLMOD); lcd_data8(0x55u);
    lcd_cmd(ST7789_MADCTL); lcd_data8(0x00u);
    lcd_cmd(ST7789_INVON);
    lcd_cmd(ST7789_NORON);
    lcd_cmd(ST7789_DISPON);
    TsukiHal_Delay(20u);
    St7789_SetBrightness(TSUKI_LCD_DEFAULT_BRIGHTNESS);
    St7789_Fill(RGB565_BLACK);
    return TSUKI_OK;
}

void St7789_SetBrightness(uint8_t percent)
{
    if (percent > TSUKI_LCD_MAX_BRIGHTNESS) percent = TSUKI_LCD_MAX_BRIGHTNESS;
    TsukiHal_BacklightSet(percent);
}

void St7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= TSUKI_LCD_WIDTH || y >= TSUKI_LCD_HEIGHT || w == 0u || h == 0u) return;
    if (x + w > TSUKI_LCD_WIDTH) w = TSUKI_LCD_WIDTH - x;
    if (y + h > TSUKI_LCD_HEIGHT) h = TSUKI_LCD_HEIGHT - y;
    lcd_window(x, y, w, h);
    uint8_t pair[2] = {(uint8_t)(color >> 8), (uint8_t)color};
    lcd_select(true); lcd_dc(true);
    for (uint32_t i = 0; i < (uint32_t)w * h; ++i) (void)TsukiHal_SpiWrite(TSUKI_SPI_DISPLAY, pair, 2u);
    lcd_select(false);
}

void St7789_Fill(uint16_t color) { St7789_FillRect(0, 0, TSUKI_LCD_WIDTH, TSUKI_LCD_HEIGHT, color); }
void St7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color) { St7789_FillRect(x, y, 1u, 1u, color); }

void St7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int dx = abs((int)x1 - (int)x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs((int)y1 - (int)y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    while (1) {
        St7789_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 = (uint16_t)((int)x0 + sx); }
        if (e2 <= dx) { err += dx; y0 = (uint16_t)((int)y0 + sy); }
    }
}

static void draw_char(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (ch < 32 || ch > 90) ch = '?';
    const uint8_t *glyph = font5x7[(uint8_t)ch - 32u];
    for (uint8_t col = 0; col < 5u; ++col) {
        for (uint8_t row = 0; row < 7u; ++row) {
            uint16_t color = (glyph[col] & (1u << row)) ? fg : bg;
            St7789_FillRect((uint16_t)(x + col * scale), (uint16_t)(y + row * scale), scale, scale, color);
        }
    }
}

void St7789_DrawText(uint16_t x, uint16_t y, const char *text, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (!text || scale == 0u) return;
    while (*text) {
        draw_char(x, y, *text++, fg, bg, scale);
        x = (uint16_t)(x + 6u * scale);
        if (x > TSUKI_LCD_WIDTH - 6u * scale) break;
    }
}

void St7789_DrawNumber(uint16_t x, uint16_t y, int32_t value, uint16_t fg, uint16_t bg, uint8_t scale)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%ld", (long)value);
    St7789_DrawText(x, y, buf, fg, bg, scale);
}