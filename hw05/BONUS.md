
# HW05 Bonus - FSM Checker

## 1. Introduction

The original lock finite state machine contains 4 states and
4 events, giving a total of 16 transitions.

All 16 entries in the original transition table are defined.

The purpose of `fsm_check()` is to identify problems in a
transition table if it has been incorrectly modified.

The checker looks for four types of problems:

1. Undefined entries (A_UNDEFINED).
2. Invalid next states.
3. States that cannot be reached from the starting state.
4. States that have no path to OPEN.

The checker uses breadth-first search (BFS) to determine
which states are reachable from the starting state.

The original transition table is used to create three
separate broken copies for testing.

---

## 2. Broken Table 1 - Undefined Entry

### Modification

In the original transition table, the transition for
LOCKED and E_RIGHT is:

    [E_RIGHT] = {GOT1, A_NONE},

To test the checker, the action is deliberately changed
to A_UNDEFINED:

    table[LOCKED][E_RIGHT].action = A_UNDEFINED;

### Checker output

    Undefined entry: LOCKED + RIGHT

### Why this is a real bug for a lock

When the user enters the correct first digit (3), the
lock should move from LOCKED to GOT1.

However, the transition has an undefined action.

This means that the transition table is incomplete and
the lock does not have a properly defined action for
that state and event combination.

The checker detects this because A_UNDEFINED has a
value of 0.

---

## 3. Broken Table 2 - Invalid Next State

### Modification

In the original transition table, the transition for
LOCKED and E_RIGHT is:

    [E_RIGHT] = {GOT1, A_NONE},

To test the checker, the next state is deliberately
changed to N_STATES:

    table[LOCKED][E_RIGHT].next = (state_t)N_STATES;

The valid states are:

    LOCKED = 0
    GOT1   = 1
    GOT2   = 2
    OPEN   = 3

N_STATES is 4, so it is not a valid state.

### Checker output

    Invalid next state: LOCKED + RIGHT

### Why this is a real bug for a lock

When the user enters the correct first digit, the lock
should move to GOT1.

Instead, the transition points to a state that does
not exist.

If the program attempts to use this invalid state to
access the transition table, it could access outside
the table's valid range and cause undefined behaviour.

The checker detects this by verifying that every
next state is within the valid state range.

---

## 4. Broken Table 3 - State With No Way Out

### Modification

In the original transition table, the transition for
GOT2 and E_RIGHT is:

    [E_RIGHT] = {OPEN, A_UNLOCK},

This allows the user to enter the final correct digit
(4) and unlock the door.

To test the checker, the next state is deliberately
changed from OPEN to GOT2:

    table[GOT2][E_RIGHT].next = GOT2;

### Checker output

    State with no way out: LOCKED
    State with no way out: GOT1
    State with no way out: GOT2

### Why this is a real bug for a lock

The correct combination is 314.

Normally, the lock follows these transitions:

    LOCKED --3--> GOT1
    GOT1   --1--> GOT2
    GOT2   --4--> OPEN

After the modification, entering the final correct
digit causes the lock to remain in GOT2 instead of
moving to OPEN.

Therefore, the lock can never reach OPEN from the
starting state.

LOCKED, GOT1, and GOT2 all have no path to OPEN.

The OPEN state is not reported because it can reach
itself.

This is a real functional bug because the user can
enter the correct combination but cannot unlock
the door.

---

## 5. Running the Bonus Tests

The bonus tests are located in:

    tests/test_check.c

To compile and execute the checker tests, run:

    make bonus

The tests verify that:

- The original transition table contains no problems.
- Undefined entries are detected.
- Invalid next states are detected.
- Unreachable states are detected.
- States with no way out are detected.

---

## 6. Conclusion

The FSM checker helps identify errors in the lock's
transition table.

Although the original transition table has all 16
entries correctly defined, modifications can introduce
problems that may prevent the lock from working correctly.

Testing three deliberately broken copies demonstrates
that the checker can identify different types of FSM
errors before the lock program is used.
