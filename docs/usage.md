# Using the oven

## Start-up
On power-up the LCD shows the main menu:

```
1:Cook (time+C)
2:Temp / Weight
```

## Cook
1. Press `1`. The screen asks for the time:
   ```
   Set time  00:00
   #:next *:back
   ```
2. Type the digits. They fill in from the right, so `1` `3` `0` shows `01:30`. `*` deletes the last digit. Confirm with `#`. The time must be between 00:01 and 99:59.
3. The screen asks for the temperature:
   ```
   Set temp    90 C
   #:start *:back
   ```
   Type up to three digits, from 30 to 100, then press `#`. An out-of-range value shows the allowed range.
4. Cooking starts at once. The top line shows the measured temperature, the set temperature and the time left; the bottom line shows what the heater is doing:
   ```
    61> 90C   01:29
   Heater ON
   ```
   The bottom line reads `Heater ON`, `Heater off`, or `Door open!`.
5. At zero the heater switches off, the display shows `Cooked!` and the buzzer beeps five times. After three seconds, or any key, the menu returns.

## Monitor
Press `2` for a live reading, for example:
```
Temp: 24.4C
Weight: 1.2kg
```
Press `*` to return to the menu.

## Safety behaviour
| Event | What happens |
|---|---|
| Door opened while cooking | Heater off, timer paused, a beep every 2 s. Closing the door resumes. |
| `*` pressed while cooking | Cook cancelled, heater off, back to the menu. |
| Temperature reaches 110 C | `OVER TEMPERATURE`. Heater off, three beeps every 4 s. Clears only after the temperature is below 100 C and `*` is pressed. |
| Program hangs | The watchdog resets the chip in about one second. |

All limits are in `firmware/src/config.h`.
