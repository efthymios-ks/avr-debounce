#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#include "debounce.h"
#include "debounce_config.h"
#include "io_macros.h"

// Default wiring (ATmega328P DIP-28):
//   BUTTON on PD2 (DIP pin 4) — internal pull-up enabled, pressed = low.
//   LED_STATE on PB0 (DIP pin 14) — mirrors the debounced button level.
//   LED_TOGGLE on PB1 (DIP pin 15) — toggles once per debounced press edge.
// Timer0 is configured for a 1 ms CTC interrupt that calls debounce_tick().

#define BUTTON D, 2
#define LED_STATE B, 0
#define LED_TOGGLE B, 1

#define BUTTON_MASK (1u << 2)

#ifndef F_CPU
#define F_CPU 8000000UL
#endif

// Timer0 compare value for 1 ms at F_CPU / 64. OCR = F_CPU / 64 / 1000 - 1.
#define TIMER0_OCR_1MS ((uint8_t)((F_CPU / 64UL / 1000UL) - 1UL))

static void setup_timer0_1ms(void)
{
#if defined(__AVR_ATmega328P__)
    // CTC mode, prescaler /64, OCR0A match raises TIMER0_COMPA.
    TCCR0A = (uint8_t)(1u << WGM01);
    TCCR0B = (uint8_t)((1u << CS01) | (1u << CS00));
    OCR0A = TIMER0_OCR_1MS;
    TIMSK0 = (uint8_t)(1u << OCIE0A);
#elif defined(__AVR_ATmega32__)
    // CTC mode, prescaler /64, OCR0 match raises TIMER0_COMP.
    TCCR0 = (uint8_t)((1u << WGM01) | (1u << CS01) | (1u << CS00));
    OCR0 = TIMER0_OCR_1MS;
    TIMSK = (uint8_t)(1u << OCIE0);
#else
#error "Unsupported MCU for demo timer setup. Add a branch for your target."
#endif
}

#if defined(__AVR_ATmega328P__)
ISR(TIMER0_COMPA_vect)
{
    debounce_tick();
}
#elif defined(__AVR_ATmega32__)
ISR(TIMER0_COMP_vect)
{
    debounce_tick();
}
#endif

int main(void)
{
    IO_MODE(BUTTON, IO_INPUT);
    IO_WRITE(BUTTON, IO_HIGH); // Enable internal pull-up.

    IO_MODE(LED_STATE, IO_OUTPUT);
    IO_WRITE(LED_STATE, IO_LOW);
    IO_MODE(LED_TOGGLE, IO_OUTPUT);
    IO_WRITE(LED_TOGGLE, IO_LOW);

    debounce_init();
    setup_timer0_1ms();
    sei();

    while (1) {
        uint8_t level = debounce_get_state() & BUTTON_MASK;
        IO_WRITE(LED_STATE, level ? IO_HIGH : IO_LOW);

        if (debounce_get_pressed() & BUTTON_MASK) {
            IO_TOGGLE(LED_TOGGLE);
        }
    }
}
