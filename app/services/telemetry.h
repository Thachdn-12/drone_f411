#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include "gcs_link.h"

/* Resets the relative-altitude reference (next valid pressure becomes 0 m). */
void telemetry_init(void);

/* Builds one GCS telemetry frame from the latest IMU/barometer snapshots.
 * A sensor is OK only if its snapshot is valid and younger than its
 * DRONE_GCS_*_STALE_MS limit; otherwise its fields are NAN (JSON null) and
 * its health is FAULT. Yaw is always NAN (no magnetometer/fusion yet).
 * Single caller (GCS task): keeps the altitude reference internally. */
void telemetry_build(uint32_t now_ms, gcs_telemetry_t *t,
                     gcs_health_t *imu_health, gcs_health_t *baro_health);

#endif
