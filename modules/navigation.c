//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | NAVIGATION MODULE
// Fall 2026
// Kurt Zierhut
//

#include "main.h"

#define STEER_GAIN_FACTOR 400

// closer than this counts as an obstacle and forces the robot into avoidance
#define OBSTACLE_CM 25

// when an obstacle is farther than this lets the robot go forward
#define CLEAR_CM 40

// readings below this are probably sensor glitches, so we ignore em
#define MIN_VALID_CM 2

// how far to drive past an obstacle before turning back to its original heading
#define PASS_CM 30

// how far (max) to back up
#define BACK_OUT_MAX_CM 30

// never turn past this many degrees:
#define MAX_TURN_TICKS TICKS_PER_90_DEGREES

// how much to rotate when turning back (about 105 degrees)
#define BACK_OUT_TICKS (TICKS_PER_90_DEGREES * 7 / 6)

// speed when turning (halfway between min and max PWM)
#define TURN_PWM ((PWM_MIN + PWM_MAX) / 2)

typedef enum {
    DRIVE,
    TURN_AWAY,
    PASS,
    RETURN,
    BACK_OUT
} NavigationState;

static WheelCounters start;
static NavigationState state;
static int target;
static int turn_direction;
static int near_count;
static int mark_cm;

void navigation_init(WheelCounters start_counters) {
    start = start_counters;
    state = DRIVE;
    target = 0;
    turn_direction = 1;
    near_count = 0;
    mark_cm = 0;
}

int drift_ticks(WheelCounters counters) {
    int left = (int)(counters.left - start.left);
    int right = (int)(counters.right - start.right);
    return left - right;
}

static int traveled_cm(WheelCounters counters) {
    int left = (int)(counters.left - start.left);
    int right = (int)(counters.right - start.right);
    return ((left + right) / 2) * 100 / TICKS_PER_100_CM;
}

static bool is_near(int cm) {
    return cm >= MIN_VALID_CM && cm < OBSTACLE_CM;
}

static bool is_clear(int cm) {
    return cm < MIN_VALID_CM || cm > CLEAR_CM;
}

static MotorPWM steer(int drift, int goal, int speed) {
    int correction = STEER_GAIN_FACTOR * (drift - goal);
    int limit = speed - PWM_MIN;

    if (correction > limit) {
        correction = limit;
    } else if (correction < -limit) {
        correction = -limit;
    }

    MotorPWM result = {speed, speed};

    if (correction > 0) {
        result.left -= correction; // if left ahead slow the left wheel
    } else {
        result.right += correction; // if right ahead slow the right wheel
    }

    return result;
}

static void start_pass(int drift, WheelCounters counters) {
    state = PASS;
    target = drift;
    mark_cm = traveled_cm(counters);
    near_count = 0;
}

MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, uint32_t elapsed_ticks) {
    (void)current_pwm;
    (void)elapsed_ticks;

    int drift = drift_ticks(sensors->counters);
    bool left_near = is_near(sensors->left_us_cm);
    bool right_near = is_near(sensors->right_us_cm);

    if (left_near || right_near) {
        near_count++;
    } else {
        near_count = 0;
    }

    if ((state == DRIVE || state == PASS || state == RETURN) && near_count >= 2) {
        if (left_near && right_near && finish_gate_passed()) {
            return steer(drift, 0, TURN_PWM);
        }

        turn_direction = (left_near && !right_near) ? 1 : -1;
        state = TURN_AWAY;
    }

    switch (state) {
    case TURN_AWAY:
        if (turn_direction * drift >= MAX_TURN_TICKS) {
            state = BACK_OUT;
            mark_cm = traveled_cm(sensors->counters);
            return (MotorPWM){0, 0};
        }

        if (is_clear(sensors->left_us_cm) && is_clear(sensors->right_us_cm)) {
            start_pass(drift, sensors->counters);
            return steer(drift, target, PWM_MAX);
        }

        if (turn_direction > 0) {
            return (MotorPWM){TURN_PWM, 0};
        }
        return (MotorPWM){0, TURN_PWM};

    case BACK_OUT:
        if (-turn_direction * drift >= BACK_OUT_TICKS ||
            mark_cm - traveled_cm(sensors->counters) >= BACK_OUT_MAX_CM) {
            start_pass(drift, sensors->counters);
            return (MotorPWM){0, 0};
        }

        if (turn_direction > 0) {
            return (MotorPWM){-PWM_MAX, -PWM_MIN};
        }
        return (MotorPWM){-PWM_MIN, -PWM_MAX};

    case PASS:
        if (traveled_cm(sensors->counters) - mark_cm >= PASS_CM) {
            state = RETURN;
            target = 0;
        }
        return steer(drift, target, PWM_MAX);

    case RETURN:
        if (abs(drift) <= 1) {
            state = DRIVE;
        }
        return steer(drift, 0, PWM_MAX);

    case DRIVE:
    default:
        return steer(drift, 0, PWM_MAX);
    }
}
