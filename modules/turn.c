#include "main.h"

// 
// Pins used
// - F0 -i- 50 cm
// - F4 -i- 300 cm
// 

#define START_HEADING 0

int current_heading = START_HEADING;
int PWM_left = 0;
int PWM_right = 0;

int left_ultrasonic_cm() {
    if ((GPIO_PORTF_DATA_R & ~0b00000001) == 0) {
        return 50;
    }
    return 300;
}
    
int right_ultrasonic_cm() {
    if ((GPIO_PORTF_DATA_R & ~0b00010000) == 0) {
        return 50;
    }
    return 300;
}

void turn_init() {
    // Initialize pins
    GPIO_PORTF_DEN_R |= 0b00010001; // digital enable bits 0 and 4 on PORTF
    GPIO_PORTF_DIR_R |= 0b00000000; // all pins as output pins
    GPIO_PORTF_PUR_R |= 0b00010001; // select bits 0,4 pullup
}

void turn_loop() {
    UARTprintf("%d - %d => %d - %d\n", left_ultrasonic_cm(), right_ultrasonic_cm(), PWM_left, PWM_right);

    
}