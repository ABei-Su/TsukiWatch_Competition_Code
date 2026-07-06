#ifndef HEALTH_ALGORITHM_H
#define HEALTH_ALGORITHM_H

#include "tsuki_types.h"

void HealthAlgorithm_Init(void);
void HealthAlgorithm_Update(const TsukiSensorFrame *frame);
const TsukiHealthMetrics *HealthAlgorithm_Metrics(void);
bool HealthAlgorithm_ShouldAlert(const TsukiSensorFrame *frame);

#endif