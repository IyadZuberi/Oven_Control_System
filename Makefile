# Run the PC tests for the oven logic:  make test
CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Ifirmware/src

test: test_oven
	./test_oven

test_oven: tests/test_oven.c firmware/src/oven.c firmware/src/convert.c firmware/src/oven.h firmware/src/convert.h firmware/src/config.h
	$(CC) $(CFLAGS) tests/test_oven.c firmware/src/oven.c firmware/src/convert.c -o test_oven

clean:
	rm -f test_oven test_oven.exe

.PHONY: test clean
