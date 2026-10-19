/*
 * config.h - every setting of the oven controller in one place.
 * Pin assignments are in the "Pin map" block. Change them here if your wiring differs.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------- Timing ---------- */
#define TICK_MS          50                      /* main loop period */
#define TICKS_PER_SEC    (1000 / TICK_MS)
#define USE_TIMER1_TICK  1                       /* 1: exact tick from Timer1; 0: simple delay (a few % slow) */

/* ---------- Oven limits ---------- */
#define TIME_MAX_SEC     5999                    /* longest cook time, 99:59 */
#define TEMP_SET_MIN_C   30                      /* lowest allowed set-point */
#define TEMP_SET_MAX_C   100                     /* highest allowed set-point (LM35 range, see docs/hardware.md) */
#define TEMP_TRIP_DC     1100                    /* over-temperature trip, tenths of a degree (110.0 C) */
#define TEMP_RESET_DC    1000                    /* a trip can be cleared once below this (100.0 C) */
#define HYST_DC          30                      /* heater switches on this far below the set-point (3.0 C) */
#define PREHEAT_FIRST    0                       /* 1: timer starts when the set-point is first reached; 0: starts at once */

/* ---------- Messages ---------- */
#define DONE_SHOW_TICKS  (3 * TICKS_PER_SEC)     /* how long "Cooked!" stays up */
#define MSG_TICKS        (2 * TICKS_PER_SEC)     /* how long an error note stays up */
#define DOOR_BEEP_TICKS  (2 * TICKS_PER_SEC)     /* one beep this often while the door is open */
#define FAULT_BEEP_TICKS (4 * TICKS_PER_SEC)

/* ---------- Sensors ---------- */
#define ADC_VREF_MV      5000L                   /* ADC reference = supply */
#define ADC_FULL_SCALE   1023L                   /* 10-bit converter */
#define ADC_SAMPLES      4                       /* readings averaged per measurement (power of two) */
#define WEIGHT_GAIN_NUM  1047L                   /* weight in kg = sensor volts x 1.047 (bench calibration) */
#define WEIGHT_GAIN_DEN  1000L
#define WEIGHT_OFFSET_MV 0L                      /* sensor voltage with an empty tray */
#define DOOR_THRESHOLD_MV 950                    /* door sensor voltage that separates closed from open */
#define DOOR_OPEN_ABOVE   1                      /* 1: open when the voltage is above the threshold */
                                                 /* bench readings: about 0.5 V door closed, about 1.4 V door open */

/* ---------- Pin map (PIC16F18877, 40-pin) ---------- */
/* LCD 16x2 (HD44780, 4-bit): RC0-RC3 = D4-D7, RC4 = RS, RC5 = E (RW to ground) */
#define LCD_RS_BIT       4
#define LCD_E_BIT        5
/* Keypad 3x4 on PORTD: RD0-RD3 = rows (outputs), RD4-RD6 = columns (inputs, weak pull-ups) */
/* Temperature sensor (LM35):  RB5 = AN13 */
#define ADC_CH_TEMP      13
/* Weight sensor (FSR divider): RA0 = AN0  */
#define ADC_CH_WEIGHT    0
/* Door sensor (IR receiver):  RB0 = AN8 (read with the ADC) */
#define ADC_CH_DOOR      8
/* Heater driver (NPN base):   RB1 */
/* Alert buzzer (NPN base):    RB2 */
/* Heating indicator buzzer:   RB3 */

#endif /* CONFIG_H */
