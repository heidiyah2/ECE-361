#include <stdlib.h>
#include "ht.h"

/* one key in a chain, with how many times it was added */
typedef struct node {
    int          key;
    size_t       count;
    struct node *next;
} node_t;

struct ht {
    node_t **buckets;   // pointer to array of nbuckets chain heads
    size_t   nbuckets;
    size_t   size;      // different keys (nodes), not total
};

ht_t *ht_create(size_t nbuckets)
{
    if (nbuckets == 0) {
        return NULL;
    }

    struct ht *t = malloc(sizeof *t);
    if (t == NULL) {
        return NULL;
    }

    t->buckets = calloc(nbuckets, sizeof(node_t *));    // calloc so all heads are NULL
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

void ht_destroy(ht_t *t)
{
    if (t == NULL) {
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {
        node_t *current = t->buckets[i];
        while (current != NULL) {
            node_t *next = current->next;   // save before free: current->next is gone after
            free(current);
            current = next;
        }
    }

    free(t->buckets);
    free(t);
}
