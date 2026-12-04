/* Unit tests for the report module (the moving average). */
#include "check.h"
#include "report.h"

int main(void) {
    report_t *r = report_create(REPORT_W);
    check(r != NULL, "report_create works");
    float avg = 0.0f;

    // readings 50.0, 51.0, ... so the test can tell which one leaves the window
    for (int i = 0; i < REPORT_W - 1; i++)
        report_add(r, 50.0f + i);
    check(report_average(r, &avg) == -1, "fewer than W readings: no average");

    report_add(r, 50.0f + (REPORT_W - 1));
    int rc = report_average(r, &avg);
    check(rc == 0, "exactly W readings: average available");
    check(rc == 0 && avg == 59.5f, "exactly W readings: average of 50..69 is 59.5");

    report_add(r, 70.0f);
    rc = report_average(r, &avg);
    check(rc == 0, "sliding by one: average available");
    check(rc == 0 && avg == 60.5f, "sliding by one: oldest (50.0) left, average of 51..70 is 60.5");

    report_destroy(r);
    return check_done();
}
