#include <stdio.h>
#include "sensor.h"

int main(void) {
    printf("Device Name: Dishwasher\n");

    int rc;
    uint32_t *base = iom361_initialize(2, 3, &rc); // 2 switches, 3 LEDs
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }

    _iom361_set_sensor1(54.53f, 70.76f);

    reading_t r;
    rc = sensor_read(base, 0, &r);
    if (rc != 0) {
        fprintf(stderr, "sensor_read failed: %d\n", rc);
        return 1;
    }
    printf("Temperature: %.1f deg C\n", r.temp_c);
    printf("Humidity: %.1f %%RH\n", r.rh_pct);

    return 0;
}
