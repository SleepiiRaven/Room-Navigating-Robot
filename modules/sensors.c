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
// - int read_ultrasonic(int mod) 
// - int read_compass(void)
// - Acceleration read_accelerometer(void)
//

#include "main.h"

#define LEFT_TRIG 0b00000100
#define LEFT_ECHO 0b01000000

static volatile int32_t left_counter_ticks = 0;
static volatile int32_t right_counter_ticks = 0;
static volatile int32_t left_direction = 1;
static volatile int32_t right_direction = 1;

void sensors_init(void) {
    // A2/A3: wheel counter digital inputs.
    GPIO_PORTA_AFSEL_R &= ~0b00001100;
    GPIO_PORTA_AMSEL_R &= ~0b00001100;
    GPIO_PORTA_PCTL_R &= ~(0b11111111u << 8);
    GPIO_PORTA_DIR_R &= ~0b00001100;
    GPIO_PORTA_PUR_R &= ~0b00001100;
    GPIO_PORTA_PDR_R &= ~0b00001100;
    GPIO_PORTA_DEN_R |= 0b00001100;

    GPIO_PORTA_IM_R &= ~0b00001100;
    GPIO_PORTA_IS_R &= ~0b00001100;
    GPIO_PORTA_IBE_R &= ~0b00001100;
    GPIO_PORTA_IEV_R |= 0b00001100;
    GPIO_PORTA_ICR_R = 0b00001100;
    GPIO_PORTA_IM_R |= 0b00001100;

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
    DelayMicroS(10000);
}

int read_ultrasonic(int mod) {
    int remaining = 29990;
    int duration = 0;
    int distance = -1;

    if (mod < 0 || mod > 1) {
        fatal_error("Ultrasonic: invalid sensor number");
    }

    uint8_t trig_pin = LEFT_TRIG << mod;
    uint8_t echo_pin = LEFT_ECHO << mod;

    GPIO_PORTD_DATA_R |= trig_pin;
    DelayMicroS(10);
    GPIO_PORTD_DATA_R &= ~trig_pin;

    while (!(GPIO_PORTD_DATA_R & echo_pin) && remaining > 0) {
        DelayMicroS(1);
        remaining--;
    }

    while ((GPIO_PORTD_DATA_R & echo_pin) && remaining > 0) {
        DelayMicroS(1);
        duration++;
        remaining--;
    }

    if (remaining > 0) {
        distance = (duration * 343) / 20000;
        DelayMicroS(remaining);
    }

    if (distance < 0) {
        fatal_error(mod == 0 ? "Left ultrasonic: timeout" : "Right ultrasonic: timeout");
    }
    return distance;
}

WheelCounters read_counters(void) {
    WheelCounters counters = {
        .left = left_counter_ticks,
        .right = right_counter_ticks
    };

    return counters;
}

void GPIOPortA_Handler(void) {
    uint32_t pending = GPIO_PORTA_MIS_R & 0b00001100;

    GPIO_PORTA_ICR_R = pending;

    if (pending & 0b00000100)
        left_counter_ticks += left_direction;

    if (pending & 0b00001000)
        right_counter_ticks += right_direction;
}

void set_wheel_directions(MotorPWM pwm) {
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
