HW09 – Hash Table ADT
Part 1: Hash Table ADT

This assignment implements a hash table ADT using separate chaining's to count how many times each key is added.

Each bucket contains a linked list of nodes. Each node stores:

The key.
The number of times the key has been added.
A pointer to the next node in the chain.

The hash function uses the following formula:

c
index = key % nbuckets;


New keys are inserted at the front of their bucket's linked list. If a key already exists, its count is incremented instead of creating another node.

Implemented Functions
Function	Description
ht_create()	Creates an empty hash table with the requested number of buckets.
ht_destroy()	Frees all nodes, buckets, and the table.
ht_add()	Adds a key or increments its existing count.
ht_count()	Returns how many times a key was added.
ht_size()	Returns the number of distinct keys.
ht_longest_chain()	Returns the length of the longest linked-list chain.
Part 2: Testing

Automated tests are implemented in:

text
tests/test_ht.c


The test suite prints PASS or FAIL for each test and returns a nonzero exit status if any test fails.

Test Coverage

The tests verify the following requirements:

Creating a hash table with zero buckets returns NULL.
Creating an empty hash table.
Adding the same key three times results in a count of 3 and a size of 1.
Handling collisions using keys 5 and 15 with 10 buckets.
Confirming that key 25, which was never added, has a count of 0.
Adding keys 1 through 1000 and verifying each has a count of 1.
Testing all four longest-chain scenarios from Table 2.
Handling NULL arguments for all applicable functions.
Destroying populated hash tables.
Table 2: Longest Chain Results
Keys Added	Buckets	Expected Longest Chain
1, 2, 3, ..., 1000	10	100
1, 2, 3, ..., 1000	1000	1
10, 20, 30, ..., 10000	1000	10
10, 20, 30, ..., 10000	1009	1
Explanation of Table 2, Row 3

In row 3, all keys are multiples of 10, so they all map to buckets whose indices are multiples of 10, resulting in 10 keys per occupied bucket and a longest chain of 10. Using 1009 buckets fixes this because 1009 is relatively prime to 10, so the multiples of 10 distribute across different buckets, resulting in a longest chain of 1.

Building and Running

A Makefile is included to simplify compiling, running, and testing the hash table.

Run these commands from the hw09 directory.

Command	Description
make	Compiles the hash table and test program.
make run	Compiles if necessary and runs the program.
make test	Runs the automated test suite.
make memcheck	Runs Valgrind to check for memory leaks and memory errors.
make valgrind	Runs Valgrind with detailed memory checking.
make clean	Removes generated executables.
Recommended Build and Test Workflow

First, clean any previously compiled files:

bash
make clean


Compile the program:

bash
make


Run the automated tests:

bash
make test


Check for memory leaks and memory errors:

bash
make memcheck


Remove generated executables:

bash
make clean

Valgrind Memory Check

The make memcheck command uses:

bash
valgrind --leak-check=full --show-leak-kinds=all \
    --track-origins=yes --error-exitcode=1 ./test_ht


A successful memory check should report:

text
All heap blocks were freed -- no leaks are possible

ERROR SUMMARY: 0 errors from 0 contexts

Project Structure
text
hw09/
├── Makefile
├── README.md
├── ht.h
├── ht.c
└── tests/
    └── test_ht.c

Final Test Results

All automated tests passed successfully.

Valgrind memory checking reported:

Total heap allocations: 6,022
Total heap frees: 6,022
Memory remaining at exit: 0 bytes
Memory leaks: 0
Memory errors: 0

Final Result: All tests passed, and Valgrind reported zero memory leaks and zero memory errors.

AI Usage:
For this homework assignment AI was used to help explain the structure of how the code had to work. Allowing a clear picture
of what the code will be doing before it was written. In addition AI was used to ensure that tests/ht.c had as many releveant
test as needed. As I thought of a few and used some from homework 8 and asked AI to see if there were any other tests that
should be added that I haven't thought of. Finally AI was mostly used for troubleshooting some errors I encountered while making
the Makefile. From VScode not being able to find Makefile to then making sure that the VScode terminal Ubuntu thourough Windows
Subsytem for Linux (WSL) oppened correctly since it was taking a while to open. Finally AI helped me fix an issue when Ubuntu could
not find Valgrind.