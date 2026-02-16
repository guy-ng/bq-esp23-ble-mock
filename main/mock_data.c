#include "mock_data.h"
#include <string.h>
#include <time.h>
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "MOCK_DATA";

// =============================================================================
// Device Information Service (DIS) - Strings
// =============================================================================

const char *mock_data_dis_model_number = "BQ-1000";
const size_t mock_data_dis_model_number_len = 7;

const char *mock_data_dis_serial_number = "MOCK-001";
const size_t mock_data_dis_serial_number_len = 8;

const char *mock_data_dis_fw_revision = "1.0.0";
const size_t mock_data_dis_fw_revision_len = 5;

const char *mock_data_dis_hw_revision = "S3-Rev1";
const size_t mock_data_dis_hw_revision_len = 7;

const char *mock_data_dis_manufacturer = "BQ";
const size_t mock_data_dis_manufacturer_len = 2;

// =============================================================================
// Battery Service
// =============================================================================

uint8_t mock_data_battery_level_value = 75;
uint8_t mock_data_battery_level[1] = { 75 };  // Keep array for API compatibility
const size_t mock_data_battery_level_len = 1;

void mock_data_set_battery_level(uint8_t level) {
    if (level > 100) level = 100;
    mock_data_battery_level_value = level;
    mock_data_battery_level[0] = level;
}

uint8_t mock_data_get_battery_level(void) {
    return mock_data_battery_level_value;
}

// =============================================================================
// Time Sync Service (mutable - Phase 3 writable)
// =============================================================================

uint8_t mock_data_time_current_time[4] = { 0x00, 0x00, 0x00, 0x00 };  // Set in init
uint8_t mock_data_time_zone[1] = { 0x00 };       // UTC+0
uint8_t mock_data_time_dst_offset[1] = { 0x00 };  // No DST
uint8_t mock_data_time_last_sync[4] = { 0x00, 0x00, 0x00, 0x00 };

uint32_t mock_data_get_current_time(void) {
    // Read as little-endian
    return (uint32_t)mock_data_time_current_time[0] |
           ((uint32_t)mock_data_time_current_time[1] << 8) |
           ((uint32_t)mock_data_time_current_time[2] << 16) |
           ((uint32_t)mock_data_time_current_time[3] << 24);
}

// =============================================================================
// Terminal Command Service
// =============================================================================

const uint8_t mock_data_terminal_status[] = { 0x00 };  // 0 = idle
const size_t mock_data_terminal_status_len = 1;

// =============================================================================
// Device Sensors Service
// =============================================================================

const uint8_t mock_data_sensor_status[] = {
    0x3F,  // Byte 0: all OK flags set (Bit0-5: Temp,Hum,Motor,Lid,Pill,Batt all OK)
    0x00,  // Byte 1: no error flags
};
const size_t mock_data_sensor_status_len = 2;

// Temperature: mutable for dynamic drift (initialized in mock_data_init)
static int16_t mock_temperature_value = 2400;  // 24.00 C (middle of 22-26 range)
uint8_t mock_data_temperature[2] = { 0x60, 0x09 };  // 2400 LE
const size_t mock_data_temperature_len = 2;

void mock_data_set_temperature(int16_t temp_x100) {
    mock_temperature_value = temp_x100;
    // Update array bytes (little-endian)
    mock_data_temperature[0] = (uint8_t)(temp_x100 & 0xFF);
    mock_data_temperature[1] = (uint8_t)((temp_x100 >> 8) & 0xFF);
}

int16_t mock_data_get_temperature(void) {
    return mock_temperature_value;
}

// Humidity: mutable for dynamic drift (initialized in mock_data_init)
static uint16_t mock_humidity_value = 5000;  // 50.00% (middle of 40-60 range)
uint8_t mock_data_humidity[2] = { 0x88, 0x13 };  // 5000 LE
const size_t mock_data_humidity_len = 2;

void mock_data_set_humidity(uint16_t humidity_x100) {
    mock_humidity_value = humidity_x100;
    // Update array bytes (little-endian)
    mock_data_humidity[0] = (uint8_t)(humidity_x100 & 0xFF);
    mock_data_humidity[1] = (uint8_t)((humidity_x100 >> 8) & 0xFF);
}

