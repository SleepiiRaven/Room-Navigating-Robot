//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | MOTOR PWM MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - A6 -o- Left Motor +
// - A7 -o- Left Motor -
// - D0 -o- Right Motor +
// - D1 -o- Right Motor -
// 
// Exposed functions
// - void apply_pwm(int left, int right)
// - int move_towards(int current, int target, int step)
//

#include "main.h"

// These here are motor speeds
// (determined by the length of time current is sent to a motor during a single pulse)
#define PWM_MIN 6400  // minimum motor speed
#define PWM_MAX 12800 // maximum motor speed
#define PWM_STEP 1600 // incremental motor speed step

void motors_init() {
    // ==== ENABLE PWM ====

    SYSCTL_RCGCPWM_R |= 0b00000010;

    // Wait until both peripherals are ready.
    while ((SYSCTL_PRGPIO_R & 0b00000001) == 0) {}
    while ((SYSCTL_PRPWM_R & 0b00000010) == 0) {}

    // Use the system clock directly for PWM, without a divider.
    SYSCTL_RCC_R &= ~0b00000000000100000000000000000000;

    // Disable PWM outputs 2 and 3 during setup.
    PWM1_ENABLE_R &= ~0b00001100;

    // Stop generator 1 and select count-down mode.
    PWM1_1_CTL_R = 0;

    // Disable analog mode and enable alternate functions on PA6 and PA7.
    GPIO_PORTA_AMSEL_R &= ~0b11000000;
    GPIO_PORTA_AFSEL_R |= 0b11000000;

    // Select M1PWM2 for PA6 and M1PWM3 for PA7.
    GPIO_PORTA_PCTL_R =
        (GPIO_PORTA_PCTL_R & ~0b11111111000000000000000000000000)
        | 0b01010101000000000000000000000000;

    // Set PA6 and PA7 as digital outputs.
    GPIO_PORTA_DIR_R |= 0b11000000;
    GPIO_PORTA_DEN_R |= 0b11000000;

    // Keep both PWM signals non-inverted.
    PWM1_INVERT_R &= ~0b00001100;

    // PA6 goes high at reload and low when the counter matches CMPA.
    PWM1_1_GENA_R = 0b0000000010001100;

    // PA7 goes high at reload and low when the counter matches CMPB.
    PWM1_1_GENB_R = 0b0000100000001100;

    // Count from 15999 down to 0 for a 16000-clock PWM period.
    PWM1_1_LOAD_R = 15999;

    // Set initial pulse widths to one clock tick.
    PWM1_1_CMPA_R = 15998;
    PWM1_1_CMPB_R = 15998;

    // Start generator 1. Outputs stay disabled until motor_pwm_write().
    PWM1_1_CTL_R |= 0b00000001;
}

// Incrementally configures the forward speed of a single motor
int move_towards(int current, int target) {
    // Increase motor speed to the target speed if motor is not moving fast enough
    if (current < target) {
        current += PWM_STEP;

        if (current > target) {
            current = target;
        }
    // Slow down motor speed to the target speed if motor is moving too fast
    } else if (current > target) {
        current -= PWM_STEP;

        if (current < target) {
            current = target;
        }
    }

    // Return the incremental change to the current motor speed
    return current;
}

// Configures both the left and right motor speeds at the same time
MotorPWM move_towards_pwm(MotorPWM current, MotorPWM target) {
    MotorPWM result = {
        .left = move_towards(current.left, target.left),
        .right = move_towards(current.right, target.right)
    };

    return result;
}

// Sends the pulses to the motors, based on the configured speed
// (configured speeds are stored in the MotorPWM struct)
void apply_pwm(MotorPWM pwm) {

    // Send pulses to the left motor
    if (pwm.left <= 0) {
        PWM1_ENABLE_R &= ~0b00000100;
    } else {
        if (pwm.left >= 16000) pwm.left = 15999;

        PWM1_1_CMPA_R = 15999 - pwm.left;
        PWM1_ENABLE_R |= 0b00000100;
    }

    // Send pulses to the right motor
    if (pwm.right <= 0) {
        PWM1_ENABLE_R &= ~0b00001000;
    } else {
        if (pwm.right >= 16000) pwm.right = 15999;

        PWM1_1_CMPB_R = 15999 - pwm.right;
        PWM1_ENABLE_R |= 0b00001000;
    }
}