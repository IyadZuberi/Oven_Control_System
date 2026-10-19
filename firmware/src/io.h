/* io.h - port setup, heater, buzzers and door sensor. */
#ifndef IO_H
#define IO_H

#include <stdbool.h>

void io_init(void);                    /* all pins, safe state: heater and buzzers off */
void heater_set(bool on);
void heat_indicator_set(bool on);
void alert_set(bool on);
bool door_is_open(void);              /* IR beam sensor, read with the ADC */
void alert_beeps(unsigned char count); /* blocking beeps (about 100 ms on, 100 ms off each) */
void wait_ms(unsigned int ms);         /* delay that keeps the watchdog fed */

#endif
