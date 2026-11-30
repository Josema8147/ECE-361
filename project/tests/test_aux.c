
#include <stdio.h>
#include <stdbool.h>
#include "aux.h"

// Tracks successful and failed tests
static int passed = 0;
static int failed = 0;

// Checks a condition and updates the test counters
static void check(bool condition, const char *message)
{
    if (condition) {
        printf("PASS: %s\n", message);
        passed++;
    } else {
        printf("FAIL: %s\n", message);
        failed++;
    }
}

// Creates a phase transition record
static phase_t make_phase(long long tick,
                          state_t from,
                          state_t to)
{
    phase_t p;

    p.tick = tick;
    p.from = from;
    p.to = to;

    return p;
}

// Compares all fields of two phase records
static bool phase_equal(phase_t a, phase_t b)
{
    return a.tick == b.tick &&
           a.from == b.from &&
           a.to == b.to;
}

// Verifies the behavior of an empty stack
static void test_empty(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create empty stack");

    if (!s) return;

    phase_t p = {0};

    check(aux_count(s) == 0,
          "Initial stack count");

    check(aux_is_empty(s),
          "New stack is empty");

    check(!aux_pop(s, &p),
          "Pop from empty stack");

    check(!aux_peek(s, &p),
          "Peek at empty stack");

    check(aux_count(s) == 0,
          "Empty operations preserve count");

    aux_destroy(s);

    check(true, "Destroy empty stack");
}

// Verifies insertion of a single phase record
static void test_single(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create single-record stack");

    if (!s) return;

    phase_t original = make_phase(10, IDLE, PITCH);
    phase_t result = {0};

    check(aux_push(s, original) == 0,
          "Push first phase record");

    check(aux_count(s) == 1,
          "Count after first push");

    check(!aux_is_empty(s),
          "Stack is not empty after push");

    check(aux_peek(s, &result),
          "Peek at first record");

    check(phase_equal(original, result),
          "Peek preserves phase information");

    check(aux_count(s) == 1,
          "Peek does not remove record");

    check(aux_pop(s, &result),
          "Pop first record");

    check(phase_equal(original, result),
          "Pop preserves phase information");

    check(aux_count(s) == 0,
          "Count after pop");

    check(aux_is_empty(s),
          "Stack is empty after pop");

    check(!aux_pop(s, &result),
          "Reject additional pop");

    aux_destroy(s);
}

// Verifies last-in, first-out ordering
static void test_lifo(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create LIFO stack");

    if (!s) return;

    phase_t records[] = {
        {10, IDLE, PITCH},
        {20, PITCH, ACTIVE},
        {30, ACTIVE, CRASH_COOL},
        {40, CRASH_COOL, CONDITION},
        {50, CONDITION, IDLE}
    };

    // Pushes phase transitions in chronological order
    for (size_t i = 0; i < 5; i++) {
        char message[80];

        snprintf(message, sizeof(message),
                 "Push phase record %zu", i + 1);

        check(aux_push(s, records[i]) == 0,
              message);
    }

    check(aux_count(s) == 5,
          "Count after five pushes");

    phase_t result = {0};

    check(aux_peek(s, &result),
          "Peek at newest phase record");

    check(phase_equal(result, records[4]),
          "Newest phase is at top");

    // Pops phase transitions in reverse chronological order
    for (int i = 4; i >= 0; i--) {
        char message[80];

        bool success = aux_pop(s, &result);

        snprintf(message, sizeof(message),
                 "LIFO pop at tick %lld",
                 records[i].tick);

        check(success &&
              phase_equal(result, records[i]),
              message);
    }

    check(aux_is_empty(s),
          "Stack empty after all LIFO pops");

    aux_destroy(s);
}

