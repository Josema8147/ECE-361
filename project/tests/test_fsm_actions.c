
#include <stdio.h>
#include <stdbool.h>
#include "fsm.h"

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

// Verifies all 30 actions in the transition table
static void test_action_table(void)
{
    // Columns: NONE, FILLED, YEAST_PITCHED, CRASH, EMPTY, COLD
    static const action_t expected[5][6] = {
        // IDLE
        {
            ACTION_NONE,
            ACTION_RESET,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_RESET,
            ACTION_NONE
        },

        // PITCH
        {
            ACTION_NONE,
            ACTION_NONE,
            ACTION_PITCH_YEAST,
            ACTION_NONE,
            ACTION_RESET,
            ACTION_NONE
        },

        // ACTIVE
        {
            ACTION_NONE,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_CHANGE_PHASE,
            ACTION_RESET,
            ACTION_NONE
        },

        // CRASH_COOL
        {
            ACTION_NONE,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_RESET,
            ACTION_CHANGE_PHASE
        },

        // CONDITION
        {
            ACTION_NONE,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_NONE,
            ACTION_RESET,
            ACTION_NONE
        }
    };

    // Checks every state and event combination
    for (int s = IDLE; s <= CONDITION; s++) {
        for (int e = NONE; e <= COLD; e++) {
            char message[100];

            snprintf(message, sizeof message,
                     "Action: %s, event %d",
                     state_name((state_t)s), e);

            check(
                fsm_action((state_t)s, (event_t)e)
                    == expected[s][e],
                message
            );
        }
    }
}

// Verifies that ACTION_NONE preserves controller information
static void test_no_action(void)
{
    bool yeast = true;
    unsigned previous = 2;

    fsm_apply_action(ACTION_NONE, &yeast, &previous);

    check(yeast, "No action preserves yeast status");

    check(previous == 2,
          "No action preserves cooling output");

    yeast = false;
    previous = 1;

    fsm_apply_action(ACTION_NONE, &yeast, &previous);

    check(!yeast, "No action preserves unset yeast status");

    check(previous == 1,
          "No action preserves heating output");
}

// Verifies that ACTION_RESET clears controller information
static void test_reset(void)
{
    bool yeast = true;
    unsigned previous = 1;

    fsm_apply_action(ACTION_RESET, &yeast, &previous);

    check(!yeast, "Reset clears yeast status");

    check(previous == 0,
          "Reset clears previous heating output");

    yeast = true;
    previous = 2;

    fsm_apply_action(ACTION_RESET, &yeast, &previous);

    check(!yeast, "Reset clears previously pitched yeast");

    check(previous == 0,
          "Reset clears previous cooling output");
}

// Verifies that accepting yeast updates the controller
static void test_pitch_yeast(void)
{
    bool yeast = false;
    unsigned previous = 2;

    fsm_apply_action(ACTION_PITCH_YEAST,
                     &yeast, &previous);

    check(yeast, "Pitch action sets yeast status");

    check(previous == 0,
          "Pitch action resets previous actuator output");

    previous = 1;

    fsm_apply_action(ACTION_PITCH_YEAST,
                     &yeast, &previous);

    check(yeast, "Pitch action preserves set yeast status");

    check(previous == 0,
          "Pitch action clears previous heating output");
}

// Verifies that phase changes preserve yeast status
static void test_change_phase(void)
{
    bool yeast = true;
    unsigned previous = 2;

    fsm_apply_action(ACTION_CHANGE_PHASE,
                     &yeast, &previous);

    check(yeast, "Phase change preserves pitched yeast");

    check(previous == 0,
          "Phase change resets cooling output");

    yeast = false;
    previous = 1;

    fsm_apply_action(ACTION_CHANGE_PHASE,
                     &yeast, &previous);

    check(!yeast, "Phase change preserves unset yeast status");

    check(previous == 0,
          "Phase change resets heating output");
}

// Executes an event using the transition table and its action
static void execute_event(state_t *state,
                          event_t event,
                          bool *yeast,
                          unsigned *previous)
{
    action_t action = fsm_action(*state, event);
    state_t next = fsm_next(*state, event);

    fsm_apply_action(action, yeast, previous);

    *state = next;
}

