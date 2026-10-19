/* lcd.h - HD44780 16x2 character LCD in 4-bit mode. */
#ifndef LCD_H
#define LCD_H

void lcd_init(void);
void lcd_clear(void);
void lcd_write_line(unsigned char row, const char *text16);  /* row 0 or 1, 16 characters */

#endif
