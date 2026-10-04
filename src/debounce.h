#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// Initialise internal debounce state. Call once at startup before enabling the tick ISR.
void debounce_init(void);

// Advance the debouncer by one sample. Call from a ~1 ms timer ISR.
void debounce_tick(void);

// Return the current debounced state. Bit N is 1 when input N is "pressed"
// (after accounting for DEBOUNCE_ACTIVE_LOW and masked by DEBOUNCE_MASK).
uint8_t debounce_get_state(void);

// Return a bitmask of inputs that transitioned 0 to 1 (press edge) since the
// previous call. The internal edge accumulator is cleared on read.
uint8_t debounce_get_pressed(void);

// Return a bitmask of inputs that transitioned 1 to 0 (release edge) since the
// previous call. The internal edge accumulator is cleared on read.
uint8_t debounce_get_released(void);

#ifdef __cplusplus
}
#endif

#endif
