
#include <stdio.h>
#include <stdlib.h>
#include "../bst.h"

static int failures = 0;

static void check(const char *name, int condition) {
    if (condition) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

int main(void) {
    size_t visits;

    /* Test 1: Remove a leaf node. */
    bst_t *t = bst_create();

    bst_insert(t, 20);
    bst_insert(t, 10);
    bst_insert(t, 30);

    check("Remove leaf", bst_remove(t, 10) == 0);
    check("Leaf no longer exists", !bst_contains(t, 10, &visits));
    check("Size after leaf removal", bst_size(t) == 2);

    bst_destroy(t);

    /* Test 2: Remove a node with one child. */
    t = bst_create();

    bst_insert(t, 20);
    bst_insert(t, 10);
    bst_insert(t, 5);

    check("Remove node with one child", bst_remove(t, 10) == 0);
    check("Child remains after removal", bst_contains(t, 5, NULL));
    check("Size after one-child removal", bst_size(t) == 2);

    bst_destroy(t);

    /* Test 3: Remove a node with two children. */
    t = bst_create();

    bst_insert(t, 20);
    bst_insert(t, 10);
    bst_insert(t, 30);
    bst_insert(t, 25);
    bst_insert(t, 35);

    check("Remove node with two children", bst_remove(t, 20) == 0);
    check("Original root no longer exists",
          !bst_contains(t, 20, NULL));
    check("Successor remains", bst_contains(t, 25, NULL));
    check("Other nodes remain",
          bst_contains(t, 10, NULL) &&
          bst_contains(t, 30, NULL) &&
          bst_contains(t, 35, NULL));
    check("Size after two-child removal", bst_size(t) == 4);

    bst_destroy(t);

    /* Test 4: Remove one duplicate at a time. */
    t = bst_create();

    bst_insert(t, 10);
    bst_insert(t, 10);

    check("First duplicate removal", bst_remove(t, 10) == 0);
    check("One duplicate remains",
          bst_size(t) == 1 && bst_contains(t, 10, NULL));

    check("Second duplicate removal", bst_remove(t, 10) == 0);
    check("Both duplicates removed",
          bst_size(t) == 0 && !bst_contains(t, 10, NULL));

    bst_destroy(t);

    /* Test 5: Missing key. */
    t = bst_create();

    bst_insert(t, 10);

    check("Missing key returns -1", bst_remove(t, 20) == -1);
    check("Missing key leaves tree unchanged", bst_size(t) == 1);

    bst_destroy(t);

    /* Test 6: NULL tree. */
    check("NULL tree returns -1", bst_remove(NULL, 10) == -1);

    bst_destroy(NULL);

    if (failures == 0) {
        printf("\nAll removal tests passed!\n");
        return 0;
    }

    printf("\n%d removal test(s) failed.\n", failures);
    return 1;
}
