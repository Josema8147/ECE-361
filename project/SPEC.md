# ECE 361 — Project 20: Fermentation Controller

**Student:** Jose Martinez Santiago
**Course:** ECE 361
**Term:** Fall 2026

## 1. System Overview

The fermentation controller simulates the operation of a fermenter through five operating states. It reads temperature, humidity, and switch inputs through the iom361 hardware model and controls heating, cooling, and RGB LED outputs.

The controller processes one reading per simulated second. Each reading is stored in a binary search tree, while phase transitions are recorded in a dynamically allocated stack.

The program supports two operating modes:

```bash
./fermenter scenario.txt
./fermenter scenario.txt --report t0 t1
```

The first mode prints a trace for every tick followed by the phase history. The second mode prints only the requested report.

## 2. Module Organization

| Module | Responsibility |
|---|---|
| main.c | Initialization, scenario parsing, simulated clock, controller execution, and output |
| sensor.c / sensor.h | Sensor register reading and conversion |
| fsm.c / fsm.h | Events, state transitions, transition actions, and actuator control |
| store.c / store.h | Opaque binary search tree |
| aux.c / aux.h | Opaque dynamic-array stack |
| report.c / report.h | Chronological reports within a time window |
| status.c / status.h | Packing and unpacking the status word |
| bits.c / bits.h | Bit-field operations reused from HW1 |
| iom361_r4.c / iom361_r4.h | Provided hardware simulation library |

The modules communicate through their public interfaces. The internal representations of the binary search tree and stack are private to their respective implementation files.

## 3. Hardware Inputs and Outputs

### 3.1 Switch Inputs

| Bit | Mask | Switch | Meaning |
|---:|---:|---|---|
| 0 | 0x1 | FILLED | Fermenter has been filled |
| 1 | 0x2 | YEAST_PITCHED | Yeast has been added |
| 2 | 0x4 | CRASH | Begin crash cooling |
| 3 | 0x8 | EMPTY | Fermenter has been emptied |

Switches are interpreted using rising-edge detection:

```c
rising = switches & ~previous_switches;
```

A switch produces an event when it changes from zero to one. Holding a switch does not repeatedly generate an event. Releasing a switch does not generate an event.

The previous switch value is initialized to zero.

### 3.2 LED Outputs

| Bit | Mask | Output |
|---:|---:|---|
| 0 | 0x1 | HEAT_WRAP |
| 1 | 0x2 | GLYCOL |

The heating wrap and glycol cooling valve are mutually exclusive.

## 4. Finite State Machine

### 4.1 States

| State | Enumeration value | Purpose |
|---|---:|---|
| IDLE | 0 | Fermenter is empty or inactive |
| PITCH | 1 | Prepare wort for yeast pitching |
| ACTIVE | 2 | Maintain fermentation temperature |
| CRASH_COOL | 3 | Reduce temperature to 2.0 degrees Celsius |
| CONDITION | 4 | Maintain conditioning temperature |

The initial state is IDLE.

### 4.2 Events

| Event | Description |
|---|---|
| NONE | No applicable event occurred |
| FILLED | Rising edge of FILLED while in IDLE |
| YEAST_PITCHED | Rising edge of YEAST_PITCHED in PITCH at or below 22.0 degrees Celsius |
| CRASH | Rising edge of CRASH while in ACTIVE |
| EMPTY | Rising edge of EMPTY in any state |
| COLD | Temperature reaches or falls below 2.0 degrees Celsius during CRASH_COOL |

Event derivation is implemented in fsm.c rather than main.c. This keeps fermentation-specific decisions and state-dependent input handling in the same module. It also allows the FSM to be tested independently of the hardware model and scenario parser.

### 4.3 Transition Actions

| Action | Behavior |
|---|---|
| ACTION_NONE | Preserve yeast status and previous actuator output |
| ACTION_RESET | Clear yeast status and previous actuator output |
| ACTION_PITCH_YEAST | Set yeast status and clear previous actuator output |
| ACTION_CHANGE_PHASE | Preserve yeast status and clear previous actuator output |

