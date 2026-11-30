#include "store.h"
#include <stdlib.h>
#include <math.h>

// Defines a tree node containing a record and links to other nodes
typedef struct node {
    record_t r;
    struct node *left, *right, *duplicate;
} node;

// Stores the root node and total number of records
struct store {
    node *root;
    size_t count;
};

// Converts temperature into a key rounded down to the nearest 0.5 degree
static int key(float t) {
    return (int)floorf(t * 2);
}

// Compares two records using their temperature keys
int record_compare(const record_t *a, const record_t *b) {
    int x = key(a->reading.temp), y = key(b->reading.temp);
    return (x > y) - (x < y);
}

// Creates and initializes an empty store
store_t *store_create(void) {
    return calloc(1, sizeof(store_t));
}

// Inserts a record into the binary search tree
int store_insert(store_t *s, record_t r) {
    if (!s) return -1;

    node **p = &s->root;

    while (*p) {
        int c = record_compare(&r, &(*p)->r);

        // Records with matching temperature keys are stored as duplicates
        if (!c) {
            while (*p) p = &(*p)->duplicate;
            break;
        }

        // Moves left for smaller keys and right for larger keys
        p = c < 0 ? &(*p)->left : &(*p)->right;
    }

    *p = calloc(1, sizeof(node));
    if (!*p) return -1;

    (*p)->r = r;
    s->count++;

    return 0;
}

// Finds records with a matching temperature key and processes them using a callback
size_t store_find(const store_t *s, float t, record_visit v, void *ctx) {
    node *n = s ? s->root : NULL;
    size_t count = 0;

    while (n) {
        int k = key(n->r.reading.temp);

        if (k == key(t)) {
            // Visits all records with the matching key, including duplicates
            for (; n; n = n->duplicate) {
                if (v) v(&n->r, ctx);
                count++;
            }
            break;
        }

        // Searches the left or right subtree based on the temperature key
        n = key(t) < k ? n->left : n->right;
    }

    return count;
}

// Traverses the tree in order and processes each record using a callback
static void walk(node *n, record_visit v, void *ctx) {
    if (!n) return;

    walk(n->left, v, ctx);

    // Visits the current node and all its duplicate records
    for (node *p = n; p; p = p->duplicate)
        v(&p->r, ctx);

    walk(n->right, v, ctx);
}

// Starts the traversal of the store if the store and callback are valid
void store_walk(const store_t *s, record_visit v, void *ctx) {
    if (s && v) walk(s->root, v, ctx);
}

// Returns the total number of records stored
size_t store_count(const store_t *s) {
    return s ? s->count : 0;
}

// Calculates the height of the binary search tree
static size_t height(node *n) {
    if (!n) return 0;

    size_t a = height(n->left), b = height(n->right);
    return 1 + (a > b ? a : b);
}

// Returns the height of the store
size_t store_height(const store_t *s) {
    return s ? height(s->root) : 0;
}

// Recursively frees all tree nodes and duplicate records
static void destroy(node *n) {
    if (!n) return;

    destroy(n->left);
    destroy(n->right);

    while (n) {
        node *p = n->duplicate;
        free(n);
        n = p;
    }
}

// Frees the entire store and its allocated memory
void store_destroy(store_t *s) {
    if (s) {
        destroy(s->root);
        free(s);
    }
}