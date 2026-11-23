CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -g
SANFLAGS = -fsanitize=address,undefined

all: treestats test_bst

bst.o: bst.c bst.h
	$(CC) $(CFLAGS) $(SANFLAGS) -c bst.c

treestats: treestats.c bst.o
	$(CC) $(CFLAGS) $(SANFLAGS) -o treestats treestats.c bst.o

test_bst: tests/test_bst.c bst.o
	$(CC) $(CFLAGS) $(SANFLAGS) -o test_bst tests/test_bst.c bst.o

test: test_bst
	./test_bst

memcheck: test_bst
	./test_bst

test_remove: tests/test_remove.c bst.o
	$(CC) $(CFLAGS) $(SANFLAGS) -o test_remove tests/test_remove.c bst.o

bonus: test_remove
	./test_remove

clean:
	rm -f *.o treestats test_bst test_remove

.PHONY: all test memcheck bonus clean