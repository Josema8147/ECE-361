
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
	./$(TARGET) scenarios/growth.txt > scenarios/growth.actual
	diff -u scenarios/growth.expected scenarios/growth.actual
	./$(TARGET) scenarios/thresholds.txt > scenarios/thresholds.actual
	diff -u scenarios/thresholds.expected scenarios/thresholds.actual
	./$(TARGET) scenarios/rule3.txt > scenarios/rule3.actual
	diff -u scenarios/rule3.expected scenarios/rule3.actual
	./$(TARGET) scenarios/unexpected.txt > scenarios/unexpected.actual
	diff -u scenarios/unexpected.expected scenarios/unexpected.actual
	./$(TARGET) scenarios/report.txt --report 1791273600 1791273639 > scenarios/report_full.actual
	diff -u scenarios/report_full.expected scenarios/report_full.actual
	./$(TARGET) scenarios/report.txt --report 1791273618 1791273622 > scenarios/report_partial.actual
	diff -u scenarios/report_partial.expected scenarios/report_partial.actual
	./$(TARGET) scenarios/report.txt --report 1791273635 1791273635 > scenarios/report_single.actual
	diff -u scenarios/report_single.expected scenarios/report_single.actual
	./$(TARGET) scenarios/report.txt --report 1791273590 1791273599 > scenarios/report_before.actual
	diff -u scenarios/report_empty.expected scenarios/report_before.actual
	./$(TARGET) scenarios/report.txt --report 1791273640 1791273650 > scenarios/report_after.actual
	diff -u scenarios/report_empty.expected scenarios/report_after.actual
	./$(TARGET) scenarios/report.txt --report 1791273620 1791273610 > scenarios/report_reversed.actual
	diff -u scenarios/report_empty.expected scenarios/report_reversed.actual
	./$(TARGET) scenarios/midnight.txt > scenarios/midnight.actual
	diff -u scenarios/midnight.expected scenarios/midnight.actual
	./$(TARGET) scenarios/midnight.txt --report 1803859198 1803859201 > scenarios/midnight_report.actual
	diff -u scenarios/midnight_report.expected scenarios/midnight_report.actual
	@echo "Scenario regression tests passed"

# Execute unit tests and scenario regression tests.
test: $(TARGET) $(TESTS)
	bash tests/run_tests.sh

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
