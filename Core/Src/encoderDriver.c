#include "encoderDriver.h"

/* 
initializing raw ticks and time since last reset. 
raw ticks refers to the hardware register value in timer 3 (unsigned), 
while pulses refer to the pulses count (signed). 
static keyword is used so that only this file can modify these variables. 
*/ 
static uint16_t lastRawTicks = 0; 
static uint32_t lastTimeMs = 0;
static encoderData testData = {0};

// bridges printf with the STM32 hardware UART pins.
int __io_putchar(int ch) {
    // forwards each character (byte) over huart3.
    // HAL_MAX_DELAY = max amount of time the UART line needs to wait
    // to send the next byte before timing out.
    // HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
	ITM_SendChar((uint32_t)ch);
    // returns the integer so that printf knows to send the next one.
    return ch;
}

void encoderInit(void) {
    // starts hardware quadrature counting on both OUT A (CH1) and OUT B (CH2)
    HAL_TIM_Encoder_Start(&ENCODER_TIM, TIM_CHANNEL_ALL); 
    // sets current position of encoder to 0. 
    __HAL_TIM_SET_COUNTER(&ENCODER_TIM, 0);

    // initializes raw ticks to 0. 
    lastRawTicks = 0;

    // GetTick returns the number of milliseconds passed since the STM32 
    // powered on or reset. a tick happens every 1 millisecond. 
    lastTimeMs = HAL_GetTick();
}

void encoderReset(encoderData *data) {
    // resets the encoder. 
    __HAL_TIM_SET_COUNTER(&ENCODER_TIM, 0); 
    lastRawTicks = 0; 
    lastTimeMs = HAL_GetTick();

    if (data != NULL) {
        data->totalPulses = 0; 
        data->distanceMeters = 0.0f; 
        data->velocityMs = 0.0f; 
        data->rpm = 0.0f; 
    }
}

// TODO convert some of the computations into static methods for better readability. 
// Will take care of it if time permits. 
void encoderUpdate(encoderData *data, uint32_t rawTicks, uint32_t currentTimeMs) {
    // if data is null, then return instead of writing to data. 
    if (data == NULL) {
        return;
    }

    // sets currentTicks to only the lower 16 bits of rawTicks. 
    // timer 3 only has a 16-bit counter register even though 
    // GET_COUNTER returns a 32-bit value, so no information is 
    // lost through truncation. 
    uint16_t currentTicks16 = (uint16_t)rawTicks; 
    // the difference in pulses between the current number 
    // of ticks and the last raw ticks retrieved. 
    int32_t changePulses = (int16_t)(currentTicks16 - lastRawTicks); 
    // the difference in time between the current time and the last time
    // number of ticks was retrieved. 
    uint32_t changeTimeMs = currentTimeMs - lastTimeMs;

    // updates the total pulses to include the change in pulses. 
    data->totalPulses += changePulses; 
    // updates the distance in meters by computing total pulses times meters per pulse. 
    // safe to typecast from int32_t to float since reset occurs before total pulses 
    // ever reaches a high value.  
    data->distanceMeters = (float)data->totalPulses * METERS_PER_PULSE;

    // updates speed and RPM only if the change in time is greater than 0 
    // to avoid divide by 0 errors. 
    if (changeTimeMs > 0) { 
        // converts change in time from milliseconds to seconds. 
        float dtSeconds = (float)changeTimeMs / 1000.0f; 
        // retrieves the change in pulses per the change in seconds. 
        float pulsesPerSecond = (float)changePulses / dtSeconds;

        // updates the velocity, equal to pulses per second * meters per pulse. 
        data->velocityMs = pulsesPerSecond * METERS_PER_PULSE; 
        // updates the RPM = pulses per second * 60 (# of seconds in 1 minute) / encoder counts per revolution. 
        data->rpm = (pulsesPerSecond / ENCODER_CPR) * 60.0f;
    }

    // updates lastRawTicks and lastTimeMs for the next time update method is called.
    lastRawTicks = currentTicks16;
    lastTimeMs = currentTimeMs;
}

// reads timer 3 and updates data. 
void encoderPoll(encoderData *data) {
    // if data is null, then return instead of writing to data. 
    if (data == NULL) {
        return;
    }

    // get the current number of ticks and current time. 
    uint32_t currentTicks = __HAL_TIM_GET_COUNTER(&ENCODER_TIM);
    uint32_t currentTime = HAL_GetTick();

    // both update and poll methods have null checks for redundancy so 
    // they can be used as independent methods. 
    encoderUpdate(data, currentTicks, currentTime);
}

void encoderTest(void) {
    encoderInit();
    encoderReset(&testData);

    // prints CSV column headers once at the start of the test.
    printf("Time_ms,TotalPulses,Distance_m,Velocity_ms,RPM\r\n");

    while (1) {
        encoderPoll(&testData);
        // prints (in this order):
        // - the time in milliseconds since the STM32 booted up. (long unsigned)
        // - totalPulses. (long long decimal)
        // - distanceMeters (float rounded to 3 decimal places)
        // - velocityMs (float rounded to 3 decimal places)
        // - rpm (float rounded to 1 decimal place)
        printf("%lu,%lld,%.3f,%.3f,%.1f\r\n",
               HAL_GetTick(),
               (long long)testData.totalPulses,
               testData.distanceMeters,
               testData.velocityMs,
               testData.rpm);
        HAL_Delay(ENCODER_TEST_DELAY_MS);
    }
}

