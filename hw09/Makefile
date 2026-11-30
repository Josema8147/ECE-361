
CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -g
INCLUDES = -I.

TARGET = test_ht.exe
SOURCE = ht.c
TEST_SOURCE = tests/test_ht.c

.PHONY: all run test valgrind clean

# Default: compile the test executable.
all: $(TARGET)

# Build the test executable.
$(TARGET): $(SOURCE) $(TEST_SOURCE) ht.h
	$(CC) $(CFLAGS) $(INCLUDES) $(SOURCE) $(TEST_SOURCE) -o $(TARGET)

# Build and run the program.
run: $(TARGET)
	./$(TARGET)

# Run automated tests.
test: $(TARGET)
	./$(TARGET)

# Run tests with Valgrind (requires Valgrind installed).
valgrind: $(TARGET)
	valgrind --leak-check=full --track-origins=yes ./$(TARGET)

# Remove generated executable.
clean:
	rm -f $(TARGET) test_ht
