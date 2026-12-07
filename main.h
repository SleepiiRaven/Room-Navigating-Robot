#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/tm4c123gh6pm.h"
#include "driverlib/fpu.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "utils/uartstdio.h"

#define SYS_CLOCK_RATE 16000000U
#define UART_BAUD_RATE 115200

// These here are motor speeds
// (determined by the length of time current is sent to a motor during a single pulse)
#define PWM_MIN 6400  // minimum motor speed
#define PWM_MAX 12800 // maximum motor speed
#define PWM_STEP 1600 // incremental motor speed step

#define TICKS_PER_100_CM 96
#define TICKS_PER_90_DEGREES 24

#define ULTRASONIC_LEFT 0
#define ULTRASONIC_RIGHT 1

#define RED_LED 0b00000010
#define BLUE_LED 0b00000100
#define GREEN_LED 0b00001000
#define ALL_LEDS (RED_LED | BLUE_LED | GREEN_LED)

// Ports used:
// A (UART, wheel counters, left motor)
// D (right motor, ultrasonics)
// E (buzzer)
// F (buttons, LEDs)

#define PORTS_USED 0b00111001
#define PWM_MODULES_USED 0b00000011
#define TIMERS_USED 0b00000001
#define UARTS_USED 0b00000001

typedef struct {
    int32_t left;
    int32_t right;
} WheelCounters;

typedef struct {
    int left_ultrasonic_cm;
    int right_ultrasonic_cm;
    WheelCounters counters;
} SensorReadings;

typedef struct {
    int left;
    int right;
} MotorPWM;

typedef enum {
    INCOMPLETE,
    COMPLETE,
    TOO_FAR
} FinishStatus;

void led_on(uint8_t color);
void led_off(uint8_t color);

// Stops the robot and reports the error until a hardware reset.
void fatal_error(const char *message) __attribute__((noreturn));

void motors_init(void);
void motors_apply(MotorPWM pwm);
MotorPWM motors_ramp(MotorPWM current, MotorPWM target);

void sensors_init(void);
int sensors_read_ultrasonic(int sensor);
WheelCounters sensors_read_counters(void);
void sensors_set_wheel_directions(MotorPWM pwm);
void GPIOPortA_Handler(void);

void buzzer_init(void);
void buzzer_tone(int frequency_hz, int duration_ms);
void buzzer_beep(int duration_ms);
void buzzer_play_start(void);
void buzzer_play_finish(void);

void navigation_init(WheelCounters start_counters);
MotorPWM navigation_update(const SensorReadings *sensors);

void finish_init(WheelCounters start_counters, uint32_t start_clock_ticks);
FinishStatus finish_update(const SensorReadings *sensors, uint32_t now_clock_ticks);
int finish_distance_cm(void);
bool finish_gate_passed(void);

void uart_init(int baud, int clock_rate);
void clock_init(void);
uint32_t clock_ticks(void);
void delay_ms(int milliseconds);
void delay_us(int microseconds);