After the transition action is applied, actuator outputs are calculated according to the resulting state and current temperature.

### 4.4 Complete Transition Table

The transition table is implemented as a two-dimensional array indexed by current state and event.

| Current state | Event | Next state | Action |
|---|---|---|---|
| IDLE | NONE | IDLE | ACTION_NONE |
| IDLE | FILLED | PITCH | ACTION_RESET |
| IDLE | YEAST_PITCHED | IDLE | ACTION_NONE |
| IDLE | CRASH | IDLE | ACTION_NONE |
| IDLE | EMPTY | IDLE | ACTION_RESET |
| IDLE | COLD | IDLE | ACTION_NONE |
| PITCH | NONE | PITCH | ACTION_NONE |
| PITCH | FILLED | PITCH | ACTION_NONE |
| PITCH | YEAST_PITCHED | ACTIVE | ACTION_PITCH_YEAST |
| PITCH | CRASH | PITCH | ACTION_NONE |
| PITCH | EMPTY | IDLE | ACTION_RESET |
| PITCH | COLD | PITCH | ACTION_NONE |
| ACTIVE | NONE | ACTIVE | ACTION_NONE |
| ACTIVE | FILLED | ACTIVE | ACTION_NONE |
| ACTIVE | YEAST_PITCHED | ACTIVE | ACTION_NONE |
| ACTIVE | CRASH | CRASH_COOL | ACTION_CHANGE_PHASE |
| ACTIVE | EMPTY | IDLE | ACTION_RESET |
| ACTIVE | COLD | ACTIVE | ACTION_NONE |
| CRASH_COOL | NONE | CRASH_COOL | ACTION_NONE |
| CRASH_COOL | FILLED | CRASH_COOL | ACTION_NONE |
| CRASH_COOL | YEAST_PITCHED | CRASH_COOL | ACTION_NONE |
| CRASH_COOL | CRASH | CRASH_COOL | ACTION_NONE |
| CRASH_COOL | EMPTY | IDLE | ACTION_RESET |
| CRASH_COOL | COLD | CONDITION | ACTION_CHANGE_PHASE |
| CONDITION | NONE | CONDITION | ACTION_NONE |
| CONDITION | FILLED | CONDITION | ACTION_NONE |
| CONDITION | YEAST_PITCHED | CONDITION | ACTION_NONE |
| CONDITION | CRASH | CONDITION | ACTION_NONE |
| CONDITION | EMPTY | IDLE | ACTION_RESET |
| CONDITION | COLD | CONDITION | ACTION_NONE |

The temperature restriction on YEAST_PITCHED is enforced during event derivation before the transition table is accessed.

### 4.5 State Diagram

```text
                  +----------------+
                  |      IDLE      | <---- Initial state
                  +----------------+
                          |
                        FILLED
                          |
                          v
                  +----------------+
                  |     PITCH      |
                  +----------------+
                          |
                  YEAST_PITCHED
                     T <= 22 C
                          |
                          v
                  +----------------+
                  |     ACTIVE     |
                  +----------------+
                          |
                        CRASH
                          |
                          v
                  +----------------+
                  |   CRASH_COOL   |
                  +----------------+
                          |
                         COLD
                      T <= 2 C
                          |
                          v
                  +----------------+
                  |   CONDITION    |
                  +----------------+

EMPTY transitions:
    IDLE       -- EMPTY --> IDLE
    PITCH      -- EMPTY --> IDLE
    ACTIVE     -- EMPTY --> IDLE
    CRASH_COOL -- EMPTY --> IDLE
    CONDITION  -- EMPTY --> IDLE

NONE and other inapplicable events preserve
the current state.
```

## 5. Temperature Control

### 5.1 IDLE

Both heating and cooling are disabled regardless of temperature.

### 5.2 PITCH

