# avr-debounce

Low-overhead button debouncing for AVR using a vertical-counter algorithm.

[![ci](https://github.com/efthymios-ks/avr-debounce/actions/workflows/ci.yml/badge.svg)](https://github.com/efthymios-ks/avr-debounce/actions/workflows/ci.yml)

## Features
- Debounces up to eight pins from a single port register in parallel.
- Vertical counter: three bytes of RAM for state and two counter bits per pin.
- O(1) work per tick — no per-sample loops, no history buffer.
- Reports debounced level plus press / release edges, with edge-latch semantics.
- Fully host-testable: the vertical-counter step is a pure function the tests call directly.
- Configurable via `-D` macros — no edits required to use a different pin register, mask, or polarity.

## Supported MCUs and toolchain
Any AVR with a port input register (`PINx`).  
Verified on ATmega328P (default, DIP-28) and ATmega32,  
built with avr-gcc using `-std=gnu99`.

## Wiring (default demo, ATmega328P DIP-28)

| Signal     | Device pin            | AVR pin | DIP-28 | Config                     | Description                                              |
|------------|-----------------------|---------|--------|----------------------------|----------------------------------------------------------|
| BUTTON     | Push button, leg 1    | PD2     | 4      | `DEBOUNCE_MASK = 1 << 2`   | Input with internal pull-up; pressed = low (active-low). |
| GND        | Push button, leg 2    | GND     | 8      | —                          | Button connects the input to ground.                     |
| LED_STATE  | LED anode (via 330 Ω) | PB0     | 14     | `#define LED_STATE B, 0`   | Output; mirrors the debounced button level.              |
| GND        | LED cathode           | GND     | 8      | —                          | LED return.                                              |
| LED_TOGGLE | LED anode (via 330 Ω) | PB1     | 15     | `#define LED_TOGGLE B, 1`  | Output; toggles once per debounced press edge.           |
| GND        | LED cathode           | GND     | 8      | —                          | LED return.                                              |

Timer0 runs CTC at 1 ms (prescaler /64, OCR = `F_CPU / 64000 - 1`), calling `debounce_tick()` from the compare-match ISR.

## Quick start

```c
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include "debounce.h"

#define BUTTON_MASK (1u << 2)

ISR(TIMER0_COMPA_vect)
{
    // Sample the pin register once per 1 ms tick.
    debounce_tick();
}

int main(void)
{
    // Configure PD2 as input with the internal pull-up enabled.
    DDRD &= (uint8_t)~(1u << 2);
    PORTD |= (uint8_t)(1u << 2);

    // CTC mode, prescaler /64, 1 ms match at F_CPU = 8 MHz.
    TCCR0A = (uint8_t)(1u << WGM01);
    TCCR0B = (uint8_t)((1u << CS01) | (1u << CS00));
    OCR0A = (uint8_t)((F_CPU / 64UL / 1000UL) - 1UL);
    TIMSK0 = (uint8_t)(1u << OCIE0A);

    debounce_init();
    sei();

    while (1) {
        uint8_t state = debounce_get_state();
        uint8_t pressed_now = debounce_get_pressed();

        if (pressed_now & BUTTON_MASK) {
            // Rising edge: button just went down this tick.
        }

        if (state & BUTTON_MASK) {
            // Button is currently held.
        }
    }
}
```

Full worked example in [`examples/demo.c`](examples/demo.c).

## API

### debounce_init
- `void debounce_init(void)`
- Does: clears internal state so no stale edges fire on the first tick.
- Notes: call once at startup before enabling the tick ISR.

### debounce_tick
- `void debounce_tick(void)`
- Does: samples `DEBOUNCE_PIN_REG`, applies `DEBOUNCE_ACTIVE_LOW`, and advances the vertical counter by one step.
- Notes: call from a ~1 ms timer ISR. Debounced state updates after four consecutive stable samples (~4 ms at the default tick rate).

### debounce_get_state
- `uint8_t debounce_get_state(void)`
- Does: returns the current debounced bitmask.
- Returns: bit N is 1 when input N is "pressed" (after `DEBOUNCE_ACTIVE_LOW` and masked by `DEBOUNCE_MASK`).

### debounce_get_pressed
- `uint8_t debounce_get_pressed(void)`
- Does: returns bits that transitioned 0 to 1 (press edge) since the previous call.
- Returns: bitmask of newly-pressed inputs.
- Notes: the internal edge accumulator is cleared on read. The read-and-clear runs inside `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)` so edges added by the ISR between read and clear are not lost.

### debounce_get_released
- `uint8_t debounce_get_released(void)`
- Does: returns bits that transitioned 1 to 0 (release edge) since the previous call.
- Returns: bitmask of newly-released inputs.
- Notes: same read-and-clear atomicity as `debounce_get_pressed`.

## Configuration

### DEBOUNCE_PIN_REG
- `#define DEBOUNCE_PIN_REG PIND`
- Does: selects the port input register the library samples each tick.
- Notes: all debounced inputs must sit on the same `PINx` register.

### DEBOUNCE_MASK
- `#define DEBOUNCE_MASK (1u << 2)`
- Does: selects which bits of `DEBOUNCE_PIN_REG` the library debounces.
- Notes: bits not in the mask are ignored and read back as 0 from the getters.

### DEBOUNCE_ACTIVE_LOW
- `#define DEBOUNCE_ACTIVE_LOW 1`
- Does: inverts the raw sample before storing. `1` means pressed when the input is low (pull-up wiring); `0` means pressed when the input is high.

## Memory usage
Before/after comparison on ATmega32 (v1's historical target).

| Build | Flash / RAM |
|-------|------------:|
| v1 (ATmega32, -Os) | did not build |
| v2 (ATmega32, -Os) | 406 B / 5 B |

## Build, test, simulate

```powershell
.\Build.ps1
.\Build.ps1 -AllMcus -DebugBuild
.\Build.ps1 -Test
.\Simulate.ps1
.\Simulate.ps1 -NoLaunch
```

`Build.ps1` installs the AVR toolchain (and host gcc for `-Test`) on first run into a per-user cache,  
with no admin and no system-wide `PATH` changes.  
Add `-RemoveTools` to uninstall what the script installed;  
pass `-NoInstall` to fail loudly instead for air-gapped or CI use.

## Limitations
- Samples a single port register per tick — all debounced inputs must share one `PINx`.
- The four-tick confirmation window is baked into the two-bit counter; change the tick frequency to change the confirmation time.
- `debounce_tick()` is intended for a timer ISR. The edge getters are safe to call from the main loop; `debounce_get_state()` is a single-byte load and does not need extra protection.

## Changelog and license
See [CHANGELOG.md](CHANGELOG.md).  
MIT — see [LICENSE](LICENSE).
