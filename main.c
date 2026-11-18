//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project
// Fall 2026
// Kurt Zierhut
//

#include "main.h"

void EnableInterrupts() {
__asm ( " CPSIE I   \n"
        " BX    LR  \n" );
}

MotorPWM current_pwm = {1600, 1600};
int initial_heading = 0;
static int previous_heading = 0;
static uint32_t previous_sample_ticks = 0;
static uint32_t run_start_ticks = 0;
static WheelCounters previous_counters;

void led_on(uint8_t color) {
    GPIO_PORTF_DATA_R |= color;
}

void led_off(uint8_t color) {
    GPIO_PORTF_DATA_R &= ~color;
}

void init(void) {
    MAP_FPULazyStackingEnable();
    ConfigureUART(115200, SYS_CLOCK_RATE);

    UARTprintf("     ==== COMP 462 Final Project Software Started ====     \n");
    UARTprintf("           by Morgan McMurray and Emma Schwartz.           \n");
    UARTprintf("To start, press and hold both buttons while the LED blinks.\n");

    // Enable clock for used ports
    SYSCTL_RCGCGPIO_R |= PORTS_USED;
    // Wait for those clocks to enable
    while ((SYSCTL_PRGPIO_R & PORTS_USED) != PORTS_USED);

    // Unlock Port F
    GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTF_CR_R |= 0b00000001;
    GPIO_PORTF_LOCK_R = 0b00000000;

    GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
    
    // Enable buttons & LEDs on Port F
    GPIO_PORTF_DIR_R |= 0b00001110;
    GPIO_PORTF_PUR_R |= 0b00010001;
    GPIO_PORTF_DEN_R |= 0b00011111;

    led_off(BLUE_LED);
    led_on(GREEN_LED | RED_LED);

    motors_init();
    clock_init();

    DelayMS(2000);

    sensors_init();
    IntMasterEnable();
}

void wait_for_buttons(void) {
    UARTprintf("Waiting for buttons...\n");

    int held_ms = 0;
    int on = 0;

    while (held_ms < 500) {
        DelayMicroS(1000);

        on++;

        if (on % 1000 < 500) {
            led_off(GREEN_LED | RED_LED | BLUE_LED);
        } else {
            led_off(GREEN_LED | RED_LED);
            led_on(BLUE_LED);
        }

        if ((GPIO_PORTF_DATA_R & 0b00010001) == 0)
            held_ms++;
        else
            held_ms = 0;
    }

    while ((GPIO_PORTF_DATA_R & 0b00010001) != 0b00010001) {
        DelayMicroS(1000);
    }

    UARTprintf("Both buttons pressed!\n");
}

void loop(void) {
    // 30 ms
    int left_cm = read_ultrasonic(0);
    if (left_cm < 0) {
        fatal_error("Left ultrasonic: timeout");
    }

    // Basically 0 ms
    int heading = read_compass();
    if (heading < 0) {
        fatal_error("Compass: read failed");
    }
    uint32_t sample_ticks = clock_ticks();
    uint32_t elapsed_ticks = sample_ticks - previous_sample_ticks;
    Acceleration acceleration = read_accelerometer();
    if (!acceleration.valid) {
        fatal_error("Accelerometer: read failed");
    }
    WheelCounters counters = read_counters();

    // 30 ms
    int right_cm = read_ultrasonic(1);

    if (right_cm < 0) {
        fatal_error("Right ultrasonic: timeout");
    }

    SensorReadings sensors = {
        .left_us_cm = left_cm,
        .right_us_cm = right_cm,
        .heading = heading,
        .counters = counters,
        .acceleration = acceleration
    };

    // Calculating PWM...
    MotorPWM target_pwm = calculate_pwm(&sensors, current_pwm, initial_heading, elapsed_ticks);

    current_pwm = move_towards_pwm(current_pwm, target_pwm);

    apply_pwm(current_pwm);

    const char *turn = current_pwm.left < current_pwm.right ? "LEFT" :
                       (current_pwm.left > current_pwm.right ? "RIGHT" : "STRAIGHT");
    int change = heading_delta(previous_heading, heading);
    UARTprintf("t_ms=%u heading=%d goal=%d step=%d turn=%s "
               "pwm_L=%d pwm_R=%d target_L=%d target_R=%d "
               "ticks_L=%u ticks_R=%u delta_L=%u delta_R=%u us_L=%d us_R=%d\n",
               (sample_ticks - run_start_ticks) / (SYS_CLOCK_RATE / 1000),
               heading, initial_heading, change, turn,
               current_pwm.left, current_pwm.right, target_pwm.left, target_pwm.right,
               counters.left, counters.right,
               counters.left - previous_counters.left, counters.right - previous_counters.right,
               left_cm, right_cm);
    previous_heading = heading;
    previous_sample_ticks = sample_ticks;
    previous_counters = counters;

}
int main(void) {
    init();

    wait_for_buttons();

    led_on(GREEN_LED | BLUE_LED | RED_LED);

    if (!calibrate_compass()) {
        fatal_error("Compass calibration failed");
    }

    apply_pwm((MotorPWM){0, 0});

    current_pwm = (MotorPWM){0, 0};

    wait_for_buttons();

    led_off(GREEN_LED | RED_LED | BLUE_LED);

    initial_heading = read_compass();
    if (initial_heading < 0) {
        fatal_error("Compass: initial heading read failed");
    }

    reset_heading_pid();
    previous_heading = initial_heading;
    previous_sample_ticks = run_start_ticks = clock_ticks();
    previous_counters = read_counters();
    UARTprintf("Starting heading hold: goal=%d (right turn decreases heading)\n", initial_heading);

    while (true) {
        loop();
    }
}


// void SysTick_Handler (void) {}