// Verifies the complete fermentation state sequence
static void test_full_cycle(void)
{
    state_t state = IDLE;
    bool yeast = false;
    unsigned previous = 0;

    // Fills the fermenter
    execute_event(&state, FILLED, &yeast, &previous);

    check(state == PITCH, "FILLED enters PITCH");
    check(!yeast, "Yeast remains unset during PITCH");
    check(previous == 0, "PITCH resets actuator history");

    // Accepts yeast after the wort has cooled
    previous = 2;

    execute_event(&state, YEAST_PITCHED,
                  &yeast, &previous);

    check(state == ACTIVE, "YEAST_PITCHED enters ACTIVE");
    check(yeast, "ACTIVE has pitched yeast");
    check(previous == 0, "ACTIVE resets actuator history");

    // Starts crash cooling
    previous = 1;

    execute_event(&state, CRASH, &yeast, &previous);

    check(state == CRASH_COOL, "CRASH enters CRASH_COOL");
    check(yeast, "CRASH_COOL preserves yeast");
    check(previous == 0, "CRASH_COOL resets actuator history");

    // Reaches the conditioning temperature
    previous = 2;

    execute_event(&state, COLD, &yeast, &previous);

    check(state == CONDITION, "COLD enters CONDITION");
    check(yeast, "CONDITION preserves yeast");
    check(previous == 0, "CONDITION resets actuator history");

    // Empties the fermenter
    previous = 1;

    execute_event(&state, EMPTY, &yeast, &previous);

    check(state == IDLE, "EMPTY returns to IDLE");
    check(!yeast, "EMPTY clears yeast status");
    check(previous == 0, "EMPTY clears actuator history");
}

// Verifies that unexpected events do not change controller information
static void test_ignored_events(void)
{
    state_t state = PITCH;
    bool yeast = false;
    unsigned previous = 2;

    // CRASH is not accepted during PITCH
    execute_event(&state, CRASH, &yeast, &previous);

    check(state == PITCH, "Unexpected CRASH preserves PITCH");
    check(!yeast, "Unexpected CRASH preserves yeast status");
    check(previous == 2, "Unexpected CRASH preserves cooling");

    state = ACTIVE;
    yeast = true;
    previous = 1;

    // FILLED is not accepted during ACTIVE
    execute_event(&state, FILLED, &yeast, &previous);

    check(state == ACTIVE, "Unexpected FILLED preserves ACTIVE");
    check(yeast, "Unexpected FILLED preserves yeast status");
    check(previous == 1, "Unexpected FILLED preserves heating");

    // Rejects yeast when the temperature exceeds 22 C
    state = PITCH;
    yeast = false;
    previous = 2;

    event_t event = fsm_event(state, 22.1f, 0x2u);

    execute_event(&state, event, &yeast, &previous);

    check(state == PITCH, "Premature yeast press preserves PITCH");
    check(!yeast, "Premature yeast press does not set yeast");
    check(previous == 2, "Premature yeast press preserves cooling");
}

// Verifies that EMPTY resets information from every state
static void test_empty_all_states(void)
{
    for (int s = IDLE; s <= CONDITION; s++) {
        state_t state = (state_t)s;
        bool yeast = true;
        unsigned previous = 2;

        execute_event(&state, EMPTY, &yeast, &previous);

        char message[100];

        snprintf(message, sizeof message,
                 "EMPTY resets controller from %s",
                 state_name((state_t)s));

        check(state == IDLE &&
              !yeast &&
              previous == 0,
              message);
    }
}

int main(void)
{
    // Executes each group of transition action tests
    test_action_table();
    test_no_action();
    test_reset();
    test_pitch_yeast();
    test_change_phase();
    test_full_cycle();
    test_ignored_events();
    test_empty_all_states();

    // Displays the final test results
    printf("\n%d passed, %d failed\n", passed, failed);

    // Returns a nonzero exit code if any test fails
    return failed == 0 ? 0 : 1;
}