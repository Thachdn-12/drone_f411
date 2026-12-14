#ifndef TASK_LIST_H
#define TASK_LIST_H

#include "FreeRTOS.h"
#include "task.h"
#include "tasks/task_baro.h"
#include "tasks/task_gcs.h"
#include "tasks/task_motor.h"
#include "tasks/task_imu.h"

enum {
    /* SYSTEM TASKS */
    /* APPLICATION TASKS */
    DR_TASK_IMU_ID,
    DR_TASK_BARO_ID,
    DR_TASK_MOTOR_ID,
    DR_TASK_GCS_ID,

    /* EOT task ID */
    DR_TASK_LIST_LEN,
};

/* Stack depth is in words (4 bytes). Only pvTaskCode, pcName, usStackDepth,
 * pvParameters and uxPriority are used (no MPU regions). */
extern const TaskParameters_t task_list[DR_TASK_LIST_LEN];

/* Creates every task in task_list. Call after the sensors and channels are
 * initialized and before vTaskStartScheduler(). Note: from the first kernel
 * object creation until the scheduler starts, interrupts up to the syscall
 * priority stay masked, so delay_ms() must not be used after this call. */
BaseType_t task_list_create_all(void);

/* NULL if the task was not created. Useful for uxTaskGetStackHighWaterMark(). */
TaskHandle_t task_list_handle(unsigned int id);

#endif
