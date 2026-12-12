#ifndef APP_CHANNELS_H
#define APP_CHANNELS_H

#include <stdbool.h>
#include "app_messages.h"

/* Latest-value mailboxes between tasks. Each publish copies the whole
 * snapshot atomically (single-slot FreeRTOS queue, overwrite on publish), so
 * a reader never sees half of an old sample and half of a new one.
 *
 * Call app_channels_init() once before the scheduler starts. Publish/read are
 * task-context only (not ISR) and never block.
 */
bool app_channels_init(void);

void app_channels_publish_imu(const imu_snapshot_t *snapshot);
/* false (output untouched) until the first publish. */
bool app_channels_read_imu(imu_snapshot_t *snapshot);

void app_channels_publish_baro(const baro_snapshot_t *snapshot);
bool app_channels_read_baro(baro_snapshot_t *snapshot);

#endif
