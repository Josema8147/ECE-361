
#include "istack.h"

#include <stdlib.h>

struct istack {
    int *data;
    size_t count;
    size_t capacity;
};

/*
 * Creates a new empty stack.
 */
istack_t *istack_create(void)
{
    istack_t *s = malloc(sizeof(istack_t));

    if (s == NULL) {
        return NULL;
    }

    s->data = malloc(ISTACK_START * sizeof(int));

    if (s->data == NULL) {
        free(s);
        return NULL;
    }

    s->count = 0;
    s->capacity = ISTACK_START;

    return s;
}

/*
 * Destroys the stack.
 */
void istack_destroy(istack_t *s)
{
    if (s == NULL) {
        return;
    }

    free(s->data);
    free(s);
}

/*
 * Pushes a value onto the stack.
 */
int istack_push(istack_t *s, int v)
{
    if (s == NULL) {
        return -1;
    }

    if (s->count == s->capacity) {
        size_t new_capacity = s->capacity * 2;

        int *new_data = realloc(
            s->data,
            new_capacity * sizeof(int)
        );

        if (new_data == NULL) {
            return -1;
        }

        s->data = new_data;
        s->capacity = new_capacity;
    }

    s->data[s->count] = v;
    s->count++;

    return 0;
}

/*
 * Removes and optionally returns the top value.
 */
int istack_pop(istack_t *s, int *v)
{
    if (s == NULL || s->count == 0) {
        return -1;
    }

    if (v != NULL) {
        *v = s->data[s->count - 1];
    }

    s->count--;

    return 0;
}

/*
 * Reads the top value without removing it.
 */
int istack_peek(const istack_t *s, int *v)
{
    if (s == NULL || s->count == 0) {
        return -1;
    }

    if (v != NULL) {
        *v = s->data[s->count - 1];
    }

    return 0;
}

/*
 * Returns the number of values.
 */
size_t istack_count(const istack_t *s)
{
    if (s == NULL) {
        return 0;
    }

    return s->count;
}

/*
 * Checks whether the stack is empty.
 */
bool istack_is_empty(const istack_t *s)
{
    return s == NULL || s->count == 0;
}

/*
 * Returns the current capacity.
 */
size_t istack_capacity(const istack_t *s)
{
    if (s == NULL) {
        return 0;
    }

    return s->capacity;
}

/*
 * Copies stack values into a new array.
 */
int *istack_to_array(const istack_t *s, size_t *n)
{
    if (n == NULL) {
        return NULL;
    }

    *n = 0;

    if (s == NULL || s->count == 0) {
        return NULL;
    }

    int *array = malloc(s->count * sizeof(int));

    if (array == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < s->count; i++) {
        array[i] = s->data[i];
    }

    *n = s->count;

    return array;
}