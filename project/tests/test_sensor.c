/* Unit tests for the sensor module. */
#include <stdio.h>
#include "check.h"
#include "sensor.h"

static void check_read(uint32_t *base, float temp, float rh, const char *label) {
    char what[100];
    reading_t r = { 0 };

    _iom361_set_sensor1(temp, rh);
    int rc = sensor_read(base, 0, &r);
    snprintf(what, sizeof what, "%s: sensor_read returns 0", label);
    check(rc == 0, what);
    snprintf(what, sizeof what, "%s: temp reads %.1f", label, temp);
    check(rc == 0 && r.temp_c == temp, what);
    snprintf(what, sizeof what, "%s: rh reads %.1f", label, rh);
    check(rc == 0 && r.rh_pct == rh, what);
}

int main(void) {
    int rc;
    uint32_t *base = iom361_initialize(2, 3, &rc);
    check(base != NULL, "iom361_initialize works");
    if (base == NULL)
        return check_done();

    check_read(base, 0.0f, 50.0f, "0 C");
    check_read(base, 100.0f, 50.0f, "100 C");
    // raw register gives 54.999924 C and 39.999962 %RH: rounding must put both back on the threshold
    check_read(base, 55.0f, 40.0f, "heater-off threshold 55.0 C, dry threshold 40.0 %RH");

    return check_done();
}
