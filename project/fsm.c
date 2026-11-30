
#include "fsm.h"

// Stores the next state and associated transition action
typedef struct {
    state_t next;
    action_t action;
} transition_t;

// Defines transitions with different controller actions
#define T(s) {s, ACTION_NONE}
#define R(s) {s, ACTION_RESET}
#define Y(s) {s, ACTION_PITCH_YEAST}
#define C(s) {s, ACTION_CHANGE_PHASE}

// Columns: NONE, FILLED, YEAST_PITCHED, CRASH, EMPTY, COLD
static const transition_t table[5][6] = {
    // IDLE
    {
        T(IDLE),
        R(PITCH),
        T(IDLE),
        T(IDLE),
        R(IDLE),
        T(IDLE)
    },

    // PITCH
    {
        T(PITCH),
        T(PITCH),
        Y(ACTIVE),
        T(PITCH),
        R(IDLE),
        T(PITCH)
    },

    // ACTIVE
    {
        T(ACTIVE),
        T(ACTIVE),
        T(ACTIVE),
        C(CRASH_COOL),
        R(IDLE),
        T(ACTIVE)
    },

    // CRASH_COOL
    {
        T(CRASH_COOL),
        T(CRASH_COOL),
        T(CRASH_COOL),
        T(CRASH_COOL),
        R(IDLE),
        C(CONDITION)
    },

    // CONDITION
    {
        T(CONDITION),
        T(CONDITION),
        T(CONDITION),
        T(CONDITION),
        R(IDLE),
        T(CONDITION)
    }
};

// Returns the next state from the transition table
state_t fsm_next(state_t s, event_t e) {
    return table[s][e].next;
}

// Returns the action from the transition table
action_t fsm_action(state_t s, event_t e) {
    return table[s][e].action;
}

// Updates controller information according to the selected action
void fsm_apply_action(action_t action,
                      bool *yeast,
                      unsigned *previous) {
    switch (action) {
        case ACTION_NONE:
            break;

        case ACTION_RESET:
            *yeast = false;
            *previous = 0;
            break;

        case ACTION_PITCH_YEAST:
            *yeast = true;
            *previous = 0;
            break;

        case ACTION_CHANGE_PHASE:
            *previous = 0;
            break;
    }
}

// Detects events using sensor readings and rising edge inputs
event_t fsm_event(state_t s, float t, uint32_t r) {
    // EMPTY has priority over all other events
    if (r & 8) return EMPTY;

    // Detects when crash cooling reaches its target
    if (s == CRASH_COOL && t <= 2) return COLD;

    // Accepts FILLED only when the fermenter is empty
    if (s == IDLE && (r & 1)) return FILLED;

    // Accepts yeast only when the temperature is safe
    if (s == PITCH && (r & 2) && t <= 22)
        return YEAST_PITCHED;

    // Accepts CRASH only during active fermentation
    if (s == ACTIVE && (r & 4)) return CRASH;

    return NONE;
}

// Determines LED output based on state and temperature
unsigned fsm_leds(state_t s, float t, unsigned p) {
    if (s == IDLE) return 0;

    if (s == PITCH) return t > 22 ? 2 : 0;

    if (s == CRASH_COOL) return t > 2 ? 2 : 0;

    // Sets the target temperature and hysteresis range
    float target = s == ACTIVE ? 19 : 2;
    float band = s == ACTIVE ? 0.5f : 1;

    // Activates cooling above the upper threshold
    if (t > target + band) return 2;

    // Activates heating below the lower threshold
    if (t < target - band) return 1;

    // Maintains an active actuator until the target is reached
    if ((p == 2 && t > target) ||
        (p == 1 && t < target))
        return p;

    return 0;
}

// Returns the name of a state as a string
const char *state_name(state_t s) {
    static const char *n[] = {
        "IDLE",
        "PITCH",
        "ACTIVE",
        "CRASH_COOL",
        "CONDITION"
    };

    return n[s];
}
