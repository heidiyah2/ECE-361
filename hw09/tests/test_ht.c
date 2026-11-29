#include <stdio.h>
#include <stdlib.h>

#include "ht.h"

static int passed = 0;
static int failed = 0;

static void check(int ok, const char *what)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    fflush(stdout);                     // so earlier results survive a crash
    if (ok) {
        passed++;
    } else {
        failed++;
    }
}

// creates a table, or records a FAIL and returns NULL so the test can stop
static ht_t *new_table(size_t nbuckets, const char *test)
{
    ht_t *t = ht_create(nbuckets);
    if (t == NULL) {
        printf("FAIL: %s: ht_create returned NULL\n", test);
        failed++;
    }
    return t;
}

// 0 buckets gives NULL
static void test_zero_buckets(void)
{
    ht_t *t = ht_create(0);
    check(t == NULL, "zero buckets: NULL");
    ht_destroy(t);                      // NULL: does nothing
}

// nothing added: size 0, longest chain 0, any key counted 0
static void test_empty(void)
{
    ht_t *t = new_table(10, "empty");
    if (t == NULL) {
        return;
    }

    check(ht_size(t) == 0, "empty: size 0");
    check(ht_longest_chain(t) == 0, "empty: longest chain 0");
    check(ht_count(t, 5) == 0, "empty: 5 counted 0");

    ht_destroy(t);
}

// one key added three times: count 3, but still one different key
static void test_one_key_three_times(void)
{
    ht_t *t = new_table(10, "one key three times");
    if (t == NULL) {
        return;
    }

    int r1 = ht_add(t, 7);
    int r2 = ht_add(t, 7);
    int r3 = ht_add(t, 7);
    check(r1 == 0 && r2 == 0 && r3 == 0, "one key three times: every add returns 0");
    check(ht_count(t, 7) == 3, "one key three times: count 3");
    check(ht_size(t) == 1, "one key three times: size 1");

    ht_destroy(t);
}

// 5 and 15 share bucket 5 with 10 buckets; 25 would too, but was never added
static void test_same_bucket(void)
{
    ht_t *t = new_table(10, "same bucket");
    if (t == NULL) {
        return;
    }

    ht_add(t, 5);
    ht_add(t, 15);
    check(ht_count(t, 5) == 1, "same bucket: 5 counted 1");
    check(ht_count(t, 15) == 1, "same bucket: 15 counted 1");
    check(ht_count(t, 25) == 0, "same bucket: 25 counted 0");
    check(ht_size(t) == 2, "same bucket: size 2");
    check(ht_longest_chain(t) == 2, "same bucket: longest chain 2");

    ht_destroy(t);
}

// 1 to 1000, each added once: each counted once
static void test_one_to_thousand(void)
{
    ht_t *t = new_table(10, "1 to 1000");
    if (t == NULL) {
        return;
    }

    for (int key = 1; key <= 1000; key++) {
        ht_add(t, key);
    }

    int all_once = 1;
    for (int key = 1; key <= 1000; key++) {
        if (ht_count(t, key) != 1) {
            all_once = 0;
        }
    }
    check(all_once, "1 to 1000: each counted 1");
    check(ht_size(t) == 1000, "1 to 1000: size 1000");

    ht_destroy(t);
}

// one row of Table 2: adds first, first + step, ..., last to a table with
// nbuckets buckets, and checks the longest chain
static void table2_row(int first, int step, int last, size_t nbuckets,
                       size_t expected, const char *name)
{
    ht_t *t = new_table(nbuckets, name);
    if (t == NULL) {
        return;
    }

    for (int key = first; key <= last; key += step) {
        ht_add(t, key);
    }
    check(ht_longest_chain(t) == expected, name);

    ht_destroy(t);
}

static void test_table2(void)
{
    table2_row(1, 1, 1000, 10, 100, "Table 2: 1..1000, 10 buckets: longest chain 100");
    table2_row(1, 1, 1000, 1000, 1, "Table 2: 1..1000, 1000 buckets: longest chain 1");
    table2_row(10, 10, 10000, 1000, 10, "Table 2: 10..10000 by 10, 1000 buckets: longest chain 10");
    table2_row(10, 10, 10000, 1009, 1, "Table 2: 10..10000 by 10, 1009 buckets: longest chain 1");
}

// NULL arguments: -1 from ht_add, 0 from the others, nothing from ht_destroy
static void test_null(void)
{
    check(ht_add(NULL, 1) == -1, "NULL: ht_add returns -1");
    check(ht_count(NULL, 1) == 0, "NULL: ht_count returns 0");
    check(ht_size(NULL) == 0, "NULL: ht_size returns 0");
    check(ht_longest_chain(NULL) == 0, "NULL: ht_longest_chain returns 0");
    ht_destroy(NULL);
    check(1, "NULL: ht_destroy does nothing");
}

// full tables, with long chains and repeated keys, destroyed;
// make memcheck is what proves nothing leaked or was freed twice
static void test_destroy_full(void)
{
    ht_t *t = new_table(7, "destroy full");
    if (t == NULL) {
        return;
    }

    for (int key = 0; key < 10000; key++) {
        ht_add(t, key);
        ht_add(t, key);                 // repeats: counts, not new nodes
    }
    check(ht_size(t) == 10000, "destroy full: size 10000 before destroy");
    ht_destroy(t);
    check(1, "destroy full: destroyed (leaks checked by make memcheck)");
}

int main(void)
{
    test_zero_buckets();
    test_empty();
    test_one_key_three_times();
    test_same_bucket();
    test_one_to_thousand();
    test_table2();
    test_null();
    test_destroy_full();

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
