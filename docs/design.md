# Design

## Goals
The brief was to design a microcontroller-controlled oven: measure and control temperature, detect the door, set an operating time, sense the weight of the food, and handle safety (overheating and overcurrent). It had to run from a low-voltage supply with a power resistor as the heater, show its status on an LCD, and take input from a keypad.

![Block diagram](../media/images/block_diagram.png)

## Software structure
One loop runs every 50 ms:

1. Read the keypad (debounced, one event per press).
2. Read the temperature, weight and door sensors.
3. Call `oven_step()`. It returns the heater state, the buzzer request and the two LCD lines.
4. Apply the outputs. The LCD is rewritten only when its text changes.
5. Wait for the Timer1 tick.

`oven_step()` and the conversions have no hardware access, so they are tested on a PC.

## State machine
```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> SET_TIME: 1
    MENU --> MONITOR: 2
    MONITOR --> MENU: *
    SET_TIME --> SET_TEMP: # (time valid)
    SET_TIME --> MENU: * (empty)
    SET_TEMP --> COOK: # (temp valid)
    SET_TEMP --> SET_TIME: * (empty)
    COOK --> DONE: time reaches 0
    COOK --> MENU: * (cancel)
    COOK --> FAULT: temp >= 110 C
    DONE --> MENU: key or 3 s
    FAULT --> MENU: * and temp < 100 C
```

## Cooking control
- **Thermostat.** The heater turns on when the temperature falls to 3 C below the set-point and off when it reaches the set-point. The 3 C band stops the relay-style switching from chattering.
- **Timer.** Counts whole seconds from the 50 ms tick, only while the door is closed. An optional setting (`PREHEAT_FIRST`) starts the timer only after the set-point is first reached.
- **Door.** Heater off and timer paused while the door is open. The thermostat latch is cleared so the heater re-evaluates when the door closes.
- **Over-temperature.** A trip at 110 C overrides everything. The oven then stays locked until it has cooled.

## Sensors
- **Temperature:** LM35, 10 mV per degree C. With a 5 V reference and 10-bit ADC, millivolts equal tenths of a degree, so the conversion is exact in integer maths.
- **Weight:** a force-sensitive resistor in a voltage divider. Weight in kg is the sensor voltage times 1.047, a constant found on the bench by comparing readings against known weights. Recalibrate it for your sensor and tray.
- **Door:** an IR emitter and phototransistor. On the bench the receiver read about 0.5 V with the beam unbroken and about 1.4 V with it broken. Both are below a PIC digital input's logic-high threshold, so the firmware reads the door sensor with the ADC and compares to a 0.95 V threshold.

## Why these choices
- **Integer maths only.** No floating point, which keeps the program small on the PIC and avoids rounding surprises.
- **Hardware-independent logic.** The whole oven behaviour is plain C that compiles on a PC, so every rule is covered by automated tests.
- **Fail-safe outputs.** Every pin starts low, and the heater is only on while `oven_step()` asks for it. The watchdog resets the chip if the loop stalls. Add a pull-down resistor on the heater driver's base so the heater stays off while the chip resets.

## Limits and ideas
- The LM35 range limits the set-point to 100 C. A real oven needs a thermocouple and amplifier.
- The weight is displayed but not used. A natural next step is to suggest a cook time from the weight.
- A PWM or PID controller would hold the temperature more tightly than on/off switching.
- A hardware thermal fuse in series with the heater would back up the software trip.