Cooling is enabled when the temperature exceeds 22.0 degrees Celsius. Cooling stops when the temperature reaches or falls below 22.0 degrees Celsius.

Heating is not used during PITCH.

### 5.3 ACTIVE

The target fermentation temperature is 19.0 degrees Celsius.

- Heating starts below 18.5 degrees Celsius.
- Cooling starts above 19.5 degrees Celsius.
- Once heating begins, it continues until the temperature reaches 19.0 degrees Celsius, unless cooling becomes necessary.
- Once cooling begins, it continues until the temperature reaches 19.0 degrees Celsius, unless heating becomes necessary.
- Neither actuator starts at exactly 18.5 or 19.5 degrees Celsius when both are initially off.

This hysteresis reduces unnecessary actuator switching.

### 5.4 CRASH_COOL

Cooling remains enabled while the temperature exceeds 2.0 degrees Celsius.

When the temperature reaches or falls below 2.0 degrees Celsius, the COLD event transitions the controller into CONDITION.

Heating is not used during CRASH_COOL.

### 5.5 CONDITION

The target conditioning temperature is 2.0 degrees Celsius.

- Heating starts below 1.0 degree Celsius.
- Cooling starts above 3.0 degrees Celsius.
- Heating continues toward the target of 2.0 degrees Celsius.
- Cooling continues toward the target of 2.0 degrees Celsius.
- Neither actuator starts at exactly 1.0 or 3.0 degrees Celsius when both are initially off.

### 5.6 Temperature Threshold Summary

| State | Heating starts | Cooling starts | Target or stopping point |
|---|---|---|---|
| IDLE | Never | Never | Not applicable |
| PITCH | Never | T > 22.0 | 22.0 |
| ACTIVE | T < 18.5 | T > 19.5 | 19.0 |
| CRASH_COOL | Never | T > 2.0 | 2.0 |
| CONDITION | T < 1.0 | T > 3.0 | 2.0 |

All temperatures are expressed in degrees Celsius.

Humidity is measured, stored, and reported but does not control the actuators because the operating rules do not specify humidity thresholds.

## 6. Additional Design Decisions

The following decisions resolve behavior not explicitly specified by the operating rules.

| Situation | Implemented decision |
|---|---|
| YEAST_PITCHED above 22.0 degrees Celsius | Ignore the press and remain in PITCH |
| Temperature decreases while YEAST_PITCHED is held | Require release and a new rising edge |
| CRASH during PITCH | Ignore |
| FILLED while already full | Ignore |
| YEAST_PITCHED outside PITCH | Ignore |
| CRASH outside ACTIVE | Ignore |
| EMPTY during any state | Return to IDLE and clear yeast and actuator status |
| Multiple simultaneous switch presses | EMPTY has highest priority |
| Multiple other applicable events | Process at most one event per tick using the current state |
| COLD and EMPTY occur together | EMPTY takes priority |
| Temperature exactly on a heating or cooling start threshold | Do not start that actuator |
| Previously enabled actuator within the deadband | Continue toward the target temperature |
| Phase transition | Reset previous actuator output and recalculate |
| Heating and cooling requested | Never enable both simultaneously |
| EMPTY while already IDLE | Reset status without recording a phase change |
| Repeated temperature keys | Preserve every reading |
| Missing scenario ticks | Hold previous input values |
| Empty or reversed report window | Print No readings |
| Invalid scenario input detected by the parser | Report an error and terminate unsuccessfully |

Phase history is updated only when the state actually changes.

## 7. Sensor Conversion

The sensor module defines:

```c
typedef struct {
    time_t timestamp;
    float temp;
    float rh;
} reading_t;
```

Temperature is converted from the raw register using:

```text
temperature = (raw_temperature / 1048576.0) * 200.0 - 50.0
```

Relative humidity is converted using:

```text
humidity = (raw_humidity / 1048576.0) * 100.0
```

Both values are rounded to one decimal place using roundf.

