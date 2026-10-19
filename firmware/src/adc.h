/* adc.h - 10-bit ADC reads. */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>

void adc_init(void);
uint16_t adc_read(uint8_t channel);      /* one conversion */
uint16_t adc_read_avg(uint8_t channel);  /* ADC_SAMPLES conversions averaged */

#endif
