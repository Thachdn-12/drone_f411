#ifndef APP_MESSAGES_H
#define APP_MESSAGES_H

#include <stdbool.h>
#include <stdint.h>
#include "bmp280.h"

/* =========================================================
 * IMU
 * ========================================================= */

typedef struct
{
    float ax;       /* g */
    float ay;
    float az;

    float gx;       /* deg/s */
    float gy;
    float gz;

    float roll;     /* deg, accelerometer-only estimate */
    float pitch;

} imu_state_t;

/* Published by the IMU task once per period. valid=false after a failed read
 * or a degenerate sample; imu/timestamp then keep the last good values. */
typedef struct
{
    imu_state_t imu;
    uint32_t timestamp_ms;  /* systick_get_tick() of the last good sample */
    bool valid;
} imu_snapshot_t;

/* =========================================================
 * Barometer
 * ========================================================= */

/* Published by the barometer task once per period, same validity rules. */
typedef struct
{
    bmp280_sample_t sample;
    uint32_t timestamp_ms;
    bool valid;
} baro_snapshot_t;

#endif
