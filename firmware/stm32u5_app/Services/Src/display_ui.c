#include "display_ui.h"
#include "st7789_display.h"
#include "tsuki_config.h"
#include <stdio.h>
#include <string.h>

static TsukiScreen s_screen;
static uint8_t s_brightness;
static TsukiDeviceStatus s_status;
static TsukiSensorFrame s_frame;
static TsukiHealthMetrics s_metrics;
static TsukiPowerInfo s_power;
static TsukiDiagReport s_diag;
static uint32_t s_last_render;
static bool s_dirty;

static void title(const char *text, uint16_t color)
{
    St7789_FillRect(0, 0, TSUKI_LCD_WIDTH, 26, color);
    St7789_DrawText(8, 8, text, RGB565_WHITE, color, 2);
}

static void label_value(uint16_t y, const char *label, int32_t value, const char *unit, uint16_t color)
{
    char buf[32];
    St7789_DrawText(12, y, label, RGB565_GRAY, RGB565_BLACK, 1);
    snprintf(buf, sizeof(buf), "%ld%s", (long)value, unit ? unit : "");
    St7789_DrawText(92, y - 5, buf, color, RGB565_BLACK, 3);
}

static void draw_footer(void)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "BAT %u%%  SCR %u", s_status.battery_percent, (unsigned)s_screen);
    St7789_FillRect(0, 220, TSUKI_LCD_WIDTH, 20, RGB565_NAVY);
    St7789_DrawText(8, 226, buf, RGB565_WHITE, RGB565_NAVY, 1);
}

static void render_dashboard(void)
{
    title("TSUKIWATCH", RGB565_BLUE);
    label_value(48, "HR", s_frame.ppg.heart_rate_x10 / 10, "", RGB565_RED);
    label_value(95, "SPO2", s_frame.ppg.spo2_x10 / 10, "%", RGB565_CYAN);
    label_value(142, "STEPS", s_metrics.step_count, "", RGB565_GREEN);
    if (s_metrics.warning_level) St7789_DrawText(35, 190, "ALERT", RGB565_YELLOW, RGB565_BLACK, 3);
    else St7789_DrawText(30, 190, "NORMAL", RGB565_GREEN, RGB565_BLACK, 3);
}

static void render_vitals(void)
{
    title("VITALS", RGB565_RED);
    label_value(52, "HR", s_frame.ppg.heart_rate_x10 / 10, "BPM", RGB565_RED);
    label_value(102, "SPO2", s_frame.ppg.spo2_x10 / 10, "%", RGB565_CYAN);
    label_value(152, "QUAL", s_frame.ppg.quality, "%", RGB565_GREEN);
}

static void render_motion(void)
{
    title("MOTION", RGB565_GREEN);
    label_value(46, "ACC X", s_frame.accel.x_mg, "", RGB565_WHITE);
    label_value(88, "ACC Y", s_frame.accel.y_mg, "", RGB565_WHITE);
    label_value(130, "ACC Z", s_frame.accel.z_mg, "", RGB565_WHITE);
    label_value(172, "STATE", s_frame.motion, "", RGB565_YELLOW);
}

static void render_power(void)
{
    title("POWER", RGB565_ORANGE);
    label_value(52, "BAT", s_power.battery_mv, "mV", RGB565_GREEN);
    label_value(102, "VBUS", s_power.vbus_mv, "mV", RGB565_CYAN);
    label_value(152, "CHG", s_power.charging ? 1 : 0, "", RGB565_YELLOW);
}

static void render_security(void)
{
    title("SECURITY", RGB565_CYAN);
    St7789_DrawText(18, 55, s_status.stsafe_ready ? "STSAFE OK" : "STSAFE FAIL", s_status.stsafe_ready ? RGB565_GREEN : RGB565_RED, RGB565_BLACK, 2);
    St7789_DrawText(18, 90, s_status.nfc_ready ? "NFC OK" : "NFC FAIL", s_status.nfc_ready ? RGB565_GREEN : RGB565_RED, RGB565_BLACK, 2);
    St7789_DrawText(18, 130, s_status.cache_has_pending ? "CACHE PENDING" : "CACHE CLEAN", RGB565_YELLOW, RGB565_BLACK, 2);
    label_value(178, "ERR", s_status.error_flags, "", RGB565_RED);
}

static void render_settings(void)
{
    title("SETTINGS", RGB565_GRAY);
    label_value(58, "BRIGHT", s_brightness, "%", RGB565_YELLOW);
    St7789_DrawText(22, 118, "SHORT: NEXT", RGB565_WHITE, RGB565_BLACK, 2);
    St7789_DrawText(22, 150, "LONG: LOWPWR", RGB565_WHITE, RGB565_BLACK, 2);
    St7789_DrawText(22, 182, "DOUBLE: DIAG", RGB565_WHITE, RGB565_BLACK, 2);
}

