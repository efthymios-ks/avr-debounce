#ifndef DEBOUNCE_CONFIG_H
#define DEBOUNCE_CONFIG_H

#include <avr/io.h>

// Which register holds the raw input level. Default: PIND.
#ifndef DEBOUNCE_PIN_REG
#define DEBOUNCE_PIN_REG PIND
#endif

// Which bits of DEBOUNCE_PIN_REG the library should debounce.
#ifndef DEBOUNCE_MASK
#define DEBOUNCE_MASK (1u << 2)
#endif

// Active-low (1 = pressed when input is low) or active-high (0 = pressed when input is low).
#ifndef DEBOUNCE_ACTIVE_LOW
#define DEBOUNCE_ACTIVE_LOW 1
#endif

#endif
