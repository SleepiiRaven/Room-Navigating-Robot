#include "main.h"

void EnableInterrupts() {
__asm ( " CPSIE I   \n"
        " BX    LR  \n" );
}

void init(void) {
    MAP_FPULazyStackingEnable();
    ConfigureUART(115200, UART_CLOCK_RATE);

    UARTprintf("=== COMP 462 Final Project Started ===\n");
    UARTprintf(" by Morgan McMurray and Emma Schwartz \n");

    // Enable clock for used ports
    SYSCTL_RCGCGPIO_R |= PORTS_USED;
    // Wait for those clocks to enable
    while ((SYSCTL_PRGPIO_R & PORTS_USED) != PORTS_USED);

    // Unlock Port F
    GPIO_PORTF_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTF_CR_R |= 0b00000001;
    GPIO_PORTF_LOCK_R = 0b00000000;

    turn_init();
}

void loop(void) {
    turn_loop(); 
}


int main(void) {
    init();
    while (true) {
        loop();
    }
}


// void SysTick_Handler (void) {}
