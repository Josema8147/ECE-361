#include "lock.h"

/*
 * Transition table:
 * 
 * Each row represents a current state.
 * Each column represents an incoming event.
 * 
 * Each entry contains:
 * { next state, action }
 * 
 * All 16 transitions are explicitly defined.
 */

 const transition_t lock_table[N_STATES][N_EVENTS] = 
 {
    /* LOCKED state transitions */
    [LOCKED] = {
        [E_RIGHT]   = {GOT1, A_NONE},
        [E_WRONG]   = {LOCKED, A_BEEP},
        [E_CLOSE]   = {LOCKED, A_NONE},
        [E_TIMEOUT] = {LOCKED, A_NONE}
    },
    /* GOT1 state transitions */
    [GOT1] = {
        [E_RIGHT]   = {GOT2, A_NONE},
        [E_WRONG]   = {LOCKED, A_BEEP},
        [E_CLOSE]   = {GOT1, A_NONE},
        [E_TIMEOUT] = {LOCKED, A_NONE}
    },
    /* GOT2 state transitions */
    [GOT2] = {
        [E_RIGHT]   = {OPEN, A_UNLOCK},
        [E_WRONG]   = {LOCKED, A_BEEP},
        [E_CLOSE]   = {GOT2, A_NONE},
        [E_TIMEOUT] = {LOCKED, A_NONE}
    },
    /* OPEN state transitions */
    [OPEN] = {
        [E_RIGHT]   = {OPEN, A_NONE},
        [E_WRONG]   = {OPEN, A_NONE},
        [E_CLOSE]   = {LOCKED, A_LOCK},
        [E_TIMEOUT] = {LOCKED, A_LOCK}
    }
};

/*
 * Process an event using the transition table
 *
 * Looks up the current and event, stores the corresponding action, and returns the next state.
 */
state_t lock_step(state_t s, event_t e, action_t *action) 
{
    transition_t transition = lock_table[s][e];

    *action = transition.action;

    return transition.next;
}

/*
 * Converts a character into an event.
 *
 * Digits are checked against the expected code:
 * LOCKED expects 3.
 * GOT1 expects 1.
 * GOT2 expects 4.
 * 
 * 'c' represents closing the door.
 * 't' represents timer expiration.
 * 
 * Returns -1 for an invalid character.
 */
int lock_event(state_t s, char c)
{
    /* Door closing */
    if (c == 'c') {
        return E_CLOSE;
    }

    /* Timer expiration */
    if (c == 't') {
        return E_TIMEOUT;
    }

    /* Reject non-digit characters */
    if (c < '0' || c > '9') {
        return -1;
    }

    /* Ignore all digits while the door is open */
   if (s == OPEN) {
        return E_WRONG;
    }

    /* Check the expected digit */
    if (s == LOCKED && c == '3') {
        return E_RIGHT;
    }

    if (s == GOT1 && c == '1') {
        return E_RIGHT;
    }

    if (s == GOT2 && c == '4') {
        return E_RIGHT;
    }

    /* Any other digit is wrong */
    return E_WRONG;
}


/*
 * Returns the name of a state.
 * Returns "?" if the state is out of range.
 */
const char *state_name(state_t s)
{
   static const char *names[N_STATES] = {
        "LOCKED",
        "GOT1",
        "GOT2",
        "OPEN"
    };

    if (s < 0 || s >= N_STATES) {
        return "?";
    }

    return names[s];
}

/*
 * Returns the name of an event.
 * Returns "?" if the event is out of range.
 */
const char *event_name(event_t e)
{
    static const char *names[N_EVENTS] = {
        "RIGHT",
        "WRONG",
        "CLOSE",
        "TIMEOUT"
    };

    if (e < 0 || e >= N_EVENTS) {
        return "?";
    }

    return names[e];
}

/*
 * Returns the name of an action.
 * Returns "?" if the action is out of range.
 */
const char *action_name(action_t a)
{
    static const char *names[N_ACTIONS] = {
        "UNDEFINED",
        "NONE",
        "UNLOCK",
        "LOCK",
        "BEEP"
    };

    if (a < 0 || a >= N_ACTIONS) {
        return "?";
    }

    return names[a];
}