#ifndef HT_H
#define HT_H

#include <stddef.h>

/* Opaque hash table type. */
typedef struct ht ht_t;

/* 
 * Creates a new hash table with nbuckets empty buckets.
 * Returns a pointer to the table, or NULL if nbuckets is 0
 * or memory allocation fails.
 * Assumes nothing about the caller.
 */
ht_t *ht_create(size_t nbuckets);

/*
 * Frees all nodes, the bucket array, and the table. 
 * Takes a pointer to a hash table. 
 * Returns nothing. Does nothing if t is NULL.
 */
void ht_destroy(ht_t *t);

/*
 * Adds one occurrence of key to the table.
 * Returns 0 on success, or -1 if t is NULL or allocation fails.
 * Assumes key is nonnegative. On failure, the table is unchanged.
 */
int ht_add(ht_t *t, int key);

/*
 * Returns the number of times key has been added. 
 * Returns 0 if t is NULL or key is not in the table.
 */
size_t ht_count(const ht_t *t, int key);

/*
 * Returns the number of distinct keys in the table.
 * Returns 0 if t is NULL.
 */
size_t ht_size(const ht_t *t);

/*
 * Returns the number of nodes in the longest bucket chain.
 * Returns 0 if t is NULL or the table is empty.
 */
size_t ht_longest_chain(const ht_t *t);

#endif