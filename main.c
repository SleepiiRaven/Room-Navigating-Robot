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

void led_on(uint8_t color) {
    GPIO_PORTF_DATA_R |= color;
}

void led_off(uint8_t color) {
    GPIO_PORTF_DATA_R &= ~color;
}

void init(void) {
    MAP_FPULazyStackingEnable();
    ConfigureUART(115200, SYS_CLOCK_RATE);

    UARTprintf("==== COMP 462 Final Project Software Started ====\n");
    UARTprintf("      by Morgan McMurray and Emma Schwartz. \n");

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

    motors_init();
    sensors_init();
}

void wait_for_buttons(void) {
    int held_ms = 0;

    while (held_ms < 500) {
        DelayMicroS(1000);

        if ((GPIO_PORTF_DATA_R & 0b00010001) == 0)
            held_ms++;
        else
            held_ms = 0;
    }

    UARTprintf("Startup complete!\n");
}

void loop(void) {
    int heading = read_compass();
    Acceleration acceleration = read_accelerometer();
    WheelCounters counters = read_counters();

    int left_cm = read_ultrasonic(0);
    DelayMS(30);

    int right_cm = read_ultrasonic(1);

    if (heading < 0) {
        UARTprintf("Compass: read failed\n");
        led_off(BLUE_LED);
        led_on(GREEN_LED | RED_LED);
        return;
    }

    if (!acceleration.valid) {
        UARTprintf("Accelerometer: read failed\n");
        led_off(BLUE_LED);
        led_on(GREEN_LED | RED_LED);
        return;
    }

    if (left_cm < 0) {
        UARTprintf("Left ultrasonic: timeout\n");
        led_off(BLUE_LED);
        led_on(GREEN_LED | RED_LED);
        return;
    }
    if (right_cm < 0) {
        UARTprintf("Right ultrasonic: timeout\n");
        led_off(BLUE_LED);
        led_on(GREEN_LED | RED_LED);
        return;
    }

    SensorReadings sensors = {
        .left_us_cm = left_cm,
        .right_us_cm = right_cm,
        .heading = heading,
        .counters = counters,
        .acceleration = acceleration
    };

    MotorPWM target_pwm = calculate_pwm(&sensors, current_pwm, initial_heading);

    current_pwm = move_towards_pwm(current_pwm, target_pwm);

    UARTprintf("======\nPWM:\n- L: %d\n- R: %d\n======\n", current_pwm.left, current_pwm.right);

    apply_pwm(current_pwm);

    DelayMS(30);
}


int main(void) {
    init();

    wait_for_buttons();

    initial_heading = read_compass();

    while (true) {
        loop();
    }
}


// void SysTick_Handler (void) {}