uint16_t mock_data_get_humidity(void) {
    return mock_humidity_value;
}

const uint8_t mock_data_motor_status[] = {
    0x00,  // Byte 0: current_pos = 0 (slot 0)
    0x00,  // Byte 1: target_pos = 0
    0x00,  // Byte 2: state = 0 (Idle)
    0x00,  // Byte 3: error_code = 0 (no error)
};
const size_t mock_data_motor_status_len = 4;

const uint8_t mock_data_lid_status[] = { 0x00 };  // 0 = closed
const size_t mock_data_lid_status_len = 1;

const uint8_t mock_data_pill_detection[] = {
    0xFF, 0x0F,  // 0x0FFF LE = all 12 slots have pills
};
const size_t mock_data_pill_detection_len = 2;

// =============================================================================
// Device Control Service
// =============================================================================

const uint8_t mock_data_control_status[] = {
    0x00,  // Byte 0: device_state = 0 (Idle)
    0x00,  // Byte 1: last_cmd = 0 (none)
    0x00,  // Byte 2: last_result = 0 (success)
    0x00,  // Byte 3: current_pos = 0
};
const size_t mock_data_control_status_len = 4;

const uint8_t mock_data_position[] = { 0x00 };  // slot 0
const size_t mock_data_position_len = 1;

// =============================================================================
// Extract Pill Service
// =============================================================================

const uint8_t mock_data_extract_status[] = {
    0x00,  // Byte 0: state = 0 (Idle)
    0x00,  // Byte 1: current_pos = 0
    0x00,  // Byte 2: target_pos = 0
    0x00,  // Byte 3: error_code = 0
};
const size_t mock_data_extract_status_len = 4;

// Extract History: 10 records x 8 bytes = 80 bytes
// Each record: timestamp_u32 (LE), position, result, 2 reserved
const uint8_t mock_data_extract_history[] = {
    // Record 0: timestamp 1700000000 (2023-11-14 22:13:20), position 0, success
    0x00, 0x29, 0x5C, 0x65,  // timestamp LE
    0x00,                     // position 0
    0x00,                     // result = success
    0x00, 0x00,               // reserved

    // Record 1: +1 hour, position 1, success
    0x10, 0x2D, 0x5C, 0x65,
    0x01,
    0x00,
    0x00, 0x00,

    // Record 2: +1 hour, position 2, success
    0x20, 0x31, 0x5C, 0x65,
    0x02,
    0x00,
    0x00, 0x00,

    // Record 3: +1 hour, position 3, success
    0x30, 0x35, 0x5C, 0x65,
    0x03,
    0x00,
    0x00, 0x00,

    // Record 4: +1 hour, position 4, success
    0x40, 0x39, 0x5C, 0x65,
    0x04,
    0x00,
    0x00, 0x00,

    // Record 5: +1 hour, position 5, success
    0x50, 0x3D, 0x5C, 0x65,
    0x05,
    0x00,
    0x00, 0x00,

    // Record 6: +1 hour, position 6, success
    0x60, 0x41, 0x5C, 0x65,
    0x06,
    0x00,
    0x00, 0x00,

    // Record 7: +1 hour, position 7, FAILURE
    0x70, 0x45, 0x5C, 0x65,
    0x07,
    0x01,  // result = failure
    0x00, 0x00,

    // Record 8: +1 hour, position 8, success
    0x80, 0x49, 0x5C, 0x65,
    0x08,
    0x00,
    0x00, 0x00,

    // Record 9: +1 hour, position 9, success
    0x90, 0x4D, 0x5C, 0x65,
    0x09,
    0x00,
    0x00, 0x00,
};
const size_t mock_data_extract_history_len = 80;

