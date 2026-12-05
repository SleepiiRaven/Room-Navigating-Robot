//
// Emma Schwartz
// COMP 462 - Final Project | BUZZER MODULE
// Fall 2026
// Kurt Zierhut
//

//
// Pins used
// - E1 -o- Buzzer
//
// Exposed functions
// - void buzzer_init(void)
// - void buzzer_tone(int frequency_hz, int duration_ms)
// - void buzzer_play_start(void)
// - void buzzer_play_finish(void)
//

#include "main.h"

#define PORT_E 0b00010000
#define BUZZER_PIN 0b00000010
#define CLOCK_TICKS_PER_MS (SYS_CLOCK_RATE / 1000)

// Note frequencies used for the jingles that the buzzer makes
#define NOTE_C4 262
#define NOTE_D4 294
#define NOTE_E4 330
#define NOTE_F4 349
#define NOTE_G4 392
#define NOTE_C5 523
#define NOTE_E5 659
#define NOTE_F5 698
#define NOTE_G5 784
#define NOTE_C6 1047

// Note lengths and time signatures used in the buzzer jingles
#define BPM 137
#define QUARTER (60000 / BPM)
#define EIGHTH (QUARTER / 2)
#define SIXTEENTH (QUARTER / 4)
#define DOTTED_EIGHTH (QUARTER * 3 / 8)
#define HALF (QUARTER * 2)
#define REST 0

typedef struct {
    int frequency_hz;
    int duration_ms;
} Note;

// These are the 3 beeps at the beginning of the robot run
static const Note start_jingle[] = {
    {NOTE_C5, 120}, {REST, 40},
    {NOTE_E5, 120}, {REST, 40},
    {NOTE_G5, 250}
};

// "Material Girl" by Madonna
static const Note finish_fanfare[] = {
    {REST, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},

    {NOTE_C4, QUARTER},
    {NOTE_C4, EIGHTH},
    {NOTE_D4, EIGHTH},
    {NOTE_D4, QUARTER},
    {REST, EIGHTH},

    {NOTE_D4, EIGHTH},
    {NOTE_D4, EIGHTH},
    {NOTE_D4, EIGHTH},

    {NOTE_C4, DOTTED_EIGHTH},
    {NOTE_E4, SIXTEENTH},
    {NOTE_C4, EIGHTH},
    {NOTE_E4, EIGHTH},
    {NOTE_E4, QUARTER},
    {REST, EIGHTH},

    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},
    {NOTE_C4, EIGHTH},

    {NOTE_D4, DOTTED_EIGHTH},
    {NOTE_E4, SIXTEENTH},
    {NOTE_D4, EIGHTH},
    {NOTE_E4, EIGHTH},
    {NOTE_E4, QUARTER}
};

static void buzzer_off(void) {
    GPIO_PORTE_DATA_R &= ~BUZZER_PIN;
}

static void wait_ms(int duration_ms) {
    uint32_t start_ticks = clock_ticks();
    while (clock_ticks() - start_ticks < (uint32_t)duration_ms * CLOCK_TICKS_PER_MS) {}
}

static void play(const Note *notes, int count) {
    for (int i = 0; i < count; i++) {
        buzzer_tone(notes[i].frequency_hz, notes[i].duration_ms);
    }
}

// Initialize port E, turn on the clock, turn off analog, turn off UART (alternate function), enable digital I/O, set to output 
void buzzer_init(void) {
    SYSCTL_RCGCGPIO_R |= PORT_E;
    while (!(SYSCTL_PRGPIO_R & PORT_E)) {}

    GPIO_PORTE_AFSEL_R &= ~BUZZER_PIN;
    GPIO_PORTE_AMSEL_R &= ~BUZZER_PIN;
    GPIO_PORTE_DEN_R |= BUZZER_PIN;
    GPIO_PORTE_DIR_R |= BUZZER_PIN;

    buzzer_off();
}

// Plays buzzer sounds based on inputted frequency and duration, controlled by pulse width modulation
void buzzer_tone(int frequency_hz, int duration_ms) {
    
    // Turns off buzzer for specified time period when there's a rest note
    if (frequency_hz == REST) {
        buzzer_off();
        wait_ms(duration_ms);
        return;
    }

    uint32_t half_period_ticks = SYS_CLOCK_RATE / (2 * frequency_hz);
    uint32_t duration_ticks = (uint32_t)duration_ms * CLOCK_TICKS_PER_MS;
    uint32_t start_ticks = clock_ticks();
    uint32_t toggle_ticks = start_ticks;

    // Plays all other notes for the specified duration
    while (clock_ticks() - start_ticks < duration_ticks) {

        // If over half the time has passed for the note to be played, make noise on the buzzer and get that note to HURRY UP
        // Pretty sure this is to account for the *slightly* inaccurate timekeeping of the custom delay_ms function
        if (clock_ticks() - toggle_ticks >= half_period_ticks) {
            GPIO_PORTE_DATA_R ^= BUZZER_PIN;
            toggle_ticks += half_period_ticks;
        }
    }

    // Turns off buzzer after note is played
    buzzer_off();
}

void buzzer_play_start(void) {
    play(start_jingle, sizeof(start_jingle) / sizeof(start_jingle[0]));
}

void buzzer_play_finish(void) {
    play(finish_fanfare, sizeof(finish_fanfare) / sizeof(finish_fanfare[0]));
}
