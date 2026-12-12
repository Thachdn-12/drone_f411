#include "task_list.h"

/* Priorities: MOTOR (output failsafe) > GCS (protocol, E-stop, heartbeat)
 * > IMU (10 ms) > BARO (1 s). Idle is 0. Stack sizes are starting points:
 * measure uxTaskGetStackHighWaterMark() on the board under load and errors.
 * GCS needs >= 4 KiB: emit()/status() frames alone use ~2 KiB at -O0. */
const TaskParameters_t task_list[DR_TASK_LIST_LEN] = {
    [DR_TASK_MOTOR_ID] = {
        .pcName       = "MOTOR",
        .pvTaskCode   = dr_task_motor_entry,
        .usStackDepth = 256,
        .pvParameters = NULL,
        .uxPriority   = 5,
    },
    [DR_TASK_IMU_ID] = {
        .pcName       = "IMU",
        .pvTaskCode   = dr_task_imu_entry,
        .usStackDepth = 512,
        .pvParameters = NULL,
        .uxPriority   = 3,
    },
    [DR_TASK_BARO_ID] = {
        .pcName       = "BARO",
        .pvTaskCode   = dr_task_baro_entry,
        .usStackDepth = 256,
        .pvParameters = NULL,
        .uxPriority   = 2,
    },
    /* Also the console logger when DRONE_GCS_ENABLED is 0. */
    [DR_TASK_GCS_ID] = {
        .pcName       = "GCS",
        .pvTaskCode   = dr_task_gcs_entry,
        .usStackDepth = 1024,
        .pvParameters = NULL,
        .uxPriority   = 4,
    },
};

static TaskHandle_t task_handles[DR_TASK_LIST_LEN];

BaseType_t task_list_create_all(void)
{
    for (unsigned int id = 0; id < DR_TASK_LIST_LEN; ++id)
    {
        const TaskParameters_t *task = &task_list[id];
        if (task->pvTaskCode == NULL)
            continue;
        if (xTaskCreate(task->pvTaskCode, task->pcName, task->usStackDepth,
                        task->pvParameters, task->uxPriority,
                        &task_handles[id]) != pdPASS)
            return pdFAIL;
    }
    return pdPASS;
}

TaskHandle_t task_list_handle(unsigned int id)
{
    return id < DR_TASK_LIST_LEN ? task_handles[id] : NULL;
}
