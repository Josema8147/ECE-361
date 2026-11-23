#include <stdio.h>
#include <stdlib.h>
#include "../bst.h"

int main(void) {
    bst_t *t = bst_create();

    if (t == NULL) {
        return 1;
    }

    size_t visits;

    /* Searching an empty tree triggers the original bug. */
    bst_contains(t, 20, &visits);

    bst_destroy(t);

    return 0;
}