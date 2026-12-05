//
// Emma Schwartz
// COMP 462 - Final Project | MOTOR PWM MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - A6 -o- Left Motor + (IN1)
// - A7 -o- Left Motor - (IN2)
// - D0 -o- Right Motor + (IN3)
// - D1 -o- Right Motor - (IN4)
// 
// Exposed functions
// - void motors_init(void)
// - void motors_apply(MotorPWM pwm)
// - MotorPWM motors_ramp(MotorPWM current, MotorPWM target)
//

#include "main.h"

#define PWM_LOAD 15999
#define MOTOR_LEFT 0
#define MOTOR_RIGHT 1

// Incrementally configures the forward speed of a single motor
static int ramp_toward(int current, int target) {
    if (target == 0 || (current > 0 && target < 0) || (current < 0 && target > 0)) {
        return 0;
    }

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

// pwm = frequency of current activation/deactivation; motor = 0 for left, 1 for right
// Scales inputted PWM to a frequency the TIVA's PWM module can handle
static void apply_motor(int pwm, int motor) {
    if (motor == MOTOR_LEFT) {
        PWM1_ENABLE_R &= ~0b00001100;

        if (pwm == 0) {
            return;
        }

        int magnitude = (pwm < 0) ? -pwm : pwm;

        // PWM_MIN = 6400 (as established in main.h)
        // PWM_LOAD = 15999 (as established here) --- this is the max frequency of the TIVA PWM module
        if (magnitude < PWM_MIN) {
            magnitude = PWM_MIN;
        }
        if (magnitude > PWM_LOAD) {
            magnitude = PWM_LOAD;
        }

        // Move left motor forward if given PWM frequency > 0, and backward if given pwm frequency < 0
        if (pwm > 0) {
            PWM1_1_CMPA_R = PWM_LOAD - magnitude;
            PWM1_ENABLE_R |= 0b00000100;
        } else {
            PWM1_1_CMPB_R = PWM_LOAD - magnitude;
            PWM1_ENABLE_R |= 0b00001000;
        }
    } else if (motor == MOTOR_RIGHT) {
        PWM0_ENABLE_R &= ~0b11000000;

        if (pwm == 0) {
            return;
        }

        int magnitude = (pwm < 0) ? -pwm : pwm;

        // Just like with the left motor, scale the PWM magnitudes to frequencies the PWM module can actually output
        if (magnitude < PWM_MIN) {
            magnitude = PWM_MIN;
        }
        if (magnitude > PWM_LOAD) {
            magnitude = PWM_LOAD;
        }

        // Also like the left motor, move right motor forward if given pwm frequency > 0 and backward if given frequency < 0
        if (pwm > 0) {
            PWM0_3_CMPA_R = PWM_LOAD - magnitude;
            PWM0_ENABLE_R |= 0b01000000;
        } else {
            PWM0_3_CMPB_R = PWM_LOAD - magnitude;
            PWM0_ENABLE_R |= 0b10000000;
        }
    }
}

void motors_init(void) {
    // ==== ENABLE PWM ====
    SYSCTL_RCGCGPIO_R |= 0b00001001;
    SYSCTL_RCGCPWM_R |= 0b00000011;

    // Wait until both peripherals are ready.
    while ((SYSCTL_PRGPIO_R & 0b00001001) != 0b00001001) {}
    while ((SYSCTL_PRPWM_R & 0b00000011) != 0b00000011) {}

    // Use the system clock directly for PWM, without a divider.
    SYSCTL_RCC_R &= ~0b00000000000100000000000000000000;

    // Disable PWM outputs 2 and 3 during setup.
    PWM1_ENABLE_R &= ~0b00001100;
    PWM0_ENABLE_R &= ~0b11000000;

    // Stop generator 1 and select count-down mode.
    PWM1_1_CTL_R = 0;
    PWM0_3_CTL_R = 0;

    // Disable analog mode and enable alternate functions on PA6 and PA7.
    GPIO_PORTA_AMSEL_R &= ~0b11000000;
    GPIO_PORTA_AFSEL_R |= 0b11000000;

    // Select M1PWM2 for PA6 and M1PWM3 for PA7.
    GPIO_PORTA_PCTL_R =
        (GPIO_PORTA_PCTL_R & ~0b11111111000000000000000000000000u)
        | 0b01010101000000000000000000000000u;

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
    PWM1_1_LOAD_R = PWM_LOAD;

    // Set initial pulse widths to one clock tick.
    PWM1_1_CMPA_R = PWM_LOAD;
    PWM1_1_CMPB_R = PWM_LOAD;

    PWM1_1_CTL_R |= 0b00000001;

    GPIO_PORTD_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTD_CR_R |= 0b00000001;

    GPIO_PORTD_AMSEL_R &= ~0b00000011;
    GPIO_PORTD_AFSEL_R |= 0b00000011;

    GPIO_PORTD_PCTL_R =
        (GPIO_PORTD_PCTL_R & ~0b00000000000000000000000011111111u)
        | 0b00000000000000000000000001000100u;

    GPIO_PORTD_DIR_R |= 0b00000011;
    GPIO_PORTD_DEN_R |= 0b00000011;

    GPIO_PORTD_LOCK_R = 0;

    PWM0_INVERT_R &= ~0b11000000;

    PWM0_3_GENA_R = 0b0000000010001100;
    PWM0_3_GENB_R = 0b0000100000001100;

    PWM0_3_LOAD_R = PWM_LOAD;
    PWM0_3_CMPA_R = PWM_LOAD;
    PWM0_3_CMPB_R = PWM_LOAD;

    PWM0_3_CTL_R |= 0b00000001;
}

// Configures both the left and right motor speeds at the same time
MotorPWM motors_ramp(MotorPWM current, MotorPWM target) {
    MotorPWM result = {
        .left = ramp_toward(current.left, target.left),
        .right = ramp_toward(current.right, target.right)
    };

    return result;
}

// Sends the pulses to the motors, based on the configured speed
// (configured speeds are stored in the MotorPWM struct)
void motors_apply(MotorPWM pwm) {
    sensors_set_wheel_directions(pwm);
    apply_motor(pwm.left, MOTOR_LEFT);
    apply_motor(pwm.right, MOTOR_RIGHT);
}
