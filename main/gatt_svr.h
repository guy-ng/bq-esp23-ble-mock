#ifndef GATT_SVR_H
#define GATT_SVR_H

#include <stdint.h>
#include <stddef.h>

int gatt_svr_init(void);

// Notification/indication helpers
int gatt_send_notify(uint16_t attr_handle, const uint8_t *data, size_t len);
int gatt_send_indicate(uint16_t attr_handle, const uint8_t *data, size_t len);

// Characteristic handle getters (for notification/indication)
uint16_t gatt_get_handle_battery_level(void);
uint16_t gatt_get_handle_terminal_tx(void);
uint16_t gatt_get_handle_terminal_status(void);
uint16_t gatt_get_handle_control_command(void);
uint16_t gatt_get_handle_control_status(void);
uint16_t gatt_get_handle_extract_command(void);
uint16_t gatt_get_handle_extract_status(void);
uint16_t gatt_get_handle_sync_control(void);
uint16_t gatt_get_handle_sync_status(void);
uint16_t gatt_get_handle_sound_control(void);

// Notification helpers for Phase 5 background tasks
int gatt_notify_battery_level(void);
int gatt_notify_mock_event(void);

#endif
