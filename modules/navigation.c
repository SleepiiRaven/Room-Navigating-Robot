//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | NAVIGATION MODULE
// Fall 2026
// Kurt Zierhut
//

#include "main.h"

#define STEER_GAIN_FACTOR 700
#define LEFT_TRIM_PWM 1600
#define SOFT_START_STEP 200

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

// heading to back out to, on the other side of 0 (about 15 degrees)
#define BACK_OUT_TICKS (TICKS_PER_90_DEGREES / 6)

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
static int target_drift;
static int turn_direction;
static int near_count;
static int maneuver_start_cm;
static int drive_speed;

static int drift_ticks(WheelCounters counters) {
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

    MotorPWM result = {speed - LEFT_TRIM_PWM, speed};

    if (correction > 0) {
        result.left -= correction; // if left ahead slow the left wheel
    } else {
        result.right += correction; // if right ahead slow the right wheel
    }

    return result;
}

static void start_pass(int drift, WheelCounters counters) {
    state = PASS;
    target_drift = drift;
    maneuver_start_cm = traveled_cm(counters);
    near_count = 0;
}

void navigation_init(WheelCounters start_counters) {
    start = start_counters;
    state = DRIVE;
    target_drift = 0;
    turn_direction = 1;
    near_count = 0;
    maneuver_start_cm = 0;
    drive_speed = PWM_MIN;
}

MotorPWM navigation_update(const SensorReadings *sensors) {
    if (drive_speed < PWM_MAX) {
        drive_speed += SOFT_START_STEP;
        if (drive_speed > PWM_MAX) {
            drive_speed = PWM_MAX;
        }
    }

    int drift = drift_ticks(sensors->counters);
    bool left_near = is_near(sensors->left_ultrasonic_cm);
    bool right_near = is_near(sensors->right_ultrasonic_cm);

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
            maneuver_start_cm = traveled_cm(sensors->counters);
            return (MotorPWM){0, 0};
        }

        if (is_clear(sensors->left_ultrasonic_cm) && is_clear(sensors->right_ultrasonic_cm)) {
            start_pass(drift, sensors->counters);
            return steer(drift, target_drift, drive_speed);
        }

        if (turn_direction > 0) {
            return (MotorPWM){TURN_PWM, 0};
        }
        return (MotorPWM){0, TURN_PWM};

    case BACK_OUT:
        if (-turn_direction * drift >= BACK_OUT_TICKS ||
            maneuver_start_cm - traveled_cm(sensors->counters) >= BACK_OUT_MAX_CM) {
            start_pass(drift, sensors->counters);
            return (MotorPWM){0, 0};
        }

        if (turn_direction > 0) {
            return (MotorPWM){-PWM_MAX, -PWM_MIN};
        }
        return (MotorPWM){-PWM_MIN, -PWM_MAX};

    case PASS:
        if (traveled_cm(sensors->counters) - maneuver_start_cm >= PASS_CM) {
            state = RETURN;
            target_drift = 0;
        }
        return steer(drift, target_drift, drive_speed);

    case RETURN:
        if (abs(drift) <= 1) {
            state = DRIVE;
        }
        return steer(drift, 0, drive_speed);

    case DRIVE:
    default:
        return steer(drift, 0, drive_speed);
    }
}
