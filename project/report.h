#ifndef REPORT_H
#define REPORT_H

#include "store.h"

/*-----------------------------------------------------
* Report module tracks moving average of 20 readings, prints every 10th once window is full.
* -----------------------------------------------------*/

#define REPORT_W 20

/* Opaque: only report.c knows what is inside. */
typedef struct report report_t;

/* Creates an empty moving average over a window of w readings.
 * Returns NULL if w < 1 or malloc fails. */
report_t *report_create(int w);

/* Frees r. Does nothing if r is NULL. Caller must not use r after destroying it. */
void report_destroy(report_t *r);

/* Adds one humidity reading; once w readings are in, the oldest leaves the window.
 * Returns 0, or -1 if r is NULL. */
int report_add(report_t *r, float rh_pct);

/* Writes the average of the last w readings, rounded to 0.1, into *avg.
 * Returns 0, or -1 if r or avg is NULL or fewer than w readings have been added. */
int report_average(const report_t *r, float *avg);

/* Walks s in key order (state, then timestamp) and feeds each record's humidity to a
 * moving average over w readings. For reading n (counting from 1), prints to stdout when n >= w and n % 10 == 0:
 *   "YYYY-MM-DD HH:MM:SS state=STATE n=N rh_avg=X.X"
 * with the timestamp and state of reading n. Returns 0, or -1 if s is NULL, w < 1, or something fails along the way. */
int report_print(const store_t *s, int w);

#endif
