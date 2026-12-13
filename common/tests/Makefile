# Host tests for common/.  Works with GNU make and BSD make; needs a C
# compiler and gcov.

CC ?=		cc
TESTFLAGS =	-std=c11 -Wall -Wextra -Werror -O0 -g --coverage -I..

test: test_rpi_board
	./test_rpi_board

test_rpi_board: test_rpi_board.c check.h ../rpi_board.c ../rpi_board.h
	$(CC) $(TESTFLAGS) -o $@ test_rpi_board.c ../rpi_board.c

coverage: test
	COVERAGE_MIN=100 sh coverage.sh test_rpi_board rpi_board

clean:
	rm -f test_rpi_board *.gcda *.gcno *.gcov

.PHONY: test coverage clean
