#include "throttleDriver.h"

extern DAC_HandleTypeDef hdac1;   // created by CubeMX in main.c (DAC1, OUT2 = PA5)

// Safe test ceiling: 620 ≈ 0.5 V ≈ ~7% throttle with your dead-zone settings.
#define THROTTLE_TEST_MAX 620

static int currentVal = 0;        // last value written to PA5

// Call once in main() (USER CODE BEGIN 2), before powering the motor controller.
void throttleInit(void) {
	HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 0);  // start at 0 V
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
	currentVal = 0;
}

// Write a raw 12-bit value to PA5 (0 = 0 V, 4095 = 3.3 V).
void DAC_SetValue(uint16_t val) {
	if (val > DAC_MAX_VALUE) {
		val = DAC_MAX_VALUE;
	}
	HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, val);
}

// Ramp up to a low level, hold, ramp back down.
void throttleTest(void) {
	accelerate(THROTTLE_TEST_MAX);
	HAL_Delay(2000);
	decelerate(0);
}

// Ramp UP from the current value to targetVal.
void accelerate(int targetVal) {
	if (targetVal > DAC_MAX_VALUE) targetVal = DAC_MAX_VALUE;
	if (targetVal < 0) targetVal = 0;

	for (int v = currentVal; v <= targetVal; v++) {
		DAC_SetValue(v);
		currentVal = v;
		HAL_Delay(STEP_DELAY_MS);   // ramp rate; increase if too fast
	}
}

// Ramp DOWN from the current value to targetVal.
void decelerate(int targetVal) {
	if (targetVal > DAC_MAX_VALUE) targetVal = DAC_MAX_VALUE;
	if (targetVal < 0) targetVal = 0;

	for (int v = currentVal; v >= targetVal; v--) {
		DAC_SetValue(v);
		currentVal = v;
		HAL_Delay(STEP_DELAY_MS);
	}
}

// Immediately drop throttle to 0.
void killThrottle(void) {
	DAC_SetValue(0);
	currentVal = 0;
}



// Set throttle in percent (0–100).
// Maps to the controller's 0.25–4.0 V active range (TPS Dead Low/High).
// PA5 can only reach 3.3 V, so anything above ~81% is capped there.
void throttleSetPercent(float pct) {
	if (pct <= 0.0f) {          // 0% = hard zero, well below the dead zone
		DAC_SetValue(0);
		return;
	}
	if (pct > 100.0f) pct = 100.0f;

	float volts = 0.25f + (pct / 100.0f) * 3.75f;
	if (volts > 3.3f) volts = 3.3f;                // DAC max

	DAC_SetValue((uint16_t)((volts / 3.3f) * 4095.0f));
}
