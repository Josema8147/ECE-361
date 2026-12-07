#ifndef AUX_H
#define AUX_H

#include <stddef.h>
#include <stdbool.h>
#include "fsm.h"

// Stores information about a state transition and when it occurred
typedef struct { long long tick; state_t from, to; } phase_t;

// Declares the auxiliary data structure
typedef struct aux aux_t;

// Creates and initializes a new auxiliary structure
aux_t *aux_create(void);

// Adds a new phase record to the structure
int aux_push(aux_t *, phase_t);

// Removes and returns the next phase record
bool aux_pop(aux_t *, phase_t *);

// Returns the next phase record without removing it
bool aux_peek(const aux_t *, phase_t *);

// Returns the number of records currently stored
size_t aux_count(const aux_t *);

// Checks whether the structure is empty
bool aux_is_empty(const aux_t *);

// Frees the memory used by the auxiliary structure
void aux_destroy(aux_t *);

#endif