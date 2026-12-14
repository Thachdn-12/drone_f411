#ifndef TASK_GCS_H
#define TASK_GCS_H
/* GCS protocol logic, run only by the GCS task (sole USART2 owner after the
 * scheduler starts). Motor writes go through motor_service. */
void task_gcs_init(void);
void task_gcs_run(void);
#endif
