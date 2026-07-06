#ifndef SENSOR_FUSION_H
#define SENSOR_FUSION_H

#include "tsuki_types.h"

void SensorFusion_Init(void);
TsukiMotionState SensorFusion_Classify(const TsukiAccelSample *accel, const TsukiPpgSample *ppg, uint16_t *flags);

#endif

