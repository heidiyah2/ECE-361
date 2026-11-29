#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h>
#include <time.h>
#include "iom361_r4.h"

/*-----------------------------------------------------
* Sensor module interacts with the humidity and temperature sensors.
* -----------------------------------------------------*/

typedef struct reading {
    time_t timestamp;
    float temp_c;
    float rh_pct;
} reading_t;

/* Reads TEMP_REG and HUMID_REG of iom361, keeps bits 19..0 of each, converts them (rounded to 0.1) as follows:
* TEMP_REG: deg C = ST / 2^20 * 200 - 50, where ST is a 20-bit raw value.
* HUMID_REG: %RH = SRH / 2^20 * 100, where SRH is a 20-bit raw value.
* Stores them with the timestamp now in *r. Returns 0, or the iom361 return code (rc) if a read fails, and changes nothing.
* Assumes base and r are non-NULL.
*/
int sensor_read(uint32_t *base, time_t now, reading_t *r);

#endif
