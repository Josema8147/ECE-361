
CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11

.PHONY: all test bonus clean

# Default target
all: lock

# Build the lock program
lock: main.o lock.o
	$(CC) $(CFLAGS) -o lock main.o lock.o

# Compile main.c
main.o: main.c lock.h
	$(CC) $(CFLAGS) -c main.c

# Compile lock.c
lock.o: lock.c lock.h
	$(CC) $(CFLAGS) -c lock.c

# Build the test executable
tests/test_lock: tests/test_lock.o lock.o
	$(CC) $(CFLAGS) -o tests/test_lock tests/test_lock.o lock.o

# Compile test_lock.c
tests/test_lock.o: tests/test_lock.c lock.h
	$(CC) $(CFLAGS) -c tests/test_lock.c -o tests/test_lock.o

# Build and execute tests
test: tests/test_lock
	./tests/test_lock

# Build the checker test executable
tests/test_check: tests/test_check.o check.o lock.o
	$(CC) $(CFLAGS) -o tests/test_check tests/test_check.o check.o lock.o

# Compile test_check.c
tests/test_check.o: tests/test_check.c check.h lock.h
	$(CC) $(CFLAGS) -c tests/test_check.c -o tests/test_check.o

# Compile check.c
check.o: check.c check.h lock.h
	$(CC) $(CFLAGS) -c check.c

# Build and execute bonus tests
bonus: tests/test_check
	./tests/test_check

# Remove generated files
clean:
	rm -f lock *.o tests/*.o tests/test_lock tests/test_check
