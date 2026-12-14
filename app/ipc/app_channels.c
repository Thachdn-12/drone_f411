#include "app_channels.h"

#include "FreeRTOS.h"
#include "queue.h"

static QueueHandle_t imu_mailbox;
static QueueHandle_t baro_mailbox;

bool app_channels_init(void)
{
    imu_mailbox = xQueueCreate(1, sizeof(imu_snapshot_t));
    baro_mailbox = xQueueCreate(1, sizeof(baro_snapshot_t));
    return imu_mailbox != NULL && baro_mailbox != NULL;
}

void app_channels_publish_imu(const imu_snapshot_t *snapshot)
{
    if (snapshot != NULL)
        (void)xQueueOverwrite(imu_mailbox, snapshot);
}

bool app_channels_read_imu(imu_snapshot_t *snapshot)
{
    return snapshot != NULL && xQueuePeek(imu_mailbox, snapshot, 0) == pdPASS;
}

void app_channels_publish_baro(const baro_snapshot_t *snapshot)
{
    if (snapshot != NULL)
        (void)xQueueOverwrite(baro_mailbox, snapshot);
}

bool app_channels_read_baro(baro_snapshot_t *snapshot)
{
    return snapshot != NULL && xQueuePeek(baro_mailbox, snapshot, 0) == pdPASS;
}
