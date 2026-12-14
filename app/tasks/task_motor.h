#ifndef APP_TASKS_TASK_MOTOR_H
#define APP_TASKS_TASK_MOTOR_H

/* Motor task: highest-priority application task. Every DRONE_MOTOR_PERIOD_MS
 * it enforces the output watchdog (motor_service_check_watchdog), so PWM is
 * gated off if the GCS task stalls while outputs are enabled.
 * PID/mixer are not implemented yet; this task never enables outputs itself. */
void dr_task_motor_entry(void *pvParameters);

#endif
