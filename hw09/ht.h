#ifndef HT_H
#define HT_H

#include <stddef.h>

typedef struct ht ht_t;                 /* opaque */

/* a new, empty table with nbuckets buckets, all empty.
 * NULL if nbuckets is 0 or memory runs out (and nothing leaked). */
ht_t *ht_create(size_t nbuckets);

/* frees every node, the bucket array, and the table; NULL does nothing.
 * Assumes t came from ht_create and is not used afterwards. */
void ht_destroy(ht_t *t);

/* counts one more of key, in bucket key % nbuckets. A key already in that chain:
 * its count goes up by 1. A new key: a new node with count 1, at the front of the chain.
 * 0, or -1 if t is NULL or memory runs out: then the table is unchanged.
 * Assumes t came from ht_create, and key is not negative. */
int ht_add(ht_t *t, int key);

/* how many times key was added; 0 if never, or if t is NULL.
 * Assumes t came from ht_create, and key is not negative. */
size_t ht_count(const ht_t *t, int key);

/* the number of different keys (not the total of all counts); 0 for NULL.
 * Assumes t came from ht_create and size is accurate. */
size_t ht_size(const ht_t *t);

/* the number of nodes in the longest chain; 0 for an empty table or NULL.
 * Assumes t came from ht_create. */
size_t ht_longest_chain(const ht_t *t);

#endif
