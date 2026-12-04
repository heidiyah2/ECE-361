/* Unit tests for the aux module (circular buffer). */
#include "check.h"
#include "aux.h"

/* Reading k is told apart by its timestamp: timestamp = k. */
static void add_reading(aux_buffer_t *b, time_t k) {
    reading_t r = { .timestamp = k };
    aux_add(b, &r);
}

/* Timestamp of the i-th newest reading, or -1 if aux_get_newest fails. */
static time_t newest(const aux_buffer_t *b, int i) {
    reading_t out;
    if (aux_get_newest(b, i, &out) != 0)
        return -1;
    return out.timestamp;
}

int main(void) {
    aux_buffer_t *b = aux_create();
    check(b != NULL, "aux_create works");
    if (b == NULL)
        return check_done();

    reading_t out;
    check(aux_count(b) == 0, "empty: count is 0");
    check(!aux_is_full(b), "empty: not full");
    check(aux_get_newest(b, 0, &out) == -1, "empty: reading returns -1");

    for (time_t k = 0; k < AUX_N; k++)
        add_reading(b, k);
    check(aux_count(b) == AUX_N, "filled to N: count is N");
    check(aux_is_full(b), "filled to N: full");
    check(newest(b, 0) == AUX_N - 1, "filled to N: newest is the last added");
    check(newest(b, AUX_N - 1) == 0, "filled to N: oldest is the first added");

    add_reading(b, AUX_N);
    check(aux_count(b) == AUX_N, "one more: count stays N");
    check(newest(b, AUX_N - 1) == 1, "one more: oldest (0) was overwritten, oldest is now 1");
    check(newest(b, 0) == AUX_N, "one more: newest is the one just added");

    for (time_t k = AUX_N + 1; k < 45; k++)
        add_reading(b, k);
    int in_order = 1;
    time_t expected = 45 - AUX_N;
    for (int i = aux_count(b) - 1; i >= 0; i--, expected++)
        if (newest(b, i) != expected)
            in_order = 0;
    check(in_order, "after wrapping (45 readings): oldest to newest is 25..44");

    aux_destroy(b);
    return check_done();
}
