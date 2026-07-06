#include "tsuki_app.h"
#include "at24cxx.h"
#include "ble_bridge.h"
#include "button.h"
#include "cache_log.h"
#include "command_router.h"
#include "diagnostics.h"
#include "display_ui.h"
#include "hal_port.h"
#include "health_algorithm.h"
#include "lis2dw12.h"
#include "max3010x.h"
#include "power_manager.h"
#include "secure_nfc_power.h"
#include "sensor_fusion.h"
#include "touch_panel.h"
#include "tsuki_config.h"
#include "tsuki_protocol.h"
#include <stdio.h>
#include <string.h>

static TsukiDeviceStatus s_status;
static TsukiPowerInfo s_power;
static TsukiSensorFrame s_latest_frame;
static uint32_t s_last_sample_ms;
static uint32_t s_last_status_ms;
static uint32_t s_last_ui_ms;
static uint16_t s_sample_period_ms = TSUKI_SAMPLE_PERIOD_MS;
static bool s_sampling_enabled;

static void send_packet(TsukiPacketType type, const uint8_t *payload, uint16_t len)
{
    (void)BleBridge_Send(type, payload, len);
}

static void send_status(void)
{
    uint8_t payload[32];
    uint16_t n = TsukiProtocol_PackStatus(&s_status, payload, sizeof(payload));
    send_packet(TSUKI_PKT_STATUS, payload, n);
}

static void send_sensor(TsukiPacketType type, const TsukiSensorFrame *frame)
{
    uint8_t payload[32];
    uint16_t n = TsukiProtocol_PackSensor(frame, payload, sizeof(payload));
    send_packet(type, payload, n);
}

static void send_power(void)
{
    uint8_t payload[16];
    uint16_t n = TsukiProtocol_PackPower(&s_power, payload, sizeof(payload));
    send_packet(TSUKI_PKT_POWER, payload, n);
}

static void send_ui(void)
{
    uint8_t payload[8];
    uint16_t n = TsukiProtocol_PackUi(DisplayUi_CurrentScreen(), DisplayUi_Brightness(), HealthAlgorithm_Metrics()->warning_level, payload, sizeof(payload));
    send_packet(TSUKI_PKT_UI, payload, n);
}

static void send_diag(void)
{
    uint8_t payload[24];
    uint16_t n = Diagnostics_Pack(payload, sizeof(payload));
    send_packet(TSUKI_PKT_DIAG, payload, n);
}

static void publish_oled_preview(const TsukiSensorFrame *frame)
{
    char text[96];
    int hr = frame->ppg.heart_rate_x10 / 10;
    int spo2 = frame->ppg.spo2_x10 / 10;
    int len = snprintf(text, sizeof(text), "SCR:%u HR:%d SPO2:%d MOT:%u BAT:%u%%", (unsigned)DisplayUi_CurrentScreen(), hr, spo2, (unsigned)frame->motion, s_status.battery_percent);
    if (len > 0) send_packet(TSUKI_PKT_OLED, (const uint8_t *)text, (uint16_t)len);
}

static void update_power(void)
{
    (void)Bq25186_ReadPowerInfo(&s_power);
    s_status.battery_mv = s_power.battery_mv;
    s_status.battery_percent = s_power.battery_percent;
}

static void sample_once(void)
{
    TsukiSensorFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.timestamp_ms = TsukiHal_Millis();
    (void)Lis2dw12_ReadAccel(&frame.accel);
    (void)Max3010x_Read(&frame.ppg);
    frame.motion = SensorFusion_Classify(&frame.accel, &frame.ppg, &frame.flags);
    HealthAlgorithm_Update(&frame);
    s_latest_frame = frame;

    if (BleBridge_IsConnected()) {
        send_sensor(TSUKI_PKT_SENSOR, &frame);
        publish_oled_preview(&frame);
        s_status.mode = TSUKI_MODE_CONNECTED;
    } else {
        (void)CacheLog_Push(&frame);
        s_status.mode = TSUKI_MODE_OFFLINE_CACHE;
    }
    s_status.cache_has_pending = CacheLog_HasPending();
    DisplayUi_UpdateData(&s_status, &s_latest_frame, HealthAlgorithm_Metrics(), &s_power, Diagnostics_Report());
}

static void sync_cache(void)
{
    TsukiSensorFrame old;
    uint8_t limit = 8;
    while (limit-- && CacheLog_Pop(&old) == TSUKI_OK) send_sensor(TSUKI_PKT_CACHE, &old);
    s_status.cache_has_pending = CacheLog_HasPending();
}

static void run_diag_and_show(void)
{
    Diagnostics_RunQuick(BleBridge_IsConnected());
    s_status.error_flags = Diagnostics_Report()->error_flags;
    DisplayUi_SetScreen(TSUKI_SCREEN_DIAGNOSTICS);
    DisplayUi_UpdateData(&s_status, &s_latest_frame, HealthAlgorithm_Metrics(), &s_power, Diagnostics_Report());
    DisplayUi_Render(true);
    send_diag();
}

