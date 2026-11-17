//
// Morgan McMurray and Emma Schwartz
// COMP 462 - Final Project | SENSORS MODULE
// Fall 2026
// Kurt Zierhut
//

// 
// Pins used
// - D2 -o- Left US TRIG
// - D3 -o- Right US TRIG
// - D6 -i- Left US ECHO
// - D7 -i- Right US ECHO
// - B2 -o- IMU SCL
// - B3 -i/o- IMU SDA
// - A2 -i- Left wheel counter
// - A3 -i- Right wheel counter
// 
// Exposed functions
// - int read_ultrasonic(int mod) 
// - int read_compass(void)
// - Acceleration read_accelerometer(void)
//

#include "main.h"

#define LEFT_TRIG 0b00000100
#define LEFT_ECHO 0b01000000

static volatile uint32_t left_counter_ticks = 0;
static volatile uint32_t right_counter_ticks = 0;

bool wait_for_i2c(void) {
    int timeout = 10000;

    while (I2C0_MCS_R & 0b00000001) {
        if (--timeout <= 0) {
            UARTprintf("I2C timeout!\n");
            return false;
        }
    }

    return true;
}

void sensors_init(void) {
    const uint32_t i2c_frequency_hz = 100000;

    const uint8_t configuration[][3] = {
        {0b00111100, 0b00000000, 0b00010100},
        {0b00111100, 0b00000001, 0b00000000},
        {0b00111100, 0b00000010, 0b00000000},
        {0b00110010, 0b00100000, 0b01000111},
        {0b00110010, 0b00100001, 0b00000000},
        {0b00110010, 0b00100010, 0b00000000},
        {0b00110010, 0b00100011, 0b00000000},
        {0b00110010, 0b00100100, 0b00000000},
        {0b00110010, 0b00100101, 0b00000000}
    };

    int i;

    // Enable clocks for ports A, B, D and I2C0.
    SYSCTL_RCGCGPIO_R |= 0b00001011;
    SYSCTL_RCGCI2C_R |= 0b00000001;

    while ((SYSCTL_PRGPIO_R & 0b00001011) != 0b00001011);
    while (!(SYSCTL_PRI2C_R & 0b00000001));

    // A2/A3: wheel counter digital inputs.
    GPIO_PORTA_AFSEL_R &= ~0b00001100;
    GPIO_PORTA_AMSEL_R &= ~0b00001100;
    GPIO_PORTA_PCTL_R &= ~(0b11111111u << 8);
    GPIO_PORTA_DIR_R &= ~0b00001100;
    GPIO_PORTA_PUR_R &= ~0b00001100;
    GPIO_PORTA_PDR_R &= ~0b00001100;
    GPIO_PORTA_DEN_R |= 0b00001100;

    GPIO_PORTA_IM_R &= ~0b00001100;
    GPIO_PORTA_IS_R &= ~0b00001100;
    GPIO_PORTA_IBE_R &= ~0b00001100;
    GPIO_PORTA_IEV_R |= 0b00001100;
    GPIO_PORTA_ICR_R = 0b00001100;
    GPIO_PORTA_IM_R |= 0b00001100;

    NVIC_EN0_R = 0b00000001;

    // Unlock D7 so it can be used as a GPIO input.
    GPIO_PORTD_LOCK_R = GPIO_LOCK_KEY;
    GPIO_PORTD_CR_R |= 0b10000000;

    // D2/D3: trigger outputs. D6/D7: echo inputs.
    GPIO_PORTD_AFSEL_R &= ~0b11001100;
    GPIO_PORTD_AMSEL_R &= ~0b11001100;
    GPIO_PORTD_PCTL_R &= ~0b11111111000000001111111100000000u;
    GPIO_PORTD_ODR_R &= ~0b11001100;
    GPIO_PORTD_PUR_R &= ~0b11001100;
    GPIO_PORTD_PDR_R &= ~0b11001100;

    // Start both trigger signals LOW.
    GPIO_PORTD_DATA_R &= ~0b00001100;
    GPIO_PORTD_DIR_R &= ~0b11000000;
    GPIO_PORTD_DIR_R |= 0b00001100;
    GPIO_PORTD_DEN_R |= 0b11001100;

    GPIO_PORTD_LOCK_R = 0;

    // B2/B3: select the I2C0 alternate functions.
    GPIO_PORTB_AMSEL_R &= ~0b00001100;
    GPIO_PORTB_AFSEL_R |= 0b00001100;
    GPIO_PORTB_PCTL_R &= ~(0b11111111u << 8);
    GPIO_PORTB_PCTL_R |= (0b00110011u << 8);
    GPIO_PORTB_DEN_R |= 0b00001100;

    // SDA uses open drain. SCL is controlled by the I2C peripheral.
    GPIO_PORTB_ODR_R |= 0b00001000;
    GPIO_PORTB_ODR_R &= ~0b00000100;
    GPIO_PORTB_PUR_R &= ~0b00001100;
    GPIO_PORTB_PDR_R &= ~0b00001100;

    // Enable I2C0 master mode and set the bus speed.
    I2C0_MCR_R = 0b00010000;
    I2C0_MTPR_R =
        ((SYS_CLOCK_RATE + 20 * i2c_frequency_hz - 1)
        / (20 * i2c_frequency_hz)) - 1;

    // Allow the sensors to finish powering up.
    DelayMicroS(10000);

    for (i = 0; i < 9; i++) {
        I2C0_MSA_R = configuration[i][0];
        I2C0_MDR_R = configuration[i][1];
        I2C0_MCS_R = 0b00000011;

        DelayMicroS(10);
        if (!wait_for_i2c()) return;

        if (I2C0_MCS_R & 0b00000010) {
            if (!(I2C0_MCS_R & 0b00010000)) {
                I2C0_MCS_R = 0b00000100;
                DelayMicroS(10);
                if (!wait_for_i2c()) return;
            }

            UARTprintf("Sensor initialization failed.\n");
            return;
        }

        I2C0_MDR_R = configuration[i][2];
        I2C0_MCS_R = 0b00000101;

        DelayMicroS(10);
        if (!wait_for_i2c()) return;

        if (I2C0_MCS_R & 0b00000010) {
            UARTprintf("Sensor initialization failed.\n");
            return;
        }
    }

    // Allow initial accelerometer and compass samples to complete.
    DelayMicroS(100000);
}

