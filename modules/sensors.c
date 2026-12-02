//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | SENSORS MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - D2 -o- Left US TRIG
// - D3 -o- Right US TRIG
// - D6 -i- Left US ECHO
// - D7 -i- Right US ECHO
// - A2 -i- Left wheel counter
// - A3 -i- Right wheel counter
// 
// Exposed functions
// - void sensors_init(void)
// - int sensors_read_ultrasonic(int sensor)
// - WheelCounters sensors_read_counters(void)
// - void sensors_set_wheel_directions(MotorPWM pwm)
//

#include "main.h"

#define LEFT_TRIGGER_PIN 0b00000100
#define LEFT_ECHO_PIN 0b01000000
#define LEFT_COUNTER_PIN 0b00000100
#define RIGHT_COUNTER_PIN 0b00001000
#define WHEEL_COUNTER_PINS (LEFT_COUNTER_PIN | RIGHT_COUNTER_PIN)
#define ULTRASONIC_TIMEOUT_US 29990
#define CLOCK_TICKS_PER_US (SYS_CLOCK_RATE / 1000000)
#define ULTRASONIC_TIMEOUT_TICKS (ULTRASONIC_TIMEOUT_US * CLOCK_TICKS_PER_US)
#define ULTRASONIC_MAX_CM ((ULTRASONIC_TIMEOUT_US * 343) / 20000)

static volatile int32_t left_counter_ticks = 0;
static volatile int32_t right_counter_ticks = 0;
static volatile int32_t left_direction = 1;
static volatile int32_t right_direction = 1;

void sensors_init(void) {
    // A2/A3: wheel counter digital inputs.
    GPIO_PORTA_AFSEL_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_AMSEL_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_PCTL_R &= ~(0b11111111u << 8);
    GPIO_PORTA_DIR_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_PUR_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_PDR_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_DEN_R |= WHEEL_COUNTER_PINS;

    GPIO_PORTA_IM_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_IS_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_IBE_R &= ~WHEEL_COUNTER_PINS;
    GPIO_PORTA_IEV_R |= WHEEL_COUNTER_PINS;
    GPIO_PORTA_ICR_R = WHEEL_COUNTER_PINS;
    GPIO_PORTA_IM_R |= WHEEL_COUNTER_PINS;

    NVIC_EN0_R = 0b00000001;

    // Unlock D7 so it can be used as a GPIO input.
    GPIO_PORTD_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTD_CR_R |= 0b10000000;

    // D2/D3: trigger outputs. D6/D7: echo inputs.
    GPIO_PORTD_AFSEL_R &= ~0b11001100;
    GPIO_PORTD_AMSEL_R &= ~0b11001100;
    GPIO_PORTD_PCTL_R &= ~0b11111111000000001111111100000000u;
    GPIO_PORTD_ODR_R &= ~0b11001100;
    GPIO_PORTD_PUR_R &= ~0b11001100;
    GPIO_PORTD_PDR_R &= ~0b11001100;

    // Start both trigger signals LOW.
    GPIO_PORTD_DATA_R &= ~0b00001100;
    GPIO_PORTD_DIR_R &= ~0b11000000;
    GPIO_PORTD_DIR_R |= 0b00001100;
    GPIO_PORTD_DEN_R |= 0b11001100;

    GPIO_PORTD_LOCK_R = 0;

    // Allow the sensors to finish powering up.
    delay_us(10000);
}

int sensors_read_ultrasonic(int sensor) {
    if (sensor != ULTRASONIC_LEFT && sensor != ULTRASONIC_RIGHT) {
        fatal_error("Ultrasonic: invalid sensor number");
    }

    uint8_t trigger_pin = LEFT_TRIGGER_PIN << sensor;
    uint8_t echo_pin = LEFT_ECHO_PIN << sensor;

    GPIO_PORTD_DATA_R |= trigger_pin;
    delay_us(10);
    GPIO_PORTD_DATA_R &= ~trigger_pin;

    uint32_t trigger_ticks = clock_ticks();

    while (!(GPIO_PORTD_DATA_R & echo_pin)) {
        if (clock_ticks() - trigger_ticks > ULTRASONIC_TIMEOUT_TICKS) {
            return ULTRASONIC_MAX_CM;
        }
    }

    uint32_t rise_ticks = clock_ticks();

    while (GPIO_PORTD_DATA_R & echo_pin) {
        if (clock_ticks() - trigger_ticks > ULTRASONIC_TIMEOUT_TICKS) {
            return ULTRASONIC_MAX_CM;
        }
    }

    uint32_t echo_us = (clock_ticks() - rise_ticks) / CLOCK_TICKS_PER_US;

    while (clock_ticks() - trigger_ticks < ULTRASONIC_TIMEOUT_TICKS) {}

    return (int)((echo_us * 343) / 20000);
}

WheelCounters sensors_read_counters(void) {
    WheelCounters counters = {
        .left = left_counter_ticks,
        .right = (int) (right_counter_ticks * 0.9) // account for drift
    };

    return counters;
}

void sensors_set_wheel_directions(MotorPWM pwm) {
    if (pwm.left > 0) {
        left_direction = 1;
    } else if (pwm.left < 0) {
        left_direction = -1;
    }

    if (pwm.right > 0) {
        right_direction = 1;
    } else if (pwm.right < 0) {
        right_direction = -1;
    }
}

void GPIOPortA_Handler(void) {
    uint32_t pending = GPIO_PORTA_MIS_R & WHEEL_COUNTER_PINS;

    GPIO_PORTA_ICR_R = pending;

    if (pending & LEFT_COUNTER_PIN) {
        left_counter_ticks += left_direction;
    }

    if (pending & RIGHT_COUNTER_PIN) {
        right_counter_ticks += right_direction;
    }
}