// Verifies dynamic capacity growth and record preservation
static void test_growth(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create growth-test stack");

    if (!s) return;

    bool inserted = true;

    // Pushes eight records to fill the initial capacity
    for (int i = 0; i < 8; i++) {
        phase_t p = make_phase(i, IDLE, PITCH);

        if (aux_push(s, p) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Fill initial eight-record capacity");

    check(aux_count(s) == 8,
          "Count at initial capacity");

    // The ninth record requires capacity growth
    check(aux_push(s,
          make_phase(8, IDLE, PITCH)) == 0,
          "Push ninth record");

    check(aux_count(s) == 9,
          "Count after first capacity growth");

    inserted = true;

    // Fills the expanded capacity of sixteen records
    for (int i = 9; i < 16; i++) {
        if (aux_push(s,
            make_phase(i, IDLE, PITCH)) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Fill sixteen-record capacity");

    check(aux_count(s) == 16,
          "Count at sixteen records");

    // The seventeenth record requires another expansion
    check(aux_push(s,
          make_phase(16, IDLE, PITCH)) == 0,
          "Push seventeenth record");

    check(aux_count(s) == 17,
          "Count after second capacity growth");

    inserted = true;

    // Forces additional reallocations by inserting 100 records
    for (int i = 17; i < 100; i++) {
        if (aux_push(s,
            make_phase(i, IDLE, PITCH)) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Push remaining records");

    check(aux_count(s) == 100,
          "Count after 100 pushes");

    phase_t result = {0};

    check(aux_peek(s, &result),
          "Peek after multiple reallocations");

    check(phase_equal(result,
          make_phase(99, IDLE, PITCH)),
          "Newest record preserved after growth");

    bool correct_order = true;
    bool correct_count = true;

    // Verifies every record survived the reallocations
    for (int i = 99; i >= 0; i--) {
        phase_t expected = make_phase(i, IDLE, PITCH);

        if (!aux_pop(s, &result) ||
            !phase_equal(result, expected)) {
            correct_order = false;
        }

        if (aux_count(s) != (size_t)i) {
            correct_count = false;
        }
    }

    check(correct_order,
          "All 100 records preserved in LIFO order");

    check(correct_count,
          "Count decreases correctly after each pop");

    check(aux_count(s) == 0,
          "Count after removing 100 records");

    check(aux_is_empty(s),
          "Stack empty after growth test");

    check(!aux_pop(s, &result),
          "Reject pop after removing all records");

    aux_destroy(s);
}

// Verifies that a stack can be reused after being emptied
static void test_reuse(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create reusable stack");

    if (!s) return;

    phase_t first = make_phase(10, IDLE, PITCH);
    phase_t second = make_phase(20, PITCH, ACTIVE);
    phase_t result = {0};

    check(aux_push(s, first) == 0,
          "Push initial record");

    check(aux_pop(s, &result) &&
          phase_equal(result, first),
          "Remove initial record");

    check(aux_is_empty(s),
          "Stack empty before reuse");

    check(aux_push(s, second) == 0,
          "Push record into reused stack");

    check(aux_count(s) == 1,
          "Correct count after reuse");

    check(aux_pop(s, &result) &&
          phase_equal(result, second),
          "Retrieve record from reused stack");

    check(aux_is_empty(s),
          "Reused stack is empty");

    aux_destroy(s);
}

// Verifies handling of invalid pointers
static void test_null(void)
{
    phase_t p = make_phase(10, IDLE, PITCH);
    phase_t result = {0};

    check(aux_push(NULL, p) != 0,
          "Reject push into NULL stack");

    check(!aux_pop(NULL, &result),
          "Reject pop from NULL stack");

    check(!aux_peek(NULL, &result),
          "Reject peek at NULL stack");

    check(aux_count(NULL) == 0,
          "NULL stack count");

    check(aux_is_empty(NULL),
          "NULL stack treated as empty");

    aux_destroy(NULL);

    check(true, "Destroy NULL stack");

    aux_t *s = aux_create();

    check(s != NULL, "Create invalid-output test stack");

    if (!s) return;

    check(aux_push(s, p) == 0,
          "Insert record for invalid-output tests");

    check(!aux_peek(s, NULL),
          "Reject NULL peek output");

    check(!aux_pop(s, NULL),
          "Reject NULL pop output");

    check(aux_count(s) == 1,
          "Invalid operations preserve count");

    check(aux_peek(s, &result) &&
          phase_equal(result, p),
          "Invalid operations preserve record");

    aux_destroy(s);
}

// Verifies destruction of a nonempty expanded stack
static void test_destroy_nonempty(void)
{
    aux_t *s = aux_create();

    check(s != NULL, "Create destruction-test stack");

    if (!s) return;

    bool inserted = true;

    // Inserts enough records to require capacity growth
    for (int i = 0; i < 20; i++) {
        if (aux_push(s,
            make_phase(i, IDLE, PITCH)) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Populate stack before destruction");

    check(aux_count(s) == 20,
          "Nonempty stack count before destruction");

    // Frees the stack without removing individual records
    aux_destroy(s);

    check(true, "Destroy nonempty expanded stack");
}

int main(void)
{
    // Executes each group of stack tests
    test_empty();
    test_single();
    test_lifo();
    test_growth();
    test_reuse();
    test_null();
    test_destroy_nonempty();

    // Displays the final test results
    printf("\n%d passed, %d failed\n", passed, failed);

    // Returns a nonzero exit code if any test fails
    return failed == 0 ? 0 : 1;
}
