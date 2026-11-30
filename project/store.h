#ifndef STORE_H
#define STORE_H

#include <stddef.h>
#include "sensor.h"
#include "fsm.h"

// Stores a sensor reading, the current FSM state and status information
typedef struct { reading_t reading; state_t state; uint32_t status; } record_t;

// Declares the store data structure
typedef struct store store_t;

// Defines a callback function for processing stored records
typedef void (*record_visit)(const record_t *, void *);

// Compares two records to determine their order
int record_compare(const record_t *a, const record_t *b);

// Creates and initializes a new store
store_t *store_create(void);

// Inserts a new record into the store
int store_insert(store_t *, record_t);

// Finds records matching the specified temperature and processes them using a callback
size_t store_find(const store_t *, float, record_visit, void *);

// Visits each record in the store using a callback function
void store_walk(const store_t *, record_visit, void *);

// Returns the total number of records in the store
size_t store_count(const store_t *);

// Returns the height of the store data structure
size_t store_height(const store_t *);

// Frees the memory used by the store
void store_destroy(store_t *);

#endif