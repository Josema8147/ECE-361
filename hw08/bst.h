
#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct bst bst_t; /* opaque */

/* Creates an empty BST. Returns NULL if allocation fails. */
bst_t *bst_create(void);

/* Frees all nodes and the tree. Assumes t is NULL or a valid BST. */
void bst_destroy(bst_t *t);

/* Inserts key; returns 0 on success or -1 if t is NULL or allocation fails. */
int bst_insert(bst_t *t, int key);

/* Checks whether key exists. Assumes visits is NULL or points to valid size_t storage. */
bool bst_contains(const bst_t *t, int key, size_t *visits);

/* Returns the number of keys. Returns 0 if t is NULL. */
size_t bst_size(const bst_t *t);

/* Returns the longest root-to-leaf path in nodes. Returns 0 if t is NULL. */
size_t bst_height(const bst_t *t);

/* Removes one occurrence of key.
   Returns 0 on success, or -1 if t is NULL or key is not found.
   Assumes t is NULL or a valid BST. */
int bst_remove(bst_t *t, int key);

#endif
