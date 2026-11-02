
#include <stdio.h>

#include "../lock.h"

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

/* Tests a single transition table entry */
static void test_transition(
    const char *name,
    state_t state,
    event_t event,
    state_t expected_state,
    action_t expected_action)
{
    action_t action;
    state_t next = lock_step(state, event, &action);

    check(name,
          next == expected_state &&
          action == expected_action);
}

/* Tests character-to-event conversion */
static void test_event(
    const char *name,
    state_t state,
    char c,
    int expected)
{
    check(name, lock_event(state, c) == expected);
}

/* Runs a sequence of input characters */
static state_t run_sequence(const char *sequence)
{
    state_t state = LOCKED;
    action_t action;
    int event;

    while (*sequence != '\0') {

        event = lock_event(state, *sequence);

        if (event != -1) {
            state = lock_step(state, (event_t)event, &action);
        }

        sequence++;
    }

    return state;
}

/* Tests all 16 transition table entries */
static void test_table(void)
{
    printf("\n--- Transition table tests ---\n");

    test_transition("LOCKED + RIGHT",
        LOCKED, E_RIGHT, GOT1, A_NONE);

    test_transition("LOCKED + WRONG",
        LOCKED, E_WRONG, LOCKED, A_BEEP);

    test_transition("LOCKED + CLOSE",
        LOCKED, E_CLOSE, LOCKED, A_NONE);

    test_transition("LOCKED + TIMEOUT",
        LOCKED, E_TIMEOUT, LOCKED, A_NONE);


    test_transition("GOT1 + RIGHT",
        GOT1, E_RIGHT, GOT2, A_NONE);

    test_transition("GOT1 + WRONG",
        GOT1, E_WRONG, LOCKED, A_BEEP);

    test_transition("GOT1 + CLOSE",
        GOT1, E_CLOSE, GOT1, A_NONE);

    test_transition("GOT1 + TIMEOUT",
        GOT1, E_TIMEOUT, LOCKED, A_NONE);


    test_transition("GOT2 + RIGHT",
        GOT2, E_RIGHT, OPEN, A_UNLOCK);

    test_transition("GOT2 + WRONG",
        GOT2, E_WRONG, LOCKED, A_BEEP);

    test_transition("GOT2 + CLOSE",
        GOT2, E_CLOSE, GOT2, A_NONE);

    test_transition("GOT2 + TIMEOUT",
        GOT2, E_TIMEOUT, LOCKED, A_NONE);


    test_transition("OPEN + RIGHT",
        OPEN, E_RIGHT, OPEN, A_NONE);

    test_transition("OPEN + WRONG",
        OPEN, E_WRONG, OPEN, A_NONE);

    test_transition("OPEN + CLOSE",
        OPEN, E_CLOSE, LOCKED, A_LOCK);

    test_transition("OPEN + TIMEOUT",
        OPEN, E_TIMEOUT, LOCKED, A_LOCK);
}

/* Tests lock_event */
static void test_events(void)
{
    printf("\n--- lock_event tests ---");

    /* LOCKED */
    printf("\nLOCKED:\n");
    test_event("Correct digit 3", LOCKED, '3', E_RIGHT);
    test_event("Wrong digit 1", LOCKED, '1', E_WRONG);
    test_event("Close character", LOCKED, 'c', E_CLOSE);
    test_event("Timeout character", LOCKED, 't', E_TIMEOUT);
    test_event("Invalid character", LOCKED, 'x', -1);

    /* GOT1 */
    printf("\nGOT1:\n");
    test_event("Correct digit 1", GOT1, '1', E_RIGHT);
    test_event("Wrong digit 2", GOT1, '2', E_WRONG);
    test_event("Close character", GOT1, 'c', E_CLOSE);
    test_event("Timeout character", GOT1, 't', E_TIMEOUT);
    test_event("Invalid character", GOT1, 'x', -1);

    /* GOT2 */
    printf("\nGOT2:\n");
    test_event("Correct digit 4", GOT2, '4', E_RIGHT);
    test_event("Wrong digit 5", GOT2, '5', E_WRONG);
    test_event("Close character", GOT2, 'c', E_CLOSE);
    test_event("Timeout character", GOT2, 't', E_TIMEOUT);
    test_event("Invalid character", GOT2, 'x', -1);

    /* OPEN */
    printf("\nOPEN:\n");
    test_event("Digit while open", OPEN, '3', E_WRONG);
    test_event("Another digit while open", OPEN, '4', E_WRONG);
    test_event("Close character", OPEN, 'c', E_CLOSE);
    test_event("Timeout character", OPEN, 't', E_TIMEOUT);
    test_event("Invalid character", OPEN, 'x', -1);
}

/* Tests complete input sequences */
static void test_sequences(void)
{
    printf("\n--- Sequence tests ---\n");

    check("Sequence 3 1 4 opens",
          run_sequence("314") == OPEN);

    check("Sequence 3 3 1 4 does not open",
          run_sequence("3314") == LOCKED);

    check("Sequence 3 1 t 4 does not open",
          run_sequence("31t4") == LOCKED);

    check("Sequence 3 1 4 c locks again",
          run_sequence("314c") == LOCKED);
}

/* Main testing function */
int main(void)
{
    printf("================================\n");
    printf("       LOCK FSM TESTS\n");
    printf("================================\n");

    test_table();
    test_events();
    test_sequences();

    printf("\n================================\n");
    printf("TEST SUMMARY\n");
    printf("================================\n");

    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("Total:  %d\n", passed + failed);

    if (failed == 0) {
        printf("\nALL TESTS PASSED!\n");
        return 0;
    }

    printf("\nSOME TESTS FAILED!\n");
    return 1;
}
