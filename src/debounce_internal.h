#ifndef DEBOUNCE_INTERNAL_H
#define DEBOUNCE_INTERNAL_H

// Internal API for debounce. Not for application code — subject to change without notice.
// Included only by src/debounce.c and tests/test_debounce.c.

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

// Advance the vertical counter with the given raw sample. The sample must
// already be post-polarity (bit set means "pressed"), unlike debounce_tick()
// which reads DEBOUNCE_PIN_REG and applies DEBOUNCE_ACTIVE_LOW itself.
void debounce_step(uint8_t sample);

#ifdef __cplusplus
}
#endif

#endif
