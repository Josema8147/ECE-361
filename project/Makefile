
# Compiler and compilation flags
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
CPPFLAGS = -I.
LDLIBS = -lm

# Enables memory and undefined behavior checking
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

# Defines the main executable and source files
TARGET = fermenter

CORE = fsm.c store.c aux.c report.c

SOURCES = main.c sensor.c fsm.c status.c bits.c \
          store.c aux.c report.c iom361_r4.c

HEADERS = sensor.h fsm.h status.h bits.h \
          store.h aux.h report.h iom361_r4.h

# Defines all standalone test executables
TESTS = tests/test_sensor \
        tests/test_status \
        tests/test_fsm \
        tests/test_store \
        tests/test_aux \
        tests/test_report \
        tests/test_clock \
        tests/test_fsm_actions

# Declares targets that do not represent files
.PHONY: all test core-test scenario-test sanitize clean

# Builds the complete controller
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SOURCES) $(LDLIBS) -o $@

# Builds the sensor tests
tests/test_sensor: tests/test_sensor.c sensor.c iom361_r4.c sensor.h iom361_r4.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_sensor.c sensor.c iom361_r4.c $(LDLIBS) -o $@

# Builds the status tests
tests/test_status: tests/test_status.c status.c bits.c status.h bits.h fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_status.c status.c bits.c -o $@

# Builds the FSM behavior tests
tests/test_fsm: tests/test_fsm.c fsm.c fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_fsm.c fsm.c -o $@

# Builds the binary search tree tests
tests/test_store: tests/test_store.c store.c store.h sensor.h fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_store.c store.c $(LDLIBS) -o $@

# Builds the stack tests
tests/test_aux: tests/test_aux.c aux.c aux.h fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_aux.c aux.c -o $@

# Builds the report tests
tests/test_report: tests/test_report.c report.c store.c fsm.c report.h store.h sensor.h fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_report.c report.c store.c fsm.c $(LDLIBS) -o $@

# Builds the clock tests
tests/test_clock: tests/test_clock.c
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_clock.c -o $@

# Builds the FSM transition action tests
tests/test_fsm_actions: tests/test_fsm_actions.c fsm.c fsm.h
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/test_fsm_actions.c fsm.c -o $@

# Builds the original smoke tests
tests/core: tests/core.c $(CORE) $(HEADERS)
	$(CC) $(CFLAGS) $(CPPFLAGS) tests/core.c $(CORE) $(LDLIBS) -o $@

# Executes the original smoke tests
core-test: tests/core
	./tests/core

# Compares controller output with verified expected output
scenario-test: $(TARGET)
	./$(TARGET) scenarios/normal.txt > scenarios/normal.actual
	diff -u scenarios/normal.expected scenarios/normal.actual
	./$(TARGET) scenarios/normal.txt --report 1791273604 1791273608 > scenarios/normal_report.actual
	diff -u scenarios/normal_report.expected scenarios/normal_report.actual
	@echo "Scenario regression tests passed"

# Executes all standalone and scenario tests
test: $(TARGET) $(TESTS) tests/core
	@set -e; \
	for t in $(TESTS); do \
	    echo ""; \
	    echo "Running $$t"; \
	    ./$$t; \
	done
	$(MAKE) core-test
	$(MAKE) scenario-test
	@echo ""
	@echo "All test suites passed"

# Rebuilds and tests with sanitizers enabled
sanitize:
	$(MAKE) clean
	ASAN_OPTIONS=detect_leaks=1 $(MAKE) CFLAGS="$(CFLAGS) $(SANFLAGS)" test

# Removes generated executables and temporary output files
clean:
	rm -f $(TARGET) $(TARGET)_san
	rm -f $(TESTS) tests/core
	rm -f tests/*_san tests/*.exe
	rm -f *.o tests/*.o
	rm -f scenarios/*.actual
