//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | ERRORS MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - A6 -o- Left Motor + (IN1), held LOW on error
// - A7 -o- Left Motor - (IN2), held LOW on error
// - D0 -o- Right Motor + (IN3), held LOW on error
// - D1 -o- Right Motor - (IN4), held LOW on error
// - F1 -o- Red LED
// - A0/A1 -- UART0 (error messages)
// 
// Exposed functions
// - void fatal_error(const char *message)
//

#include "main.h"

void fatal_error(const char *message) {
    // we are NOT letting the default settings control what happens on a fatal error
    IntMasterDisable();

    // Stop PWM before doing any logging, including faults during startup.
    if (SYSCTL_PRPWM_R & 0b00000010) {
        PWM1_ENABLE_R &= ~0b00001100;
        PWM1_1_CTL_R = 0;
    }
    if (SYSCTL_PRPWM_R & 0b00000001) {
        PWM0_ENABLE_R &= ~0b11000000;
        PWM0_3_CTL_R = 0;
    }

    // Hold all four motor inputs LOW instead of leaving them on PWM.
    if (SYSCTL_PRGPIO_R & 0b00000001) {
        GPIO_PORTA_DATA_R &= ~0b11000000;
        GPIO_PORTA_AFSEL_R &= ~0b11000000;
        GPIO_PORTA_DIR_R |= 0b11000000;
        GPIO_PORTA_DEN_R |= 0b11000000;
    }
    if (SYSCTL_PRGPIO_R & 0b00001000) {
        GPIO_PORTD_DATA_R &= ~0b00000011;
        GPIO_PORTD_AFSEL_R &= ~0b00000011;
        GPIO_PORTD_DIR_R |= 0b00000011;
        GPIO_PORTD_DEN_R |= 0b00000011;
    }

    // Make the indicator available even if normal initialization did not finish.
    GPIO_PORTF_AFSEL_R &= ~ALL_LEDS;
    GPIO_PORTF_AMSEL_R &= ~ALL_LEDS;
    GPIO_PORTF_DIR_R |= ALL_LEDS;
    GPIO_PORTF_DEN_R |= ALL_LEDS;
    led_off(ALL_LEDS);
    led_on(RED_LED);

    // This project uses polling UART output, so interrupts can stay disabled.
    uart_init(UART_BAUD_RATE, SYS_CLOCK_RATE);
    while (true) {
        led_on(RED_LED);
        UARTprintf("ERROR: %s\n", message);
        delay_ms(500);
        led_off(RED_LED);
        delay_ms(500);
    }
}