static void render_diag(void)
{
    title("DIAGNOSTICS", RGB565_NAVY);
    const char *names[] = {"LIS", "MAX", "SAFE", "NFC", "PWR", "EEP", "LCD", "TCH", "BLE"};
    bool vals[] = {s_diag.lis2dw12_ok, s_diag.max3010x_ok, s_diag.stsafe_ok, s_diag.st25dv_ok, s_diag.bq25186_ok, s_diag.eeprom_ok, s_diag.display_ok, s_diag.touch_ok, s_diag.ble_ok};
    for (uint8_t i = 0; i < 9u; ++i) {
        uint16_t x = (i % 3u) * 75u + 12u;
        uint16_t y = (i / 3u) * 48u + 55u;
        St7789_DrawText(x, y, names[i], RGB565_WHITE, RGB565_BLACK, 1);
        St7789_FillRect(x, (uint16_t)(y + 14u), 45u, 18u, vals[i] ? RGB565_GREEN : RGB565_RED);
    }
}

void DisplayUi_Init(void)
{
    s_screen = TSUKI_SCREEN_DASHBOARD;
    s_brightness = TSUKI_LCD_DEFAULT_BRIGHTNESS;
    memset(&s_status, 0, sizeof(s_status));
    memset(&s_frame, 0, sizeof(s_frame));
    memset(&s_metrics, 0, sizeof(s_metrics));
    memset(&s_power, 0, sizeof(s_power));
    memset(&s_diag, 0, sizeof(s_diag));
    (void)St7789_Init();
    St7789_SetBrightness(s_brightness);
    s_dirty = true;
}

void DisplayUi_SetBrightness(uint8_t percent)
{
    if (percent > 100u) percent = 100u;
    s_brightness = percent;
    St7789_SetBrightness(percent);
    s_dirty = true;
}

uint8_t DisplayUi_Brightness(void) { return s_brightness; }
void DisplayUi_SetScreen(TsukiScreen screen) { if (screen < TSUKI_SCREEN_COUNT) { s_screen = screen; s_dirty = true; } }
void DisplayUi_NextScreen(void) { s_screen = (TsukiScreen)(((uint8_t)s_screen + 1u) % TSUKI_SCREEN_COUNT); s_dirty = true; }
TsukiScreen DisplayUi_CurrentScreen(void) { return s_screen; }

void DisplayUi_UpdateData(const TsukiDeviceStatus *status, const TsukiSensorFrame *frame, const TsukiHealthMetrics *metrics, const TsukiPowerInfo *power, const TsukiDiagReport *diag)
{
    if (status) s_status = *status;
    if (frame) s_frame = *frame;
    if (metrics) s_metrics = *metrics;
    if (power) s_power = *power;
    if (diag) s_diag = *diag;
    s_dirty = true;
}

void DisplayUi_HandleTouch(const TsukiTouchPoint *touch)
{
    if (!touch || !touch->valid || !touch->pressed) return;
    if (touch->x > 180u && touch->y < 60u) DisplayUi_NextScreen();
    else if (touch->y > 190u) DisplayUi_SetScreen(TSUKI_SCREEN_SETTINGS);
    else if (touch->x < 80u && s_brightness >= 10u) DisplayUi_SetBrightness((uint8_t)(s_brightness - 10u));
    else if (touch->x > 160u && s_brightness <= 90u) DisplayUi_SetBrightness((uint8_t)(s_brightness + 10u));
}

void DisplayUi_Render(bool force)
{
    uint32_t now = s_status.uptime_ms;
    if (!force && !s_dirty && (now - s_last_render) < 500u) return;
    s_last_render = now;
    s_dirty = false;
    St7789_Fill(RGB565_BLACK);
    switch (s_screen) {
    case TSUKI_SCREEN_DASHBOARD: render_dashboard(); break;
    case TSUKI_SCREEN_VITALS: render_vitals(); break;
    case TSUKI_SCREEN_MOTION: render_motion(); break;
    case TSUKI_SCREEN_POWER: render_power(); break;
    case TSUKI_SCREEN_SECURITY: render_security(); break;
    case TSUKI_SCREEN_SETTINGS: render_settings(); break;
    case TSUKI_SCREEN_DIAGNOSTICS: render_diag(); break;
    default: render_dashboard(); break;
    }
    draw_footer();
}