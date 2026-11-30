
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

// Tracks successful and failed tests
static int passed = 0;
static int failed = 0;

// Checks a condition and updates the test counters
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

// Converts a Unix timestamp into a formatted UTC string
static bool format_utc(time_t timestamp,
                       char *buffer,
                       size_t capacity)
{
    struct tm *utc = gmtime(&timestamp);

    if (!utc) return false;

    return strftime(buffer, capacity,
                    "%Y-%m-%d %H:%M:%S",
                    utc) != 0;
}

// Checks a timestamp against its expected UTC representation
static void check_time(time_t timestamp,
                       const char *expected,
                       const char *message)
{
    char buffer[32];

    bool success = format_utc(
        timestamp, buffer, sizeof buffer
    );

    check(success &&
          strcmp(buffer, expected) == 0,
          message);
}

// Verifies basic Unix timestamp conversion
static void test_epoch(void)
{
    check_time(
        (time_t)0,
        "1970-01-01 00:00:00",
        "Unix epoch"
    );

    check_time(
        (time_t)1,
        "1970-01-01 00:00:01",
        "One second after epoch"
    );

    check_time(
        (time_t)59,
        "1970-01-01 00:00:59",
        "Final second of first minute"
    );

    check_time(
        (time_t)60,
        "1970-01-01 00:01:00",
        "Minute rollover"
    );

    check_time(
        (time_t)3600,
        "1970-01-01 01:00:00",
        "Hour rollover"
    );
}

// Verifies simulated timestamp arithmetic
static void test_ticks(void)
{
    time_t start = (time_t)0;

    check(start + 0 == start,
          "Tick zero preserves start timestamp");

    check(start + 1 == 1,
          "Tick one advances one second");

    check(start + 59 == 59,
          "Tick 59 advances 59 seconds");

    check(start + 60 == 60,
          "Tick 60 advances one minute");

    check(start + 3600 == 3600,
          "Tick 3600 advances one hour");

    bool consecutive = true;

    // Verifies that every tick advances exactly one second
    for (int tick = 1; tick <= 1000; tick++) {
        time_t previous = start + tick - 1;
        time_t current = start + tick;

        if (difftime(current, previous) != 1.0) {
            consecutive = false;
        }
    }

    check(consecutive,
          "1000 consecutive simulated ticks");
}

// Verifies midnight rollover
static void test_midnight(void)
{
    time_t start = (time_t)86380;

    check_time(
        start,
        "1970-01-01 23:59:40",
        "Start before midnight"
    );

    check_time(
        start + 19,
        "1970-01-01 23:59:59",
        "Final second before midnight"
    );

    check_time(
        start + 20,
        "1970-01-02 00:00:00",
        "Midnight date rollover"
    );

    check_time(
        start + 21,
        "1970-01-02 00:00:01",
        "First second after midnight"
    );

    check_time(
        start + 59,
        "1970-01-02 00:00:39",
        "Tick 59 after midnight rollover"
    );
}

// Verifies the February 2027 calendar boundary
static void test_february_2027(void)
{
    // February 28, 2027 at 23:59:01 UTC
    time_t start = (time_t)1803859141;

    check_time(
        start,
        "2027-02-28 23:59:01",
        "February 2027 start timestamp"
    );

    check_time(
        start + 58,
        "2027-02-28 23:59:59",
        "Final second of February 2027"
    );

    check_time(
        start + 59,
        "2027-03-01 00:00:00",
        "February 2027 month rollover"
    );

    check_time(
        start + 60,
        "2027-03-01 00:00:01",
        "First second after month rollover"
    );
}

// Verifies calendar behavior during a leap year
static void test_leap_year(void)
{
    check_time(
        (time_t)1709164799,
        "2024-02-28 23:59:59",
        "Final second before leap day"
    );

    check_time(
        (time_t)1709164800,
        "2024-02-29 00:00:00",
        "Leap day begins"
    );

    check_time(
        (time_t)1709251199,
        "2024-02-29 23:59:59",
        "Final second of leap day"
    );

    check_time(
        (time_t)1709251200,
        "2024-03-01 00:00:00",
        "Month rollover after leap day"
    );
}

// Verifies rollover into a new calendar year
static void test_year_rollover(void)
{
    check_time(
        (time_t)1798761599,
        "2026-12-31 23:59:59",
        "Final second of 2026"
    );

    check_time(
        (time_t)1798761600,
        "2027-01-01 00:00:00",
        "First second of 2027"
    );
}

// Verifies timestamps around the Year 2038 boundary
static void test_2038(void)
{
    check_time(
        (time_t)2147483647LL,
        "2038-01-19 03:14:07",
        "Maximum signed 32-bit timestamp"
    );

    // A wider time_t can represent timestamps beyond this boundary
    if (sizeof(time_t) > 4) {
        check_time(
            (time_t)2147483648LL,
            "2038-01-19 03:14:08",
            "Timestamp beyond 32-bit limit"
        );
    }

    printf("time_t size: %zu bytes\n",
           sizeof(time_t));
}

int main(void)
{
    // Executes each group of clock tests
    test_epoch();
    test_ticks();
    test_midnight();
    test_february_2027();
    test_leap_year();
    test_year_rollover();
    test_2038();

    // Displays the final test results
    printf("\n%d passed, %d failed\n",
           passed, failed);

    // Returns a nonzero exit code if any test fails
    return failed == 0 ? 0 : 1;
}
