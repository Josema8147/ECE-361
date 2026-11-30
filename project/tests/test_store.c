
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>
#include "store.h"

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
static record_t make_record(float temp, float rh,
                            time_t timestamp, state_t state,
                            uint32_t status)
{
    record_t r = {0};

    r.reading.temp = temp;
    r.reading.rh = rh;
    r.reading.timestamp = timestamp;
    r.state = state;
    r.status = status;

    return r;
}

// Compares floating-point values using a small tolerance
static bool nearly_equal(float a, float b)
{
    return fabsf(a - b) < 0.001f;
}

// Collects records received through a callback
typedef struct {
    record_t records[128];
    size_t count;
    bool overflow;
} collector_t;

// Copies a visited record into the collector
static void collect_record(const record_t *r, void *ctx)
{
    collector_t *c = ctx;

    if (c->count < 128) {
        c->records[c->count] = *r;
        c->count++;
    } else {
        c->overflow = true;
    }
}

// Verifies temperature comparison and quantization
static void test_compare(void)
{
    record_t a = make_record(21.2f, 60, 100, ACTIVE, 0);
    record_t b = make_record(21.4f, 65, 101, ACTIVE, 0);

    check(record_compare(&a, &b) == 0,
          "Records in the same temperature bin");

    b.reading.temp = 21.5f;

    check(record_compare(&a, &b) < 0,
          "Comparison with higher temperature bin");

    check(record_compare(&b, &a) > 0,
          "Comparison with lower temperature bin");

    a.reading.temp = 21.0f;
    b.reading.temp = 21.4f;

    check(record_compare(&a, &b) == 0,
          "Lower boundary belongs to the same bin");

    a.reading.temp = 21.49f;
    b.reading.temp = 21.5f;

    check(record_compare(&a, &b) < 0,
          "Exact upper quantization boundary");

    a.reading.temp = 20.9f;
    b.reading.temp = 21.0f;

    check(record_compare(&a, &b) < 0,
          "Neighboring temperature bins");

    a.reading.temp = -0.4f;
    b.reading.temp = -0.1f;

    check(record_compare(&a, &b) == 0,
          "Negative temperatures in the same bin");

    b.reading.temp = 0.0f;

    check(record_compare(&a, &b) < 0,
          "Negative temperature compared with zero");

    a.reading.temp = -0.5f;
    b.reading.temp = -0.6f;

    check(record_compare(&a, &b) > 0,
          "Negative quantization boundary");

    a.reading.temp = 21.2f;
    b.reading.temp = 21.2f;

    check(record_compare(&a, &b) == 0,
          "Identical temperature keys");
}

// Verifies the behavior of an empty store
static void test_empty(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create empty store");

    if (!s) return;

    check(store_count(s) == 0,
          "Empty store count");

    check(store_height(s) == 0,
          "Empty store height");

    collector_t c = {0};

    check(store_find(s, 19.0f, collect_record, &c) == 0,
          "Search empty store");

    check(c.count == 0,
          "Empty search does not call callback");

    store_walk(s, collect_record, &c);

    check(c.count == 0,
          "Traverse empty store");

    store_destroy(s);

    check(true, "Destroy empty store");
}

// Verifies insertion and preservation of record information
static void test_single_record(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create single-record store");

    if (!s) return;

    record_t r = make_record(
        19.2f, 65.0f, 1000, ACTIVE, 0x2Au
    );

    check(store_insert(s, r) == 0,
          "Insert first record");

    check(store_count(s) == 1,
          "Count after one insertion");

    check(store_height(s) == 1,
          "Height after one insertion");

    collector_t c = {0};

    check(store_find(s, 19.2f, collect_record, &c) == 1,
          "Find inserted record");

    check(c.count == 1,
          "Callback receives one record");

    check(nearly_equal(c.records[0].reading.temp, 19.2f),
          "Preserve record temperature");

    check(nearly_equal(c.records[0].reading.rh, 65.0f),
          "Preserve record humidity");

    check(c.records[0].reading.timestamp == 1000,
          "Preserve record timestamp");

    check(c.records[0].state == ACTIVE,
          "Preserve record state");

    check(c.records[0].status == 0x2Au,
          "Preserve record status");

    store_destroy(s);
}

// Verifies insertion and retrieval of duplicate temperature keys
static void test_duplicates(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create duplicate-record store");

    if (!s) return;

    check(store_insert(s,
          make_record(21.2f, 60, 100, PITCH, 1)) == 0,
          "Insert original temperature key");

    check(store_insert(s,
          make_record(21.4f, 61, 101, PITCH, 2)) == 0,
          "Insert first duplicate");

    check(store_insert(s,
          make_record(21.0f, 62, 102, ACTIVE, 3)) == 0,
          "Insert second duplicate");

    check(store_count(s) == 3,
          "Count includes duplicate records");

    check(store_height(s) == 1,
          "Duplicates do not increase tree height");

    collector_t c = {0};

    check(store_find(s, 21.3f, collect_record, &c) == 3,
          "Find all records in the same bin");

    check(c.count == 3,
          "Callback receives all duplicates");

    check(c.records[0].reading.timestamp == 100,
          "Original record returned first");

    check(c.records[1].reading.timestamp == 101,
          "First duplicate returned second");

    check(c.records[2].reading.timestamp == 102,
          "Second duplicate returned third");

    check(store_find(s, 21.4f, NULL, NULL) == 3,
          "Count matching records without callback");

    check(store_find(s, 21.5f, NULL, NULL) == 0,
          "Adjacent bin does not match duplicates");

    check(store_find(s, 30.0f, NULL, NULL) == 0,
          "Search for nonexistent temperature");

    store_destroy(s);
}

