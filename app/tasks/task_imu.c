#include "task_imu.h"

#include "FreeRTOS.h"
#include "task.h"
#include "mpu6050.h"
#include "systick.h"
#include "drone_config.h"
#include "app_channels.h"
#include "attitude.h"

/* =========================================================
 * Local State (owned by the IMU task after boot)
 * ========================================================= */

static bool available;
static volatile uint32_t read_errors;
static volatile uint32_t invalid_samples;

/* =========================================================
 * Init
 * ========================================================= */

bool task_imu_init(void)
{
    read_errors = 0;
    invalid_samples = 0;
    available = mpu6050_init() == 0;
    return available;
}

uint32_t task_imu_error_count(void)
{
    return read_errors + invalid_samples;
}

/* =========================================================
 * Task
 * ========================================================= */

void dr_task_imu_entry(void *pvParameters)
{
    (void)pvParameters;

    if (!available)
    {
        /* Nothing is published: telemetry reports the IMU as faulted. */
        for (;;)
            vTaskDelay(pdMS_TO_TICKS(1000U));
    }

    imu_snapshot_t snapshot = {0};
    const TickType_t period = pdMS_TO_TICKS(DRONE_IMU_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    for (;;)
    {
        /* Missed releases are skipped, not replayed back-to-back. */
        if (xTaskDelayUntil(&last_wake, period) == pdFALSE)
            last_wake = xTaskGetTickCount();

        mpu6050_raw_t raw;
        imu_state_t state;
        bool ok = false;
        if (mpu6050_read_raw(&raw) != 0)
            ++read_errors;
        else if (!attitude_update(&raw, &state))
            ++invalid_samples;
        else
            ok = true;

        /* On failure keep the last good data but mark it invalid. */
        if (ok)
        {
            snapshot.imu = state;
            snapshot.timestamp_ms = systick_get_tick();
        }
        snapshot.valid = ok;
        app_channels_publish_imu(&snapshot);
    }
}
