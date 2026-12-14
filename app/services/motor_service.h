#ifndef MOTOR_SERVICE_H
#define MOTOR_SERVICE_H

#include <stdbool.h>
#include <stdint.h>

/* Sole owner of TIM1/PWM once the application runs: nothing else may call
 * pwm_write_us()/pwm_disable_outputs() except the fatal/fault path.
 * Every call is a short FreeRTOS critical section (register writes only), so
 * the GCS and motor tasks can both use it. Not callable from ISRs.
 *
 * Output watchdog: the command owner (GCS task) calls motor_service_kick()
 * every cycle. If outputs are enabled and no kick arrives for timeout_ms, the
 * motor task's motor_service_check_watchdog() gates all outputs off and
 * latches a fault. While latched every write fails, so the command owner
 * sees a driver failure and must stop/disarm; a confirmed
 * motor_service_disable_all() clears the latch (a new ARM is still needed).
 */

/* After pwm_init(), before the scheduler. Outputs stay off. */
void motor_service_init(void);

/* index 0..3 maps to PWM CH1..CH4. True only when the PWM driver applied it. */
bool motor_service_write_us(uint8_t index, uint16_t pulse_us);

/* Gates every channel off. True when the driver confirms outputs are off. */
bool motor_service_disable_all(void);

bool motor_service_outputs_active(void);
bool motor_service_watchdog_tripped(void);

void motor_service_kick(uint32_t now_ms);

/* Returns true if this call tripped the watchdog. */
bool motor_service_check_watchdog(uint32_t now_ms, uint32_t timeout_ms);

#endif
