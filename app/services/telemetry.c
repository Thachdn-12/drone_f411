#include "telemetry.h"

#include <math.h>
#include "app_channels.h"
#include "drone_config.h"

#define STANDARD_GRAVITY 9.80665f

static float reference_pressure_pa;

void telemetry_init(void)
{
    reference_pressure_pa = 0.0f;
}

void telemetry_build(uint32_t now_ms, gcs_telemetry_t *t,
                     gcs_health_t *imu_health, gcs_health_t *baro_health)
{
    if (t == 0 || imu_health == 0 || baro_health == 0)
        return;

    *t = (gcs_telemetry_t){ .roll=NAN, .pitch=NAN, .yaw=NAN,
        .ax=NAN, .ay=NAN, .az=NAN, .gx=NAN, .gy=NAN, .gz=NAN,
        .pressure=NAN, .temperature=NAN, .altitude=NAN };

    imu_snapshot_t imu;
    bool imu_ok = app_channels_read_imu(&imu) && imu.valid &&
        (uint32_t)(now_ms - imu.timestamp_ms) <= DRONE_GCS_IMU_STALE_MS;

    baro_snapshot_t baro;
    bool baro_ok = app_channels_read_baro(&baro) && baro.valid &&
        baro.sample.pressure_pa >= 30000U && baro.sample.pressure_pa <= 110000U &&
        (uint32_t)(now_ms - baro.timestamp_ms) <= DRONE_GCS_BARO_STALE_MS;

    if (imu_ok)
    {
        t->roll = imu.imu.roll;
        t->pitch = imu.imu.pitch;
        t->ax = imu.imu.ax * STANDARD_GRAVITY;
        t->ay = imu.imu.ay * STANDARD_GRAVITY;
        t->az = imu.imu.az * STANDARD_GRAVITY;
        t->gx = imu.imu.gx;
        t->gy = imu.imu.gy;
        t->gz = imu.imu.gz;
    }
    if (baro_ok)
    {
        t->pressure = (float)baro.sample.pressure_pa;
        t->temperature = (float)baro.sample.temperature_centi_c / 100.0f;
        if (reference_pressure_pa == 0.0f)
            reference_pressure_pa = t->pressure;
        /* Standard barometric approximation; local pressure is our zero datum.
         * https://github.com/adafruit/Adafruit_BMP280_Library (readAltitude). */
        t->altitude = 44330.0f * (1.0f - powf(t->pressure / reference_pressure_pa, 0.1903f));
    }
    *imu_health = imu_ok ? GCS_HEALTH_OK : GCS_HEALTH_FAULT;
    *baro_health = baro_ok ? GCS_HEALTH_OK : GCS_HEALTH_FAULT;
}
