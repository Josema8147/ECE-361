#ifndef FSM_H
#define FSM_H

#include <stdint.h>

// Defines the possible states of the finite state machine
typedef enum { IDLE, PITCH, ACTIVE, CRASH_COOL, CONDITION } state_t;

// Defines the events that can trigger a state change
typedef enum { NONE, FILLED, YEAST_PITCHED, CRASH, EMPTY, COLD } event_t;

// Determines the next state based on the current state and event
state_t fsm_next(state_t s, event_t e);

// Detects events based on the current state, temperature and rising edge input
event_t fsm_event(state_t s, float t, uint32_t rising);

// Controls the LED outputs based on the current state and temperature
unsigned fsm_leds(state_t s, float t, unsigned previous);

// Returns the name of the current state as a string
const char *state_name(state_t s);

#endif