<h1 align="center">Oven Control System</h1>

<p align="center">
  <b>A PIC16F18877 oven controller: keypad, LCD, thermostat, door interlock and an over-temperature trip, in C.</b>
</p>

<p align="center">
  <a href="https://github.com/IyadZuberi/Oven_Control_System/actions/workflows/tests.yml"><img alt="Tests" src="https://github.com/IyadZuberi/Oven_Control_System/actions/workflows/tests.yml/badge.svg"></a>
  <img alt="C99" src="https://img.shields.io/badge/language-C99-A8B9CC?logo=c&logoColor=white">
  <img alt="PIC16F18877" src="https://img.shields.io/badge/MCU-PIC16F18877-red">
  <img alt="XC8" src="https://img.shields.io/badge/toolchain-MPLAB%20X%20%2B%20XC8-blue">
  <img alt="Licence MIT" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <img src="media/images/cover.jpg" width="800" alt="The oven controller rig on its breadboards">
</p>

---

## Table of contents
- [What it does](#what-it-does)
- [At a glance](#at-a-glance)
- [Features](#features)
- [The display](#the-display)
- [How to use it](#how-to-use-it)
- [Hardware](#hardware)
- [Architecture](#architecture)
- [Build and flash](#build-and-flash)
- [Tests](#tests)
- [Project structure](#project-structure)
- [Tech stack](#tech-stack)
- [Safety](#safety)
- [Roadmap](#roadmap)
- [Team](#team)
- [Licence](#licence)

---

## What it does

A microcontroller-based oven controller on a PIC16F18877. A keypad sets the cook time and temperature, a 16x2 LCD shows what is happening, and a thermostat switches a heating element to hold the set temperature. It also watches a door sensor, shows the weight of the food, and shuts everything down if the temperature gets too high.

A team project of six; [@IyadZuberi](https://github.com/IyadZuberi) was the lead programmer. The hardware is built on breadboards with a power resistor as the heating element, so no mains power is involved. This repository holds the control firmware (C, XC8), the hardware documentation and the tests.

## At a glance

| | |
|---|---|
| **Microcontroller** | PIC16F18877, 32 MHz internal oscillator |
| **Language / toolchain** | C99, MPLAB X and XC8 |
| **Inputs** | 3x4 keypad, LM35 temperature sensor, force sensor (weight), IR door sensor |
| **Outputs** | 16x2 LCD, heating element (transistor driver), two buzzers |
| **Software** | State-machine UI, thermostat, door interlock, over-temperature trip, watchdog |
| **Tests** | 75 automated checks, run on every push |

## Features
- **Cook mode:** enter a time (mm:ss) and a temperature (30-100 C). A thermostat with 3 C of hysteresis holds the temperature. At zero the heater turns off, the display says "Cooked!" and the buzzer beeps five times.
- **Monitor mode:** live temperature and weight readout.
- **Door interlock:** opening the door switches the heater off, pauses the timer and beeps as a reminder. Closing the door resumes cooking.
- **Over-temperature trip:** at 110 C the heater is cut and the oven stays locked until it has cooled and `*` is pressed.
- **Cancel any time:** `*` during a cook stops it and turns the heater off.
- **Watchdog:** a hung program resets the chip and drops the heater.

## The display
```
Main menu          Enter time         Enter temperature
1:Cook (time+C)    Set time  01:30    Set temp    90 C
2:Temp / Weight    #:next *:back      #:start *:back

Cooking            Door open          Over temperature
 61> 90C   01:29    61> 90C   01:29   OVER TEMPERATURE
Heater ON          Door open!         Cool, press *

Monitor            Finished
Temp: 24.4C        Cooked!
Weight: 1.2kg      Enjoy your meal
```

## How to use it
| Key | Where | Action |
|---|---|---|
| `1` | Main menu | Start a cook: enter time, then temperature |
| `2` | Main menu | Live temperature and weight |
| `0`-`9` | Entry screens | Type digits (the time fills in from the right, like a microwave) |
| `#` | Entry screens | Confirm |
| `*` | Entry screens | Delete a digit, or go back |
| `*` | While cooking | Cancel |

The full walkthrough is in [docs/usage.md](docs/usage.md).

## Hardware
| Part | Role |
|---|---|
| PIC16F18877 (40-pin) with PICkit 4 | Microcontroller and programmer |
| 16x2 HD44780 LCD (4-bit mode) | Display |
| 3x4 matrix keypad | Input |
| LM35 temperature sensor (10 mV per degree C) | Temperature |
| Force-sensitive resistor in a voltage divider | Weight |
| IR emitter and phototransistor | Door sensor |
| Power resistor (50 W rating, 15 V supply), NPN driver with heat sink | Heating element |
| Two buzzers on NPN drivers | Alert and heater-on indicator |

![Block diagram](media/images/block_diagram.png)

Component details, bench measurements and the pin map are in [docs/hardware.md](docs/hardware.md).

![Keypad and LCD on the rig](media/images/keypad_and_lcd.png)

## Architecture

```mermaid
flowchart TB
  subgraph HW["Hardware"]
    KP["3x4 keypad"]
    TS["LM35 temperature"]
    FS["Force sensor, weight"]
    DR["IR door sensor"]
    LCD["16x2 LCD"]
    HT["Heating element<br/>(transistor driver)"]
    BZ["Two buzzers"]
  end
  subgraph FW["firmware/src (C, XC8)"]
    DRV["Drivers<br/>io.c, adc.c, lcd.c, keypad.c"]
    CNV["convert.c<br/>ADC counts to temp, weight, door<br/>(no hardware access)"]
    OV["oven.c<br/>menus, entry, timer, thermostat,<br/>door pause, safety<br/>(no hardware access)"]
    MN["main.c<br/>50 ms Timer1 tick + loop, watchdog"]
  end
  KP --> DRV
  TS --> DRV
  FS --> DRV
  DR --> DRV
  DRV --> CNV --> OV
  MN --- OV
  OV --> DRV
  DRV --> LCD
  DRV --> HT
  DRV --> BZ
```

```mermaid
stateDiagram-v2
  [*] --> Menu
  Menu --> EnterTime: 1
  EnterTime --> EnterTemp: #
  EnterTemp --> Cooking: #
  Menu --> Monitor: 2
  Cooking --> DoorOpen: door opens
  DoorOpen --> Cooking: door closes
  Cooking --> Finished: timer reaches zero
  Cooking --> Menu: * cancels
  Cooking --> OverTemp: 110 C
  OverTemp --> Menu: cooled and * pressed
```

The state diagram is a summary of the behaviour described above. The full state machine is in [docs/design.md](docs/design.md).

## Software design
The oven behaviour is separated from the hardware drivers so it can be tested on a PC:

| File | Job |
|---|---|
| `oven.c` | Menus, number entry, timer, thermostat, door pause, safety. No hardware access. |
| `convert.c` | ADC counts to temperature, weight and door state. No hardware access. |
| `io.c`, `adc.c`, `lcd.c`, `keypad.c` | Hardware drivers: ports, ADC, LCD, keypad scan |
| `main.c` | Configuration bits, a 50 ms Timer1 tick, and the loop that links sensors, logic and outputs |
| `config.h` | Every limit, threshold and setting in one place |

Design notes and the state machine are in [docs/design.md](docs/design.md).

## Build and flash
Tools: MPLAB X IDE, the XC8 compiler (2.40 or later) and a PICkit 4.

1. In MPLAB X create a *Standalone Project* for the **PIC16F18877** with the **XC8** toolchain.
2. Add every `.c` and `.h` file from `firmware/src`.
3. Build and program. The configuration bits are set in `main.c`.

Or from a command line: `xc8-cc -mcpu=16F18877 -std=c99 -O2 -o oven.hex firmware/src/*.c`

Check the pin map in [docs/hardware.md](docs/hardware.md) against your wiring, and calibrate the weight constant in `config.h`.

## Tests
The oven logic and the conversions are tested on a PC with any C compiler:

```
make test
```

The 75 checks cover menu navigation, keypad entry limits, thermostat hysteresis, the timer, the door pause, cancel, the over-temperature trip and reset, and a closed-loop simulation of a 3-minute cook at 70 C. They also run automatically on GitHub for every push. See [docs/testing.md](docs/testing.md).

## Safety
This is a teaching prototype. It uses a low-voltage resistor as the heater and must never be connected to mains power or a real oven. A real appliance would also need a hardware over-temperature cut-out that works without the software.

## Project structure
```
firmware/src/   C source for the PIC16F18877
tests/          PC tests for the oven logic
docs/           usage, design, hardware, testing
media/images/   photos and diagrams
.github/        CI workflow that runs the tests
```

## Tech stack

| Layer | Choice |
|---|---|
| Microcontroller | PIC16F18877, 32 MHz internal oscillator |
| Language and toolchain | C99, MPLAB X, XC8, PICkit 4 |
| Tests | Plain C on a PC with `make test`, GitHub Actions |
| Hardware design | Breadboard rig, Multisim simulations of the sensors |

## Roadmap

- [x] Cook mode with thermostat hysteresis, timer and door interlock
- [x] Over-temperature trip and watchdog
- [x] Monitor mode with live temperature and weight
- [x] 75 automated checks on a PC
- [ ] A hardware over-temperature cut-out that works without the software
- [ ] Calibrate the weight sensor for real use (`config.h` constant)

## Team

A team project of six. Firmware by [@IyadZuberi](https://github.com/IyadZuberi) as lead programmer.

## Licence
MIT. See [LICENSE](LICENSE).
