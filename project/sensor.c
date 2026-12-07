#include <math.h>      /* roundf() */
#include <stddef.h>    /* NULL */
#include "sensor.h"    /* sensor_read() declaration */
#include "iom361_r4.h" /* iom361_readReg(), TEMP_REG, HUMID_REG */

/* Reads raw temperature and humidity registers from iom361 and converts to physical units */
int sensor_read(uint32_t *base, float *temp_c, float *rh_pct) {
    /* Guard against NULL output pointers before dereferencing */
    if (temp_c == NULL || rh_pct == NULL) {
        return 1;
    }

    /* Read 32-bit raw temperature register; propagate non-zero bus/register error */
    int rc = 0;
    uint32_t raw_temp = iom361_readReg(base, TEMP_REG, &rc);
    if (rc != 0) {
        return rc;
    }

    /* Read 32-bit raw humidity register; propagate non-zero bus/register error */
    uint32_t raw_humid = iom361_readReg(base, HUMID_REG, &rc);
    if (rc != 0) {
        return rc;
    }

    /* Mask to 20-bit unsigned values per AHT20 register format (bits [19:0]) */
    uint32_t st = raw_temp & 0xFFFFFu;
    uint32_t srh = raw_humid & 0xFFFFFu;

    /* Apply AHT20 datasheet conversion formulas (1048576.0f = 2^20):
       - Temperature spans [-50.0 C, +150.0 C] (200-degree range)
       - Relative humidity spans [0.0%, 100.0%] */
    float t = ((float)st / 1048576.0f) * 200.0f - 50.0f;
    float h = ((float)srh / 1048576.0f) * 100.0f;

    /* Round to nearest 0.1 */
    *temp_c = roundf(t * 10.0f) / 10.0f;
    *rh_pct = roundf(h * 10.0f) / 10.0f;

    return 0; /* Success */
}