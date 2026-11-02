#include <stdio.h>

#include "lock.h"

int main(void)
{
    state_t state = LOCKED;
    action_t action;
    int ch;
    int event;

    while ((ch = getchar()) != EOF) {
        
        event = lock_event(state, (char)ch);

        /* Igonre characters that are not valid inputs */
        if (event == -1) {
            continue;
        }
        
        /* Save the current state before processing */
        state_t old_state = state;

        /* Process the event */
        state = lock_step(state, (event_t)event, &action);

        /* Print the event and transition */
        printf("%s %c %s -> %s %s\n",
               state_name(old_state),
               ch,
               event_name((event_t)event),
               state_name(state),
               action_name(action));
    }

    printf("Final: %s\n", state_name(state));

    return 0;
}