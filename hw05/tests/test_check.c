
#include <stdio.h>
#include <string.h>

#include "../lock.h"
#include "../check.h"

static int passed = 0;
static int failed = 0;

/* Reports the result of an individual test */
static void check(const char *name, int condition)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

/* Copy the original transition table */
static void copy_table(
    transition_t dest[N_STATES][N_EVENTS])
{
    memcpy(dest, lock_table, sizeof(lock_table));
}

/* Tests the original valid transition table */
static void test_valid_table(void)
{
    int result;

    printf("\n--- Valid table test ---\n");

    result = fsm_check(lock_table, LOCKED, stdout);

    check("Original table has no problems", result == 0);
}

/* Tests detection of an undefined entry */
static void test_undefined(void)
{
    transition_t table[N_STATES][N_EVENTS];
    int result;

    printf("\n--- Undefined entry test ---\n");

    copy_table(table);

    table[LOCKED][E_RIGHT].action = A_UNDEFINED;

    result = fsm_check(
        (const transition_t (*)[N_EVENTS])table, 
        LOCKED, 
        stdout
    );

    check("Undefined entry detected", result > 0);
}

/* Tests detection of an invalid next state */
static void test_invalid_state(void)
{
    transition_t table[N_STATES][N_EVENTS];
    int result;

    printf("\n--- Invalid next state test ---\n");

    copy_table(table);

    table[LOCKED][E_RIGHT].next = (state_t)N_STATES;

    result = fsm_check(
        (const transition_t (*)[N_EVENTS])table, 
        LOCKED, 
        stdout
    );

    check("Invalid next state detected", result > 0);
}

/* Tests detection of an unreachable state */
static void test_unreachable(void)
{
    transition_t table[N_STATES][N_EVENTS];
    int result;

    printf("\n--- Unreachable state test ---\n");

    copy_table(table);

    /* Prevent LOCKED from reaching GOT1 */
    table[LOCKED][E_RIGHT].next = LOCKED;

    result = fsm_check(
        (const transition_t (*)[N_EVENTS])table, 
        LOCKED, 
        stdout
    );

    check("Unreachable state detected", result > 0);
}

/* Tests detection of a state with no way out */
static void test_no_way_out(void)
{
    transition_t table[N_STATES][N_EVENTS];
    int result;

    printf("\n--- No way out test ---\n");

    copy_table(table);

    /* Prevent GOT2 from reaching OPEN */
    table[GOT2][E_RIGHT].next = GOT2;

    result = fsm_check(
        (const transition_t (*)[N_EVENTS])table, 
        LOCKED, 
        stdout
    );

    check("State with no way out detected", result > 0);
}

/* Main testing function */
int main(void)
{
    printf("================================\n");
    printf("       FSM CHECKER TESTS\n");
    printf("================================\n");

    test_valid_table();
    test_undefined();
    test_invalid_state();
    test_unreachable();
    test_no_way_out();

    printf("\n================================\n");
    printf("TEST SUMMARY\n");
    printf("================================\n");

    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("Total:  %d\n", passed + failed);

    if (failed == 0) {
        printf("\nALL CHECKER TESTS PASSED!\n");
        return 0;
    }

    printf("\nSOME CHECKER TESTS FAILED!\n");
    return 1;
}
