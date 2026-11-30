
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "fsm.h"

/* Keep track of successful and failed tests. */
static int passed = 0;
static int failed = 0;

/* Check a condition and update the test counters. */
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

/* Verify all possible state and event combinations. */
static void test_transitions(void)
{
    static const state_t expected[5][6] = {
        {IDLE, PITCH, IDLE, IDLE, IDLE, IDLE},
        {PITCH, PITCH, ACTIVE, PITCH, IDLE, PITCH},
        {ACTIVE, ACTIVE, ACTIVE, CRASH_COOL, IDLE, ACTIVE},
        {CRASH_COOL, CRASH_COOL, CRASH_COOL,
         CRASH_COOL, IDLE, CONDITION},
        {CONDITION, CONDITION, CONDITION,
         CONDITION, IDLE, CONDITION}
    };

    /* Check all 30 entries in the transition table. */
    for (int s = IDLE; s <= CONDITION; s++) {
        for (int e = NONE; e <= COLD; e++) {

            char message[100];

            snprintf(message, sizeof(message),
                     "Transition: %s, event %d",
                     state_name((state_t)s), e);

            check(
                fsm_next((state_t)s, (event_t)e)
                    == expected[s][e],
                message
            );
        }
    }
}

/* Verify that switch inputs generate the correct events. */
static void test_events(void)
{
    /* Test the FILLED switch. */
    check(fsm_event(IDLE, 25.0f, 1u) == FILLED,
          "FILLED accepted in IDLE");

    /* Test yeast pitching above, at, and below 22 C. */
    check(fsm_event(PITCH, 22.1f, 2u) == NONE,
          "Reject yeast above 22 C");

    check(fsm_event(PITCH, 22.0f, 2u) == YEAST_PITCHED,
          "Accept yeast at 22 C");

    check(fsm_event(PITCH, 21.9f, 2u) == YEAST_PITCHED,
          "Accept yeast below 22 C");

    /* Test the CRASH switch. */
    check(fsm_event(ACTIVE, 19.0f, 4u) == CRASH,
          "CRASH accepted in ACTIVE");

    /* Test automatic crash cooling completion. */
    check(fsm_event(CRASH_COOL, 2.1f, 0u) == NONE,
          "Continue crash cooling above 2 C");

    check(fsm_event(CRASH_COOL, 2.0f, 0u) == COLD,
          "Crash cooling complete at 2 C");

    check(fsm_event(CRASH_COOL, 1.9f, 0u) == COLD,
          "Crash cooling complete below 2 C");

    /* EMPTY must be recognized in every state. */
    for (int s = IDLE; s <= CONDITION; s++) {
        check(fsm_event((state_t)s, 19.0f, 8u) == EMPTY,
              "EMPTY recognized");
    }

    /* EMPTY takes priority over other switch events. */
    for (int s = IDLE; s <= CONDITION; s++) {
        check(fsm_event((state_t)s, 2.0f, 15u) == EMPTY,
              "EMPTY has highest priority");
    }

    /* Test every individual switch in every state. */
    static const event_t expected[5][4] = {
        {FILLED, NONE, NONE, EMPTY},
        {NONE, YEAST_PITCHED, NONE, EMPTY},
        {NONE, NONE, CRASH, EMPTY},
        {NONE, NONE, NONE, EMPTY},
        {NONE, NONE, NONE, EMPTY}
    };

    for (int s = IDLE; s <= CONDITION; s++) {
        for (unsigned bit = 0; bit < 4; bit++) {

            char message[100];

            snprintf(message, sizeof(message),
                     "Switch %u in %s",
                     bit, state_name((state_t)s));

            check(
                fsm_event((state_t)s, 19.0f, 1u << bit)
                    == expected[s][bit],
                message
            );
        }
    }
}

/* Verify that holding a switch does not repeat an event. */
static void test_rising_edges(void)
{
    uint32_t previous = 0;
    uint32_t current = 1;

    /* Detect bits that changed from zero to one. */
    uint32_t rising = current & ~previous;

    check(fsm_event(IDLE, 25.0f, rising) == FILLED,
          "Initial switch press detected");

    /* Holding the switch must not generate another event. */
    previous = current;
    rising = current & ~previous;

    check(fsm_event(IDLE, 25.0f, rising) == NONE,
          "Held switch does not repeat");

    /* Releasing the switch must not generate an event. */
    current = 0;
    rising = current & ~previous;

    check(fsm_event(IDLE, 25.0f, rising) == NONE,
          "Switch release ignored");

    /* Pressing the switch again generates a new event. */
    previous = current;
    current = 1;
    rising = current & ~previous;

    check(fsm_event(IDLE, 25.0f, rising) == FILLED,
          "Second switch press detected");
}

/* Verify actuator behavior in IDLE and PITCH. */
static void test_idle_pitch(void)
{
    /* Both actuators must remain off in IDLE. */
    check(fsm_leds(IDLE, 30.0f, 2u) == 0u,
          "IDLE disables cooling");

    check(fsm_leds(IDLE, 0.0f, 1u) == 0u,
          "IDLE disables heating");

    /* PITCH cools the liquid when above 22 C. */
    check(fsm_leds(PITCH, 22.1f, 0u) == 2u,
          "PITCH cooling above 22 C");

    check(fsm_leds(PITCH, 22.0f, 2u) == 0u,
          "PITCH cooling stops at 22 C");

    check(fsm_leds(PITCH, 21.9f, 0u) == 0u,
          "PITCH actuators off below 22 C");
}