The sensor module returns readings through an output pointer and reports errors through its return value. It does not print output.

## 8. Binary Search Tree — K2

### 8.1 Record Definition

```c
typedef struct {
    reading_t reading;
    state_t state;
    uint32_t status;
} record_t;
```

Each record contains the timestamp, temperature, humidity, fermentation state, and packed status word.

### 8.2 Opaque Type

The public header declares:

```c
typedef struct store store_t;
```

Only store.c defines the internal tree structure. Other modules interact with the tree through its public functions.

### 8.3 Temperature Quantization

The binary search tree is ordered using temperature quantized into 0.5-degree Celsius bins.

The integer key is calculated as:

```c
key = (int)floorf(temperature * 2.0f);
```

Examples:

| Temperature | Integer key | Temperature bin |
|---:|---:|---|
| 21.0 | 42 | [21.0, 21.5) |
| 21.2 | 42 | [21.0, 21.5) |
| 21.4 | 42 | [21.0, 21.5) |
| 21.5 | 43 | [21.5, 22.0) |
| 22.0 | 44 | [22.0, 22.5) |

The original temperature is preserved in the record. Quantization is used only for comparison and searching.

The record_compare function returns a negative value, zero, or a positive value according to the relative ordering of the quantized keys.

### 8.4 Duplicate Keys

Records with identical quantized keys are stored in a linked duplicate chain associated with the corresponding tree node.

This approach preserves every reading, including readings with different timestamps, humidity values, states, and status words.

Using only a duplicate counter would discard information required by the time-window report. Using timestamps as secondary tree keys would increase the number of distinct tree nodes. A duplicate chain preserves all readings without increasing the tree height for repeated temperature keys.

Duplicate records are visited in insertion order within their temperature bin.

### 8.5 Public Operations

- store_create
- store_insert
- store_find
- store_walk
- store_count
- store_height
- store_destroy

The count includes all records, including duplicates. The height counts tree levels and does not include duplicate chains. An empty tree has height zero.

### 8.6 Computational Complexity

Let n be the total number of records, u the number of distinct temperature keys, h the tree height, and d the number of records associated with a matching key.

| Operation | Time complexity |
|---|---|
| Create | O(1) |
| Insert distinct key | O(h) |
| Insert duplicate | O(h + d) |
| Find all matching records | O(h + d) |
| In-order traversal | O(n) |
| Count | O(1) |
| Height | O(u) |
| Destroy | O(n) |

Total storage is O(n).

The tree is not self-balancing. In the worst case, increasing or decreasing keys produce a tree with height equal to the number of distinct keys.

## 9. Auxiliary Stack — S1

### 9.1 Phase Record

```c
typedef struct {
    long long tick;
    state_t from;
    state_t to;
} phase_t;
```

Each record stores the tick and the previous and next fermentation states.

### 9.2 Opaque Type

```c
typedef struct aux aux_t;
```

The internal array, element count, and capacity are private to aux.c.

### 9.3 Capacity Growth

The stack begins with capacity for eight phase records. When full, its capacity doubles using realloc.

```text
8 -> 16 -> 32 -> 64 -> 128 -> ...
```

The doubling strategy avoids reallocating memory for every insertion. Existing phase records remain in their original order.

The implementation checks for capacity overflow and allocation failure before replacing the existing array.

### 9.4 Public Operations

- aux_create
- aux_push
- aux_pop
- aux_peek
- aux_count
- aux_is_empty
- aux_destroy

The stack follows last-in, first-out ordering. Normal program execution prints the phase history newest first.

### 9.5 Stack Complexity and Alternative

| Operation | Dynamic-array stack | Linked-list stack |
|---|---|---|
| Push | Amortized O(1), worst-case O(n) | O(1) |
| Pop | O(1) | O(1) |
| Peek | O(1) | O(1) |
| Count | O(1) | O(1) with stored count |
| Is empty | O(1) | O(1) |
| Destroy | O(1) array deallocation | O(n) |
| Storage | O(n) | O(n) |

