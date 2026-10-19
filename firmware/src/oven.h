/*
 * oven.h - oven controller logic: menus, keypad entry, timer, thermostat and safety.
 * No hardware access here. main.c feeds it the sensor readings once per tick and
 * applies its outputs, so the same code is tested on a PC (see tests/).
 */
#ifndef OVEN_H
#define OVEN_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ST_MENU,
    ST_MONITOR,
    ST_SET_TIME,
    ST_SET_TEMP,
    ST_COOK,
    ST_DONE,
    ST_FAULT
} oven_state_t;

typedef struct {
    oven_state_t state;
    uint16_t entry;          /* number being typed on the keypad */
    uint8_t  entry_len;      /* digits typed so far */
    uint16_t set_time_s;     /* chosen cook time, seconds */
    uint16_t set_temp_c;     /* chosen temperature, whole degrees C */
    uint16_t remaining_s;    /* cook time left */
    uint8_t  sec_ticks;      /* ticks counted towards the next second */
    bool     heater_on;      /* thermostat latch */
    bool     started;        /* timer is running (false while pre-heating, if enabled) */
    uint16_t hold_ticks;     /* generic tick counter for messages and beeps */
    uint16_t msg_ticks;      /* ticks left to show an error note */
} oven_t;

typedef struct {
    int16_t  temp_dc;        /* temperature in tenths of a degree C */
    uint16_t weight_g;       /* grams */
    bool     door_open;
    char     key;            /* '0'-'9', '*', '#', or 0 when no new key press */
} oven_inputs_t;

typedef struct {
    bool    heater;          /* drive the heating element */
    bool    heat_indicator;  /* indicator buzzer, on while the heater is on */
    uint8_t beeps;           /* number of alert beeps to sound now */
    char    line1[17];       /* LCD row 1, 16 characters */
    char    line2[17];       /* LCD row 2, 16 characters */
} oven_outputs_t;

void oven_init(oven_t *o);

/* Call once per tick (TICK_MS). */
void oven_step(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out);

#endif