int read_ultrasonic(int mod) {
    if (mod > 1 || mod < 0) {
        return -1;
    }

    uint8_t trig_pin = LEFT_TRIG << mod;
    uint8_t echo_pin = LEFT_ECHO << mod;
    
    GPIO_PORTD_DATA_R |= trig_pin;

    DelayMicroS(10);

    GPIO_PORTD_DATA_R &= ~trig_pin;

    // Wait for ECHO to go HIGH
    int timeout = 30000;

    while (!(GPIO_PORTD_DATA_R & echo_pin)) {
        DelayMicroS(1);

        if (timeout <= 0) {
            // Echo never arrived
            UARTprintf("Timeout: Ultrasonic sensor never returned an echo.\n");
            return -1;
        }

        timeout -= 1;
    }

    // Measure ECHO HIGH duration
    int duration = 0;
    timeout = 30000;

    while (GPIO_PORTD_DATA_R & echo_pin) {
        DelayMicroS(1);
        duration++;

        if (--timeout <= 0) {
            // Echo stayed HIGH too long, object is too far away.
            return -1;
        }
    }

    int distance = (duration * 343) / 20000;

    return distance;
}

static int COMPASS_X_OFFSET = 0;
static int COMPASS_Y_OFFSET = 0;

static const int ACCEL_X_OFFSET = -1200;
static const int ACCEL_Y_OFFSET = -700;
static const int ACCEL_Z_OFFSET = -2800;
static const float ACCEL_COUNTS_PER_M_S2 = 1734.0f;

bool read_compass_raw(int16_t *x, int16_t *y) {
    uint8_t data[6];

    I2C0_MSA_R = 0b00111100;
    I2C0_MDR_R = 0b00000011;
    I2C0_MCS_R = 0b00000111;

    DelayMicroS(10);

    if (!wait_for_i2c()) return false;
    if (I2C0_MCS_R & 0b00000010) return false;

    I2C0_MSA_R = 0b00111101;

    for (int i = 0; i < 6; i++) {
        if (i == 0)
            I2C0_MCS_R = 0b00001011;
        else if (i == 5)
            I2C0_MCS_R = 0b00000101;
        else
            I2C0_MCS_R = 0b00001001;

        DelayMicroS(10);

        if (!wait_for_i2c()) return false;

        if (I2C0_MCS_R & 0b00000010) {
            if (!(I2C0_MCS_R & 0b00010000)) {
                I2C0_MCS_R = 0b00000100;
                wait_for_i2c();
            }

            return false;
        }

        data[i] = I2C0_MDR_R;
    }

    *x = (int16_t)((data[0] << 8) | data[1]);
    *y = (int16_t)((data[4] << 8) | data[5]);

    return true;
}

