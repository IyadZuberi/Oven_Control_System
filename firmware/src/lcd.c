#include <xc.h>
#include "config.h"
#include "io.h"
#include "lcd.h"

/* LCD wiring: RC0-RC3 = D4-D7, RC4 = RS, RC5 = E */

static void lcd_nibble(unsigned char nib)
{
    LATC = (unsigned char)((LATC & 0xF0) | (nib & 0x0F));
    LATC |= (unsigned char)(1u << LCD_E_BIT);
    __delay_us(2);
    LATC &= (unsigned char)~(1u << LCD_E_BIT);
    __delay_us(50);
}

static void lcd_send(unsigned char value, unsigned char rs)
{
    if (rs) LATC |= (unsigned char)(1u << LCD_RS_BIT);
    else    LATC &= (unsigned char)~(1u << LCD_RS_BIT);
    lcd_nibble((unsigned char)(value >> 4));
    lcd_nibble(value);
}

void lcd_clear(void)
{
    lcd_send(0x01, 0);
    __delay_ms(2);
}

void lcd_init(void)
{
    wait_ms(50);                          /* power-up time */
    LATC &= (unsigned char)~(1u << LCD_RS_BIT);
    lcd_nibble(0x03);
    __delay_ms(5);
    lcd_nibble(0x03);
    __delay_us(150);
    lcd_nibble(0x03);
    lcd_nibble(0x02);                     /* switch to 4-bit mode */
    lcd_send(0x28, 0);                    /* 4-bit, 2 lines, 5x8 font */
    lcd_send(0x0C, 0);                    /* display on, no cursor */
    lcd_send(0x06, 0);                    /* entry mode: move right */
    lcd_clear();
}

void lcd_write_line(unsigned char row, const char *text16)
{
    unsigned char i;
    lcd_send((unsigned char)(0x80 | (row ? 0x40 : 0x00)), 0);   /* set cursor to start of row */
    for (i = 0; i < 16 && text16[i] != '\0'; i++) lcd_send((unsigned char)text16[i], 1);
}
