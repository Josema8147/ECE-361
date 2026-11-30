# Compiler used to build the project
CC = gcc

# Compiler flags: C11 standard, warnings enabled and debugging information
CFLAGS = -std=c11 -Wall -Wextra -g

# Links the math library
LDLIBS = -lm

# Core source files shared by the main program and tests
CORE = fsm.c store.c aux.c report.c

# Builds the main fermenter application
fermenter: main.c sensor.c $(CORE) iom361_r4.c
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

# Builds the core test executable
tests/core: tests/core.c $(CORE)
	$(CC) $(CFLAGS) -I. $^ $(LDLIBS) -o $@

# Runs the core tests
core-test: tests/core
	./tests/core

# Runs all tests
test: core-test

# Removes generated executables
clean:
	rm -f fermenter tests/core

# Declares these targets as commands rather than files
.PHONY: test core-test clean