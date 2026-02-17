#ifndef GATT_HELPERS_H
#define GATT_HELPERS_H

#include <stdint.h>
#include <stddef.h>
#include "host/ble_gatt.h"

// UUID extraction utility
uint16_t bq_uuid16_from_chr(const struct ble_gatt_access_ctxt *ctxt);

// Logging helpers
void log_read_response(const char *chr_name, uint16_t uuid_short,
                       const uint8_t *data, size_t len);
void log_write_request(const char *chr_name, uint16_t uuid_short,
                        const uint8_t *data, size_t len);
void log_notify_data(const char *chr_name, uint16_t uuid_short,
                     const uint8_t *data, size_t len);

// Read/write data helper
int gatt_read_data(struct ble_gatt_access_ctxt *ctxt,
                   const uint8_t *data, size_t len,
                   const char *chr_name, uint16_t uuid_short);

// Handle registry struct
typedef struct {
    // Battery
    uint16_t battery_level;
    // OTA
    uint16_t ota_fw_receive;
    uint16_t ota_command;
    // Terminal
    uint16_t terminal_tx;
    uint16_t terminal_status;
    // Sensors
    uint16_t sensor_status;
    uint16_t temperature;
    uint16_t humidity;
    uint16_t motor_status;
    uint16_t lid_status;
    uint16_t pill_detection;
    // Control
    uint16_t control_command;
    uint16_t control_status;
    uint16_t position;
    // Extract
    uint16_t extract_command;
    uint16_t extract_status;
    // Sub Drive
    uint16_t sub_drive_info;
    uint16_t sub_drive_status;
    uint16_t pill_count;
    // Notifications
    uint16_t notification;
    uint16_t alert_status;
    // Sync
    uint16_t sync_control;
    uint16_t sync_data;
    uint16_t sync_status;
    // Sound
    uint16_t sound_control;
} gatt_handles_t;

extern gatt_handles_t g_handles;

#endif // GATT_HELPERS_H
