#ifndef GATT_SVR_H
#define GATT_SVR_H

#include <stdint.h>
#include <stddef.h>
#include "gatt_helpers.h"

int gatt_svr_init(void);

// Notification/indication helpers
int gatt_send_notify(uint16_t attr_handle, const uint8_t *data, size_t len);
int gatt_send_indicate(uint16_t attr_handle, const uint8_t *data, size_t len);

// Handle registry getter
const gatt_handles_t *gatt_get_handles(void);

// Notification helpers
int gatt_notify_battery_level(void);
int gatt_notify_mock_event(void);

// Sensor notification helpers
int gatt_notify_sensor_status(const uint8_t *data, size_t len);
int gatt_notify_temperature(int16_t temp_celsius_x100);
int gatt_notify_humidity(uint16_t humidity_x100);
int gatt_notify_motor_status(uint8_t current_pos, uint8_t target_pos,
                              uint8_t state, uint8_t error);
int gatt_notify_lid_status(uint8_t is_open);
int gatt_notify_pill_detection(uint16_t presence_bitmap);

// Sync notification helper
int gatt_notify_sync_status(uint8_t state, uint16_t pending, uint16_t synced, uint8_t progress);

#endif