A linked-list stack is an alternative implementation that provides constant-time insertion and removal without resizing. However, it requires a separate allocation and an additional pointer for every node. The dynamic-array stack provides contiguous storage, fewer allocations, and amortized constant-time insertion. Its disadvantage is that a capacity expansion can require copying existing records, and unused capacity consumes additional memory. The dynamic-array implementation was selected because phase changes are relatively infrequent and the assignment requires an initial capacity of eight with doubling.

## 10. Report Definition — Q1

The report command is:

```bash
./fermenter scenario.txt --report t0 t1
```

Both t0 and t1 are Unix timestamps expressed in seconds.

A record is included if:

```text
t0 <= record.timestamp <= t1
```

Both endpoints are inclusive.

The report contains:

- UTC timestamp
- Fermentation state
- Temperature in degrees Celsius
- Relative humidity in percent

The report accesses records only through the public store interface. It traverses the tree, collects matching records into a temporary array, and sorts the selected records chronologically using qsort.

Chronological sorting is necessary because the tree itself is ordered by temperature rather than timestamp.

If the window is reversed or contains no matching records, the output is:

```text
No readings
```

Report mode does not print the normal trace or phase history.

The traversal requires O(n) time. The sorting cost is typically O(m log m) for m matching records, depending on the qsort implementation. The temporary array requires O(n) additional storage because it is allocated using the total record count.

## 11. Packed Status Word

The status word is a uint32_t packed and unpacked using the HW1 get_field and set_field functions.

| Field | Bit position | Width |
|---|---:|---:|
| State | 0–2 | 3 |
| HEAT_WRAP | 3 | 1 |
| GLYCOL | 4 | 1 |
| Yeast pitched | 5 | 1 |
| Reserved | 6–31 | 26 |

All reserved bits are zero.

```text
31                         6  5    4     3    2  1  0
+---------------------------+----+-----+----+---------+
|       Reserved (0)        | Y  |  G  | H  |  State  |
+---------------------------+----+-----+----+---------+

Y = Yeast pitched
G = Glycol cooling
H = Heating wrap
```

Examples:

| Condition | Status word |
|---|---|
| IDLE, all flags cleared | 0x00000000 |
| PITCH, cooling enabled | 0x00000011 |
| ACTIVE, yeast pitched, heating enabled | 0x0000002A |
| CRASH_COOL, yeast pitched, cooling enabled | 0x00000033 |
| CONDITION, yeast pitched, both actuators off | 0x00000024 |

Yeast status is set when YEAST_PITCHED is accepted and cleared when the fermenter is emptied or a new batch begins.

## 12. RGB LED Assignments

Each state has a distinct RGB color.

| State | Color | Red | Green | Blue |
|---|---|---:|---:|---:|
| IDLE | Gray | 128 | 128 | 128 |
| PITCH | Yellow | 255 | 255 | 0 |
| ACTIVE | Green | 0 | 255 | 0 |
| CRASH_COOL | Blue | 0 | 0 | 255 |
| CONDITION | Cyan | 0 | 255 | 255 |

The RGB register is constructed using build_rgb_reg and written through iom361_writeReg.

## 13. Simulated Clock

The controller uses time_t to represent Unix timestamps.

Each reading receives the timestamp:

```text
timestamp = start_time + tick
```

Each tick represents one second. The simulation does not depend on the actual system clock or require a real-time delay.

The controller uses gmtime and strftime to format timestamps as:

```text
YYYY-MM-DD HH:MM:SS
```

All timestamps are UTC.

### 13.1 Scenario Parsing

The scenario begins with a start timestamp followed by rows containing:

```text
tick temperature humidity switches
```

Example:

```text
start 1791273600
0 19.0 60.0 0x0
5 19.0 60.0 0x1
6 19.0 60.0 0x0
```

