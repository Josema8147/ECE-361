#ifndef LOCK_H
#define LOCK_H

/* Possible state of the lock */
typedef enum {
    LOCKED,
    GOT1,
    GOT2,
    OPEN,
    N_STATES
} state_t;

/* All possible events. */
typedef enum {
    E_RIGHT,
    E_WRONG,
    E_CLOSE,
    E_TIMEOUT,
    N_EVENTS
} event_t;

/* All possible actions. */
typedef enum {
    A_UNDEFINED,
    A_NONE,
    A_UNLOCK,
    A_LOCK,
    A_BEEP,
    N_ACTIONS
} action_t;

/* Represents one state transition */
typedef struct {
    state_t next;  /* Next state */
    action_t action;     /* Action to perform */
} transition_t;

/* Transition table containing every state/event combination */
extern const transition_t lock_table[N_STATES][N_EVENTS];

/* Process an event and returns the next state */
state_t lock_step(state_t s, event_t e, action_t *action);

/* Converts a typed character into an event */
int lock_event(state_t s, char c);

/* Returns the name of a state */
const char *state_name(state_t s);

/* Returns the name of an event */
const char *event_name(event_t e);

/* Returns the name of an action */
const char *action_name(action_t a);

#endif /* LOCK_H */