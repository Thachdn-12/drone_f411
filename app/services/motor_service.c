#include "motor_service.h"

#include "FreeRTOS.h"
#include "task.h"
#include "pwm.h"

#define MOTOR_COUNT 4U

static bool outputs_active;
static bool watchdog_tripped;
static uint32_t last_kick_ms;

void motor_service_init(void)
{
    outputs_active = false;
    watchdog_tripped = false;
    last_kick_ms = 0;
    (void)pwm_disable_outputs();
}

bool motor_service_write_us(uint8_t index, uint16_t pulse_us)
{
    if (index >= MOTOR_COUNT)
        return false;

    bool ok = false;
    taskENTER_CRITICAL();
    if (!watchdog_tripped)
    {
        ok = pwm_write_us((uint8_t)(index + PWM_CH1), pulse_us);
        /* A failed write may still have enabled the channel; assume active. */
        outputs_active = true;
    }
    taskEXIT_CRITICAL();
    return ok;
}

bool motor_service_disable_all(void)
{
    taskENTER_CRITICAL();
    bool ok = pwm_disable_outputs();
    if (ok)
    {
        outputs_active = false;
        watchdog_tripped = false;
    }
    taskEXIT_CRITICAL();
    return ok;
}

bool motor_service_outputs_active(void)
{
    return outputs_active;
}

bool motor_service_watchdog_tripped(void)
{
    return watchdog_tripped;
}

void motor_service_kick(uint32_t now_ms)
{
    taskENTER_CRITICAL();
    last_kick_ms = now_ms;
    taskEXIT_CRITICAL();
}

bool motor_service_check_watchdog(uint32_t now_ms, uint32_t timeout_ms)
{
    bool tripped = false;
    taskENTER_CRITICAL();
    if (outputs_active && !watchdog_tripped &&
        (uint32_t)(now_ms - last_kick_ms) > timeout_ms)
    {
        /* Latch even if the disable is not confirmed: writes stay blocked. */
        watchdog_tripped = true;
        if (pwm_disable_outputs())
            outputs_active = false;
        tripped = true;
    }
    taskEXIT_CRITICAL();
    return tripped;
}
