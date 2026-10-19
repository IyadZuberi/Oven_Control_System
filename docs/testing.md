# Testing

## Automated tests (PC)
`tests/test_oven.c` runs 75 checks on the oven logic and the sensor conversions. They need only a C compiler:

```
make test
```

or, without make:

```
gcc -std=c99 -Wall -Wextra -I firmware/src tests/test_oven.c firmware/src/oven.c firmware/src/convert.c -o test_oven
./test_oven
```

The same command runs on GitHub for every push (`.github/workflows/tests.yml`).

Expected output: `75 checks, 0 failed`.

| Area | What is checked |
|---|---|
| Conversions | 0 and full-scale ADC, clamping, the LM35 scale, weight gain, door thresholds (0.5 V closed, 1.4 V open) |
| Menus | Main menu text, monitor screen, back with `*` |
| Time entry | Digits shift in from the right, backspace, 00:00 rejected, back to menu on an empty entry |
| Temperature entry | Above 100 C and below 30 C rejected with the range message, a valid entry starts the cook |
| Thermostat | On when 3 C below the set-point, off at the set-point, stays in its band |
| Timer | Counts down per second, finishes with five beeps, returns to the menu |
| Door | Heater off, timer frozen, reminder beeps, resumes on close |
| Cancel | `*` stops the cook and the heater |
| Over-temperature | Trips at 110 C, stays locked, will not reset while hot, resets below 100 C |
| Simulation | A 3-minute cook at 70 C against a simple heating and cooling model: duration is right, overshoot stays under 2 C and the temperature stays near the set-point |

## Static check of the hardware layer
The driver code (`main.c`, `io.c`, `adc.c`, `lcd.c`, `keypad.c`) was compiled with `-Wall -Wextra` against Microchip's own `pic16f18877.h` register definitions (with the compiler-specific keywords stubbed out for a PC compiler). This confirms that every register and bit name used exists on the chip. The configuration-bit settings were checked against the chip's list of valid settings.

## Bring-up on the board
The checklist in [hardware.md](hardware.md) lists what to verify first on a new build: supply, LCD, keypad, temperature, door sensor and heater. The weight constant and the door threshold are the two values to calibrate for a particular rig.

## Bench measurements from the build
See [hardware.md](hardware.md) for the temperature sensor table, the force sensor readings, and the door sensor voltages measured while building the rig.
