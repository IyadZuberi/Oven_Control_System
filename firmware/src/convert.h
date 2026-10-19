/* convert.h - sensor conversions. Pure functions, no hardware access. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stdint.h>
#include <stdbool.h>

/* ADC count (0-1023) to millivolts at the pin. */
uint16_t adc_to_mv(uint16_t counts);

/* LM35: 10 mV per degree C, so 1 mV = 0.1 C. Returns tenths of a degree C. */
int16_t adc_to_temp_dc(uint16_t counts);

/* Weight sensor voltage to grams: kg = volts x gain, so g = mV x gain. Never negative. */
uint16_t adc_to_weight_g(uint16_t counts);

/* IR door sensor: true when the voltage says the beam is broken (door open). */
bool door_open_from_mv(uint16_t mv);

#endif
