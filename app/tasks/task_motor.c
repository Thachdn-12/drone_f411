#include "task_motor.h"

#include "FreeRTOS.h"
#include "task.h"
#include "drone_config.h"
#include "systick.h"
#include "motor_service.h"

static volatile uint32_t watchdog_trips;

void dr_task_motor_entry(void *pvParameters)
{
    (void)pvParameters;

    const TickType_t period = pdMS_TO_TICKS(DRONE_MOTOR_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    for (;;)
    {
        if (xTaskDelayUntil(&last_wake, period) == pdFALSE)
            last_wake = xTaskGetTickCount();

        /* No UART here (GCS owns it); the GCS task reports the trip by
         * dropping its session. The counter is visible from GDB. */
        if (motor_service_check_watchdog(systick_get_tick(), DRONE_MOTOR_WATCHDOG_MS))
            ++watchdog_trips;
    }
}
