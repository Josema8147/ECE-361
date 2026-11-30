
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "report.h"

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

// Creates a record containing sensor and controller information
static record_t make_record(time_t timestamp,
                            float temp,
                            float rh,
                            state_t state)
{
    record_t r = {0};

    r.reading.timestamp = timestamp;
    r.reading.temp = temp;
    r.reading.rh = rh;
    r.state = state;
    r.status = 0;

    return r;
}

// Captures report output using a temporary file
static bool capture_report(const store_t *s,
                           time_t lo,
                           time_t hi,
                           char *buffer,
                           size_t capacity)
{
    if (!buffer || capacity == 0) return false;

    buffer[0] = '\0';

    FILE *file = tmpfile();

    if (!file) return false;

    // Generates the report in the temporary file
    if (report_print(s, lo, hi, file) != 0) {
        fclose(file);
        return false;
    }

    // Moves to the beginning of the generated report
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return false;
    }

    // Copies the report into the output buffer
    size_t n = fread(buffer, 1, capacity - 1, file);

    buffer[n] = '\0';

    // Checks for reading errors or truncated output
    int extra = fgetc(file);

    bool success = !ferror(file) && extra == EOF;

    fclose(file);

    return success;
}

// Counts the number of lines in a generated report
static size_t count_lines(const char *text)
{
    size_t count = 0;

    while (*text) {
        if (*text == '\n') {
            count++;
        }

        text++;
    }

    return count;
}

// Verifies report generation from an empty store
static void test_empty(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create empty report store");

    if (!s) return;

    char output[1024];

    check(capture_report(s, 100, 200,
                         output, sizeof output),
          "Generate report from empty store");

    check(strcmp(output, "No readings\n") == 0,
          "Empty report message");

    store_destroy(s);
}

// Verifies report generation with reversed timestamps
static void test_reversed(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create reversed-window store");

    if (!s) return;

    check(store_insert(s,
          make_record(100, 19.0f, 60.0f, ACTIVE)) == 0,
          "Insert record for reversed-window test");

    char output[1024];

    check(capture_report(s, 200, 100,
                         output, sizeof output),
          "Generate reversed-window report");

    check(strcmp(output, "No readings\n") == 0,
          "Reversed window returns no readings");

    store_destroy(s);
}

