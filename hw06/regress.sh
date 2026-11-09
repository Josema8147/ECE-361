
#!/bin/sh

set -eu

echo "Running HW06 regression tests..."

failed=0

for scenario in scenarios/scenario1.txt scenarios/scenario2.txt
do
    name=$(basename "$scenario")
    expected="expected/$name"
    actual="tests/actual_$name"

    echo ""
    echo "Testing $scenario"

    if ./replay "$scenario" > "$actual"; then
        if diff -u "$expected" "$actual"; then
            echo "PASS: $name"
        else
            echo "FAIL: $name"
            failed=1
        fi
    else
        echo "FAIL: replay could not run $name"
        failed=1
    fi

    rm -f "$actual"
done

echo ""

if [ "$failed" -eq 0 ]; then
    echo "All regression tests passed."
    exit 0
else
    echo "Some regression tests failed."
    exit 1
fi