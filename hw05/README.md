
# HW05 - Combination Lock FSM

## 1. Overview

This homework assignment implements a combination lock using a Finite State
Machine (FSM) in C.

The lock requires the user to enter the correct combination:

    3 1 4

The lock starts in the LOCKED state. Each correct digit moves
the FSM to the next state. Once all three correct digits have
been entered, the lock opens.

If an incorrect digit is entered, the lock returns to LOCKED
and produces a beep.

The door can be closed using the character 'c'. The timer
can also expire using the character 't'.

---

## 2. Files

The homework contains the following files:

    hw05/
    |
    |-- lock.h
    |-- lock.c
    |-- main.c
    |-- Makefile
    |-- check.h
    |-- check.c
    |-- README.md
    |-- BONUS.md
    |
    |-- tests/
        |-- test_lock.c
        |-- test_check.c

### File descriptions

- `lock.h`: Defines the states, events, actions, and function
  declarations.
- `lock.c`: Implements the transition table and FSM functions.
- `main.c`: Reads user input and processes lock events.
- `Makefile`: Compiles the program and runs the tests.
- `check.h`: Declares the FSM checker function.
- `check.c`: Checks the transition table for possible problems.
- `tests/test_lock.c`: Tests the original lock FSM.
- `tests/test_check.c`: Tests the FSM checker.
- `BONUS.md`: Documents the bonus FSM checker and examples
  of broken transition tables.

---

## 3. States

The FSM contains four possible states:

| State | Description |
|---|---|
| LOCKED | Initial state. Waiting for the first correct digit (3). |
| GOT1 | The first correct digit (3) has been entered. Waiting for 1. |
| GOT2 | The first two correct digits (31) have been entered. Waiting for 4. |
| OPEN | The correct combination (314) has been entered and the lock is open. |

## 4. Events

The FSM supports four events:

| Event | Description |
|---|---|
| E_RIGHT | The correct digit has been entered. |
| E_WRONG | An incorrect digit has been entered. |
| E_CLOSE | The door has been closed ('c'). |
| E_TIMEOUT | The timer has expired ('t'). |

## 5. Actions

The FSM supports the following actions:

| Action | Description |
|---|---|
| A_UNDEFINED | Represents an undefined transition. |
| A_NONE | No action is performed. |
| A_UNLOCK | Unlocks the door. |
| A_LOCK | Locks the door. |
| A_BEEP | Produces a beep when an incorrect digit is entered. |

---

## 6. State Diagram

The following diagram represents the lock FSM.

                         E_RIGHT / A_NONE
                  +--------------------------+
                  |                          |
                  v                          |
              +--------+                 +--------+
              | LOCKED |                 |  GOT1  |
              +--------+                 +--------+
                  ^                          |
                  |                          |
                  | E_WRONG / A_BEEP         | E_RIGHT / A_NONE
                  |                          |
                  |                          v
                  |                      +--------+
                  +----------------------|  GOT2  |
                                         +--------+
                                              |
                                              | E_RIGHT / A_UNLOCK
                                              v
                                         +--------+
                                         |  OPEN  |
                                         +--------+
                                              |
                                              | E_CLOSE / A_LOCK
                                              | E_TIMEOUT / A_LOCK
                                              |
                                              v
                                          LOCKED

Additional transitions:

- LOCKED + E_CLOSE -> LOCKED / A_NONE
- LOCKED + E_TIMEOUT -> LOCKED / A_NONE
- GOT1 + E_CLOSE -> GOT1 / A_NONE
- GOT1 + E_TIMEOUT -> LOCKED / A_NONE
- GOT2 + E_CLOSE -> GOT2 / A_NONE
- GOT2 + E_TIMEOUT -> LOCKED / A_NONE
- OPEN + E_RIGHT -> OPEN / A_NONE
- OPEN + E_WRONG -> OPEN / A_NONE

All incorrect digit entries in LOCKED, GOT1, and GOT2
return the lock to LOCKED and produce A_BEEP.

---

## 7. Transition Table

Each entry contains the next state and the action performed.

| Current State | E_RIGHT | E_WRONG | E_CLOSE | E_TIMEOUT |
|---|---|---|---|---|
| LOCKED | GOT1 / A_NONE | LOCKED / A_BEEP | LOCKED / A_NONE | LOCKED / A_NONE |
| GOT1 | GOT2 / A_NONE | LOCKED / A_BEEP | GOT1 / A_NONE | LOCKED / A_NONE |
| GOT2 | OPEN / A_UNLOCK | LOCKED / A_BEEP | GOT2 / A_NONE | LOCKED / A_NONE |
| OPEN | OPEN / A_NONE | OPEN / A_NONE | LOCKED / A_LOCK | LOCKED / A_LOCK |

---

## 8. Building the Program

The project uses GCC and a Makefile.

To build the program, run:

    make

This compiles `main.c` and `lock.c` and creates the
lock executable.

To remove compiled files, run:

    make clean

---

## 9. Running the Program

Run the program using:

    ./lock

Enter the combination one character at a time:

    314

The lock should transition through:

    LOCKED -> GOT1 -> GOT2 -> OPEN

The program prints the current state, input character,
event, next state, and action.

To close the door, enter:

    c

The lock returns to LOCKED and performs A_LOCK.

To stop the program, send EOF or interrupt it using
Ctrl + C.

---

## 10. Testing

The project contains two sets of tests.

### Original FSM tests

Run:

    make test

This executes `tests/test_lock.c` and checks:

- All 16 transition table entries.
- Character-to-event conversion.
- Correct and incorrect digits.
- Complete input sequences.

### Bonus FSM checker tests

Run:

    make bonus

This executes `tests/test_check.c` and checks:

- The original transition table has no problems.
- Undefined entries are detected.
- Invalid next states are detected.
- Unreachable states are detected.
- States with no path to OPEN are detected.

---

## 11. Bonus FSM Checker

The bonus checker is implemented in `check.c` and
declared in `check.h`.

The function:

    int fsm_check(
        const transition_t table[N_STATES][N_EVENTS],
        state_t start,
        FILE *out
    );

checks the transition table for possible errors.

It prints one line for every problem found and returns
the total number of problems.

Breadth-first search (BFS) is used to determine which
states are reachable from the starting state.

The checker also determines which states have a path
to OPEN.

See `BONUS.md` for examples of three deliberately
broken transition tables and their checker output.

---

## 12. Conclusion

The homework this week demonstrates how a Finite State Machine
can be implemented in C using a transition table.

The lock uses four states, four events, and five possible
actions to control its behaviour.

Unit tests verify the original FSM, while the bonus
checker identifies potential errors in transition tables.
