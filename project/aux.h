#ifndef AUX_H
#define AUX_H

#include <stdbool.h>
#include "sensor.h"

/*-----------------------------------------------------
* AUX module contains buffer of last 20 readings, new reading overwrites oldest reading.
* -----------------------------------------------------*/

#define AUX_N 20

/* Opaque: only aux.c knows what is inside. */
typedef struct aux_buffer aux_buffer_t;

/* Creates a new, empty buffer. Returns NULL if malloc fails. */
aux_buffer_t *aux_create(void);

/* Frees the buffer. Does nothing if b is NULL. Caller must not use b after destroying it. */
void aux_destroy(aux_buffer_t *b);

/* Adds a copy of *r; when full, overwrites the oldest. Returns 0, or -1 if b or r is NULL. */
int aux_add(aux_buffer_t *b, const reading_t *r);

/* Copies the i-th newest reading into *out (i = 0 is the newest, i = count - 1 the oldest).
 * Returns 0, or -1 if b or out is NULL or i is not in 0..count-1. */
int aux_get_newest(const aux_buffer_t *b, int i, reading_t *out);

/* Number of readings (0 to AUX_N), or -1 if b is NULL. */
int aux_count(const aux_buffer_t *b);

/* True if the buffer holds AUX_N readings. False if b is NULL. */
bool aux_is_full(const aux_buffer_t *b);

#endif
