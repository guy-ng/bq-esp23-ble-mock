#ifndef MOCK_DATA_H
#define MOCK_DATA_H

#include <stdint.h>
#include <stddef.h>

// =============================================================================
// Device Information Service (DIS) - Strings
// =============================================================================

extern const char *mock_data_dis_model_number;
extern const size_t mock_data_dis_model_number_len;

extern const char *mock_data_dis_serial_number;
extern const size_t mock_data_dis_serial_number_len;

extern const char *mock_data_dis_fw_revision;
extern const size_t mock_data_dis_fw_revision_len;

extern const char *mock_data_dis_hw_revision;
extern const size_t mock_data_dis_hw_revision_len;

extern const char *mock_data_dis_manufacturer;
extern const size_t mock_data_dis_manufacturer_len;

// =============================================================================
// Battery Service
// =============================================================================

extern uint8_t mock_data_battery_level[];  // Remove const - now mutable for notifications
extern uint8_t mock_data_battery_level_value;
extern const size_t mock_data_battery_level_len;

void mock_data_set_battery_level(uint8_t level);
uint8_t mock_data_get_battery_level(void);

// =============================================================================
// Time Sync Service (mutable - Phase 3 writable)
// =============================================================================

extern uint8_t mock_data_time_current_time[4];  // uint32 LE
extern uint8_t mock_data_time_zone[1];
extern uint8_t mock_data_time_dst_offset[1];
extern uint8_t mock_data_time_last_sync[4];     // uint32 LE

uint32_t mock_data_get_current_time(void);

// =============================================================================
// Terminal Command Service
// =============================================================================

extern const uint8_t mock_data_terminal_status[];
extern const size_t mock_data_terminal_status_len;

// =============================================================================
// Device Sensors Service
// =============================================================================

extern const uint8_t mock_data_sensor_status[];
extern const size_t mock_data_sensor_status_len;

extern uint8_t mock_data_temperature[];  // Remove const - now mutable for dynamic drift
extern const size_t mock_data_temperature_len;

extern uint8_t mock_data_humidity[];  // Remove const - now mutable for dynamic drift
extern const size_t mock_data_humidity_len;

// Temperature and humidity getters/setters for dynamic drift
void mock_data_set_temperature(int16_t temp_x100);
int16_t mock_data_get_temperature(void);
void mock_data_set_humidity(uint16_t humidity_x100);
uint16_t mock_data_get_humidity(void);

extern const uint8_t mock_data_motor_status[];
extern const size_t mock_data_motor_status_len;

extern const uint8_t mock_data_lid_status[];
extern const size_t mock_data_lid_status_len;

extern const uint8_t mock_data_pill_detection[];
extern const size_t mock_data_pill_detection_len;

// =============================================================================
// Device Control Service
// =============================================================================

extern const uint8_t mock_data_control_status[];
extern const size_t mock_data_control_status_len;

extern const uint8_t mock_data_position[];
extern const size_t mock_data_position_len;

// =============================================================================
// Extract Pill Service
// =============================================================================

extern const uint8_t mock_data_extract_status[];
extern const size_t mock_data_extract_status_len;

extern const uint8_t mock_data_extract_history[];
extern const size_t mock_data_extract_history_len;

extern uint8_t mock_data_schedule[];  // mutable - Phase 3 writable
extern const size_t mock_data_schedule_len;

// =============================================================================
// Sub Drive Service
// =============================================================================

extern const uint8_t mock_data_sub_drive_info[];
extern const size_t mock_data_sub_drive_info_len;

extern const uint8_t mock_data_sub_drive_status[];
extern const size_t mock_data_sub_drive_status_len;

extern const uint8_t mock_data_pill_count[];
extern const size_t mock_data_pill_count_len;

extern const uint8_t mock_data_medication_info[];
extern const size_t mock_data_medication_info_len;

// =============================================================================
// Notifications Service
// =============================================================================

extern uint8_t mock_data_notification_config[];  // mutable - Phase 3 writable
extern const size_t mock_data_notification_config_len;

extern const uint8_t mock_data_alert_status[];
extern const size_t mock_data_alert_status_len;

// =============================================================================
// Offline Sync Service
// =============================================================================

extern const uint8_t mock_data_sync_status[];
extern const size_t mock_data_sync_status_len;

extern uint8_t mock_data_last_sync_time[];  // mutable - Phase 7 writable
extern const size_t mock_data_last_sync_time_len;

void mock_data_set_last_sync_time(uint32_t timestamp);
uint32_t mock_data_get_last_sync_time(void);

// =============================================================================
// Sound File Service
// =============================================================================

extern const uint8_t mock_data_sound_list[];
extern const size_t mock_data_sound_list_len;

extern uint8_t mock_data_sound_config[];  // mutable - Phase 3 writable
extern const size_t mock_data_sound_config_len;

extern uint8_t mock_data_volume[];  // mutable - Phase 3 writable
extern const size_t mock_data_volume_len;

// =============================================================================
// Initialization
// =============================================================================

void mock_data_init(void);

#endif // MOCK_DATA_H
