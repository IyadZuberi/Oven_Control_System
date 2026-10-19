# Hardware

The oven was built on two breadboard stations. No mains voltage is used: the heating element is a power resistor driven from a 15 V supply.

![The rig](../media/images/cover.jpg)

Left board: PIC16F18877, LCD, keypad, LM35 and the force sensor. Right board: the heating element, its driver, the buzzers and the IR door sensor.

## Parts
| Part | Notes |
|---|---|
| PIC16F18877, 40-pin | Programmed with a PICkit 4 |
| 16x2 character LCD (HD44780) | 4-bit mode, contrast set with a variable resistor |
| 3x4 matrix keypad | |
| LM35DT temperature sensor | 5 V, output to RB5, 10 mV per degree C |
| Force-sensitive resistor (FSR) | In a voltage divider with a fixed resistor, as the weight sensor |
| IR LED and phototransistor | Door sensor, with a red LED showing the beam state |
| Two buzzers, two NPN transistors | One alerts the user, one indicates that the heater is on |
| Power resistor, 50 W rating (HSA50, marked 15R J) | Heating element, aluminium housing |
| High-power NPN transistor with heat sink | Drives the heating element from a 15 V supply |

## Pin map used by the firmware
All of these can be changed in `firmware/src/config.h` (the port set-up is in `io.c`).

| Function | Pin |
|---|---|
| LCD D4-D7 | RC0-RC3 |
| LCD RS | RC4 |
| LCD E | RC5 (RW to ground) |
| Keypad rows | RD0-RD3 (outputs) |
| Keypad columns | RD4-RD6 (inputs, weak pull-ups on) |
| Temperature sensor (LM35) | RB5 (AN13) |
| Door sensor (IR receiver) | RB0 (AN8) |
| Weight sensor | RA0 (AN0) |
| Heater driver | RB1 |
| Alert buzzer | RB2 |
| Heating indicator buzzer | RB3 |

The LCD pins follow the connection table used on the rig. Check the others against your own wiring.

## Sensors

### Temperature sensor (LM35)
Pin 1 = 5 V, pin 2 = output (to RB5), pin 3 = ground.

![LM35 on the breadboard](../media/images/temperature_sensor_lm35.png)

Bench test: with the sensor warmed by a heat gun and body heat, the output was read with a multimeter and checked against a laser thermometer.

| Voltage (mV) | Temperature (C) |
|---|---|
| 261 | 24.4 |
| 273 | 24.9 |
| 289 | 27.1 |
| 300 | 28.3 |

### Weight sensor (force-sensitive resistor)
Resistance falls as force rises. Bench measurements: **45.8 kOhm** lightly pressed and **1.626 kOhm** firmly pressed.

![Force sensor on the breadboard](../media/images/force_sensor_weight.png)
![Force sensor test readings](../media/images/force_sensor_test.png)

### Door sensor (IR)
The emitter sends a beam to the phototransistor. With the beam unbroken the receiver read about 0.5 V; with the beam broken (door open) about 1.4 V.

![IR door sensor](../media/images/door_sensor_ir.png)

## Outputs

### Heating element
A power resistor on a 15 V external supply. The PIC cannot supply this current, so a high-power NPN transistor with a heat sink switches it. The part on the rig is marked **15R J**: at 15 V that is 1 A (15 W), and the 50 W rating gives a limit of about 1.83 A.

![Heating element and driver](../media/images/heating_element.png)

Add a pull-down resistor on the transistor base so the heater is off while the chip is resetting or unprogrammed.

### Buzzers
Each buzzer is driven by a PIC pin through an NPN transistor (buzzer in the collector).

![Buzzer driver](../media/images/buzzer_driver.png)

## Simulation
The circuit was drawn in Multisim with variable resistors standing in for the temperature and weight sensors. Multisim could not simulate the microcontroller itself, so the controller logic is verified separately by the automated tests.

![Multisim schematic](../media/images/multisim_schematic.png)
![Multisim sensor stand-ins](../media/images/multisim_sensor_simulation.png)

## Bring-up checklist
1. Check the 5 V supply and that the programmer detects the chip.
2. LCD: expect the main menu. If the screen is blank or shows blocks, adjust the contrast resistor first.
3. Keypad: press each key in the monitor screen or entry screens and confirm the digit.
4. Temperature: compare the monitor reading with a thermometer.
5. Door: break the beam and watch the heater/pause behaviour in a cook.
6. Heater: test with the supply current-limited before any long run.
