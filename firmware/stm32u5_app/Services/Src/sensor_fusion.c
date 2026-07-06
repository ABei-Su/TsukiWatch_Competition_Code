#include "sensor_fusion.h"
#include <stdlib.h>

void SensorFusion_Init(void) {}

TsukiMotionState SensorFusion_Classify(const TsukiAccelSample *accel, const TsukiPpgSample *ppg, uint16_t *flags)
{
    uint16_t f = 0;
    if (!accel || !accel->valid) {
        if (flags) *flags = 0x0001u;
        return TSUKI_MOTION_STILL;
    }
    if (!ppg || !ppg->valid) f |= 0x0002u;
    if (ppg && ppg->valid && (ppg->heart_rate_x10 > 1300 || ppg->spo2_x10 < 930)) f |= 0x0010u;
    if (accel->wrist_raise) f |= 0x0020u;

    int32_t dyn = labs(accel->x_mg) + labs(accel->y_mg) + labs(accel->z_mg - 1000);
    TsukiMotionState state = TSUKI_MOTION_STILL;
    if (dyn > 900) state = TSUKI_MOTION_ALERT;
    else if (accel->wrist_raise) state = TSUKI_MOTION_WRIST_RAISE;
    else if (dyn > 420) state = TSUKI_MOTION_SPORT;
    else if (dyn > 160) state = TSUKI_MOTION_WALK;
    else if (dyn > 50) state = TSUKI_MOTION_LIGHT;
    if (flags) *flags = f;
    return state;
}

