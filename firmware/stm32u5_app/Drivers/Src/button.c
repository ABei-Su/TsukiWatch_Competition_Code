#include "button.h"
#include "hal_port.h"
#include "tsuki_config.h"

#define DEBOUNCE_MS       30u
#define LONG_PRESS_MS     900u
#define DOUBLE_GAP_MS     350u

static bool s_stable_down;
static bool s_last_raw;
static uint32_t s_last_change;
static uint32_t s_down_time;
static uint32_t s_last_release;
static uint8_t s_click_pending;

void Button_Init(void)
{
    s_stable_down = false;
    s_last_raw = false;
    s_last_change = TsukiHal_Millis();
    s_down_time = 0;
    s_last_release = 0;
    s_click_pending = 0;
}

bool Button_IsDown(void)
{
    return s_stable_down;
}

TsukiButtonEvent Button_Task(void)
{
    uint32_t now = TsukiHal_Millis();
    bool raw_down = !TsukiHal_GpioRead(TSUKI_PIN_KEY_PA0);
    if (raw_down != s_last_raw) {
        s_last_raw = raw_down;
        s_last_change = now;
    }
    if ((now - s_last_change) < DEBOUNCE_MS) return TSUKI_BUTTON_NONE;

    if (raw_down != s_stable_down) {
        s_stable_down = raw_down;
        if (s_stable_down) {
            s_down_time = now;
        } else {
            uint32_t held = now - s_down_time;
            if (held >= LONG_PRESS_MS) {
                s_click_pending = 0;
                return TSUKI_BUTTON_LONG;
            }
            if (s_click_pending && (now - s_last_release) < DOUBLE_GAP_MS) {
                s_click_pending = 0;
                s_last_release = now;
                return TSUKI_BUTTON_DOUBLE;
            }
            s_click_pending = 1;
            s_last_release = now;
        }
    }

    if (s_click_pending && (now - s_last_release) >= DOUBLE_GAP_MS) {
        s_click_pending = 0;
        return TSUKI_BUTTON_SHORT;
    }
    return TSUKI_BUTTON_NONE;
}