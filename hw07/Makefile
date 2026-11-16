
CC = gcc

SHELL = C:/msys64/usr/bin/bash.exe

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -g

SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

all: balance.exe

balance.exe: balance.c istack.c istack.h
	$(CC) $(CFLAGS) balance.c istack.c -o balance.exe

tests/test_istack.exe: tests/test_istack.c istack.c istack.h
	$(CC) $(CFLAGS) tests/test_istack.c istack.c -o tests/test_istack.exe

test: balance.exe tests/test_istack.exe
	./tests/test_istack.exe
	./regress.sh

memcheck:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(SANFLAGS)" test

clean:
	rm -f balance.exe
	rm -f tests/test_istack.exe
	rm -f actual.out

.PHONY: all test memcheck clean
