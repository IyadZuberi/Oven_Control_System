/*
 * Oven controller - PIC16F18877 @ 32 MHz (internal oscillator), XC8.
 * Reads a 3x4 keypad, an LM35 temperature sensor, a weight sensor and a door sensor,
 * drives a heating element through a transistor and shows status on a 16x2 LCD.
 * All behaviour is in oven.c; this file only connects it to the hardware.
 */
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "io.h"
#include "adc.h"
#include "lcd.h"
#include "keypad.h"
#include "convert.h"
#include "oven.h"

/* Configuration bits (PIC16F18877) */
#pragma config FEXTOSC = OFF
#pragma config RSTOSC = HFINT32
#pragma config CLKOUTEN = OFF
#pragma config CSWEN = ON
#pragma config FCMEN = ON
#pragma config MCLRE = ON
#pragma config PWRTE = ON
#pragma config LPBOREN = ON
#pragma config BOREN = ON
#pragma config BORV = LO
#pragma config ZCD = OFF
#pragma config PPS1WAY = OFF
#pragma config STVREN = ON
#pragma config WDTCPS = WDTCPS_10     /* watchdog about 1 s: a hung program resets and drops the heater */
#pragma config WDTE = ON
#pragma config WDTCWS = WDTCWS_7
#pragma config WDTCCS = LFINTOSC
#pragma config WRT = OFF
#pragma config SCANE = available
#pragma config LVP = OFF
#pragma config CP = OFF
#pragma config CPD = OFF

/* ---------- Tick timing ---------- */
#if USE_TIMER1_TICK
/* Timer1 counts 1 us per step (FOSC/4 = 8 MHz, prescaler 1:8); preload so it overflows every TICK_MS. */
#define TMR1_PRELOAD  (65536UL - (TICK_MS * 1000UL))

static void tick_reload(void)
{
    TMR1H = (unsigned char)(TMR1_PRELOAD >> 8);
    TMR1L = (unsigned char)(TMR1_PRELOAD & 0xFF);
}

static void tick_init(void)
{
    T1CLK = 0x01;                 /* clock source FOSC/4 */
    T1CON = 0x31;                 /* prescaler 1:8, timer on */
    tick_reload();
    PIR4bits.TMR1IF = 0;
}

static void tick_wait(void)
{
    while (!PIR4bits.TMR1IF) { CLRWDT(); }
    PIR4bits.TMR1IF = 0;
    tick_reload();
}
#else
static void tick_init(void) { }
static void tick_wait(void) { wait_ms(TICK_MS); }
#endif

/* ---------- LCD refresh: only rewrite a row when its text changed ---------- */
static char shown1[17];
static char shown2[17];

static void lcd_refresh(const char *l1, const char *l2)
{
    uint8_t i;
    bool diff1 = false, diff2 = false;
    for (i = 0; i < 17; i++) {
        if (shown1[i] != l1[i]) diff1 = true;
        if (shown2[i] != l2[i]) diff2 = true;
    }
    if (diff1) { lcd_write_line(0, l1); for (i = 0; i < 17; i++) shown1[i] = l1[i]; }
    if (diff2) { lcd_write_line(1, l2); for (i = 0; i < 17; i++) shown2[i] = l2[i]; }
}

void main(void)
{
    oven_t oven;
    oven_inputs_t in;
    oven_outputs_t out;

    io_init();                    /* heater and buzzers off first */
    adc_init();
    lcd_init();
    tick_init();
    oven_init(&oven);
    shown1[0] = '\0';             /* force a full redraw on the first pass */
    shown2[0] = '\0';

    for (;;) {
        in.key       = keypad_poll();
        in.temp_dc   = adc_to_temp_dc(adc_read_avg(ADC_CH_TEMP));
        in.weight_g  = adc_to_weight_g(adc_read_avg(ADC_CH_WEIGHT));
        in.door_open = door_is_open();

        oven_step(&oven, &in, &out);

        heater_set(out.heater);
        heat_indicator_set(out.heat_indicator);
        lcd_refresh(out.line1, out.line2);
        if (out.beeps) alert_beeps(out.beeps);

        tick_wait();
    }
}
