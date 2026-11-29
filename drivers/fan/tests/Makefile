# Host tests for the kernel-independent parts of the module.
# Works with GNU make and BSD make; needs a C compiler and gcov.
#
#   test_logic  driver/rp1fan_logic.c (board, sensor, levels, speeds)
#   test_hw     driver/rp1fan_hw.c (register sequences, on arrays)
#
# `make coverage` fails unless both files are covered 100% by lines and
# by branches.

CC ?=		cc
DRIVER =	../driver
TESTFLAGS =	-std=c11 -Wall -Wextra -Werror -O0 -g --coverage -I$(DRIVER)
TESTS =		test_logic test_hw

all: test

test_logic: test_logic.c check.h $(DRIVER)/rp1fan_logic.c $(DRIVER)/rp1fan_logic.h $(DRIVER)/rp1fan_reg.h
	$(CC) $(TESTFLAGS) -o test_logic test_logic.c $(DRIVER)/rp1fan_logic.c

test_hw: test_hw.c check.h $(DRIVER)/rp1fan_hw.c $(DRIVER)/rp1fan_hw.h $(DRIVER)/rp1fan_reg.h
	$(CC) $(TESTFLAGS) -o test_hw test_hw.c $(DRIVER)/rp1fan_hw.c

test: $(TESTS)
	./test_logic
	./test_hw

coverage: test
	sh coverage.sh test_logic rp1fan_logic
	sh coverage.sh test_hw rp1fan_hw

clean:
	rm -f $(TESTS) *.gcda *.gcno *.gcov

.PHONY: all test coverage clean
