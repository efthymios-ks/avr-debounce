# sim/

SimulIDE circuit for the demo.

## Setup (one-time, Windows)

1. Run `.\Build.ps1 -Mcu atmega328p -OutDir build/sim` from the repo root.
2. Open SimulIDE and build the circuit:
   - MCU: ATmega328P
   - Push button on PD2 to GND, with internal pull-up (no external resistor)
   - LED on PB0 via 330 Ω to GND (mirrors the debounced level)
   - LED on PB1 via 330 Ω to GND (toggles on each debounced press)
3. Load the firmware: right-click the MCU, *Load firmware*, select `build/sim/demo.hex`.
4. Save the circuit as `demo.sim1` here.

After that, `.\Simulate.ps1` builds and opens the circuit automatically.

## Expected behavior

- LED on PB0 follows the button: pressed (closed to GND) turns the LED on, released turns it off, with a few ms of debouncing.
- LED on PB1 flips state once per press, regardless of how long the button is held or how badly it bounces.
