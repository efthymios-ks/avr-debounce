#include "debounce.h"
#include "debounce_config.h"
#include "debounce_internal.h"

#ifdef __AVR__
#include <util/atomic.h>
#define DEBOUNCE_ATOMIC ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
#else
#define DEBOUNCE_ATOMIC
#endif

// Vertical-counter debouncing: eight pins debounced in parallel, three bytes of
// RAM, constant time per tick. Debounced state updates after four consecutive
// stable samples.
//
//   state   = debounced level per bit (what the application sees).
//   count_0 = low bit of the per-pin 2-bit stability counter.
//   count_1 = high bit of the per-pin 2-bit stability counter.
//   delta   = pins whose current sample differs from the debounced state.
//   edges_pressed  = 0 to 1 transitions since the last get_pressed() read.
//   edges_released = 1 to 0 transitions since the last get_released() read.

static volatile uint8_t state;
static volatile uint8_t count_0;
static volatile uint8_t count_1;
static volatile uint8_t edges_pressed;
static volatile uint8_t edges_released;

void debounce_init(void)
{
    state = 0;
    count_0 = 0;
    count_1 = 0;
    edges_pressed = 0;
    edges_released = 0;
}

void debounce_step(uint8_t sample)
{
    uint8_t previous = state;
    uint8_t delta = sample ^ previous;
    count_1 = (count_1 ^ count_0) & delta;
    count_0 = (uint8_t)(~count_0) & delta;
    uint8_t changes = (uint8_t)(~(count_0 | count_1)) & delta;
    uint8_t next = previous ^ changes;

    state = next;
    edges_pressed |= (uint8_t)(next & ~previous);
    edges_released |= (uint8_t)(previous & ~next);
}

void debounce_tick(void)
{
    uint8_t raw = (uint8_t)DEBOUNCE_PIN_REG;
#if DEBOUNCE_ACTIVE_LOW
    uint8_t sample = (uint8_t)~raw;
#else
    uint8_t sample = raw;
#endif
    debounce_step(sample);
}

uint8_t debounce_get_state(void)
{
    return state & (uint8_t)DEBOUNCE_MASK;
}

uint8_t debounce_get_pressed(void)
{
    uint8_t edges;
    DEBOUNCE_ATOMIC {
        edges = edges_pressed;
        edges_pressed = 0;
    }
    return edges & (uint8_t)DEBOUNCE_MASK;
}

uint8_t debounce_get_released(void)
{
    uint8_t edges;
    DEBOUNCE_ATOMIC {
        edges = edges_released;
        edges_released = 0;
    }
    return edges & (uint8_t)DEBOUNCE_MASK;
}
