#include <stdlib.h>
#include "ht.h"

/* A linked-list node representing one distinct key. */
struct node {
    int key;
    size_t count;
    struct node *next;
};

/* The hash table structure. */
struct ht {
    size_t nbuckets;
    size_t size;
    struct node **buckets;
};

/*
 * Creates a new hash table with nbuckets empty buckets.
 * Returns NULL if nbuckets is 0 or allocation fails.
 */
ht_t *ht_create(size_t nbuckets)
{
    if (nbuckets == 0) {
        return NULL;
    }

    ht_t *t = malloc(sizeof(ht_t));

    if (t == NULL) {
        return NULL;
    }

    t->buckets = calloc(nbuckets, sizeof(struct node *));

    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;

    return t;
}

/*
 * Frees all nodes, the bucket array, and the table.
 * Does nothing if t is NULL.
 */
void ht_destroy(ht_t *t)
{
    if (t == NULL) {
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {
        struct node *current = t->buckets[i];

        while (current != NULL) {
            struct node *next = current->next;
            free(current);
            current = next;
        }
    }

    free(t->buckets);
    free(t);
}

/*
 * Adds one occurence of key.
 * Returns 0 on success or -1 on failure.
 * Assumes key is nonnegative.
 */
int ht_add(ht_t *t, int key)
{
    if (t == NULL) {
        return -1;
    }

    size_t index = (size_t)key % t->nbuckets;

    struct node *current = t->buckets[index];

    /* Check whether the key already exists. */
    while (current != NULL) {
        if (current ->key == key) {
            current->count++;
            return 0;
        }

        current = current->next;
    }

    /* Key is new: allocate a node. */
    struct node *new_node = malloc(sizeof(struct node));

    if (new_node == NULL) {
        return -1;
    }

    new_node->key = key;
    new_node->count = 1;


    /* Insert at the front of the chain. */
    new_node->next = t->buckets[index];
    t->buckets[index] = new_node;

    t->size++;

    return 0;
}

/*
 * Returns the number of times key was added.
 * Returns 0 if t is NULL or key is absent.
 */
size_t ht_count(const ht_t *t, int key)
{
    if (t == NULL) {
        return 0;
    }

    size_t index = (size_t)key % t->nbuckets;

    struct node *current = t->buckets[index];

    while (current != NULL) {
        if (current->key == key) {
            return current->count;
        }

        current = current->next;
    }

    return 0;
}

/*
 * Returns the number of distinct keys.
 * Returns 0 if t is NULL.
 */
size_t ht_size(const ht_t *t)
{
    if (t == NULL) {
        return 0;
    }

    return t->size;
}

/*
 * Returns the length of the longest bucket chain.
 * Returns 0 if t is NULL or the table is empty.
 */
size_t ht_longest_chain(const ht_t *t)
{
    if (t == NULL) {
        return 0;
    }

    size_t longest = 0;

    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;

        struct node *current = t->buckets[i];
        
        while (current != NULL) {
            length++;
            current = current->next;
        }

        if (length > longest) {
            longest = length;
        }
    }

    return longest;
}