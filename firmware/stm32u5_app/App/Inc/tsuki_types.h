#ifndef TSUKI_TYPES_H
#define TSUKI_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TSUKI_OK = 0,
    TSUKI_E_IO = -1,
    TSUKI_E_TIMEOUT = -2,
    TSUKI_E_BAD_ID = -3,
    TSUKI_E_BAD_ARG = -4,
    TSUKI_E_CRC = -5,
    TSUKI_E_NO_SPACE = -6,
    TSUKI_E_NOT_READY = -7
} TsukiStatus;

typedef enum {
    TSUKI_MOTION_STILL = 0,
    TSUKI_MOTION_LIGHT = 1,
    TSUKI_MOTION_WALK = 2,
    TSUKI_MOTION_SPORT = 3,
    TSUKI_MOTION_WRIST_RAISE = 4,
    TSUKI_MOTION_ALERT = 5
} TsukiMotionState;

typedef enum {
    TSUKI_MODE_BOOT = 0,
    TSUKI_MODE_CONNECTED,
    TSUKI_MODE_OFFLINE_CACHE,
    TSUKI_MODE_LOW_POWER,
    TSUKI_MODE_ERROR
} TsukiRunMode;

typedef enum {
    TSUKI_SCREEN_DASHBOARD = 0,
    TSUKI_SCREEN_VITALS,
    TSUKI_SCREEN_MOTION,
    TSUKI_SCREEN_POWER,
    TSUKI_SCREEN_SECURITY,
    TSUKI_SCREEN_SETTINGS,
    TSUKI_SCREEN_DIAGNOSTICS,
    TSUKI_SCREEN_COUNT
} TsukiScreen;

typedef enum {
    TSUKI_BUTTON_NONE = 0,
    TSUKI_BUTTON_SHORT,
    TSUKI_BUTTON_LONG,
    TSUKI_BUTTON_DOUBLE
} TsukiButtonEvent;

typedef struct {
    int16_t x_mg;
    int16_t y_mg;
    int16_t z_mg;
    uint8_t activity;
    bool wrist_raise;
    bool valid;
} TsukiAccelSample;

typedef struct {
    uint32_t red;
    uint32_t ir;
    uint32_t green;
    int16_t heart_rate_x10;
    int16_t spo2_x10;
    uint8_t quality;
    bool valid;
} TsukiPpgSample;

typedef struct {
    uint32_t timestamp_ms;
    TsukiPpgSample ppg;
    TsukiAccelSample accel;
    TsukiMotionState motion;
    uint16_t flags;
} TsukiSensorFrame;

typedef struct {
    uint8_t id;
    uint16_t x;
    uint16_t y;
    bool pressed;
    bool valid;
} TsukiTouchPoint;

typedef struct {
    uint16_t step_count;
    uint16_t active_minutes;
    uint16_t still_minutes;
    uint8_t stress_score;
    uint8_t warning_level;
} TsukiHealthMetrics;

typedef struct {
    int16_t battery_mv;
    int16_t vbus_mv;
    uint8_t battery_percent;
    bool charging;
    bool vbus_present;
    bool power_good;
} TsukiPowerInfo;

typedef struct {
    bool mcu_ok;
    bool lis2dw12_ok;
    bool max3010x_ok;
    bool stsafe_ok;
    bool st25dv_ok;
    bool bq25186_ok;
    bool eeprom_ok;
    bool display_ok;
    bool touch_ok;
    bool ble_ok;
    uint16_t error_flags;
} TsukiDiagReport;

typedef struct {
    uint32_t uptime_ms;
    TsukiRunMode mode;
    uint8_t battery_percent;
    int16_t battery_mv;
    bool ble_connected;
    bool cache_has_pending;
    bool stsafe_ready;
    bool nfc_ready;
    uint16_t error_flags;
} TsukiDeviceStatus;

#endif