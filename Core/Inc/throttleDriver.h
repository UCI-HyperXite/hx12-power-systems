#ifndef THROTTLEDRIVER_H
#define THROTTLEDRIVER_H

#include "main.h"

#define DAC_MAX_VALUE 4095
#define STEP_DELAY_MS 5

void throttleInit(void);
void DAC_SetValue(uint16_t val);
void throttleTest(void);
void accelerate(int targetVal);
void decelerate(int targetVal);
void killThrottle(void);
void throttleSetPercent(float pct);

#endif
