#include "main.h"

int heading_delta(int previous, int current) {
    int delta = current - previous;
    if (delta > 180) delta -= 360;
    if (delta < -180) delta += 360;
    return delta;
}

static float integral = 0.0f;
static float previous_error = 0.0f;
static int pid_ready = 0;

void reset_heading_pid(void) {
    integral = 0.0f;
    previous_error = 0.0f;
    pid_ready = 0;
}

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, int initial_heading, uint32_t elapsed_ticks) {
    // We're using PID control,
    // p is the proportional part,
    // i is the integral part,
    // d is the derivative part
    const float kp = 40.0f;
    const float ki = 0.5f;
    const float kd = 1.0f;

    MotorPWM result = {PWM_MAX, PWM_MAX};
    float dt = (float)elapsed_ticks / SYS_CLOCK_RATE;
    (void)current_pwm;

    if (dt <= 0.0f) {
        fatal_error("Navigation: invalid control interval");
    }

    // Shortest **SIGNED** angle between current heading and target.
    int error = initial_heading - sensors->heading;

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

    UARTprintf("KP, KI, KD: %.2f %.2f %.2f\n", kp, ki, kd);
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
    UARTprintf("PID: error=%d correction=%d dt_ms=%u\n",
               error, (int)correction, elapsed_ticks / (SYS_CLOCK_RATE / 1000));

    return result;
}
