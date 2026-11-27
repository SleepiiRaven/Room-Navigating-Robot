//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | NAVIGATION MODULE
// Fall 2026
// Kurt Zierhut
//

#include "main.h"

#define STEER_KP 400

static WheelCounters start;

void navigation_init(WheelCounters start_counters) {
    start = start_counters;
}

// Positive: left wheel ahead (drifting right). Negative: right wheel ahead.
int drift_ticks(WheelCounters counters) {
    int left = (int)(counters.left - start.left);
    int right = (int)(counters.right - start.right);
    return left - right;
}

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, uint32_t elapsed_ticks) {
    (void)current_pwm;
    (void)elapsed_ticks;

    int correction = STEER_KP * drift_ticks(sensors->counters);
    int limit = PWM_MAX - PWM_MIN;

    if (correction > limit) {
        correction = limit;
    } else if (correction < -limit) {
        correction = -limit;
    }

    MotorPWM result = {PWM_MAX, PWM_MAX};

    if (correction > 0) {
        result.left -= correction; // if left ahead slow the left wheel
    } else {
        result.right += correction; // if right ahead slow the right wheel
    }

    return result;
}
