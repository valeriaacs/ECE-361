#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h> /* uint32_t */
#include <time.h>   /* time_t */

/* A single timestamped sensor measurement */
typedef struct {
    time_t timestamp; /* Unix epoch sample timestamp (primary key K1 in store) */
    float temp_c;     /* Temperature in degrees Celsius, rounded to 0.1 C */
    float rh_pct;     /* Relative humidity in percent, rounded to 0.1 %RH */
} reading_t;

/**
- sensor_read() - reads TEMP_REG and HUMID_REG from iom361, converts them
- to degrees C and %RH rounded to 0.1, and stores them in *temp_c and *rh_pct.
 *
- Returns 0 on success, or the iom361 return code on failure (changing nothing).
 */
int sensor_read(uint32_t *base, float *temp_c, float *rh_pct);

#endif /* SENSOR_H */