// Verifies that both time-window endpoints are included
static void test_inclusive(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create inclusive-window store");

    if (!s) return;

    bool inserted = true;

    // Inserts five consecutive timestamped readings
    for (int i = 0; i < 5; i++) {
        record_t r = make_record(
            100 + i, 19.0f, 60.0f, ACTIVE
        );

        if (store_insert(s, r) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Insert five timestamped records");

    char output[2048];

    check(capture_report(s, 101, 103,
                         output, sizeof output),
          "Generate inclusive-window report");

    check(count_lines(output) == 3,
          "Inclusive window contains three readings");

    check(strstr(output,
          "1970-01-01 00:01:41") != NULL,
          "Starting timestamp included");

    check(strstr(output,
          "1970-01-01 00:01:42") != NULL,
          "Middle timestamp included");

    check(strstr(output,
          "1970-01-01 00:01:43") != NULL,
          "Ending timestamp included");

    check(strstr(output,
          "1970-01-01 00:01:40") == NULL,
          "Reading before window excluded");

    check(strstr(output,
          "1970-01-01 00:01:44") == NULL,
          "Reading after window excluded");

    store_destroy(s);
}

// Verifies windows containing no stored readings
static void test_no_matches(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create no-match store");

    if (!s) return;

    check(store_insert(s,
          make_record(100, 19.0f, 60.0f, ACTIVE)) == 0,
          "Insert first no-match test record");

    check(store_insert(s,
          make_record(200, 20.0f, 65.0f, ACTIVE)) == 0,
          "Insert second no-match test record");

    char output[1024];

    // Requests a window before the first reading
    check(capture_report(s, 0, 99,
                         output, sizeof output),
          "Generate report before first reading");

    check(strcmp(output, "No readings\n") == 0,
          "No readings before first timestamp");

    // Requests a window after the last reading
    check(capture_report(s, 201, 300,
                         output, sizeof output),
          "Generate report after last reading");

    check(strcmp(output, "No readings\n") == 0,
          "No readings after last timestamp");

    // Requests a window between the two readings
    check(capture_report(s, 101, 199,
                         output, sizeof output),
          "Generate report between stored readings");

    check(strcmp(output, "No readings\n") == 0,
          "No readings between stored timestamps");

    store_destroy(s);
}

// Verifies a report containing exactly one timestamp
static void test_single_timestamp(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create single-timestamp store");

    if (!s) return;

    check(store_insert(s,
          make_record(100, 19.0f, 60.0f, ACTIVE)) == 0,
          "Insert first timestamp");

    check(store_insert(s,
          make_record(101, 20.0f, 65.0f, ACTIVE)) == 0,
          "Insert second timestamp");

    char output[1024];

    check(capture_report(s, 101, 101,
                         output, sizeof output),
          "Generate single-timestamp report");

    check(count_lines(output) == 1,
          "Single timestamp produces one reading");

    check(strcmp(output,
          "1970-01-01 00:01:41 state=ACTIVE "
          "temp=20.0 rh=65.0\n") == 0,
          "Single-timestamp report content");

    store_destroy(s);
}

// Verifies chronological sorting independently of temperature
static void test_chronological(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create chronological-test store");

    if (!s) return;

    check(store_insert(s,
          make_record(102, 2.0f, 70.0f, CONDITION)) == 0,
          "Insert newest reading first");

    check(store_insert(s,
          make_record(100, 25.0f, 60.0f, PITCH)) == 0,
          "Insert oldest reading second");

    check(store_insert(s,
          make_record(101, 19.0f, 65.0f, ACTIVE)) == 0,
          "Insert middle reading last");

    char output[2048];

    check(capture_report(s, 100, 102,
                         output, sizeof output),
          "Generate chronological report");

    check(count_lines(output) == 3,
          "Chronological report contains three records");

    const char *expected =
        "1970-01-01 00:01:40 state=PITCH "
        "temp=25.0 rh=60.0\n"
        "1970-01-01 00:01:41 state=ACTIVE "
        "temp=19.0 rh=65.0\n"
        "1970-01-01 00:01:42 state=CONDITION "
        "temp=2.0 rh=70.0\n";

    check(strcmp(output, expected) == 0,
          "Records sorted chronologically");

    store_destroy(s);
}

// Verifies that duplicate temperature keys remain in reports
static void test_duplicates(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create duplicate-report store");

    if (!s) return;

    check(store_insert(s,
          make_record(102, 21.2f, 60.0f, PITCH)) == 0,
          "Insert original temperature key");

    check(store_insert(s,
          make_record(100, 21.4f, 61.0f, PITCH)) == 0,
          "Insert duplicate temperature key");

    check(store_insert(s,
          make_record(101, 21.0f, 62.0f, ACTIVE)) == 0,
          "Insert another duplicate temperature key");

    char output[2048];

    check(capture_report(s, 100, 102,
                         output, sizeof output),
          "Generate report containing duplicates");

    check(count_lines(output) == 3,
          "All duplicate records included");

    const char *expected =
        "1970-01-01 00:01:40 state=PITCH "
        "temp=21.4 rh=61.0\n"
        "1970-01-01 00:01:41 state=ACTIVE "
        "temp=21.0 rh=62.0\n"
        "1970-01-01 00:01:42 state=PITCH "
        "temp=21.2 rh=60.0\n";

    check(strcmp(output, expected) == 0,
          "Duplicate records sorted by timestamp");

    store_destroy(s);
}

// Verifies UTC formatting across a midnight boundary
static void test_midnight(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create midnight-test store");

    if (!s) return;

    // These timestamps represent consecutive UTC dates
    check(store_insert(s,
          make_record(86399, 19.0f, 60.0f, ACTIVE)) == 0,
          "Insert reading before midnight");

    check(store_insert(s,
          make_record(86400, 19.0f, 60.0f, ACTIVE)) == 0,
          "Insert reading after midnight");

    char output[1024];

    check(capture_report(s, 86399, 86400,
                         output, sizeof output),
          "Generate midnight report");

    check(strstr(output,
          "1970-01-01 23:59:59") != NULL,
          "Correct UTC time before midnight");

    check(strstr(output,
          "1970-01-02 00:00:00") != NULL,
          "Correct UTC date after midnight");

    check(count_lines(output) == 2,
          "Both midnight readings included");

    store_destroy(s);
}

// Verifies report generation with more than 30 readings
static void test_large_report(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create large-report store");

    if (!s) return;

    bool inserted = true;

    // Inserts 40 readings in reverse chronological order
    for (int i = 39; i >= 0; i--) {
        record_t r = make_record(
            100 + i,
            18.0f + (i % 5) * 0.5f,
            60.0f,
            ACTIVE
        );

        if (store_insert(s, r) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Insert 40 report records");

    check(store_count(s) == 40,
          "Store contains 40 records");

    char output[8192];

    check(capture_report(s, 100, 139,
                         output, sizeof output),
          "Generate full 40-record report");

    check(count_lines(output) == 40,
          "Full report contains 40 readings");

    check(capture_report(s, 110, 129,
                         output, sizeof output),
          "Generate partial large report");

    check(count_lines(output) == 20,
          "Partial report contains 20 readings");

    bool ordered = true;
    const char *position = output;

    // Verifies every selected timestamp appears in order
    for (int i = 110; i <= 129; i++) {
        time_t timestamp = (time_t)i;
        char expected[32];

        struct tm *utc = gmtime(&timestamp);

        if (!utc ||
            !strftime(expected, sizeof expected,
                      "%Y-%m-%d %H:%M:%S", utc)) {
            ordered = false;
            break;
        }

        const char *found = strstr(position, expected);

        if (!found) {
            ordered = false;
            break;
        }

        position = found + strlen(expected);
    }

    check(ordered,
          "Large report timestamps are chronological");

    check(store_count(s) == 40,
          "Report does not modify the store");

    store_destroy(s);
}

// Verifies formatting for every fermentation state
static void test_states(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create state-formatting store");

    if (!s) return;

    bool inserted = true;

    for (int i = IDLE; i <= CONDITION; i++) {
        record_t r = make_record(
            100 + i, 19.0f, 60.0f, (state_t)i
        );

        if (store_insert(s, r) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Insert all five fermentation states");

    char output[2048];

    check(capture_report(s, 100, 104,
                         output, sizeof output),
          "Generate report with all states");

    check(strstr(output, "state=IDLE ") != NULL,
          "Report displays IDLE");

    check(strstr(output, "state=PITCH ") != NULL,
          "Report displays PITCH");

    check(strstr(output, "state=ACTIVE ") != NULL,
          "Report displays ACTIVE");

    check(strstr(output, "state=CRASH_COOL ") != NULL,
          "Report displays CRASH_COOL");

    check(strstr(output, "state=CONDITION ") != NULL,
          "Report displays CONDITION");

    store_destroy(s);
}

int main(void)
{
    // Executes each group of report tests
    test_empty();
    test_reversed();
    test_inclusive();
    test_no_matches();
    test_single_timestamp();
    test_chronological();
    test_duplicates();
    test_midnight();
    test_large_report();
    test_states();

    // Displays the final test results
    printf("\n%d passed, %d failed\n", passed, failed);

    // Returns a nonzero exit code if any test fails
    return failed == 0 ? 0 : 1;
}