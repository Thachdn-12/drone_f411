#ifndef APP_TASKS_TASK_IMU_H
#define APP_TASKS_TASK_IMU_H

#include <stdbool.h>
#include <stdint.h>

/* Boot only (before the scheduler; uses delay_ms): initializes the MPU6050.
 * Returns false if the sensor is missing; the task then publishes nothing and
 * telemetry reports the IMU as faulted. Reset the board to retry. */
bool task_imu_init(void);

/* IMU task: sole owner of I2C1/MPU6050. Every DRONE_IMU_PERIOD_MS it reads one
 * sample, runs attitude_update() and publishes an imu_snapshot_t. */
void dr_task_imu_entry(void *pvParameters);

/* Debug counters (readable from GDB or a future diagnostics task). */
uint32_t task_imu_error_count(void);

#endif
