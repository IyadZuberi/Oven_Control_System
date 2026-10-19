#include <xc.h>
#include "config.h"
#include "adc.h"

void adc_init(void)
{
    ADCON0 = 0x84;       /* ADC on, result right-justified, clock from FOSC */
    ADCLK  = 15;         /* FOSC/32 = 1 MHz conversion clock at 32 MHz */
    ADREF  = 0x00;       /* reference VDD and VSS */
    ADACQ  = 0;
    ADPRE  = 0;
}

uint16_t adc_read(uint8_t channel)
{
    ADPCH = channel;
    __delay_us(20);                        /* let the sample capacitor settle */
    ADCON0bits.ADGO = 1;
    while (ADCON0bits.ADGO) { }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

uint16_t adc_read_avg(uint8_t channel)
{
    uint32_t sum = 0;
    uint8_t i;
    for (i = 0; i < ADC_SAMPLES; i++) sum += adc_read(channel);
    return (uint16_t)(sum / ADC_SAMPLES);
}
