#include "main.h"

static float integral = 0.0f;
static float previous_error = 0.0f;
static int pid_ready = 0;

// time per loop!
static float dt = 0.06f;

void reset_heading_pid(void) {
    integral = 0.0f;
    previous_error = 0.0f;
    pid_ready = 0;
}

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, int initial_heading) {
    // We're using PID control,
    // p is the proportional part,
    // i is the integral part,
    // d is the derivative part
    const float kp = 10.0f;
    const float ki = 0.1f;
    const float kd = 5.0f;

    MotorPWM result = {PWM_MAX, PWM_MAX};

    if (dt <= 0.0f) {
        fatal_error("Navigation: invalid control interval");
    }

    // Shortest **SIGNED** angle between current heading and target.
    int error = initial_heading - sensors->heading - initial_heading;

    if (error > 180) {
        error -= 360;
    } else if (error < -180) {
        error += 360;
    }

    // Needs 1 cycle to initialize.
    if (!pid_ready) {
        previous_error = error;
        pid_ready = 1;
    }

    float change = error - previous_error;

    if (change > 180.0f) {
        change -= 360.0f;
    } else if (change < -180.0f) {
        change += 360.0f;
    }

    float derivative = change / dt;
    float limit = (float)(PWM_MAX - PWM_MIN);
    float candidate_integral = integral + error * dt;

    float correction =
        kp * error + ki * candidate_integral + kd * derivative;

    if ((correction >= -limit && correction <= limit) ||
        (correction > limit && error < 0.0f) ||
        (correction < -limit && error > 0.0f)) {
        integral = candidate_integral;
    }

    UARTprintf("KP, KI, KD: %0.2f %0.2f %0.2f\n", kp, ki, kd);

    correction = kp * error + ki * integral + kd * derivative;

    if (correction > limit) {
        correction = limit;
    } else if (correction < -limit) {
        correction = -limit;
    }

    if (correction > 0.0f) {
        result.left = PWM_MAX - (int)correction;
    } else {
        result.right = PWM_MAX + (int)correction;
    }

    previous_error = error;

    return result;
}
