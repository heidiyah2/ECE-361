#ifndef STORE_H
#define STORE_H

#include <stdint.h>
#include "sensor.h"
#include "fsm.h"

/*-----------------------------------------------------
* Store module handles readings, current state, and status word.
* -----------------------------------------------------*/

/* One record per tick. Callers build records and read them. */
typedef struct record {
    reading_t reading;
    state_t current_state;
    uint32_t status_word;
} record_t;

/* Opaque: only store.c knows what is inside. */
typedef struct store store_t;

/* Called by store_walk once per record, in key order. ctx (context, whatever the callback needs) is passed through unchanged. */
typedef void (*store_visit_t)(const record_t *r, void *ctx);

/* Creates a new, empty store and returns a pointer to it. Returns NULL if malloc fails. */
store_t *store_create(void);

/* Frees every record and the store. Does nothing if s is NULL. Caller must not use s after destroying it. */
void store_destroy(store_t *s);

/* Inserts a copy of *r in key order (state, then timestamp). Records with equal
 * keys are kept in order of arrival. Returns 0, or -1 if s or r is NULL or malloc fails. */
int store_insert(store_t *s, const record_t *r);

/* Compares two records by state, then by timestamp.
 * Returns <0 if a comes before b, 0 if equal keys, >0 if a comes after b.
 * Precondition: a and b must not be NULL. */
int record_compare(const record_t *a, const record_t *b);

/* Finds the record with the same state and timestamp as *key and copies it into *out.
 * With equal keys, finds the earliest arrival. Returns 0, or -1 if not found or s, key, or out is NULL. */
int store_find(const store_t *s, const record_t *key, record_t *out);

/* Calls visit on every record in key order. Returns 0, or -1 if s or visit is NULL. */
int store_walk(const store_t *s, store_visit_t visit, void *ctx);

/* Number of records, or -1 if s is NULL. */
int store_count(const store_t *s);

/* Nodes on the longest root-to-leaf path (empty = 0, one record = 1), or -1 if s is NULL. */
int store_height(const store_t *s);

#endif