// Schedule: 14 entries x 6 bytes = 84 bytes
// Each entry: day_mask, hour, minute, position, enabled, reserved
uint8_t mock_data_schedule[] = {
    // Entry 0: Daily 08:00 slot 0 (enabled)
    0x7F,  // day_mask = 0x7F (all 7 days)
    0x08,  // hour = 8
    0x00,  // minute = 0
    0x00,  // position = 0
    0x01,  // enabled = true
    0x00,  // reserved

    // Entry 1: Daily 13:00 slot 1 (enabled)
    0x7F, 0x0D, 0x00, 0x01, 0x01, 0x00,

    // Entry 2: Daily 20:00 slot 2 (enabled)
    0x7F, 0x14, 0x00, 0x02, 0x01, 0x00,

    // Entries 3-13: disabled (all zeros)
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
const size_t mock_data_schedule_len = 84;

// =============================================================================
// Sub Drive Service
// =============================================================================

const uint8_t mock_data_sub_drive_info[] = {
    // Bytes 0-15: UUID128 (mock cartridge ID)
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
    0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
    // Bytes 16-19: mfg_date uint32 LE (2024-01-15 = 1705276800)
    0x00, 0x6C, 0xAA, 0x65,
    // Bytes 20-23: exp_date uint32 LE (2025-01-15 = 1736899200)
    0x00, 0xD0, 0x7B, 0x67,
    // Byte 24: total_slots = 12
    0x0C,
    // Byte 25: cartridge_type = 1 (standard)
    0x01,
};
const size_t mock_data_sub_drive_info_len = 26;

const uint8_t mock_data_sub_drive_status[] = {
    0x01,        // Byte 0: status = 1 (Active)
    0x00,        // Byte 1: error = 0
    0x1E, 0x00,  // Bytes 2-3: total_extractions = 30 (LE)
    0x1C, 0x00,  // Bytes 4-5: successful_extractions = 28 (LE)
};
const size_t mock_data_sub_drive_status_len = 6;

const uint8_t mock_data_pill_count[] = {
    0x05, 0x03, 0x04, 0x05, 0x02, 0x05,  // Slots 0-5 pill counts
    0x04, 0x03, 0x05, 0x02, 0x04, 0x03,  // Slots 6-11 pill counts
    0x2D,                                // Byte 12: total = 45
};
const size_t mock_data_pill_count_len = 13;

const uint8_t mock_data_medication_info[] = {
    // Bytes 0-31: name UTF-8 null-padded (32 bytes)
    'A','s','p','i','r','i','n',' ','1','0','0','m','g', 0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    // Bytes 32-47: NDC ASCII null-padded (16 bytes)
    '0','0','0','0','2','-','1','1','0','0','-','0','2', 0,0,0,
    // Bytes 48-51: dosage_u32 mcg LE (100000 mcg = 100mg)
    0xA0, 0x86, 0x01, 0x00,
    // Byte 52: dosage_unit = 1 (mg)
    0x01,
};
const size_t mock_data_medication_info_len = 53;

// =============================================================================
// Notifications Service
// =============================================================================

uint8_t mock_data_notification_config[] = {
    0x1F,  // Byte 0: enabled_bitmap (all 5 notification types enabled)
    0x0F,  // Byte 1: reminder_lead_min = 15
    0x14,  // Byte 2: low_batt_threshold = 20%
    0x16,  // Byte 3: quiet_start = 22 (10 PM)
    0x07,  // Byte 4: quiet_end = 7 (7 AM)
};
const size_t mock_data_notification_config_len = 5;

const uint8_t mock_data_alert_status[] = {
    0x00,              // Byte 0: no active alerts
    0x00, 0x00, 0x00, 0x00,  // Bytes 1-4: timestamp = 0 (no alerts)
};
const size_t mock_data_alert_status_len = 5;

// =============================================================================
// Offline Sync Service
// =============================================================================

const uint8_t mock_data_sync_status[] = {
    0x00,        // Byte 0: state = 0 (Idle)
    0x00, 0x00,  // Bytes 1-2: records_pending = 0 (LE)
    0x00, 0x00,  // Bytes 3-4: records_synced = 0 (LE)
    0x00,        // Byte 5: progress_pct = 0
};
const size_t mock_data_sync_status_len = 6;

uint8_t mock_data_last_sync_time[] = {
    0x00, 0x00, 0x00, 0x00,  // uint32 LE = 0 (never synced)
};
const size_t mock_data_last_sync_time_len = 4;

void mock_data_set_last_sync_time(uint32_t timestamp) {
    // Store as little-endian
    mock_data_last_sync_time[0] = (uint8_t)(timestamp & 0xFF);
    mock_data_last_sync_time[1] = (uint8_t)((timestamp >> 8) & 0xFF);
    mock_data_last_sync_time[2] = (uint8_t)((timestamp >> 16) & 0xFF);
    mock_data_last_sync_time[3] = (uint8_t)((timestamp >> 24) & 0xFF);
}

uint32_t mock_data_get_last_sync_time(void) {
    // Read as little-endian
    return (uint32_t)mock_data_last_sync_time[0] |
           ((uint32_t)mock_data_last_sync_time[1] << 8) |
           ((uint32_t)mock_data_last_sync_time[2] << 16) |
           ((uint32_t)mock_data_last_sync_time[3] << 24);
}

// =============================================================================
// Sound File Service
// =============================================================================

const uint8_t mock_data_sound_list[] = {
    // Entry 0: Reminder chime
    0x01,  // Byte 0: sound_id = 1
    'R','e','m','i','n','d','e','r',' ','C','h','i','m','e', 0, 0,  // Bytes 1-16: name
    0xE8, 0x03,  // Bytes 17-18: duration_ms = 1000 (LE)
    0x01,        // Byte 19: type = 1 (chime)

    // Entry 1: Success tone
    0x02,
    'S','u','c','c','e','s','s',' ','T','o','n','e', 0, 0, 0, 0,
    0xF4, 0x01,  // 500ms
    0x02,        // type = 2 (tone)

    // Entry 2: Error buzz
    0x03,
    'E','r','r','o','r',' ','B','u','z','z', 0, 0, 0, 0, 0, 0,
    0xD0, 0x07,  // 2000ms
    0x03,        // type = 3 (buzz)
};
const size_t mock_data_sound_list_len = 60;

uint8_t mock_data_sound_config[] = {
    0x01,  // Byte 0: reminder_id = 1
    0x02,  // Byte 1: success_id = 2
    0x03,  // Byte 2: error_id = 3
    0x03,  // Byte 3: low_batt_id = 3 (error buzz)
    0x02,  // Byte 4: extraction_id = 2 (success tone)
};
const size_t mock_data_sound_config_len = 5;

uint8_t mock_data_volume[] = {
    0x50,  // Byte 0: level = 80 (out of 100)
    0x00,  // Byte 1: mute_flag = 0 (not muted)
};
const size_t mock_data_volume_len = 2;

// =============================================================================
// Initialization
// =============================================================================

void mock_data_init(void) {
    // Get current epoch time and store as uint32 LE in current_time
    time_t now = time(NULL);
    uint32_t epoch_time;

    if (now == (time_t)-1 || now < 1000000000) {
        // Time not available or invalid, use fallback: 1700000000 (2023-11-14)
        epoch_time = 1700000000;
        ESP_LOGW(TAG, "System time unavailable, using fallback: %u", epoch_time);
    } else {
        epoch_time = (uint32_t)now;
        ESP_LOGI(TAG, "System time initialized: %u", epoch_time);
    }

    // Store as little-endian
    mock_data_time_current_time[0] = (uint8_t)(epoch_time & 0xFF);
    mock_data_time_current_time[1] = (uint8_t)((epoch_time >> 8) & 0xFF);
    mock_data_time_current_time[2] = (uint8_t)((epoch_time >> 16) & 0xFF);
    mock_data_time_current_time[3] = (uint8_t)((epoch_time >> 24) & 0xFF);

    // Initialize temperature array from static value
    mock_data_temperature[0] = (uint8_t)(mock_temperature_value & 0xFF);
    mock_data_temperature[1] = (uint8_t)((mock_temperature_value >> 8) & 0xFF);

    // Initialize humidity array from static value
    mock_data_humidity[0] = (uint8_t)(mock_humidity_value & 0xFF);
    mock_data_humidity[1] = (uint8_t)((mock_humidity_value >> 8) & 0xFF);

    ESP_LOGI(TAG, "Mock data initialized");
}