static void handle_command(const TsukiFrame *frame)
{
    TsukiCommandRequest req = CommandRouter_Parse(frame);
    if (!req.valid) return;
    switch (req.command) {
    case TSUKI_CMD_START_SAMPLE:
        s_sampling_enabled = true;
        break;
    case TSUKI_CMD_STOP_SAMPLE:
        s_sampling_enabled = false;
        break;
    case TSUKI_CMD_STATUS:
        send_status(); send_power(); send_ui();
        break;
    case TSUKI_CMD_SYNC_CACHE:
        sync_cache();
        break;
    case TSUKI_CMD_CLEAR_CACHE:
        CacheLog_Clear();
        s_status.cache_has_pending = false;
        break;
    case TSUKI_CMD_AUTH: {
        uint8_t digest[16];
        if (Stsafe_Authenticate(digest, sizeof(digest)) == TSUKI_OK) send_packet(TSUKI_PKT_AUTH, digest, sizeof(digest));
        break;
    }
    case TSUKI_CMD_LOW_POWER_DEMO:
        s_status.mode = TSUKI_MODE_LOW_POWER;
        DisplayUi_SetScreen(TSUKI_SCREEN_POWER);
        break;
    case TSUKI_CMD_NEXT_SCREEN:
        DisplayUi_NextScreen();
        send_ui();
        break;
    case TSUKI_CMD_SET_SCREEN:
        DisplayUi_SetScreen((TsukiScreen)req.value);
        send_ui();
        break;
    case TSUKI_CMD_SET_BRIGHTNESS:
        DisplayUi_SetBrightness(req.value);
        send_ui();
        break;
    case TSUKI_CMD_RUN_DIAG:
        run_diag_and_show();
        break;
    case TSUKI_CMD_SAVE_SETTINGS:
        (void)At24cxx_SaveSettings(DisplayUi_Brightness(), s_sample_period_ms, 0u);
        break;
    case TSUKI_CMD_SHIP_MODE:
        (void)Bq25186_SetShipMode(req.value != 0u);
        break;
    case TSUKI_CMD_FAST_SAMPLE:
        s_sample_period_ms = req.value ? TSUKI_FAST_SAMPLE_PERIOD_MS : TSUKI_SAMPLE_PERIOD_MS;
        break;
    default:
        break;
    }
}

static void handle_local_input(void)
{
    TsukiButtonEvent ev = Button_Task();
    if (ev == TSUKI_BUTTON_SHORT) DisplayUi_NextScreen();
    else if (ev == TSUKI_BUTTON_LONG) s_status.mode = TSUKI_MODE_LOW_POWER;
    else if (ev == TSUKI_BUTTON_DOUBLE) run_diag_and_show();

    TsukiTouchPoint touch;
    if (TouchPanel_Read(&touch) == TSUKI_OK) DisplayUi_HandleTouch(&touch);
}

void TsukiApp_Init(void)
{
    memset(&s_status, 0, sizeof(s_status));
    memset(&s_power, 0, sizeof(s_power));
    memset(&s_latest_frame, 0, sizeof(s_latest_frame));
    s_status.mode = TSUKI_MODE_BOOT;
    s_sampling_enabled = true;
    CacheLog_Init();
    SensorFusion_Init();
    HealthAlgorithm_Init();
    Diagnostics_Init();
    Button_Init();
    PowerManager_Init();
    BleBridge_Init();

    uint8_t brightness = TSUKI_LCD_DEFAULT_BRIGHTNESS;
    uint8_t settings_flags = 0;
    uint16_t saved_period = TSUKI_SAMPLE_PERIOD_MS;
    (void)At24cxx_LoadSettings(&brightness, &saved_period, &settings_flags);
    if (saved_period >= 100u && saved_period <= 10000u) s_sample_period_ms = saved_period;

    if (Lis2dw12_Init() != TSUKI_OK) s_status.error_flags |= 0x0001u;
    if (Max3010x_Init() != TSUKI_OK) s_status.error_flags |= 0x0002u;
    s_status.stsafe_ready = (Stsafe_Init() == TSUKI_OK);
    s_status.nfc_ready = (St25dv_Init() == TSUKI_OK);
    (void)TouchPanel_Init();
    DisplayUi_Init();
    DisplayUi_SetBrightness(brightness);
    (void)St25dv_WriteNdefText("TsukiWatch-U5 BLE+STSAFE+LCD");
    update_power();
    Diagnostics_RunQuick(false);
    DisplayUi_UpdateData(&s_status, &s_latest_frame, HealthAlgorithm_Metrics(), &s_power, Diagnostics_Report());
    DisplayUi_Render(true);
}

void TsukiApp_Task(void)
{
    uint32_t now = TsukiHal_Millis();
    BleBridge_Task();
    TsukiFrame rx;
    while (BleBridge_ReadFrame(&rx)) handle_command(&rx);

    s_status.ble_connected = BleBridge_IsConnected();
    PowerManager_Update(&s_status);
    update_power();
    handle_local_input();

    if (s_sampling_enabled && (now - s_last_sample_ms >= s_sample_period_ms)) {
        s_last_sample_ms = now;
        sample_once();
    }
    if (now - s_last_status_ms >= TSUKI_STATUS_PERIOD_MS) {
        s_last_status_ms = now;
        send_status();
        send_power();
        send_ui();
    }
    if (now - s_last_ui_ms >= TSUKI_UI_PERIOD_MS) {
        s_last_ui_ms = now;
        DisplayUi_UpdateData(&s_status, &s_latest_frame, HealthAlgorithm_Metrics(), &s_power, Diagnostics_Report());
        DisplayUi_Render(false);
    }
    if (s_status.ble_connected && CacheLog_HasPending()) sync_cache();
    PowerManager_SleepIfAllowed(&s_status);
}

const TsukiDeviceStatus *TsukiApp_Status(void)
{
    return &s_status;
}