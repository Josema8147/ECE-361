
#include <stdio.h>
#include <stdlib.h>
#include "bst.h"

int main(void) {
    bst_t *t = bst_create();

    if (t == NULL) {
        return 1;
    }

    int value;
    int result;
    size_t count = 0;

    while ((result = scanf("%d", &value)) == 1) {
        if (bst_insert(t, value) != 0) {
            bst_destroy(t);
            return 1;
        }

        count++;
    }

    if (result == 0) {
        printf("not a number after %zu values\n", count);
        bst_destroy(t);
        return 1;
    }

    if (count == 0) {
        printf("empty tree\n");
    } else {
        printf("n %zu, height %zu\n",
               bst_size(t), bst_height(t));
    }

    bst_destroy(t);
    return 0;
}
