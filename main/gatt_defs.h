#ifndef GATT_DEFS_H
#define GATT_DEFS_H

#include "host/ble_uuid.h"

// Helper macro: Declare 128-bit UUID from 16-bit short code in the BQ base
// Base: 0000XXXX-0000-1000-8000-00805f9b34fb
// LE bytes: fb 34 9b 5f 80 00 00 80 00 10 00 00 LL HH 00 00
// where LLHH is the short_id in little-endian
#define BQ_UUID128_DECLARE(short_id) \
    BLE_UUID128_DECLARE( \
        0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80, \
        0x00, 0x10, 0x00, 0x00, \
        (uint8_t)((short_id) & 0xff), (uint8_t)(((short_id) >> 8) & 0xff), \
        0x00, 0x00)

// =============================================================================
// STANDARD 16-BIT SERVICE UUIDs
// =============================================================================

#define SVC_UUID_DIS        0x180A  // Device Information Service
#define SVC_UUID_BATTERY    0x180F  // Battery Service

// =============================================================================
// CUSTOM 128-BIT SERVICE UUIDs (BQ Protocol Base)
// =============================================================================

#define SVC_UUID_OTA            0x8018  // BLE OTA Service
#define SVC_UUID_TIME_SYNC      0x1802  // Time Sync Service
#define SVC_UUID_TERMINAL       0x1803  // Terminal Command Service
#define SVC_UUID_SENSORS        0x1804  // Device Sensors Service
#define SVC_UUID_CONTROL        0x1805  // Device Control Service
#define SVC_UUID_EXTRACT        0x1806  // Extract Pill Service
#define SVC_UUID_SUB_DRIVE      0x1807  // Sub Drive Service
#define SVC_UUID_NOTIF          0x1808  // Notifications Service
#define SVC_UUID_OFFLINE_SYNC   0x1809  // Offline Sync Service
#define SVC_UUID_SOUND          0x180B  // Sound File Service

// =============================================================================
// STANDARD 16-BIT CHARACTERISTIC UUIDs (Device Information Service)
// =============================================================================

#define CHR_UUID_MODEL_NUMBER   0x2A24  // Model Number String
#define CHR_UUID_SERIAL_NUMBER  0x2A25  // Serial Number String
#define CHR_UUID_FW_REVISION    0x2A26  // Firmware Revision String
#define CHR_UUID_HW_REVISION    0x2A27  // Hardware Revision String
#define CHR_UUID_MANUFACTURER   0x2A29  // Manufacturer Name String

// =============================================================================
// STANDARD 16-BIT CHARACTERISTIC UUID (Battery Service)
// =============================================================================

#define CHR_UUID_BATTERY_LEVEL  0x2A19  // Battery Level

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (OTA Service)
// =============================================================================

#define CHR_UUID_OTA_FW_RECEIVE 0x8020  // Firmware Receive
#define CHR_UUID_OTA_COMMAND    0x8022  // OTA Command

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Time Sync Service)
// =============================================================================

#define CHR_UUID_CURRENT_TIME   0x2C01  // Current Time
#define CHR_UUID_TIME_ZONE      0x2C02  // Time Zone
#define CHR_UUID_DST_OFFSET     0x2C03  // DST Offset
#define CHR_UUID_LAST_SYNC      0x2C04  // Last Sync Time

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Terminal Command Service)
// =============================================================================

#define CHR_UUID_TERMINAL_TX    0x2D01  // Terminal TX (Device->App)
#define CHR_UUID_TERMINAL_RX    0x2D02  // Terminal RX (App->Device)
#define CHR_UUID_TERMINAL_STATUS 0x2D03 // Command Status

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Device Sensors Service)
// =============================================================================

#define CHR_UUID_SENSOR_STATUS  0x2E01  // Sensor Status
#define CHR_UUID_TEMPERATURE    0x2E02  // Temperature
#define CHR_UUID_HUMIDITY       0x2E03  // Humidity
#define CHR_UUID_MOTOR_STATUS   0x2E04  // Motor Status
#define CHR_UUID_LID_STATUS     0x2E05  // Lid Status
#define CHR_UUID_PILL_DETECTION 0x2E06  // Pill Detection

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Device Control Service)
// =============================================================================

#define CHR_UUID_CONTROL_COMMAND 0x2F01 // Control Command
#define CHR_UUID_CONTROL_STATUS  0x2F02 // Control Status
#define CHR_UUID_POSITION        0x2F03 // Position

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Extract Pill Service)
// =============================================================================

#define CHR_UUID_EXTRACT_COMMAND 0x3001 // Extract Command
#define CHR_UUID_EXTRACT_STATUS  0x3002 // Extract Status
#define CHR_UUID_EXTRACT_HISTORY 0x3003 // Extract History
#define CHR_UUID_SCHEDULE        0x3004 // Schedule

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Sub Drive Service)
// =============================================================================

#define CHR_UUID_SUB_DRIVE_INFO  0x3101 // Sub Drive Info
#define CHR_UUID_SUB_DRIVE_STATUS 0x3102 // Sub Drive Status
#define CHR_UUID_PILL_COUNT      0x3103 // Pill Count
#define CHR_UUID_MEDICATION_INFO 0x3104 // Medication Info

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Notifications Service)
// =============================================================================

#define CHR_UUID_NOTIFICATION        0x3201 // Notification
#define CHR_UUID_NOTIFICATION_CONFIG 0x3202 // Notification Config
#define CHR_UUID_ALERT_STATUS        0x3203 // Alert Status
#define CHR_UUID_ACKNOWLEDGE         0x3204 // Acknowledge

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Offline Sync Service)
// =============================================================================

#define CHR_UUID_SYNC_CONTROL   0x3301  // Sync Control
#define CHR_UUID_SYNC_DATA      0x3302  // Sync Data
#define CHR_UUID_SYNC_STATUS    0x3303  // Sync Status
#define CHR_UUID_LAST_SYNC_TIME 0x3304  // Last Sync Time

// =============================================================================
// CUSTOM 128-BIT CHARACTERISTIC UUIDs (Sound File Service)
// =============================================================================

#define CHR_UUID_SOUND_CONTROL  0x3401  // Sound Control
#define CHR_UUID_SOUND_UPLOAD   0x3402  // Sound Upload
#define CHR_UUID_SOUND_LIST     0x3403  // Sound List
#define CHR_UUID_SOUND_CONFIG   0x3404  // Sound Config
#define CHR_UUID_VOLUME         0x3405  // Volume

#endif // GATT_DEFS_H
