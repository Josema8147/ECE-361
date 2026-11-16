
#ifndef ISTACK_H
#define ISTACK_H

#include <stddef.h>
#include <stdbool.h>

#define ISTACK_START 8 /* room at first; doubles when full */

typedef struct istack istack_t; /* opaque */

/*
 * Creates a new empty stack with ISTACK_START capacity.
 * Returns a pointer to the stack, or NULL if allocation fails.
 * Assumes nothing.
 */
istack_t *istack_create(void);

/*
 * Frees the stack and its allocated array.
 * Returns nothing.
 * Assumes s is a valid stack pointer or NULL.
 */
void istack_destroy(istack_t *s);

/*
 * Pushes v onto the stack. Doubles capacity if full.
 * Returns 0 on success, or -1 if s is NULL or allocation fails.
 * On failure, the stack remains unchanged.
 */
int istack_push(istack_t *s, int v);

/*
 * Removes the top value and optionally stores it in *v.
 * Returns 0 on success, or -1 if s is NULL or empty.
 * Assumes v is NULL or points to writable memory.
 * On failure, *v remains unchanged.
 */
int istack_pop(istack_t *s, int *v);

/*
 * Reads the top value without removing it.
 * Returns 0 on success, or -1 if s is NULL or empty.
 * Assumes v is NULL or points to writable memory.
 * On failure, *v remains unchanged.
 */
int istack_peek(const istack_t *s, int *v);

/*
 * Returns the number of values in the stack.
 * Returns 0 if s is NULL.
 */
size_t istack_count(const istack_t *s);

/*
 * Returns true if the stack is empty.
 * Returns true if s is NULL.
 */
bool istack_is_empty(const istack_t *s);

/*
 * Returns the current capacity of the stack.
 * Returns 0 if s is NULL.
 */
size_t istack_capacity(const istack_t *s);

/*
 * Creates a new array containing stack values from bottom to top.
 * Stores the number of values in *n.
 * Returns NULL if s is NULL, empty, or allocation fails.
 * Assumes n is a valid pointer.
 * The caller owns the returned array and must free it.
 */
int *istack_to_array(const istack_t *s, size_t *n);

#endif