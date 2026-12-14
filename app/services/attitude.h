#ifndef ATTITUDE_H
#define ATTITUDE_H

#include <stdbool.h>
#include "app_messages.h"
#include "mpu6050.h"

/* MPU6050 reset ranges: accel +-2 g, gyro +-250 deg/s. */
#define ATTITUDE_ACCEL_LSB_PER_G   16384.0f
#define ATTITUDE_GYRO_LSB_PER_DPS  131.0f
/* Below this accel magnitude (free fall, all-zero bus data) the gravity
 * direction is undefined, so roll/pitch cannot be estimated. */
#define ATTITUDE_MIN_ACCEL_G       0.2f

/* Converts one raw sample to physical units and estimates roll/pitch from the
 * accelerometer only (no gyro fusion yet). Returns true and writes *out only
 * when every field is finite and the gravity vector is usable; otherwise
 * returns false and leaves *out unchanged. Pure computation, no I/O. */
bool attitude_update(const mpu6050_raw_t *raw, imu_state_t *out);

#endif
