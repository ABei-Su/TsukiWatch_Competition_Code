#include "health_algorithm.h"
#include <stdlib.h>

static TsukiHealthMetrics s_metrics;
static uint32_t s_last_step_ms;
static int16_t s_last_z;

void HealthAlgorithm_Init(void)
{
    s_metrics.step_count = 0;
    s_metrics.active_minutes = 0;
    s_metrics.still_minutes = 0;
    s_metrics.stress_score = 20;
    s_metrics.warning_level = 0;
    s_last_step_ms = 0;
    s_last_z = 1000;
}

void HealthAlgorithm_Update(const TsukiSensorFrame *frame)
{
    if (!frame || !frame->accel.valid) return;
    int16_t dz = (int16_t)abs(frame->accel.z_mg - s_last_z);
    if ((frame->motion == TSUKI_MOTION_WALK || frame->motion == TSUKI_MOTION_SPORT) && dz > 120 && (frame->timestamp_ms - s_last_step_ms) > 280u) {
        s_metrics.step_count++;
        s_last_step_ms = frame->timestamp_ms;
    }
    s_last_z = frame->accel.z_mg;

    if (frame->motion >= TSUKI_MOTION_WALK) s_metrics.active_minutes = (uint16_t)(s_metrics.active_minutes + 1u);
    else s_metrics.still_minutes = (uint16_t)(s_metrics.still_minutes + 1u);

    uint8_t stress = 20;
    if (frame->ppg.valid && frame->ppg.heart_rate_x10 > 1000) stress += 20;
    if (frame->ppg.valid && frame->ppg.spo2_x10 < 950) stress += 25;
    if (frame->motion == TSUKI_MOTION_ALERT) stress += 35;
    if (stress > 100u) stress = 100u;
    s_metrics.stress_score = stress;
    s_metrics.warning_level = HealthAlgorithm_ShouldAlert(frame) ? 2u : (stress > 65u ? 1u : 0u);
}

const TsukiHealthMetrics *HealthAlgorithm_Metrics(void)
{
    return &s_metrics;
}

bool HealthAlgorithm_ShouldAlert(const TsukiSensorFrame *frame)
{
    if (!frame) return false;
    if (frame->motion == TSUKI_MOTION_ALERT) return true;
    if (frame->ppg.valid && frame->ppg.spo2_x10 < 920) return true;
    if (frame->ppg.valid && frame->ppg.heart_rate_x10 > 1450) return true;
    return false;
}