The first input row must begin at tick zero. Subsequent tick values must increase strictly. Blank lines and comments are ignored.

When ticks are omitted, the previous temperature, humidity, and switch values remain unchanged until the next specified tick.

The controller generates one reading per tick through the final specified tick.

### 13.2 Year 2038 Problem

A signed 32-bit time_t has a maximum value of 2147483647, corresponding to January 19, 2038, at 03:14:07 UTC.

The next second cannot be represented by that type. An unchecked implementation could overflow or produce an invalid timestamp, potentially causing incorrect dates, chronological ordering, and time-window reports.

The controller checks timestamp representability before using calculated timestamps. On a system with a signed 32-bit time_t, an unrepresentable timestamp should cause the simulation to fail rather than continue with an incorrect date.

The tested Ubuntu WSL environment uses an eight-byte time_t. A signed 64-bit time_t avoids the specific 2038 representability limit.

## 14. Evaluation of the Assigned States

The five assigned states provide a clear representation of the fermentation process. IDLE separates inactive operation from production, PITCH prevents premature yeast addition, ACTIVE maintains the fermentation temperature, CRASH_COOL represents the cooling transition, and CONDITION maintains the final temperature. Separating CRASH_COOL from CONDITION is useful because the former primarily requires cooling, while the latter requires both heating and cooling around a target. The main limitation is that the state set does not include an explicit fault state for sensor failures or hardware communication errors. The current simulation handles detected failures by terminating unsuccessfully. A real fermentation controller could benefit from a dedicated fault state that disables actuators and reports an alarm.

## 15. Testing and Verification

The project was compiled and tested in Ubuntu WSL using GCC with:

```text
-std=c11 -Wall -Wextra -g
```

Sanitizer testing additionally used:

```text
-fsanitize=address,undefined -fno-omit-frame-pointer
```

Memory leak detection was enabled using ASAN_OPTIONS=detect_leaks=1.

### 15.1 Unit Test Results

| Test suite | Passed | Failed |
|---|---:|---:|
| Sensor | 55 | 0 |
| Status | 53 | 0 |
| FSM | 106 | 0 |
| Store | 77 | 0 |
| Auxiliary stack | 76 | 0 |
| Report | 69 | 0 |
| Clock | 28 | 0 |
| FSM actions | 75 | 0 |
| Total | 539 | 0 |

### 15.2 Scenario Tests

| Scenario | Verification |
|---|---|
| normal.txt | Complete fermentation cycle |
| growth.txt | Stack expansion beyond eight phase changes |
| thresholds.txt | Exact temperature boundaries and hysteresis |
| rule3.txt | Crash cooling and conditioning recovery |
| unexpected.txt | Unexpected switches, held switches, and EMPTY behavior |
| report.txt | Forty readings and six report windows |
| midnight.txt | Midnight and month rollover |

Fourteen output comparisons are performed across the seven scenario files.

### 15.3 Final Results

Both the standard build and sanitized build produced:

```text
Tests: 553 passed, 0 failed
```

No compiler warnings or sanitizer errors were reported during these runs.

The aggregate counts each unit assertion and each scenario comparison as one check. The original core smoke test remains separately available through make core-test.

### 15.4 Build Commands

```bash
make
make test
make scenario-test
make core-test
make sanitize
make clean
```

## 16. Limitations

The binary search tree is not balanced, so its performance depends on insertion order. Duplicate insertion requires traversing the existing duplicate chain.

The report allocates temporary storage proportional to the total number of readings.

The clock unit tests verify timestamp arithmetic and standard-library formatting separately from the private clock helpers in main.c. The scenario tests provide additional integration coverage of the production clock.

The controller is a simulation rather than a physical fermentation control system. Sensor failures, allocation failures, and detected malformed input cause unsuccessful termination rather than entry into a dedicated hardware fault state.

The successful test results demonstrate the behavior covered by the implemented tests but do not establish correctness for every possible input or allocation failure.