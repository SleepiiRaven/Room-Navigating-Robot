//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | FINISH MODULE
// Fall 2026
// Kurt Zierhut
//

#include "main.h"

#define COURSE_LENGTH_CM 2200
#define COURSE_MIN_CM   (COURSE_LENGTH_CM * 8 / 10)
#define COURSE_MAX_CM   (COURSE_LENGTH_CM * 2)
#define COURSE_MAX_MS   120000
#define WALL_STOP_CM   2000

static WheelCounters start;
static uint32_t start_ticks;
static int wall_count;
static int distance_cm;

void finish_init(WheelCounters start_counters, uint32_t start_clock_ticks) {
    start = start_counters;
    start_ticks = start_clock_ticks;
    wall_count = 0;
    distance_cm = 0;
}

int finish_distance_cm(void) {
    return distance_cm;
}

bool finish_gate_passed(void) {
    return distance_cm >= COURSE_MIN_CM;
}

FinishStatus finish_update(const SensorReadings *sensors, uint32_t now_clock_ticks) {
    int left = (int)(sensors->counters.left - start.left);
    int right = (int)(sensors->counters.right - start.right);
    distance_cm = ((left + right) / 2) * 100 / TICKS_PER_100_CM;

    uint32_t elapsed_ms = (now_clock_ticks - start_ticks) / (SYS_CLOCK_RATE / 1000);

    if (distance_cm > COURSE_MAX_CM || elapsed_ms > COURSE_MAX_MS) {
        return TOO_FAR;
    }

    if (distance_cm < COURSE_MIN_CM) {
        wall_count = 0;
        return INCOMPLETE;
    }

    if (sensors->left_ultrasonic_cm <= WALL_STOP_CM && sensors->right_ultrasonic_cm <= WALL_STOP_CM) {
        wall_count++;
    } else {
        wall_count = 0;
    }

    if (wall_count >= 3) {
        return COMPLETE;
    }
    return INCOMPLETE;
}
