#include "fsm.h"

// Stores the next state and whether a state change occurs
typedef struct {
    state_t next;
    int changed;
} transition_t;

// Defines transitions where the state does not change
#define T(s) {s, 0}

// Defines transitions where the state changes
#define C(s) {s, 1}

// Defines the state transitions based on the current state and event
static const transition_t table[5][6] = {
    {T(IDLE), C(PITCH), T(IDLE), T(IDLE), T(IDLE), T(IDLE)},
    {T(PITCH), T(PITCH), C(ACTIVE), T(PITCH), C(IDLE), T(PITCH)},
    {T(ACTIVE), T(ACTIVE), T(ACTIVE), C(CRASH_COOL), C(IDLE), T(ACTIVE)},
    {T(CRASH_COOL), T(CRASH_COOL), T(CRASH_COOL), T(CRASH_COOL), C(IDLE), C(CONDITION)},
    {T(CONDITION), T(CONDITION), T(CONDITION), T(CONDITION), C(IDLE), T(CONDITION)}
};

// Returns the next state based on the current state and event
state_t fsm_next(state_t s, event_t e) {
    return table[s][e].next;
}

// Detects events using sensor readings and rising edge inputs
event_t fsm_event(state_t s, float t, uint32_t r) {
    if (r & 8) return EMPTY;

    if (s == CRASH_COOL && t <= 2) return COLD;
    if (s == IDLE && (r & 1)) return FILLED;
    if (s == PITCH && (r & 2) && t <= 22) return YEAST_PITCHED;
    if (s == ACTIVE && (r & 4)) return CRASH;

    return NONE;
}

// Determines LED output based on the current state and temperature
unsigned fsm_leds(state_t s, float t, unsigned p) {
    if (s == IDLE) return 0;
    if (s == PITCH) return t > 22 ? 2 : 0;
    if (s == CRASH_COOL) return t > 2 ? 2 : 0;

    // Sets the target temperature and acceptable temperature range
    float target = s == ACTIVE ? 19 : 2;
    float band = s == ACTIVE ? 0.5f : 1;

    if (t > target + band) return 2;
    if (t < target - band) return 1;

    // Maintains the previous LED output when temperature is within the range
    if ((p == 2 && t > target) || (p == 1 && t < target)) return p;

    return 0;
}

// Returns the name of a state as a string
const char *state_name(state_t s) {
    static const char *n[] = {
        "IDLE", "PITCH", "ACTIVE", "CRASH_COOL", "CONDITION"
    };

    return n[s];
}