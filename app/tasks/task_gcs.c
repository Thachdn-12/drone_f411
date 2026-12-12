#include "task_gcs.h"

#include "FreeRTOS.h"
#include "task.h"
#include "drone_config.h"
#include "systick.h"

#if DRONE_GCS_ENABLED
#include "gcs/task_gcs.h"
#include "motor_service.h"
#else
#include "uart.h"
#include "app_channels.h"
#endif

#if DRONE_GCS_ENABLED

void dr_task_gcs_entry(void *pvParameters)
{
    (void)pvParameters;

    task_gcs_init();
    const TickType_t period = pdMS_TO_TICKS(DRONE_GCS_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    for (;;)
    {
        /* Proves to the motor task that the command owner is still running. */
        motor_service_kick(systick_get_tick());
        /* Each run drains up to 64 RX bytes; at 1 ms that is well above the
         * 11.5 bytes/ms of 115200 baud, so the 255-byte RX ring cannot fill. */
        task_gcs_run();

        if (xTaskDelayUntil(&last_wake, period) == pdFALSE)
            last_wake = xTaskGetTickCount();
    }
}

#else /* Console mode */

void dr_task_gcs_entry(void *pvParameters)
{
    (void)pvParameters;

    const TickType_t period = pdMS_TO_TICKS(DRONE_LOG_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t last_baro_ms = 0;
    bool baro_was_valid = true;

    for (;;)
    {
        if (xTaskDelayUntil(&last_wake, period) == pdFALSE)
            last_wake = xTaskGetTickCount();

        imu_snapshot_t imu;
        if (app_channels_read_imu(&imu) && imu.valid)
            uart_printf("R=%d P=%d\r\n", (int)imu.imu.roll, (int)imu.imu.pitch);

        baro_snapshot_t baro;
        if (app_channels_read_baro(&baro))
        {
            if (baro.valid && baro.timestamp_ms != last_baro_ms)
            {
                last_baro_ms = baro.timestamp_ms;
                uart_printf("BMP280: T_centiC=%d P_Pa=%u\r\n",
                            (int)baro.sample.temperature_centi_c,
                            (unsigned int)baro.sample.pressure_pa);
            }
            else if (!baro.valid && baro_was_valid)
            {
                uart_printf("BMP280: read failed\r\n");
            }
            baro_was_valid = baro.valid;
        }
    }
}

#endif
