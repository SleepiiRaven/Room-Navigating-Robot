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

typedef struct {
    float x;
    float y;
    float z;
    bool valid;
} Acceleration;

typedef struct {
    uint32_t left;
    uint32_t right;
} WheelCounters;

typedef struct {
    int left_us_cm;
    int right_us_cm;
    int heading;
    WheelCounters counters;
    Acceleration acceleration;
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

int current_heading;

void apply_pwm(MotorPWM pwm);
MotorPWM move_towards_pwm(MotorPWM current, MotorPWM target);
int read_ultrasonic(int mod);
int read_compass(void);
Acceleration read_accelerometer(void);
WheelCounters read_counters(void);
MotorPWM calculate_pwm(const SensorReadings *sensors, MotorPWM current_pwm);

// Ports used:
// - A
// - B
// - D
// - F
#define PORTS_USED 0b00110011