// Verifies in-order traversal of the binary search tree
static void test_traversal(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create traversal store");

    if (!s) return;

    float temperatures[] = {
        19.0f, 18.0f, 21.0f, 17.0f,
        18.5f, 21.2f, 21.4f
    };

    bool inserted = true;

    // Inserts temperatures in an unsorted order
    for (size_t i = 0; i < 7; i++) {
        record_t r = make_record(
            temperatures[i], 60,
            (time_t)i, ACTIVE, 0
        );

        if (store_insert(s, r) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Insert unsorted records");

    check(store_count(s) == 7,
          "Count after seven insertions");

    check(store_height(s) == 3,
          "Height of three-level tree");

    collector_t c = {0};

    store_walk(s, collect_record, &c);

    check(c.count == 7,
          "Traversal visits every record");

    check(!c.overflow,
          "Traversal collector does not overflow");

    float expected[] = {
        17.0f, 18.0f, 18.5f, 19.0f,
        21.0f, 21.2f, 21.4f
    };

    // Checks the order of each visited record
    for (size_t i = 0; i < 7; i++) {
        char message[80];

        snprintf(message, sizeof(message),
                 "In-order traversal position %zu", i);

        check(nearly_equal(
                  c.records[i].reading.temp, expected[i]),
              message);
    }

    bool ordered = true;

    // Verifies that temperature keys never decrease
    for (size_t i = 1; i < c.count; i++) {
        if (record_compare(&c.records[i - 1],
                           &c.records[i]) > 0) {
            ordered = false;
        }
    }

    check(ordered, "Traversal produces ordered keys");

    store_destroy(s);
}

// Verifies height and count after increasing insertions
static void test_height(void)
{
    store_t *s = store_create();

    check(s != NULL, "Create height-test store");

    if (!s) return;

    check(store_insert(s,
          make_record(0.0f, 60, 0, ACTIVE, 0)) == 0,
          "Insert first distinct key");

    check(store_height(s) == 1,
          "Tree height after one key");

    check(store_insert(s,
          make_record(0.5f, 60, 1, ACTIVE, 0)) == 0,
          "Insert second distinct key");

    check(store_height(s) == 2,
          "Tree height after two keys");

    bool inserted = true;

    // Increasing keys create a right-skewed tree
    for (int i = 2; i < 100; i++) {
        record_t r = make_record(
            i * 0.5f, 60, (time_t)i, ACTIVE, 0
        );

        if (store_insert(s, r) != 0) {
            inserted = false;
        }
    }

    check(inserted, "Insert remaining 98 distinct keys");

    check(store_count(s) == 100,
          "Count after 100 distinct keys");

    check(store_height(s) == 100,
          "Height after 100 increasing keys");

    check(store_find(s, 0.0f, NULL, NULL) == 1,
          "Find first key in large tree");

    check(store_find(s, 25.0f, NULL, NULL) == 1,
          "Find middle key in large tree");

    check(store_find(s, 49.5f, NULL, NULL) == 1,
          "Find final key in large tree");

    check(store_find(s, 50.0f, NULL, NULL) == 0,
          "Absent key in large tree");

    collector_t c = {0};

    store_walk(s, collect_record, &c);

    check(c.count == 100,
          "Traverse all 100 records");

    bool ordered = c.count == 100;

    for (size_t i = 0; i < c.count; i++) {
        if (!nearly_equal(c.records[i].reading.temp,
                          i * 0.5f)) {
            ordered = false;
        }
    }

    check(ordered, "Large tree traversal is ordered");

    store_destroy(s);

    check(true, "Destroy populated tree");
}

// Verifies handling of NULL store pointers
static void test_null(void)
{
    record_t r = make_record(19.0f, 60, 0, ACTIVE, 0);

    check(store_insert(NULL, r) != 0,
          "Reject insertion into NULL store");

    check(store_count(NULL) == 0,
          "NULL store count");

    check(store_height(NULL) == 0,
          "NULL store height");

    check(store_find(NULL, 19.0f, NULL, NULL) == 0,
          "Search NULL store");

    collector_t c = {0};

    store_walk(NULL, collect_record, &c);

    check(c.count == 0,
          "Traverse NULL store");

    store_destroy(NULL);

    check(true, "Destroy NULL store");
}

int main(void)
{
    // Executes each group of store tests
    test_compare();
    test_empty();
    test_single_record();
    test_duplicates();
    test_traversal();
    test_height();
    test_null();

    // Displays the final test results
    printf("\n%d passed, %d failed\n", passed, failed);

    // Returns a nonzero exit code if any test fails
    return failed == 0 ? 0 : 1;
}
