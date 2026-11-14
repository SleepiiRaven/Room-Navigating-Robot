#include "main.h"

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, int initial_heading) {
    MotorPWM result = {PWM_MAX, PWM_MAX};

    int error = (sensors->heading - initial_heading + 540) % 360 - 180;
    int correction = abs(error) * 80;

    if (correction > PWM_MAX - PWM_MIN) {
        correction = PWM_MAX - PWM_MIN;
    }

    if (error > 3) {
        result.left = PWM_MAX - correction;
    } else if (error < -3) {
        result.right = PWM_MAX - correction;
    }

    return result;
}