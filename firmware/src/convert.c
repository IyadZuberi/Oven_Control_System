#include "convert.h"
#include "config.h"

uint16_t adc_to_mv(uint16_t counts)
{
    if (counts > ADC_FULL_SCALE) counts = (uint16_t)ADC_FULL_SCALE;
    return (uint16_t)(((uint32_t)counts * (uint32_t)ADC_VREF_MV) / (uint32_t)ADC_FULL_SCALE);
}

int16_t adc_to_temp_dc(uint16_t counts)
{
    return (int16_t)adc_to_mv(counts);
}

uint16_t adc_to_weight_g(uint16_t counts)
{
    int32_t mv = (int32_t)adc_to_mv(counts) - WEIGHT_OFFSET_MV;
    if (mv < 0) mv = 0;
    return (uint16_t)((mv * WEIGHT_GAIN_NUM) / WEIGHT_GAIN_DEN);
}

bool door_open_from_mv(uint16_t mv)
{
    return DOOR_OPEN_ABOVE ? (mv > DOOR_THRESHOLD_MV) : (mv < DOOR_THRESHOLD_MV);
}
