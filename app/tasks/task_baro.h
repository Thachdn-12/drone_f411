#ifndef APP_TASKS_TASK_BARO_H
#define APP_TASKS_TASK_BARO_H

#include <stdint.h>
#include "bmp280.h"

/* Boot only (before the scheduler; needs spi1_init() and a running SysTick).
 * A failure leaves the task idle; telemetry reports the barometer as faulted.
 * Reset the board after fixing wiring to retry. */
bmp280_status_t task_baro_init(void);

/* Barometer task: sole owner of SPI1/BMP280. Every DRONE_BARO_PERIOD_MS it
 * reads one compensated sample and publishes a baro_snapshot_t. */
void dr_task_baro_entry(void *pvParameters);

uint32_t task_baro_error_count(void);

#endif
