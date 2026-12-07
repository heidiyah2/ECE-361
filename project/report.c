#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include "report.h"
#include "clock.h"

struct report {
    int *window;    // last w humidity values, in tenths (395 = 39.5 %RH)
    int w;          // window size: how many readings are averaged (W)
    int count;      // readings in the window so far, 0 to w
    int head;       // index of the next write
    int sum;        // running total of window, in tenths
};

report_t *report_create(int w) {     // Used by report_print
    if (w < 1)
        return NULL;
    report_t *r = malloc(sizeof *r);
    if (r == NULL)
        return NULL;
    r->window = malloc((size_t)w * sizeof r->window[0]);
    if (r->window == NULL) {
        free(r);
        return NULL;
    }
    r->w = w;
    r->count = 0;
    r->head = 0;
    r->sum = 0;
    return r;
}

void report_destroy(report_t *r) {     // Used by report_print
    if (r == NULL)
        return;
    free(r->window);
    free(r);
}

int report_add(report_t *r, float rh_pct) {     // Used by print_visit
    if (r == NULL)
        return -1;
    int tenths = (int)lroundf(rh_pct * 10.0f);  // cast shows intent (long to int)

    if (r->count == r->w)
        r->sum -= r->window[r->head];   // oldest leaves before its slot is overwritten
    else
        r->count++;

    r->window[r->head] = tenths;        // add new value to buffer
    r->sum += tenths;
    r->head = (r->head + 1) % r->w;     // wraps head to beginning at last slot
    return 0;
}

int report_average(const report_t *r, float *avg) {     // Used by print_visit
    if (r == NULL || avg == NULL || r->count < r->w)
        return -1;
    // average in tenths, rounded half away from zero, then back to %RH
    long avg_tenths = lround((double)r->sum / r->w);
    *avg = avg_tenths / 10.0f;
    return 0;
}

// Data print_visit needs between calls, passed through store_walk as ctx (context)
struct print_ctx {
    report_t *r;
    int w;          // window size, for the n >= w print check
    int n;          // readings visited so far (reading number in walk order)
    bool failed;    // set on the first error; later visits do nothing
};

static void print_visit(const record_t *rec, void *ctx) {     // Used by report_print (callback passed to store_walk)
    struct print_ctx *c = ctx;
    if (c->failed)
        return;
    if (report_add(c->r, rec->reading.rh_pct) != 0) {
        c->failed = true;
        return;
    }
    c->n++;
    // is it time to print (every 10 readings)?
    if (c->n >= c->w && c->n % 10 == 0) {
        float avg;
        char when[CLOCK_STR_SIZE];      // 20
        if (report_average(c->r, &avg) != 0 ||
            clock_format(rec->reading.timestamp, when, sizeof when) != 0) {
            c->failed = true;
            return;
        }
        printf("%s state=%s n=%d rh_avg=%.1f\n", when, fsm_state_name(rec->current_state), c->n, avg);
    }
}

int report_print(const store_t *s, int w) {
    if (s == NULL || w < 1)
        return -1;
    report_t *r = report_create(w);
    if (r == NULL)
        return -1;

    struct print_ctx ctx = { .r = r, .w = w, .n = 0, .failed = false };
    int rc = store_walk(s, print_visit, &ctx);

    report_destroy(r);
    return (rc != 0 || ctx.failed) ? -1 : 0;
}
