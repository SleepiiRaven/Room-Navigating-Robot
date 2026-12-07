//
// Morgan McMurray
// COMP 462 - Final Project | FINISH MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Exposed functions
// - void finish_init(WheelCounters start_counters, uint32_t start_clock_ticks)
// - int finish_distance_cm(void)
// - bool finish_gate_passed(void)
// - FinishStatus finish_update(const SensorReadings *sensors, uint32_t now_clock_ticks)
//

#include "main.h"

// Constants to determine a rough estimate of how long the course *should* be
#define COURSE_LENGTH_CM 2400
#define COURSE_MIN_CM   (COURSE_LENGTH_CM * 8 / 10)
#define COURSE_MAX_CM   (COURSE_LENGTH_CM * 2)
#define COURSE_MAX_MS   120000
#define WALL_STOP_CM   40

static WheelCounters start;
static uint32_t start_ticks;
static int wall_count = 0;
static int distance_cm = 0;

// Initialize variables required for determining whether the robot has finished:
// 1. Memory area for wheel counter values
// 2. System clock time when the robot starts running
// 3. Number of loops where walls are sensed (0)
// 4. How far the robot has gone (0)
void finish_init(WheelCounters start_counters, uint32_t start_clock_ticks) {
    start = start_counters;
    start_ticks = start_clock_ticks;
}

// Returns how far the robot has gone in cm, according to the wheel counters
int finish_distance_cm(void) {
    return distance_cm;
}

bool finish_gate_passed(void) {
    return distance_cm >= COURSE_MIN_CM;
}

// FinishStatus is an enum of INCOMPLETE, COMPLETE, and TOO_FAR
FinishStatus finish_update(const SensorReadings *sensors, uint32_t now_clock_ticks) {

    // Get number of ticks from both the left and the right counters and determine how far the robot has moved in cm
    int left = (int)(sensors->counters.left - start.left);
    int right = (int)(sensors->counters.right - start.right);
    distance_cm = ((left + right) / 2) * 100 / TICKS_PER_100_CM;

    uint32_t elapsed_ms = (now_clock_ticks - start_ticks) / (SYS_CLOCK_RATE / 1000);

    // If the robot runs for too long (either distance-wise or time-wise) return
    // a TOO_FAR status
    if (distance_cm > COURSE_MAX_CM || elapsed_ms > COURSE_MAX_MS) {
        return TOO_FAR;
    }

    // If the robot hasn't run for long enough (distance-wise) return an
    // INCOMPLETE status
    if (distance_cm < COURSE_MIN_CM) {
        wall_count = 0;
        return INCOMPLETE;
    }

    // If the robot has neither moved too far nor not far enough,
    // figure out whether there's a wall in front of the robot
    if (sensors->left_ultrasonic_cm <= WALL_STOP_CM && sensors->right_ultrasonic_cm <= WALL_STOP_CM) {
        wall_count++;
    } else {
        wall_count = 0;
    }

    // If the robot has sensed a wall with both ultrasonic sensors
    // for over 3 loops, return a COMPLETE status
    if (wall_count >= 3) {
        return COMPLETE;
    }

    // Otherwise, the robot hasn't run its course yet, so return an INCOMPLETE status
    return INCOMPLETE;
}
