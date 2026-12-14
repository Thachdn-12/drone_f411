#include "FreeRTOS.h"
#include "task.h"
#include "uart.h"
#include "pwm.h"
#include "system.h"
#include "task_list.h"
#include "app_channels.h"

_Static_assert(configCPU_CLOCK_HZ == SYSTEM_CORE_CLOCK_HZ,
               "FreeRTOS SysTick reload must use the real core clock");
_Static_assert(configTICK_RATE_HZ == 1000, "Task periods assume a 1 ms tick");

/* System handler priority register 3: PendSV [23:16], SysTick [31:24]. */
#define SCB_SHPR3 (*(volatile uint32_t *)0xE000ED20UL)

/* Defined in the FreeRTOS ARM_CM4F port. */
extern void xPortSysTickHandler(void);

/* =========================================================
 * Fatal Error Path
 * ========================================================= */

/* Inspect from GDB after a halt: where the failure was detected. */
volatile const char *g_fatal_file;
volatile int g_fatal_line;

void app_fatal_error(const char *file, int line)
{
    /* No UART, mutexes or delays: just make the outputs safe and stop. */
    __asm volatile ("cpsid i" ::: "memory");
    (void)pwm_disable_outputs();
    g_fatal_file = file;
    g_fatal_line = line;
    for (;;)
    {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void)task;
    app_fatal_error(task_name, -1);
}

void vApplicationMallocFailedHook(void)
{
    app_fatal_error("malloc", -2);
}

/* =========================================================
 * Kernel Tick
 * ========================================================= */

/* Overrides the weak hook in drivers/systick: the driver millisecond counter
 * keeps running for timeouts/GCS, and the kernel gets its tick once started. */
void systick_os_tick_hook(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
        xPortSysTickHandler();
}

/* =========================================================
 * App Run
 * ========================================================= */

void drone_app_run(void)
{
    /* Last boot message: once kernel objects exist, interrupts stay masked
     * until the scheduler starts, so the UART drains only after that. */
    uart_printf("Starting FreeRTOS scheduler\r\n");

    /* SysTick resets to priority 0, which BASEPRI cannot mask. Give it the
     * kernel priority now (the port would do so only inside
     * xPortStartScheduler) so no tick reaches the kernel between
     * xSchedulerRunning=pdTRUE and the first task start. */
    SCB_SHPR3 = (SCB_SHPR3 & 0x00FFFFFFUL) |
                ((uint32_t)configKERNEL_INTERRUPT_PRIORITY << 24);

    if (!app_channels_init())
        app_fatal_error(__FILE__, __LINE__);
    if (task_list_create_all() != pdPASS)
        app_fatal_error(__FILE__, __LINE__);

    vTaskStartScheduler();

    /* Only reached if the idle task could not be created. */
    app_fatal_error(__FILE__, __LINE__);
}
