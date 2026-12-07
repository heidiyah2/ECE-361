#include <stdlib.h>
#include "store.h"

struct node {
    record_t rec;
    struct node *left;
    struct node *right;
};

struct store {
    struct node *root;
    int count;
};

store_t *store_create(void) {
    store_t *s = malloc(sizeof *s);
    if (s == NULL)
        return NULL;
    s->root = NULL;
    s->count = 0;
    return s;
}

/* Post-order: children first, so their pointers are read before the node is freed. */
static void destroy_nodes(struct node *n) {     // Used by store_destroy (and itself)
    if (n == NULL)
        return;
    destroy_nodes(n->left);
    destroy_nodes(n->right);
    free(n);
}

// uses recursive helper above, as in HW08
void store_destroy(store_t *s) {
    if (s == NULL)
        return;
    destroy_nodes(s->root);
    free(s);
}

int store_insert(store_t *s, const record_t *r) {
    if (s == NULL || r == NULL)
        return -1;

    struct node *new_node = malloc(sizeof *new_node);
    if (new_node == NULL)
        return -1;
    new_node->rec = *r;         // assign new node the record, set children to NULL
    new_node->left = NULL;
    new_node->right = NULL;

    if (s->root == NULL) {      // if no root, new node becomes root
        s->root = new_node;
    } else {
        struct node *current = s->root;
        struct node *parent;

        while (1) {
            parent = current;
            /* Equal keys go right, so arrival order is kept. */
            if (record_compare(r, &parent->rec) < 0) {      // -1: r goes left; 1 or 0: r goes right
                current = current->left;                    // go down one level (left)
                if (current == NULL) {                      // if NULL new node goes here
                    parent->left = new_node;
                    break;
                }
            } else {
                current = current->right;
                if (current == NULL) {
                    parent->right = new_node;
                    break;
                }
            }
        }
    }

    s->count++;     // increase total record count
    return 0;
}

int record_compare(const record_t *a, const record_t *b) {     // Used by store_insert and store_find
    /* Key 1: state */
    if (a->current_state < b->current_state) {
        return -1;
    }
    if (a->current_state > b->current_state) {
        return 1;
    }

    /* Key 2: timestamp (only reached when states are equal). */
    if (a->reading.timestamp < b->reading.timestamp) {
        return -1;
    }
    if (a->reading.timestamp > b->reading.timestamp) {
        return 1;
    }

    return 0; /* equal keys */
}

int store_find(const store_t *s, const record_t *key, record_t *out) {     // Used by unit tests
    if (s == NULL || key == NULL || out == NULL)
        return -1;

    const struct node *current = s->root;
    while (current != NULL) {
        int c = record_compare(key, &current->rec);
        if (c == 0) {       // first match is the earliest: later equal keys sit below it, to the right
            *out = current->rec;
            return 0;
        }
        current = (c < 0) ? current->left : current->right;
    }
    return -1;
}

// helper for store_walk
static void in_order(const struct node *n, store_visit_t visit, void *ctx) {
    if (n == NULL)
        return;
    in_order(n->left, visit, ctx);
    visit(&n->rec, ctx);
    in_order(n->right, visit, ctx);
}

// uses helper in_order above
int store_walk(const store_t *s, store_visit_t visit, void *ctx) {     // Used by report_print
    if (s == NULL || visit == NULL)
        return -1;
    in_order(s->root, visit, ctx);
    return 0;
}

int store_count(const store_t *s) {     // Used by unit tests
    if (s == NULL)
        return -1;
    return s->count;
}

static int height(const struct node *n) {     // Used by store_height (and itself)
    if (n == NULL)
        return 0;
    int left = height(n->left);
    int right = height(n->right);
    return 1 + (left > right ? left : right);
}

int store_height(const store_t *s) {     // Used by unit tests
    if (s == NULL)
        return -1;
    return height(s->root);
}