/* Verify active fermentation temperature control. */
static void test_active(void)
{
    /* Heating starts below 18.5 C. */
    check(fsm_leds(ACTIVE, 18.4f, 0u) == 1u,
          "ACTIVE heating below 18.5 C");

    check(fsm_leds(ACTIVE, 18.5f, 0u) == 0u,
          "ACTIVE heating boundary");

    /* Cooling starts above 19.5 C. */
    check(fsm_leds(ACTIVE, 19.6f, 0u) == 2u,
          "ACTIVE cooling above 19.5 C");

    check(fsm_leds(ACTIVE, 19.5f, 0u) == 0u,
          "ACTIVE cooling boundary");

    /* Heating continues until the target is reached. */
    check(fsm_leds(ACTIVE, 18.7f, 1u) == 1u,
          "ACTIVE heating hysteresis");

    check(fsm_leds(ACTIVE, 19.0f, 1u) == 0u,
          "ACTIVE heating stops at target");

    /* Cooling continues until the target is reached. */
    check(fsm_leds(ACTIVE, 19.3f, 2u) == 2u,
          "ACTIVE cooling hysteresis");

    check(fsm_leds(ACTIVE, 19.0f, 2u) == 0u,
          "ACTIVE cooling stops at target");

    /* Neither actuator starts inside the acceptable range. */
    check(fsm_leds(ACTIVE, 18.8f, 0u) == 0u,
          "ACTIVE lower deadband");

    check(fsm_leds(ACTIVE, 19.2f, 0u) == 0u,
          "ACTIVE upper deadband");
}

/* Verify crash cooling actuator behavior. */
static void test_crash(void)
{
    check(fsm_leds(CRASH_COOL, 2.1f, 0u) == 2u,
          "CRASH cooling above 2 C");

    check(fsm_leds(CRASH_COOL, 2.0f, 2u) == 0u,
          "CRASH cooling stops at 2 C");

    check(fsm_leds(CRASH_COOL, 1.9f, 0u) == 0u,
          "CRASH actuators off below target");
}

/* Verify conditioning temperature control. */
static void test_condition(void)
{
    /* Heating starts below 1 C. */
    check(fsm_leds(CONDITION, 0.9f, 0u) == 1u,
          "CONDITION heating below 1 C");

    check(fsm_leds(CONDITION, 1.0f, 0u) == 0u,
          "CONDITION heating boundary");

    /* Cooling starts above 3 C. */
    check(fsm_leds(CONDITION, 3.1f, 0u) == 2u,
          "CONDITION cooling above 3 C");

    check(fsm_leds(CONDITION, 3.0f, 0u) == 0u,
          "CONDITION cooling boundary");

    /* Heating continues until the target is reached. */
    check(fsm_leds(CONDITION, 1.5f, 1u) == 1u,
          "CONDITION heating hysteresis");

    check(fsm_leds(CONDITION, 2.0f, 1u) == 0u,
          "CONDITION heating stops at target");

    /* Cooling continues until the target is reached. */
    check(fsm_leds(CONDITION, 2.5f, 2u) == 2u,
          "CONDITION cooling hysteresis");

    check(fsm_leds(CONDITION, 2.0f, 2u) == 0u,
          "CONDITION cooling stops at target");

    /* Neither actuator starts inside the acceptable range. */
    check(fsm_leds(CONDITION, 1.5f, 0u) == 0u,
          "CONDITION lower deadband");

    check(fsm_leds(CONDITION, 2.5f, 0u) == 0u,
          "CONDITION upper deadband");
}

/* Verify that heating and cooling are never enabled together. */
static void test_actuator_safety(void)
{
    bool safe = true;

    /* Test temperatures from -10 C through 40 C. */
    for (int s = IDLE; s <= CONDITION; s++) {
        for (int t = -100; t <= 400; t++) {
            for (unsigned previous = 0;
                 previous <= 3; previous++) {

                float temperature = t / 10.0f;

                unsigned leds = fsm_leds(
                    (state_t)s, temperature, previous
                );

                /* Only OFF, HEAT, or GLYCOL is permitted. */
                if (leds != 0u &&
                    leds != 1u &&
                    leds != 2u) {
                    safe = false;
                }
            }
        }
    }

    check(safe, "Heating and cooling are mutually exclusive");
}

/* Verify the printable names of all five states. */
static void test_state_names(void)
{
    static const char *expected[] = {
        "IDLE",
        "PITCH",
        "ACTIVE",
        "CRASH_COOL",
        "CONDITION"
    };

    for (int s = IDLE; s <= CONDITION; s++) {
        check(
            strcmp(state_name((state_t)s), expected[s]) == 0,
            "Correct state name"
        );
    }
}

int main(void)
{
    /* Execute each group of FSM tests. */
    test_transitions();
    test_events();
    test_rising_edges();
    test_idle_pitch();
    test_active();
    test_crash();
    test_condition();
    test_actuator_safety();
    test_state_names();

    /* Display the total number of passed and failed tests. */
    printf("\n%d passed, %d failed\n", passed, failed);

    /* Return a nonzero exit code if any test fails. */
    return failed == 0 ? 0 : 1;
}
