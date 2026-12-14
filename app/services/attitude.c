#include "attitude.h"

#include <math.h>
#include "arm_math.h"

#define RAD_TO_DEG 57.2957795f

bool attitude_update(const mpu6050_raw_t *raw, imu_state_t *out)
{
    if (raw == 0 || out == 0)
        return false;

    imu_state_t s;

    /* Accelerometer (g) */
    s.ax = (float)raw->ax / ATTITUDE_ACCEL_LSB_PER_G;
    s.ay = (float)raw->ay / ATTITUDE_ACCEL_LSB_PER_G;
    s.az = (float)raw->az / ATTITUDE_ACCEL_LSB_PER_G;

    /* Gyroscope (deg/s) */
    s.gx = (float)raw->gx / ATTITUDE_GYRO_LSB_PER_DPS;
    s.gy = (float)raw->gy / ATTITUDE_GYRO_LSB_PER_DPS;
    s.gz = (float)raw->gz / ATTITUDE_GYRO_LSB_PER_DPS;

    float32_t yz_sq = (s.ay * s.ay) + (s.az * s.az);
    float32_t norm_sq = yz_sq + (s.ax * s.ax);
    if (norm_sq < ATTITUDE_MIN_ACCEL_G * ATTITUDE_MIN_ACCEL_G)
        return false;

    /* CMSIS leaves the output unwritten on error (e.g. atan2(0,0)), so every
     * status must be checked before the results are used. */
    float32_t yz_norm = 0.0f;
    float32_t roll_rad = 0.0f;
    float32_t pitch_rad = 0.0f;
    if (arm_sqrt_f32(yz_sq, &yz_norm) != ARM_MATH_SUCCESS ||
        arm_atan2_f32(s.ay, s.az, &roll_rad) != ARM_MATH_SUCCESS ||
        arm_atan2_f32(-s.ax, yz_norm, &pitch_rad) != ARM_MATH_SUCCESS)
        return false;

    s.roll = roll_rad * RAD_TO_DEG;
    s.pitch = pitch_rad * RAD_TO_DEG;
    if (!isfinite(s.roll) || !isfinite(s.pitch))
        return false;

    *out = s;
    return true;
}
