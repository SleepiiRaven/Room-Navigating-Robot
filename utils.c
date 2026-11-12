#include "main.h"

void ConfigureUART(int baud, int clock_rate){
    // Enable the GPIO Peripheral used by the UART.
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    // Enable UART0
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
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

void DelayMS(int milliseconds) {
    MAP_SysCtlDelay((MAP_SysCtlClockGet() / 3000U) * milliseconds);
}

void DelayMicroS(int microseconds) {
    MAP_SysCtlDelay((MAP_SysCtlClockGet() / 3000000U) * microseconds);
}
