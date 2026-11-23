
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include "bst.h"

struct node {
    int data;
    struct node *leftChild;
    struct node *rightChild;
};

struct bst {
    struct node *root;
};

/* Helper to free all nodes recursively. */
static void destroy_nodes(struct node *node) {
    if (node == NULL) {
        return;
    }

    destroy_nodes(node->leftChild);
    destroy_nodes(node->rightChild);
    free(node);
}

/* Helper to count nodes. */
static size_t count_nodes(const struct node *node) {
    if (node == NULL) {
        return 0;
    }

    return 1 + count_nodes(node->leftChild)
             + count_nodes(node->rightChild);
}

/* Helper to calculate height. */
static size_t node_height(const struct node *node) {
    if (node == NULL) {
        return 0;
    }

    size_t left = node_height(node->leftChild);
    size_t right = node_height(node->rightChild);

    return 1 + (left > right ? left : right);
}

/* Creates a new empty tree. */
bst_t *bst_create(void) {
    bst_t *t = malloc(sizeof(bst_t));

    if (t == NULL) {
        return NULL;
    }

    t->root = NULL;
    return t;
}

/* Frees the entire tree. */
void bst_destroy(bst_t *t) {
    if (t == NULL) {
        return;
    }

    destroy_nodes(t->root);
    free(t);
}

/* Adapted from the original TutorialsPoint insert(). */
int bst_insert(bst_t *t, int key) {
    if (t == NULL) {
        return -1;
    }

    struct node *tempNode = malloc(sizeof(struct node));

    if (tempNode == NULL) {
        return -1;
    }

    tempNode->data = key;
    tempNode->leftChild = NULL;
    tempNode->rightChild = NULL;

    if (t->root == NULL) {
        t->root = tempNode;
        return 0;
    }

    struct node *current = t->root;
    struct node *parent = NULL;

    while (current != NULL) {
        parent = current;

        if (key < parent->data) {
            current = current->leftChild;
        } else {
            current = current->rightChild;
        }
    }

    if (key < parent->data) {
        parent->leftChild = tempNode;
    } else {
        parent->rightChild = tempNode;
    }

    return 0;
}

/* Adapted from the original TutorialsPoint search(). */
bool bst_contains(const bst_t *t, int key, size_t *visits) {
    size_t count = 0;

    if (visits != NULL) {
        *visits = 0;
    }

    if (t == NULL) {
        return false;
    }

    const struct node *current = t->root;

    while (current != NULL) {
        count++;

        if (current->data == key) {
            if (visits != NULL) {
                *visits = count;
            }
            return true;
        }

        if (current->data > key) {
            current = current->leftChild;
        } else {
            current = current->rightChild;
        }
    }

    if (visits != NULL) {
        *visits = count;
    }

    return false;
}

/* Returns the number of nodes. */
size_t bst_size(const bst_t *t) {
    if (t == NULL) {
        return 0;
    }

    return count_nodes(t->root);
}

/* Returns the height of the tree. */
size_t bst_height(const bst_t *t) {
    if (t == NULL) {
        return 0;
    }

    return node_height(t->root);
}

/*
 * Removes a node from the tree.
 * Uses a pointer to the node link so the parent
 * can be updated when a node is deleted.
 */
static int remove_node(struct node **link, int key) {
    struct node *current = *link;

    if (current == NULL) {
        return -1;
    }

    /* Search left subtree. */
    if (key < current->data) {
        return remove_node(&current->leftChild, key);
    }

    /* Search right subtree. */
    if (key > current->data) {
        return remove_node(&current->rightChild, key);
    }

    /* Case 1: No children. */
    if (current->leftChild == NULL &&
        current->rightChild == NULL) {

        *link = NULL;
        free(current);
        return 0;
    }

    /* Case 2: Only right child. */
    if (current->leftChild == NULL) {
        *link = current->rightChild;
        free(current);
        return 0;
    }

    /* Case 2: Only left child. */
    if (current->rightChild == NULL) {
        *link = current->leftChild;
        free(current);
        return 0;
    }

    /* Case 3: Two children. */
    struct node **successorLink = &current->rightChild;

    while ((*successorLink)->leftChild != NULL) {
        successorLink = &(*successorLink)->leftChild;
    }

    struct node *successor = *successorLink;

    current->data = successor->data;

    *successorLink = successor->rightChild;

    free(successor);

    return 0;
}

/* Removes the first occurrence of key reached by BST search. */
int bst_remove(bst_t *t, int key) {
    if (t == NULL) {
        return -1;
    }

    return remove_node(&t->root, key);
}
