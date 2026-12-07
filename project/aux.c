#include "aux.h"
#include <stdlib.h>

// Stores phase records in a dynamically allocated array
struct aux {
    phase_t *items;
    size_t count, capacity;
};

// Creates a new auxiliary structure with an initial capacity of 8 records
aux_t *aux_create(void) {
    aux_t *s = calloc(1, sizeof *s);
    if (!s) return NULL;

    s->capacity = 8;
    s->items = malloc(8 * sizeof *s->items);

    if (!s->items) {
        free(s);
        return NULL;
    }

    return s;
}

// Adds a phase record, increasing the array capacity if needed
int aux_push(aux_t *s, phase_t p) {
    if (!s) return -1;

    if (s->count == s->capacity) {
        if (s->capacity > SIZE_MAX / 2 / sizeof p) return -1;

        size_t c = s->capacity * 2;
        phase_t *a = realloc(s->items, c * sizeof p);

        if (!a) return -1;

        s->items = a;
        s->capacity = c;
    }

    s->items[s->count++] = p;
    return 0;
}

// Returns the most recently added record without removing it
bool aux_peek(const aux_t *s, phase_t *p) {
    if (!s || !s->count || !p) return false;

    *p = s->items[s->count - 1];
    return true;
}

// Removes the most recently added record
bool aux_pop(aux_t *s, phase_t *p) {
    if (!aux_peek(s, p)) return false;

    s->count--;
    return true;
}

// Returns the number of records currently stored
size_t aux_count(const aux_t *s) {
    return s ? s->count : 0;
}

// Checks whether the auxiliary structure contains any records
bool aux_is_empty(const aux_t *s) {
    return aux_count(s) == 0;
}

// Frees the allocated array and auxiliary structure
void aux_destroy(aux_t *s) {
    if (s) {
        free(s->items);
        free(s);
    }
}