#include "task_gcs.h"
#include "gcs_link.h"
#include "drone_config.h"
#include "board_config.h"
#include "systick.h"
#include "uart.h"
#include "motor_service.h"
#include "telemetry.h"

static uint32_t last_poll, last_telemetry;
static uart_stats_t previous_stats;
static bool tx_failed;

bool gcs_physical_bench_enable(void)
{
    return gpio_read(BOARD_BENCH_PORT, BOARD_BENCH_PIN) == 0U;
}

bool gcs_esc_write_us(uint8_t index, uint16_t pulse_us)
{
    /* Recheck the physical gate at every write, including ramp updates. */
    return index < 4U && gcs_physical_bench_enable() &&
           motor_service_write_us(index, pulse_us);
}

bool gcs_esc_disable_outputs(void) { return motor_service_disable_all(); }

void gcs_uart_send(const char *data, size_t length)
{
    /* uart_write copies the complete frame or rejects it; never send a prefix. */
    if (length > UINT32_MAX || uart_write((const uint8_t *)data, (uint32_t)length) != UART_OK)
        tx_failed = true;
}

static void publish(uint32_t now)
{
    gcs_telemetry_t t;
    gcs_health_t imu, baro;
    telemetry_build(now, &t, &imu, &baro);
    gcs_set_sensor_health(imu, baro, GCS_CAL_NEEDED);
    gcs_publish_telemetry(&t);
}

void task_gcs_init(void)
{
    gpio_clock_enable(BOARD_BENCH_PORT);
    gpio_pull(BOARD_BENCH_PORT, BOARD_BENCH_PIN, GPIO_PULL_UP);
    gpio_mode(BOARD_BENCH_PORT, BOARD_BENCH_PIN, GPIO_INPUT);
    tx_failed = false;
    telemetry_init();
    uart_get_stats(&previous_stats);
    last_poll = last_telemetry = systick_get_tick();
    gcs_init(last_poll);
    (void)gcs_configure_esc(DRONE_GCS_ESC_MIN_US, DRONE_GCS_ESC_MAX_US, DRONE_GCS_ESC_RAMP);
}

void task_gcs_run(void)
{
    uint32_t now = systick_get_tick();
    uart_stats_t stats;
    uart_get_stats(&stats);
    if (tx_failed || stats.rx_dropped != previous_stats.rx_dropped ||
        stats.rx_errors != previous_stats.rx_errors ||
        stats.tx_dma_errors != previous_stats.tx_dma_errors)
    {
        gcs_transport_fault();
        tx_failed = false;
    }
    previous_stats = stats;
    /* The motor task gated outputs because this task stalled: drop the
     * session so the GCS must reconnect and re-arm explicitly. */
    if (motor_service_watchdog_tripped())
        gcs_transport_fault();
    /* Safety poll before parsing: an overdue heartbeat cannot be revived first. */
    gcs_poll(now);
    uint8_t bytes[64];
    uint32_t received = 0;
    uart_status_t result = uart_read(bytes, sizeof bytes, &received);
    if (result == UART_OK)
        for (uint32_t i = 0; i < received; ++i)
        {
            gcs_rx_byte(bytes[i], systick_get_tick());
            if (tx_failed) break;
        }
    else if (result != UART_ERR_WOULD_BLOCK) tx_failed = true;
    now = systick_get_tick();
    if ((uint32_t)(now - last_poll) >= DRONE_GCS_POLL_MS)
    { last_poll = now; gcs_poll(now); }
    if ((uint32_t)(now - last_telemetry) >= DRONE_GCS_TELEMETRY_MS)
    { last_telemetry = now; publish(now); }
    if (tx_failed) { gcs_transport_fault(); tx_failed = false; }
}
