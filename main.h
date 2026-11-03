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

#define UART_CLOCK_RATE 16000000U
#define CLOCK_TICKS_PER_MICROSECOND 16
#define MICROSECONDS_PER_SECOND 1000000

void ConfigureUART(int baud, int clock_rate);
void Delay(uint32_t count);
void DelayMicroseconds(uint32_t microseconds);
int i_atan2(int x, int y);
int i_sin(int angle);
int i_cos(int angle);
void EnableInterrupts(void);

void SysTick_Handler(void);
void PortF_Handler(void);

void turn_loop(void);
void turn_init(void);

// Ports used:
// - F
#define PORTS_USED 0b00100000