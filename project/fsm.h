
#ifndef FSM_H
#define FSM_H

#include <stdint.h>
#include <stdbool.h>

// Defines the possible states of the finite state machine
typedef enum {
    IDLE,
    PITCH,
    ACTIVE,
    CRASH_COOL,
    CONDITION
} state_t;

// Defines the events that can trigger a state change
typedef enum {
    NONE,
    FILLED,
    YEAST_PITCHED,
    CRASH,
    EMPTY,
    COLD
} event_t;

// Defines the actions associated with state transitions
typedef enum {
    ACTION_NONE,
    ACTION_RESET,
    ACTION_PITCH_YEAST,
    ACTION_CHANGE_PHASE
} action_t;

// Determines the next state based on the current state and event
state_t fsm_next(state_t s, event_t e);

// Returns the action associated with a transition
action_t fsm_action(state_t s, event_t e);

// Applies the selected action to the controller information
void fsm_apply_action(action_t action,
                      bool *yeast,
                      unsigned *previous);

// Detects events using temperature and rising edge inputs
event_t fsm_event(state_t s, float t, uint32_t rising);

// Controls the LED outputs based on state and temperature
unsigned fsm_leds(state_t s, float t, unsigned previous);

// Returns the name of the current state
const char *state_name(state_t s);

#endif
