#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "status.h"
#include "bits.h"

// Tracks the number of successful and failed tests
static int passed = 0;
static int failed = 0;

// Checks a test condition and records whether it passed or failed
static void check(bool condition, const char *message)
{
    if (condition) {
        printf("PASS: %s\n", message);
        passed++;
    } else {
        printf("FAIL: %s\n", message);
        failed++;
    }
}

int main(void)
{
    status_t original;
    status_t decoded;
    uint32_t word;

    // Test 1: Checks that an IDLE status produces an empty word
    original = (status_t){IDLE, false, false, false};
    word = status_pack(original);

    check(word == 0x00000000u, "IDLE status");

    // Test 2: Checks packing when heat and yeast are enabled
    original = (status_t){ACTIVE, true, false, true};
    word = status_pack(original);

    check(word == 0x0000002Au, "ACTIVE with heat");

    // Test 3: Checks packing when glycol and yeast are enabled
    original = (status_t){CRASH_COOL, false, true, true};
    word = status_pack(original);

    check(word == 0x00000033u, "CRASH_COOL with glycol");

    // Test 4: Checks that each field is correctly extracted
    decoded = status_unpack(word);

    check(decoded.state == CRASH_COOL, "Unpack state");
    check(decoded.heat == false, "Unpack heat");
    check(decoded.glycol == true, "Unpack glycol");
    check(decoded.yeast == true, "Unpack yeast");

    // Test 5: Checks that unused bits remain zero
    check(get_field(word, 6, 26) == 0,
          "Reserved bits are zero");

    // Test 6: Checks that all five fermentation states can be packed and unpacked
    for (int state = IDLE; state <= CONDITION; state++) {
        original = (status_t){
            (state_t)state, false, false, false
        };

        word = status_pack(original);
        decoded = status_unpack(word);

        check(decoded.state == original.state,
              "State round-trip");
    }

    // Test 7: Checks every combination of flags for each fermentation state
    for (int state = IDLE; state <= CONDITION; state++) {
        for (unsigned flags = 0; flags < 8; flags++) {

            original = (status_t){
                (state_t)state,
                (flags & 1u) != 0,
                (flags & 2u) != 0,
                (flags & 4u) != 0
            };

            word = status_pack(original);
            decoded = status_unpack(word);

            // Verifies all fields and confirms reserved bits remain zero
            check(
                decoded.state == original.state &&
                decoded.heat == original.heat &&
                decoded.glycol == original.glycol &&
                decoded.yeast == original.yeast &&
                get_field(word, 6, 26) == 0,
                "Complete status round-trip"
            );
        }
    }

    // Displays the final test results
    printf("\n%d passed, %d failed\n", passed, failed);

    return failed == 0 ? 0 : 1;
}