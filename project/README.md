# ECE 361 — Project 20: Fermentation Controller

**Student:** Jose Martinez Santiago

**Course:** ECE 361 — Fall 2026

## Project Overview

This project implements a simulated fermentation controller in C11 using the provided iom361_r4 hardware simulation library.

The controller monitors temperature, relative humidity, and switch inputs to manage five fermentation states:

- IDLE
- PITCH
- ACTIVE
- CRASH_COOL
- CONDITION

The implementation uses a table-driven finite state machine, an opaque binary search tree (K2), an opaque dynamic-array stack (S1), a packed 32-bit status word, and chronological time-window reporting (Q1).

## Requirements

- GCC with C11 support
- GNU Make
- Bash
- Linux or Ubuntu WSL
- AddressSanitizer and UndefinedBehaviorSanitizer support for sanitizer testing

The required iom361_r4 library files are included in the project directory.

## Compilation

Navigate to the project directory:

```bash
cd project
```

Compile the program:

```bash
make
```

This generates the `fermenter` executable.

## Running the Controller

Run the normal fermentation scenario:

```bash
./fermenter scenarios/normal.txt
```

The program displays one trace per simulated second, including:

- UTC timestamp
- Fermentation state
- Temperature
- Relative humidity
- Actuator LED values
- Packed status word

At the end of normal execution, the phase history is displayed in newest-first order.

## Time-Window Report

Generate a chronological report using inclusive Unix timestamp boundaries:

```bash
./fermenter scenarios/normal.txt --report 1791273604 1791273608
```

Report mode displays only the readings within the specified time window.

If no readings match the requested window, the program prints:

```text
No readings
```

## Project Structure

| File or directory | Description |
|---|---|
| main.c | Controller execution and scenario processing |
| sensor.c / sensor.h | Sensor reading and conversion |
| fsm.c / fsm.h | State machine and temperature control |
| store.c / store.h | Opaque binary search tree |
| aux.c / aux.h | Opaque dynamic-array stack |
| report.c / report.h | Time-window reporting |
| status.c / status.h | Status word packing and unpacking |
| bits.c / bits.h | Bit-field operations from HW1 |
| iom361_r4.c / iom361_r4.h | Provided hardware simulation library |
| Makefile | Compilation, testing, and cleanup |
| tests/ | Unit tests and automated test runner |
| scenarios/ | Scenario inputs and expected outputs |
| SPEC.md | Detailed design specification |
| AI_USAGE.md | AI assistance disclosure |
| ASSIGNMENT.md | Project assignment reference |
| .gitignore | Generated file exclusions |

## Scenario Tests

| Scenario | Purpose |
|---|---|
| normal.txt | Complete fermentation cycle |
| growth.txt | Dynamic stack capacity expansion |
| thresholds.txt | Temperature boundaries and hysteresis |
| rule3.txt | Crash cooling and conditioning recovery |
| unexpected.txt | Unexpected and held switch inputs |
| report.txt | Time-window reporting |
| midnight.txt | Midnight and month rollover |

Expected output files are included in the scenarios directory for automated comparisons.

## Automated Testing

Run all unit tests and scenario comparisons:

```bash
make test
```

Run only the scenario comparisons:

```bash
make scenario-test
```

Run the original core smoke test:

```bash
make core-test
```

## Sanitizer Testing

Run all tests with AddressSanitizer, UndefinedBehaviorSanitizer, and memory leak detection:

```bash
make sanitize
```

## Verified Test Results

| Test suite | Passed | Failed |
|---|---:|---:|
| Sensor | 55 | 0 |
| Status | 53 | 0 |
| FSM | 106 | 0 |
| Binary search tree | 77 | 0 |
| Auxiliary stack | 76 | 0 |
| Report | 69 | 0 |
| Clock | 28 | 0 |
| FSM actions | 75 | 0 |
| Scenario comparisons | 14 | 0 |
| **Total** | **553** | **0** |

Both standard and sanitized test runs produced:

```text
Tests: 553 passed, 0 failed
```

The verified builds completed without compiler warnings or reported sanitizer errors.

## Cleanup

Remove compiled executables, object files, and generated scenario outputs:

```bash
make clean
```

## Documentation

See [SPEC.md](SPEC.md) for the complete technical specification, including the state transition table, state diagram, data structure implementations, temperature thresholds, design decisions, and computational complexity.

See [AI_USAGE.md](AI_USAGE.md) for information regarding AI assistance during project development.