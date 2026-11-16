
#!/bin/sh

passed=0
failed=0

run_test()
{
    name="$1"

    ./balance.exe < "inputs/$name.txt" > "actual.out"
    actual_status=$?

    expected_status=$(cat "expected/$name.status")

    if diff -u "expected/$name.out" actual.out > /dev/null &&
       [ "$actual_status" = "$expected_status" ]; then

        echo "PASS: $name"
        passed=$((passed + 1))
    else
        echo "FAIL: $name"

        echo "Expected output:"
        cat "expected/$name.out"

        echo "Actual output:"
        cat actual.out

        echo "Expected status: $expected_status"
        echo "Actual status: $actual_status"

        failed=$((failed + 1))
    fi
}

run_test balanced
run_test deep
run_test mismatch
run_test unexpected
run_test unclosed
run_test empty

rm -f actual.out

echo ""
echo "Regression results: $passed passed, $failed failed"

if [ "$failed" -ne 0 ]; then
    exit 1
fi

exit 0
