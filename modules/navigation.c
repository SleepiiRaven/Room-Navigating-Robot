#include "main.h"

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, int initial_heading) {
    MotorPWM result;

    UARTprintf("Current heading: %d\nInitial heading (target): %d\n", sensors->heading, initial_heading);

    int left_difference = sensors->heading - initial_heading;
    int right_difference = initial_heading - sensors->heading;

    if (left_difference < 0) {
        left_difference += 360;
    }

    if (right_difference < 0) {
        right_difference += 360;
    }

    if (left_difference > 15 && right_difference > 15) {
        if (left_difference < right_difference) {
            // Turn left
            result.left = PWM_MIN;
            result.right = PWM_MAX;

            UARTprintf("Turning Left!\n");
            led_off(GREEN_LED | BLUE_LED);
            led_on(RED_LED);
        } else {
            // Turn right
            result.left = PWM_MAX;
            result.right = PWM_MIN;

            UARTprintf("Turning Right!\n");
            led_off(RED_LED | BLUE_LED);
            led_on(GREEN_LED);
        }
    } else {
        // Continue forward
        result.left = PWM_MAX;
        result.right = PWM_MAX;

        UARTprintf("Continuing forward!\n");
        led_off(RED_LED | GREEN_LED);
        led_on(BLUE_LED);
    }

    return result;
}