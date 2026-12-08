//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - F0 -i- SW2 button
// - F1 -o- Red LED
// - F2 -o- Blue LED
// - F3 -o- Green LED
// - F4 -i- SW1 button
// 
// Exposed functions
// - void led_on(uint8_t color)
// - void led_off(uint8_t color)
// - int main(void)
//

#include "main.h"

#define BUTTONS 0b00010001
#define BUTTON_HOLD_MS 500
#define BLINK_PERIOD_MS 1000

static MotorPWM current_pwm = {3200, 3200};

static void init(void) {
    MAP_FPULazyStackingEnable();

    SYSCTL_RCGCGPIO_R |= PORTS_USED;
    SYSCTL_RCGCPWM_R |= PWM_MODULES_USED;
    SYSCTL_RCGCTIMER_R |= TIMERS_USED;
    SYSCTL_RCGCUART_R |= UARTS_USED;

    while ((SYSCTL_PRGPIO_R & PORTS_USED) != PORTS_USED) {}
    while ((SYSCTL_PRPWM_R & PWM_MODULES_USED) != PWM_MODULES_USED) {}
    while ((SYSCTL_PRTIMER_R & TIMERS_USED) != TIMERS_USED) {}
    while ((SYSCTL_PRUART_R & UARTS_USED) != UARTS_USED) {}

    uart_init(UART_BAUD_RATE, SYS_CLOCK_RATE);

    UARTprintf("     ==== COMP 462 Final Project Software Started ====     \n");
    UARTprintf("           by Morgan McMurray and Emma Schwartz.           \n");
    UARTprintf("To start, press and hold both buttons while the LED blinks.\n");

    // Unlock Port F
    GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTF_CR_R |= 0b00000001;
    GPIO_PORTF_LOCK_R = 0b00000000;

    GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;

    // Enable buttons & LEDs on Port F
    GPIO_PORTF_DIR_R |= 0b00001110;
    GPIO_PORTF_PUR_R |= BUTTONS;
    GPIO_PORTF_DEN_R |= 0b00011111;

    led_off(BLUE_LED);
    led_on(GREEN_LED | RED_LED);

    motors_init();
    clock_init();

    delay_ms(2000);

    sensors_init();
    buzzer_init();
    IntMasterEnable();
}

static void wait_for_buttons(void) {
    UARTprintf("Waiting for buttons...\n");

    int held_ms = 0;
    int elapsed_ms = 0;

    while (held_ms < BUTTON_HOLD_MS) {
        delay_us(1000);
        elapsed_ms++;

        if (elapsed_ms % BLINK_PERIOD_MS == 0) {
            led_off(ALL_LEDS);
        } else if (elapsed_ms % BLINK_PERIOD_MS == BLINK_PERIOD_MS / 2) {
            led_off(GREEN_LED | RED_LED);
            led_on(BLUE_LED);
        }

        if ((GPIO_PORTF_DATA_R & BUTTONS) == 0) {
            held_ms++;
        } else {
            held_ms = 0;
        }
    }

    led_off(ALL_LEDS);
    led_on(GREEN_LED);

    while ((GPIO_PORTF_DATA_R & BUTTONS) != BUTTONS) {
        delay_us(1000);
    }

    UARTprintf("Both buttons pressed!\n");
}

static void stop_finished(void) {
    motors_apply((MotorPWM){0, 0});
    led_off(ALL_LEDS);
    led_on(GREEN_LED);
    UARTprintf("FINISHED at %d cm\n", finish_distance_cm());
    buzzer_play_finish();
    while (true) {}
}

static void loop(void) {
    // 30 ms
    int left_cm = sensors_read_ultrasonic(ULTRASONIC_LEFT);
    uint32_t now_ticks = clock_ticks();
    WheelCounters counters = sensors_read_counters();
    // 30 ms
    int right_cm = sensors_read_ultrasonic(ULTRASONIC_RIGHT);

    SensorReadings sensors = {
        .left_ultrasonic_cm = left_cm,
        .right_ultrasonic_cm = right_cm,
        .counters = counters
    };

    FinishStatus status = finish_update(&sensors, now_ticks);
    if (status == COMPLETE) {
        stop_finished();
    } else if (status == TOO_FAR) {
        fatal_error("Course overrun: no end wall found");
    }

    // Calculating PWM...
    MotorPWM target_pwm = navigation_update(&sensors);
    current_pwm = motors_ramp(current_pwm, target_pwm);
    motors_apply(current_pwm);
}

void led_on(uint8_t color) {
    GPIO_PORTF_DATA_R |= color;
}

void led_off(uint8_t color) {
    GPIO_PORTF_DATA_R &= ~color;
}

int main(void) {
    init();
    wait_for_buttons();
    led_off(ALL_LEDS);
    buzzer_play_start();
    led_on(ALL_LEDS);

    WheelCounters start_counters = sensors_read_counters();
    navigation_init(start_counters);
    finish_init(start_counters, clock_ticks());

    while (true) {
        loop();
    }
}
