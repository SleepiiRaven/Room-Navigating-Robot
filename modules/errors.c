#include "main.h"

void fatal_error(const char *message) {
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
    SYSCTL_RCGCGPIO_R |= 0b00100000;
    while (!(SYSCTL_PRGPIO_R & 0b00100000)) {}
    GPIO_PORTF_AFSEL_R &= ~(RED_LED | GREEN_LED | BLUE_LED);
    GPIO_PORTF_AMSEL_R &= ~(RED_LED | GREEN_LED | BLUE_LED);
    GPIO_PORTF_DIR_R |= RED_LED | GREEN_LED | BLUE_LED;
    GPIO_PORTF_DEN_R |= RED_LED | GREEN_LED | BLUE_LED;
    led_off(RED_LED | GREEN_LED | BLUE_LED);
    led_on(RED_LED);

    // This project uses polling UART output, so interrupts can stay disabled.
    ConfigureUART(115200, SYS_CLOCK_RATE);
    while (true) {
        led_on(RED_LED);
        UARTprintf("ERROR: %s\n", message);
        DelayMS(500);
        led_off(RED_LED);
        DelayMS(500);
    }
}
