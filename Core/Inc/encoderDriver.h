#ifndef ENCODER_DRIVER_H
#define ENCODER_DRIVER_H

// importing necessary libraries. 
#include <stdio.h>
#include <stdint.h>
#include "stm32h7xx_hal.h"

/* 
defining wiring variables (constant). 
OUT A wire (encoder) goes to PB4 (STM32). 
OUT B wire (encoder) goes to PB5 (STM32). 
both channel A and B happen to use GPIO B because timer 3's two channels are 
located at PB4 and PB5. both channels are required to use the same timer. 
*/ 
#define ENCODER_TIM htim3 // timer 3
#define ENCODER_OUT_A_PORT GPIOB // channel A to GPIO port B (same as channel B).       
#define ENCODER_OUT_A_PIN GPIO_PIN_4 // channel 1 (OUT A/black wire). 
#define ENCODER_OUT_B_PORT GPIOB // channel B to GPIO port B (same as channel A). 
#define ENCODER_OUT_B_PIN GPIO_PIN_5 // channel 2 (OUT B/white wire). 

// defining encoder variables (constant). 
#define ENCODER_CPR 16.0f // specifies counts per revolution (4 PPR * 4x quadrature). 
#define WHEEL_DIAMETER_M 0.065f // wheel diameter in meters. (TODO must be modified to use wheel rather than encoder diameter)
#define PI 3.14159265f // pi for circle-related calculations. 
#define METERS_PER_PULSE ((PI * WHEEL_DIAMETER_M) / ENCODER_CPR) // meters per pulse = (pi * diameter) / counts per revolution.
#define ENCODER_TEST_DELAY_MS 50 // specifies 50 millisecond delay for encoderTest method.

extern TIM_HandleTypeDef htim3;  // existing instance of timer 3 of type TIM_HandleTypeDef.
// extern UART_HandleTypeDef huart3; // existing instance of uart config object of type UART_HandleTypeDef.

// encoder data struct. 
typedef struct {
    int64_t totalPulses; // stores the number of pulses since the last reset.
                         // (positive = moving forward, negative = moving backward)
    float distanceMeters; // total distance traveled in meters. 
    float velocityMs; // linear speed in meters/second. 
    float rpm; // rotational speed of encoder in revolutions/minute. 
} encoderData;

// encoder methods 
// void inside the parentheses means that the method strictly takes no arguments. 
void encoderInit(void); // initializes encoder. 
// data = pointer to encoderData struct instance. 
void encoderReset(encoderData *data); // resets encoder. 
// rawTicks = current pulse count read from timer. 
// currentTimeMs = current timestamp from GetTick method. 
void encoderUpdate(encoderData *data, uint32_t rawTicks, uint32_t currentTimeMs); // updates encoder. 
void encoderPoll(encoderData *data); // reads current timer ticks and time before updating encoder. 
void encoderTest(void); // executes encoder testing.

#endif
