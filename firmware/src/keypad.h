/* keypad.h - 3x4 matrix keypad with debounce. */
#ifndef KEYPAD_H
#define KEYPAD_H

/* Call once per tick. Returns a key character ('0'-'9', '*', '#') once when a key
   is newly pressed and has been stable for one tick, otherwise 0. */
char keypad_poll(void);

#endif
