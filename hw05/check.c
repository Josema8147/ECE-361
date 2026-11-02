#include <stdio.h>
#include "check.h"

/* Check whether a state value is valid*/
static int valid_state(state_t s)
{
    return s >= 0 && s < N_STATES;
}

/*Check whether a state is reachable from start using BFS */
static void find_reachable(
    const transition_t table[N_STATES][N_EVENTS],
    state_t start,
    int reachable[N_STATES]
)

{
    state_t queue[N_STATES];
    int front = 0;
    int rear = 0; 
    int i;

    for (i = 0; i < N_STATES; i++) {
        reachable[i] = 0;
    }

    if (!valid_state(start)) {
        return;
    }

    reachable[start] = 1;
    queue[rear++] = start;

    while (front < rear) {
        state_t current = queue[front++];

        for (i = 0; i < N_EVENTS; i++) {
            transition_t t = table[current][i];

            if (t.action == A_UNDEFINED || !valid_state(t.next)) {
                continue;
            }
            
            if (!reachable[t.next]) {
                reachable[t.next] = 1;
                queue[rear++] = t.next;
            }
        }
    }
}

/* Find states that have a path to OPEN */
static void find_escape_states(
    const transition_t table[N_STATES][N_EVENTS],
    int can_reach_open[N_STATES]
)
{
    int changed;
    int i;
    int j;

    for (i = 0; i < N_STATES; i++) {
        can_reach_open[i] = 0;
    }

    can_reach_open[OPEN] = 1;

    do {
        changed = 0;

        for (i = 0; i < N_STATES; i++) {
            if (can_reach_open[i]) {
                continue;
            }

            for (j = 0; j < N_EVENTS; j++) {
                transition_t t = table[i][j];

                if (t.action == A_UNDEFINED || !valid_state(t.next)) {
                    continue;
                }

                if (can_reach_open[t.next]) {
                    can_reach_open[i] = 1;
                    changed = 1;
                    break;
                }
            }
        }
    } while (changed);
}

/* Check the transition table for problems */
int fsm_check(
    const transition_t table[N_STATES][N_EVENTS],
    state_t start,
    FILE *out
)
{
    int problems = 0;
    int reachable[N_STATES];
    int can_reach_open[N_STATES];
    int i, j;

    if (table == NULL || out == NULL) {
        return 0;
    }

    /* Check every transition entry */
    for (i = 0; i < N_STATES; i++) {
        for (j = 0; j < N_EVENTS; j++) {
            transition_t t = table[i][j];

            if (t.action == A_UNDEFINED) {
                fprintf(out, 
                    "Undefined entry: %s + %s\n",
                    state_name((state_t)i),
                    event_name((event_t)j));

                problems++;
            } 

            if (!valid_state(t.next)) {
                fprintf(out, 
                    "Invalid next state: %s + %s\n",
                    state_name((state_t)i),
                    event_name((event_t)j)),

                problems++;
            }
        }
    }

    /* Check states reachable from start*/
    find_reachable(table, start, reachable);

    for (i = 0; i < N_STATES; i++) {
        if (!reachable[i]) {
            fprintf(out, 
                "Unreachable state: %s\n", 
                state_name((state_t)i));

            problems++;
        }
    }

    /* Check which states can eventually reach OPEN */
    find_escape_states(table, can_reach_open);

    for (i = 0; i < N_STATES; i++) {
        if (!can_reach_open[i]) {
            fprintf(out, 
                "State with no way out: %s\n", 
                state_name((state_t)i));

            problems++;
        }
    }

    return problems;
}