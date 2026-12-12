#ifndef APP_TASKS_TASK_GCS_H
#define APP_TASKS_TASK_GCS_H

/* GCS task: the only USART2 user once the scheduler runs (RX consumer and TX
 * producer), so no other task may log. With DRONE_GCS_ENABLED it runs the GCS
 * v2 protocol every DRONE_GCS_PERIOD_MS and kicks the motor watchdog; with
 * GCS disabled it prints the console roll/pitch and BMP280 logs instead. */
void dr_task_gcs_entry(void *pvParameters);

#endif
