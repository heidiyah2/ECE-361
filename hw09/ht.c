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

int ht_add(ht_t *t, int key)
{
    if (t == NULL) {
        return -1;
    }

    size_t i = (size_t)key % t->nbuckets;     // keys are never negative

    // already in the chain: count one more
    for (node_t *current = t->buckets[i]; current != NULL; current = current->next) {
        if (current->key == key) {
            current->count++;
            return 0;
        }
    }

    // new key: new node at the front of the chain
    node_t *node = malloc(sizeof(node_t));
    if (node == NULL) {
        return -1;                              // nothing changed yet
    }
    node->key = key;
    node->count = 1;
    node->next = t->buckets[i];                 // link old chain first
    t->buckets[i] = node;                       // make node the head
    t->size++;
    return 0;
}

size_t ht_count(const ht_t *t, int key)
{
    if (t == NULL) {
        return 0;
    }

    size_t i = (size_t)key % t->nbuckets;

    for (const node_t *current = t->buckets[i]; current != NULL; current = current->next) {
        if (current->key == key) {
            return current->count;
        }
    }
    return 0;
}

size_t ht_size(const ht_t *t)
{
    if (t == NULL) {
        return 0;
    }
    return t->size;
}

size_t ht_longest_chain(const ht_t *t)
{
    if (t == NULL) {
        return 0;
    }

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;                      // reset for each bucket
        for (const node_t *current = t->buckets[i]; current != NULL; current = current->next) {
            length++;
        }
        if (length > longest) {
            longest = length;
        }
    }
    return longest;
}
