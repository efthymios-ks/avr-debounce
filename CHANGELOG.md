# Changelog

## v2.0.0 — 2026-10-04

Complete rewrite.  
All public symbols are renamed and the storage algorithm has changed,  
so this release is a hard break with v1.  
Portfolio project, no backward-compatibility shims.

### Renames

| v1                                     | v2                                                                                         |
|----------------------------------------|--------------------------------------------------------------------------------------------|
| `DebounceISR()`                        | `debounce_tick()` (call from timer ISR)                                                    |
| `DebounceGet()`                        | `debounce_get_state()`                                                                     |
| —                                      | `debounce_init()`, `debounce_get_pressed()`, `debounce_get_released()` (new)               |
| `DEBOUNCE_MAX`, hardcoded `PINA`       | `DEBOUNCE_PIN_REG`, `DEBOUNCE_MASK`, `DEBOUNCE_ACTIVE_LOW`                                 |
| `DebounceBuffer[DEBOUNCE_MAX]` (RAM)   | `state`, `count_0`, `count_1`, `edges_pressed`, `edges_released` (5 bytes, `static` in .c) |

### Fixes

- Build failure: `inline` functions in `main.c` were declared without external definitions,  
  which fails to link at any optimisation level.  
  The new library puts all code in `src/debounce.c` as regular functions.
- `DDRA &= (1<<0)` and `PORTA &= (1<<0)` cleared every other bit of the port because they were missing the `~` complement.  
  The new design never touches `DDRx` or `PORTx` —  
  the application wires its own input pin and configures it.
- Globals declared in the old header broke multi-translation-unit builds under GCC ≥ 10 (`-fno-common` default).  
  Library state is now `static` in `debounce.c`,  
  exposed only through accessor functions.
- Timer comment claimed prescaler bits `010` but the code set `011` (/64, which is correct for 1 ms at 8 MHz).  
  The wrong comment is gone;  
  the new demo documents the actual prescaler choice.

### Algorithm change

- Replaced the ten-sample ring buffer with a vertical counter: 8 pins debounced in parallel using 3 bytes of RAM and a handful of bitwise operations per tick (constant work, no loop over samples).
- Debounced state updates after four consecutive stable samples (~4 ms at the default 1 ms tick) instead of ten.
- Added press / release edge accumulators cleared on read, so an application can poll edges without needing its own previous-state copy.

### Project changes

- Repo renamed `AVR-Button-Debounce` → `avr-debounce`.
- Restructured to `src/ examples/ tests/ sim/ scripts/` to match the shared v2.0.0 layout across every `avr-*` library.
- Added `Build.ps1`, `Simulate.ps1`, `scripts/Common.psm1` for Windows + Linux build and test automation.
- Added host-side Unity tests under `tests/` with fake AVR registers;  
  the pure vertical-counter step is exercised directly via `src/debounce_internal.h`.
- Added GitHub Actions CI running the matrix build + tests on Ubuntu.
- Added `src/io_macros.h` (shared with every `avr-*` library) for pin manipulation in the demo.

## v1 — initial release

Ten-sample ring buffer debouncer with hard-coded `PINA` port and a global `DebounceBuffer[]` array.
