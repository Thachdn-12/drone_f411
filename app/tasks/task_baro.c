#include "task_baro.h"

#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "systick.h"
#include "drone_config.h"
#include "app_channels.h"

static bool active;
static volatile uint32_t read_errors;

bmp280_status_t task_baro_init(void)
{
    bmp280_status_t status = bmp280_init();
    active = status == BMP280_OK;
    read_errors = 0;
    return status;
}

uint32_t task_baro_error_count(void)
{
    return read_errors;
}

void dr_task_baro_entry(void *pvParameters)
{
    (void)pvParameters;

    if (!active)
    {
        for (;;)
            vTaskDelay(pdMS_TO_TICKS(1000U));
    }

    baro_snapshot_t snapshot = {0};
    const TickType_t period = pdMS_TO_TICKS(DRONE_BARO_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    for (;;)
    {
        if (xTaskDelayUntil(&last_wake, period) == pdFALSE)
            last_wake = xTaskGetTickCount();

        bmp280_sample_t sample;
        bool ok = bmp280_read(&sample) == BMP280_OK;
        if (ok)
        {
            snapshot.sample = sample;
            snapshot.timestamp_ms = systick_get_tick();
        }
        else
        {
            ++read_errors;
        }
        snapshot.valid = ok;
        app_channels_publish_baro(&snapshot);
    }
}
