
#!/bin/bash

# Keep track of all successful and failed checks.
passed=0
failed=0

# Create a temporary file for capturing test output.
log=$(mktemp) || exit 1
trap 'rm -f "$log"' EXIT

# Execute a unit test and collect its reported counters.
run_unit()
{
    local executable="$1"
    local result
    local summary
    local p
    local f

    printf "\nRunning %s\n" "$executable"

    "$executable" > "$log" 2>&1
    result=$?

    cat "$log"

    # Extract the final passed and failed counters.
    summary=$(grep -E '^[0-9]+ passed, [0-9]+ failed$' "$log" | tail -n 1)

    if [ -n "$summary" ]; then
        p=$(echo "$summary" | awk '{print $1}')
        f=$(echo "$summary" | awk '{print $3}')

        passed=$((passed + p))
        failed=$((failed + f))

        # Detect abnormal termination despite a successful summary.
        if [ "$result" -ne 0 ] && [ "$f" -eq 0 ]; then
            failed=$((failed + 1))
        fi
    else
        echo "FAIL: Missing unit test summary"
        failed=$((failed + 1))
    fi
}

# Execute a scenario and compare it with its expected output.
run_scenario()
{
    local name="$1"
    local expected="$2"

    shift 2

    local actual="scenarios/${name}.actual"

    printf "\nRunning scenario: %s\n" "$name"

    if ./fermenter "$@" > "$actual" &&
       diff -u "$expected" "$actual"; then
        echo "PASS: $name"
        passed=$((passed + 1))
    else
        echo "FAIL: $name"
        failed=$((failed + 1))
    fi
}

# Execute all unit test suites.
run_unit ./tests/test_sensor
run_unit ./tests/test_status
run_unit ./tests/test_fsm
run_unit ./tests/test_store
run_unit ./tests/test_aux
run_unit ./tests/test_report
run_unit ./tests/test_clock
run_unit ./tests/test_fsm_actions

# Verify normal controller operation.
run_scenario normal \
    scenarios/normal.expected \
    scenarios/normal.txt

run_scenario normal_report \
    scenarios/normal_report.expected \
    scenarios/normal.txt --report 1791273604 1791273608

# Verify stack growth.
run_scenario growth \
    scenarios/growth.expected \
    scenarios/growth.txt

# Verify temperature thresholds.
run_scenario thresholds \
    scenarios/thresholds.expected \
    scenarios/thresholds.txt

# Verify crash cooling and conditioning.
run_scenario rule3 \
    scenarios/rule3.expected \
    scenarios/rule3.txt

# Verify unexpected switch inputs.
run_scenario unexpected \
    scenarios/unexpected.expected \
    scenarios/unexpected.txt

# Verify chronological reports and time windows.
run_scenario report_full \
    scenarios/report_full.expected \
    scenarios/report.txt --report 1791273600 1791273639

run_scenario report_partial \
    scenarios/report_partial.expected \
    scenarios/report.txt --report 1791273618 1791273622

run_scenario report_single \
    scenarios/report_single.expected \
    scenarios/report.txt --report 1791273635 1791273635

run_scenario report_before \
    scenarios/report_empty.expected \
    scenarios/report.txt --report 1791273590 1791273599

run_scenario report_after \
    scenarios/report_empty.expected \
    scenarios/report.txt --report 1791273640 1791273650

run_scenario report_reversed \
    scenarios/report_empty.expected \
    scenarios/report.txt --report 1791273620 1791273610

# Verify midnight rollover.
run_scenario midnight \
    scenarios/midnight.expected \
    scenarios/midnight.txt

run_scenario midnight_report \
    scenarios/midnight_report.expected \
    scenarios/midnight.txt --report 1803859198 1803859201

# Display the combined test results.
printf "\nTests: %d passed, %d failed\n" "$passed" "$failed"

# Return a failure status if any check failed.
if [ "$failed" -ne 0 ]; then
    exit 1
fi

exit 0