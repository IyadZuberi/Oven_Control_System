#include <xc.h>
#include "config.h"
#include "io.h"
#include "adc.h"
#include "convert.h"

void wait_ms(unsigned int ms)
{
    while (ms >= 10) {
        __delay_ms(10);
        CLRWDT();
        ms -= 10;
    }
}

void io_init(void)
{
    /* PORTA: RA0 = weight sensor (analog in), rest outputs low */
    ANSELA = 0x01;
    TRISA  = 0x01;
    LATA   = 0x00;

    /* PORTB: RB0 = door sensor (analog in), RB5 = LM35 (analog in).
       RB1 heater, RB2 alert buzzer, RB3 heating indicator: outputs, low. */
    ANSELB = 0x21;
    TRISB  = 0x21;
    LATB   = 0x00;

    /* PORTC: LCD on RC0-RC5, all digital outputs */
    ANSELC = 0x00;
    TRISC  = 0x00;
    LATC   = 0x00;

    /* PORTD: keypad. RD0-RD3 rows (outputs), RD4-RD6 columns (inputs with weak pull-ups). */
    ANSELD = 0x00;
    TRISD  = 0xF0;
    WPUD   = 0x70;
    LATD   = 0x0F;
}

void heater_set(bool on)         { LATBbits.LATB1 = on ? 1 : 0; }
void heat_indicator_set(bool on) { LATBbits.LATB3 = on ? 1 : 0; }
void alert_set(bool on)          { LATBbits.LATB2 = on ? 1 : 0; }

bool door_is_open(void)
{
    return door_open_from_mv(adc_to_mv(adc_read_avg(ADC_CH_DOOR)));
}

void alert_beeps(unsigned char count)
{
    while (count > 0) {
        alert_set(true);
        wait_ms(100);
        alert_set(false);
        wait_ms(100);
        count--;
    }
}
