/* Unit tests for the clock module. */
#include <stdio.h>
#include <string.h>
#include "check.h"
#include "clock.h"

static void check_time(const sim_clock_t *c, const char *expected, const char *label) {
    char buf[CLOCK_STR_SIZE];
    char what[100];

    int rc = clock_format(clock_now(c), buf, sizeof buf);
    snprintf(what, sizeof what, "%s: format returns 0", label);
    check(rc == 0, what);
    snprintf(what, sizeof what, "%s: prints %s", label, expected);
    check(rc == 0 && strcmp(buf, expected) == 0, what);
}

static void tick_n(sim_clock_t *c, int n) {
    for (int i = 0; i < n; i++)
        clock_tick(c);
}

int main(void) {
    sim_clock_t c;

    clock_init(&c, 1794771000);
    check_time(&c, "2026-11-15 19:30:00", "start time");

    tick_n(&c, 59);
    check_time(&c, "2026-11-15 19:30:59", "59 seconds later");

    clock_init(&c, 1794787199);
    check_time(&c, "2026-11-15 23:59:59", "before midnight");
    clock_tick(&c);
    check_time(&c, "2026-11-16 00:00:00", "one second after 23:59:59");

    clock_init(&c, 1803859199);
    check_time(&c, "2027-02-28 23:59:59", "before 1 March");
    clock_tick(&c);
    check_time(&c, "2027-03-01 00:00:00", "one second after 28 Feb 2027 23:59:59");

    return check_done();
}
