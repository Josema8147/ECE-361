#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "ht.h"

/* Track whether any test has failed. */
static int failures = 0;

/* Print the result of a test. */
static void check(int condition, const char *name)
{
    if (condition) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

/* Test creating a table with zero buckets. */
static void test_zero_buckets(void)
{
    ht_t *t = ht_create(0);

    check(t == NULL, "zero buckets returns NULL");

    ht_destroy(t);
}

/* Test an empty table. */
static void test_empty_table(void)
{
    ht_t *t = ht_create(10);

    check(t != NULL, "create empty table");
    check(ht_size(t) == 0, "empty table size is zero");
    check(ht_longest_chain(t) == 0, "empty table longest chain is zero");
    check(ht_count(t, 5) == 0, "missing key count is zero");

    ht_destroy(t);
}

/* Test adding one key three times. */
static void test_repeated_key(void)
{
    ht_t *t = ht_create(10);

    ht_add(t, 7);
    ht_add(t, 7);
    ht_add(t, 7);

    check(ht_count(t, 7) == 3, "one key added three times");
    check(ht_size(t) == 1, "repeated key only counts once in size");
    check(ht_longest_chain(t) == 1, "repeated key creates one node");

    ht_destroy(t);
}

/* Test two different keys in the same bucket. */
static void test_collision(void)
{
    ht_t *t = ht_create(10);

    ht_add(t, 5);
    ht_add(t, 15);

    check(ht_count(t, 5) == 1, "collision: key 5 count");
    check(ht_count(t, 15) == 1, "collision: key 15 count");
    check(ht_count(t, 25) == 0, "collision: missing key 25");
    check(ht_size(t) == 2, "collision: table size");
    check(ht_longest_chain(t) == 2, "collision: longest chain");

    ht_destroy(t);
}

/* Test adding keys 1 through 1000. */
static void test_thousand_keys(void)
{
    ht_t *t = ht_create(1000);

    for (int i = 1; i <= 1000; i++) {
        ht_add(t, i);
    }

    int correct = 1;

    for (int i = 1; i <= 1000; i++) {
        if (ht_count(t, i) != 1) {
            correct = 0;
            break;
        }
    }

    check(correct, "keys 1 through 1000 each counted once");
    check(ht_size(t) == 1000, "1000 distinct keys");

    ht_destroy(t);
}

/* Test the longest-chain requirements from Table 2. */
static void test_longest_chain(
    int start,
    int end,
    int step,
    size_t buckets,
    size_t expected,
    const char *name)
{
    ht_t *t = ht_create(buckets);

    for (int i = start; i <= end; i += step) {
        ht_add(t, i);
    }

    check(ht_longest_chain(t) == expected, name);

    ht_destroy(t);
}

/* Test NULL arguments. */
static void test_null_arguments(void)
{
    check(ht_add(NULL, 5) == -1, "ht_add NULL table");
    check(ht_count(NULL, 5) == 0, "ht_count NULL table");
    check(ht_size(NULL) == 0, "ht_size NULL table");
    check(ht_longest_chain(NULL) == 0, "ht_longest_chain NULL table");

    ht_destroy(NULL);
    check(1, "ht_destroy NULL table");
}

/* Test destroying a populated table. */
static void test_destroy_full_table(void)
{
    ht_t *t = ht_create(10);

    for (int i = 1; i <= 1000; i++) {
        ht_add(t, i);
    }

    ht_destroy(t);

    check(1, "destroy populated table");
}

int main(void)
{
    printf("===== Hash Table Tests =====\n\n");

    test_zero_buckets();
    test_empty_table();
    test_repeated_key();
    test_collision();
    test_thousand_keys();

    printf("\n===== Table 2: Longest Chain =====\n\n");

    test_longest_chain(
        1, 1000, 1, 10, 100,
        "1-1000 with 10 buckets: longest chain = 100"
    );

    test_longest_chain(
        1, 1000, 1, 1000, 1,
        "1-1000 with 1000 buckets: longest chain = 1"
    );

    test_longest_chain(
        10, 10000, 10, 1000, 10,
        "10-10000 by 10 with 1000 buckets: longest chain = 10"
    );

    test_longest_chain(
        10, 10000, 10, 1009, 1,
        "10-10000 by 10 with 1009 buckets: longest chain = 1"
    );

    printf("\n===== NULL Argument Tests =====\n\n");

    test_null_arguments();
    test_destroy_full_table();

    printf("\n=============================\n");

    if (failures > 0) {
        printf("FAILED: %d test(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("ALL TESTS PASSED!\n");
    return EXIT_SUCCESS;
}