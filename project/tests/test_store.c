/* Unit tests for the store module (and record_compare). */
#include <stdio.h>
#include "check.h"
#include "store.h"

#define WALK_N 8

static record_t make_record(state_t st, time_t t, uint32_t tag) {
    return (record_t){ .reading = { .timestamp = t }, .current_state = st, .status_word = tag };
}

struct walk_ctx {
    record_t seen[WALK_N];
    int n;
};

static void collect(const record_t *r, void *ctx) {
    struct walk_ctx *w = ctx;
    if (w->n < WALK_N)
        w->seen[w->n] = *r;
    w->n++;
}

static void test_record_compare(void) {
    record_t early = make_record(WASH, 100, 0);
    record_t late  = make_record(WASH, 200, 0);
    check(record_compare(&early, &late) < 0, "compare: same state, earlier timestamp comes first");
    check(record_compare(&late, &early) > 0, "compare: same state, later timestamp comes after");

    record_t idle = make_record(IDLE, 100, 0);
    record_t dry  = make_record(DRY, 100, 0);
    check(record_compare(&idle, &dry) < 0, "compare: same timestamp, earlier state comes first");
    check(record_compare(&dry, &idle) > 0, "compare: same timestamp, later state comes after");

    record_t copy = early;
    check(record_compare(&early, &copy) == 0, "compare: equal records give 0");
    check(record_compare(&copy, &early) == 0, "compare: equal records give 0 both ways");
}

static void test_insert_empty(void) {
    store_t *s = store_create();
    check(s != NULL, "insert into empty: store_create works");
    record_t r = make_record(PREWASH, 10, 1);
    check(store_insert(s, &r) == 0, "insert into empty: returns 0");
    check(store_count(s) == 1, "insert into empty: count is 1");
    check(store_height(s) == 1, "insert into empty: height is 1");
    store_destroy(s);
}

static void test_find(void) {
    store_t *s = store_create();
    record_t a = make_record(IDLE, 1, 11);
    record_t b = make_record(WASH, 5, 22);
    record_t c = make_record(DRY, 3, 33);
    store_insert(s, &a);
    store_insert(s, &b);
    store_insert(s, &c);

    record_t key = make_record(WASH, 5, 0);
    record_t out = { 0 };
    check(store_find(s, &key, &out) == 0, "find: record that is there returns 0");
    check(out.status_word == 22, "find: copies out the matching record");

    record_t missing = make_record(WASH, 6, 0);
    check(store_find(s, &missing, &out) == -1, "find: record that is not there returns -1");
    store_destroy(s);
}

static void test_walk_order(void) {
    record_t in[WALK_N] = {
        make_record(DRY, 5, 0),     make_record(IDLE, 9, 0),
        make_record(WASH, 2, 0),    make_record(IDLE, 1, 0),
        make_record(PREWASH, 7, 0), make_record(DONE, 3, 0),
        make_record(WASH, 8, 0),    make_record(PREWASH, 4, 0),
    };
    store_t *s = store_create();
    for (int i = 0; i < WALK_N; i++)
        store_insert(s, &in[i]);

    struct walk_ctx w = { .n = 0 };
    check(store_walk(s, collect, &w) == 0, "walk: returns 0");
    check(w.n == WALK_N, "walk: visits every record once");

    int in_order = 1;
    for (int i = 0; i + 1 < WALK_N && i + 1 < w.n; i++)
        if (record_compare(&w.seen[i], &w.seen[i + 1]) >= 0)
            in_order = 0;
    check(in_order, "walk: visits records in key order");
    store_destroy(s);
}

static void test_count_height(void) {
    store_t *s = store_create();
    for (int i = 0; i < 100; i++) {
        record_t r = make_record(WASH, 1000 + i, 0);   // increasing timestamps, as the program inserts them
        store_insert(s, &r);
        if (i == 0) {
            check(store_count(s) == 1, "after 1 insert: count is 1");
            check(store_height(s) == 1, "after 1 insert: height is 1");
        } else if (i == 1) {
            check(store_count(s) == 2, "after 2 inserts: count is 2");
            check(store_height(s) == 2, "after 2 inserts: height is 2");
        }
    }
    check(store_count(s) == 100, "after 100 inserts: count is 100");
    check(store_height(s) == 100, "after 100 inserts in key order: height is 100 (a chain)");
    store_destroy(s);
}

static void test_destroy_empty(void) {
    store_t *s = store_create();
    store_destroy(s);
    check(1, "destroy an empty tree: returns without error");
}

int main(void) {
    test_record_compare();
    test_insert_empty();
    test_find();
    test_walk_order();
    test_count_height();
    test_destroy_empty();
    return check_done();
}
