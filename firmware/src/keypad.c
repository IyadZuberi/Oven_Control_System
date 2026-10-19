#include <xc.h>
#include "config.h"
#include "keypad.h"

static const char keymap[4][3] = {
    { '1', '2', '3' },
    { '4', '5', '6' },
    { '7', '8', '9' },
    { '*', '0', '#' }
};

static char last_raw = 0;    /* key seen on the previous tick */
static char reported = 0;    /* key already reported and still held */

/* Raw scan: rows RD0-RD3 are driven low one at a time, columns RD4-RD6 are read (low = pressed). */
static char keypad_scan(void)
{
    unsigned char r, cols;
    char found = 0;
    for (r = 0; r < 4 && found == 0; r++) {
        LATD = (unsigned char)(0x0F & ~(1u << r));
        __delay_us(10);
        cols = (unsigned char)((PORTD >> 4) & 0x07);
        if (!(cols & 0x01))      found = keymap[r][0];
        else if (!(cols & 0x02)) found = keymap[r][1];
        else if (!(cols & 0x04)) found = keymap[r][2];
    }
    LATD = 0x0F;
    return found;
}

char keypad_poll(void)
{
    char now = keypad_scan();
    char result = 0;

    if (now == 0) {
        reported = 0;                      /* released: the next press counts again */
    } else if (now == last_raw && now != reported) {
        reported = now;                    /* stable for two ticks: report once */
        result = now;
    }
    last_raw = now;
    return result;
}
