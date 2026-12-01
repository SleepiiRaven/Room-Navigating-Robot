#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "inc/hw_i2c.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/tm4c123gh6pm.h"
#include "driverlib/fpu.h"
#include "driverlib/gpio.h"
#include "driverlib/i2c.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/systick.h"
#include "driverlib/uart.h"
#include "utils/uartstdio.h"
#include "driverlib/adc.h"

#include "utils.h"

#define SYS_CLOCK_RATE 16000000U
#define CLOCK_TICKS_PER_MICROSECOND 16
#define MICROSECONDS_PER_SECOND 1000000


// These here are motor speeds
// (determined by the length of time current is sent to a motor during a single pulse)
#define PWM_MIN 6400  // minimum motor speed
#define PWM_MAX 12800 // maximum motor speed
#define PWM_STEP 1600 // incremental motor speed step

#define RED_LED 0b00000010
#define BLUE_LED 0b00000100
#define GREEN_LED 0b00001000

void led_on(uint8_t color);

void led_off(uint8_t color);

// Stops the robot and reports the error until a hardware reset.
void fatal_error(const char *message) __attribute__((noreturn));

typedef struct {
    int32_t left;
    int32_t right;
} WheelCounters;

typedef struct {
    int left_us_cm;
    int right_us_cm;
    WheelCounters counters;
} SensorReadings;

typedef struct {
    int left;
    int right;
} MotorPWM;

void ConfigureUART(int baud, int clock_rate);
void Delay(uint32_t count);
void DelayMicroseconds(uint32_t microseconds);
int i_atan2(int x, int y);
int i_sin(int angle);
int i_cos(int angle);
void EnableInterrupts(void);
void clock_init(void);
uint32_t clock_ticks(void);

void apply_pwm(MotorPWM pwm);
MotorPWM move_towards_pwm(MotorPWM current, MotorPWM target);
int read_ultrasonic(int mod);
WheelCounters read_counters(void);
MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm, uint32_t elapsed_ticks);
void navigation_init(WheelCounters start_counters);
int drift_ticks(WheelCounters counters);
void set_wheel_directions(MotorPWM pwm);

#define TICKS_PER_100_CM 96
#define TICKS_PER_90_DEGREES 24

typedef enum {
    INCOMPLETE,
    COMPLETE,
    TOO_FAR
} FinishStatus;

void finish_init(WheelCounters start_counters, uint32_t start_clock_ticks);
FinishStatus finish_update(const SensorReadings *sensors, uint32_t now_clock_ticks);
int finish_distance_cm(void);
bool finish_gate_passed(void);

void GPIOPortA_Handler(void);
void motors_init(void);
void sensors_init(void);

// Ports used:
// - A
// - B
// - D
// - F
#define PORTS_USED 0b00110011
