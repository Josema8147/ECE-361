
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAX_NAME 160

typedef struct Node {
    struct Node *left;
    struct Node *right;
    uint32_t size;
    unsigned char height;
    char name[MAX_NAME + 1];
} Node;

static uint32_t size(Node *n) {
    return n ? n->size : 0;
}

static int height(Node *n) {
    return n ? n->height : 0;
}

static void update(Node *n) {
    uint32_t a = size(n->left);
    uint32_t b = size(n->right);

    n->size = 1 + a + b;

    int h1 = height(n->left);
    int h2 = height(n->right);

    n->height = 1 + (h1 > h2 ? h1 : h2);
}

static Node *rotate_right(Node *y) {
    Node *x = y->left;

    y->left = x->right;
    x->right = y;

    update(y);
    update(x);

    return x;
}

static Node *rotate_left(Node *x) {
    Node *y = x->right;

    x->right = y->left;
    y->left = x;

    update(x);
    update(y);

    return y;
}

static Node *balance(Node *n) {
    if (!n)
        return NULL;

    update(n);

    int b = height(n->left) - height(n->right);

    if (b > 1) {
        if (height(n->left->right) > height(n->left->left))
            n->left = rotate_left(n->left);

        return rotate_right(n);
    }

    if (b < -1) {
        if (height(n->right->left) > height(n->right->right))
            n->right = rotate_right(n->right);

        return rotate_left(n);
    }

    return n;
}

/* Build a balanced tree from the linked list in O(n). */
static Node *build_tree(Node **cursor, uint32_t count) {
    if (count == 0)
        return NULL;

    uint32_t left_count = count / 2;
    uint32_t right_count = count - left_count - 1;

    Node *left = build_tree(cursor, left_count);

    Node *root = *cursor;
    *cursor = root->right;

    root->left = left;
    root->right = build_tree(cursor, right_count);

    update(root);

    return root;
}

/* Swap guest names. */
static void swap_names(Node *a, Node *b) {
    char temp[MAX_NAME + 1];

    memcpy(temp, a->name, sizeof(temp));
    memcpy(a->name, b->name, sizeof(temp));
    memcpy(b->name, temp, sizeof(temp));
}

/* Remove the guest at zero-based rank k. */
static Node *remove_rank(Node *root, uint32_t k) {
    uint32_t left_size = size(root->left);

    if (k < left_size) {
        root->left = remove_rank(root->left, k);
    } else if (k > left_size) {
        root->right = remove_rank(
            root->right, k - left_size - 1
        );
    } else {
        if (!root->left || !root->right) {
            Node *child = root->left
                        ? root->left
                        : root->right;

            free(root);
            return child;
        }

        Node *successor = root->right;

        while (successor->left)
            successor = successor->left;

        swap_names(root, successor);

        root->right = remove_rank(root->right, 0);
    }

    return balance(root);
}

static void free_tree(Node *root) {
    if (!root)
        return;

    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

static void free_list(Node *head) {
    while (head) {
        Node *next = head->right;
        free(head);
        head = next;
    }
}

static int valid_k(const char *s, uint32_t *result) {
    if (!*s)
        return 0;

    uint64_t value = 0;

    for (; *s; ++s) {
        if (*s < '0' || *s > '9')
            return 0;

        value = value * 10 + (unsigned)(*s - '0');

        if (value > 2000000000ULL)
            return 0;
    }

    if (value == 0)
        return 0;

    *result = (uint32_t)value;
    return 1;
}

int main(int argc, char **argv) {
    uint32_t k;

    if (argc != 2 || !valid_k(argv[1], &k)) {
        fprintf(stderr, "usage: ./pie k (k >= 1)\n");
        return 1;
    }

    Node *head = NULL;
    Node *tail = NULL;

    uint32_t count = 0;
    char line[256];

    /* Read guests into a temporary linked list. */
    while (fgets(line, sizeof(line), stdin)) {
        size_t len = strlen(line);

        if (len && line[len - 1] == '\n')
            line[--len] = '\0';

        if (len && line[len - 1] == '\r')
            line[--len] = '\0';

        if (len == 0)
            continue;

        if (len > MAX_NAME) {
            free_list(head);
            return 1;
        }

        if (count >= 1000000) {
            free_list(head);
            return 1;
        }

        Node *n = malloc(sizeof(Node));

        if (!n) {
            free_list(head);
            return 1;
        }

        n->left = NULL;
        n->right = NULL;
        n->size = 1;
        n->height = 1;

        memcpy(n->name, line, len + 1);

        if (tail)
            tail->right = n;
        else
            head = n;

        tail = n;
        ++count;
    }

    if (count == 0) {
        puts("no guests: more pie for the cook");
        return 0;
    }

    /* Build the balanced AVL tree in O(n). */
    Node *cursor = head;
    Node *root = build_tree(&cursor, count);

    /* Calculate the first guest to leave. */
    uint32_t current =
        (uint32_t)(((uint64_t)k + count - 2) % count);

    while (count > 1) {
        /* Find the guest at the current rank. */
        Node *p = root;
        uint32_t rank = current;

        while (p) {
            uint32_t left_size = size(p->left);

            if (rank < left_size) {
                p = p->left;
            } else if (rank > left_size) {
                rank -= left_size + 1;
                p = p->right;
            } else {
                break;
            }
        }

        printf("couch: %s\n", p->name);

        root = remove_rank(root, current);
        --count;

        /* Calculate the next guest to leave. */
        uint64_t step = (k > 1)
            ? (uint64_t)(k - 2) % count
            : 0;

        current = (uint32_t)((current + step) % count);
    }

    printf("last slice: %s\n", root->name);

    free_tree(root);

    return 0;
}