int read_compass(void) {
    int16_t x, y;

    if (!read_compass_raw(&x, &y))
        return -1;

    int heading = i_atan2(
        x - COMPASS_X_OFFSET,
        y - COMPASS_Y_OFFSET
    ) % 360;

    return heading < 0 ? heading + 360 : heading;
}

bool calibrate_compass(void) {
    int16_t x, y;

    int x_min = 32767;
    int x_max = -32768;
    int y_min = 32767;
    int y_max = -32768;

    int samples = 0;

    UARTprintf("==== COMPASS CALIBRATION ====\n");
    UARTprintf("Rotating robot...\n");

    apply_pwm((MotorPWM){-PWM_MIN, PWM_MIN});

    for (int i = 0; i < 50; i++) {
        if (read_compass_raw(&x, &y)) {
            if (x < x_min) x_min = x;
            if (x > x_max) x_max = x;

            if (y < y_min) y_min = y;
            if (y > y_max) y_max = y;

            samples++;
        }

        DelayMS(100);
    }

    apply_pwm((MotorPWM){0, 0});

    UARTprintf("Samples: %d / 300\n", samples);
    UARTprintf("X min: %d, max: %d\n", x_min, x_max);
    UARTprintf("Y min: %d, max: %d\n", y_min, y_max);

    if (samples < 40) {
        UARTprintf("Calibration failed: Not enough successful readings.\n");
        return false;
    }

    if (x_max <= x_min) {
        UARTprintf("Calibration failed: X values aren't changing.\n");
        return false;
    }

    if (y_max <= y_min) {
        UARTprintf("Calibration failed: Y values aren't changing.\n");
        return false;
    }

    COMPASS_X_OFFSET = (x_min + x_max) / 2;
    COMPASS_Y_OFFSET = (y_min + y_max) / 2;

    UARTprintf("Calibration complete!\n");
    UARTprintf("X range: %d to %d\n", x_min, x_max);
    UARTprintf("Y range: %d to %d\n", y_min, y_max);
    UARTprintf("X offset: %d\n", COMPASS_X_OFFSET);
    UARTprintf("Y offset: %d\n", COMPASS_Y_OFFSET);

    return true;
}

Acceleration read_accelerometer(void) {
    Acceleration result = {0};
    uint8_t data[6];
    int i;
    int16_t x, y, z;

    // Select the first data register and enable automatic register increment.
    I2C0_MSA_R = 0b00110010;
    I2C0_MDR_R = 0b10101000;
    I2C0_MCS_R = 0b00000111;

    DelayMicroS(10);
    if (!wait_for_i2c()) return result;

    if (I2C0_MCS_R & 0b00000010)
        return result;

    // Switch to reading from the accelerometer.
    I2C0_MSA_R = 0b00110011;

    for (i = 0; i < 6; i++) {
        if (i == 0)
            I2C0_MCS_R = 0b00001011;  // Start and acknowledge.
        else if (i == 5)
            I2C0_MCS_R = 0b00000101;  // Read final byte and stop.
        else
            I2C0_MCS_R = 0b00001001;  // Continue and acknowledge.

        DelayMicroS(10);
        if (!wait_for_i2c()) return result;

        if (I2C0_MCS_R & 0b00000010) {
            // Stop unless another master has taken control of the bus.
            if (!(I2C0_MCS_R & 0b00010000)) {
                I2C0_MCS_R = 0b00000100;
                DelayMicroS(10);
                if (!wait_for_i2c()) return result;
            }

            return result;
        }

        data[i] = I2C0_MDR_R;
    }

    // Data order is X low/high, Y low/high, Z low/high.
    x = (int16_t)((data[1] << 8) | data[0]);
    y = (int16_t)((data[3] << 8) | data[2]);
    z = (int16_t)((data[5] << 8) | data[4]);

    // Apply calibration and convert to m/s².
    result.x = (x - ACCEL_X_OFFSET) / ACCEL_COUNTS_PER_M_S2;
    result.y = (y - ACCEL_Y_OFFSET) / ACCEL_COUNTS_PER_M_S2;
    result.z = (z - ACCEL_Z_OFFSET) / ACCEL_COUNTS_PER_M_S2;
    result.valid = true;

    return result;
}

WheelCounters read_counters(void) {
    WheelCounters counters = {
        .left = left_counter_ticks,
        .right = right_counter_ticks
    };

    return counters;
}

void GPIOPortA_Handler(void) {
    uint32_t pending = GPIO_PORTA_MIS_R & 0b00001100;

    GPIO_PORTA_ICR_R = pending;

    if (pending & 0b00000100)
        left_counter_ticks++;

    if (pending & 0b00001000)
        right_counter_ticks++;
}