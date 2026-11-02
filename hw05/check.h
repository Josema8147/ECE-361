#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include "lock.h"

/*
 * Checks a finite state machine trnsition table.
 * Prints one line for each problem found.
 * Returns the total  number of problems.
 */
int fsm_check(
    const transition_t table[N_STATES][N_EVENTS],
    state_t start,
    FILE *out
);

#endif /* CHECK_H */