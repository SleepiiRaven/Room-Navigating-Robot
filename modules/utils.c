//
// Morgan McMurray
// COMP 462 - Final Project | UTILS MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - A0 -i- (UART0 RX)
// - A1 -o- (UART0 TX)
// 
// Exposed functions
// - void clock_init(void)
// - uint32_t clock_ticks(void)
// - void uart_init(int baud, int clock_rate)
// - void delay_ms(int milliseconds)
// - void delay_us(int microseconds)
//

#include "main.h"

// Free-running timer: elapsed time includes sensor reads and serial logging.
void clock_init(void) {
    TIMER0_CTL_R = 0;
    TIMER0_CFG_R = TIMER_CFG_32_BIT_TIMER;
    TIMER0_TAMR_R = TIMER_TAMR_TAMR_PERIOD | TIMER_TAMR_TACDIR;
    TIMER0_TAILR_R = UINT32_MAX;
    TIMER0_TAV_R = 0;
    TIMER0_IMR_R = 0;
    TIMER0_CTL_R = TIMER_CTL_TAEN;
}

uint32_t clock_ticks(void) {
    return TIMER0_TAV_R;
}

void uart_init(int baud, int clock_rate) {
    // Configure GPIO Pins for UART mode.
    MAP_GPIOPinConfigure(GPIO_PA0_U0RX);
    MAP_GPIOPinConfigure(GPIO_PA1_U0TX);
    MAP_GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    // Use the internal 16MHz oscillator as the UART clock source.
    UARTClockSourceSet(UART0_BASE, UART_CLOCK_PIOSC);
    // Initialize the UART for console I/O.
    // Assumes uP clock is at 16 Mhz
    UARTStdioConfig(0, baud, clock_rate);
}

void delay_ms(int milliseconds) {
    MAP_SysCtlDelay((MAP_SysCtlClockGet() / 3000U) * milliseconds);
}

void delay_us(int microseconds) {
    MAP_SysCtlDelay((MAP_SysCtlClockGet() / 3000000U) * microseconds);
}
