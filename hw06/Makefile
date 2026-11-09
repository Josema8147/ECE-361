
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Iiom361_r4
LDLIBS = -lm

.PHONY: all test clean

all: replay

replay: main.o sensor.o panel.o scenario.o iom361_r4.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

test_hw06: tests/test_hw06.o sensor.o panel.o scenario.o iom361_r4.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

main.o: main.c sensor.h panel.h scenario.h iom361_r4/iom361_r4.h

sensor.o: sensor.c sensor.h iom361_r4/iom361_r4.h

panel.o: panel.c panel.h iom361_r4/iom361_r4.h

scenario.o: scenario.c scenario.h

iom361_r4.o: iom361_r4/iom361_r4.c iom361_r4/iom361_r4.h
	$(CC) $(CFLAGS) -c iom361_r4/iom361_r4.c -o $@

tests/test_hw06.o: tests/test_hw06.c sensor.h panel.h scenario.h iom361_r4/iom361_r4.h

test: replay test_hw06
	./test_hw06
	./regress.sh

clean:
	rm -f replay test_hw06
	rm -f *.o tests/*.o
	rm -f tests/scenario_*.txt
	rm -f tests/actual_*.txt
