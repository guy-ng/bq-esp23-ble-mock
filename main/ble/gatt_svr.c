#include "host/ble_hs.h"
#include "services/gatt/ble_svc_gatt.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "ble_gap.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "GATT";

// External service definitions from per-service files
extern const struct ble_gatt_svc_def svc_dis_defs[];
extern const struct ble_gatt_svc_def svc_battery_defs[];
extern const struct ble_gatt_svc_def svc_ota_defs[];
extern const struct ble_gatt_svc_def svc_time_sync_defs[];
extern const struct ble_gatt_svc_def svc_terminal_defs[];
extern const struct ble_gatt_svc_def svc_sensors_defs[];
extern const struct ble_gatt_svc_def svc_control_defs[];
extern const struct ble_gatt_svc_def svc_extract_defs[];
extern const struct ble_gatt_svc_def svc_sub_drive_defs[];
extern const struct ble_gatt_svc_def svc_notif_defs[];
extern const struct ble_gatt_svc_def svc_sync_defs[];
extern const struct ble_gatt_svc_def svc_sound_defs[];

// =============================================================================
// NOTIFICATION/INDICATION HELPERS
// =============================================================================

int gatt_send_notify(uint16_t attr_handle, const uint8_t *data, size_t len) {
    uint16_t conn_handle = bq_ble_get_conn_handle();
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE) {
        ESP_LOGW(TAG, "Cannot notify: no connection");
        return -1;
    }

    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
    if (om == NULL) {
        ESP_LOGE(TAG, "Cannot notify: mbuf alloc failed");
        return -1;
    }

    int rc = ble_gatts_notify_custom(conn_handle, attr_handle, om);
    if (rc != 0) {
        ESP_LOGE(TAG, "Notify failed: %d", rc);
        return rc;
    }

    ESP_LOGI(TAG, "NOTIFY attr=0x%04X, %d bytes", attr_handle, (int)len);
    return 0;
}

int gatt_send_indicate(uint16_t attr_handle, const uint8_t *data, size_t len) {
    uint16_t conn_handle = bq_ble_get_conn_handle();
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE) {
        ESP_LOGW(TAG, "Cannot indicate: no connection");
        return -1;
    }

    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
    if (om == NULL) {
        ESP_LOGE(TAG, "Cannot indicate: mbuf alloc failed");
        return -1;
    }

    int rc = ble_gatts_indicate_custom(conn_handle, attr_handle, om);
    if (rc != 0) {
        ESP_LOGE(TAG, "Indicate failed: %d", rc);
        return rc;
    }

    ESP_LOGI(TAG, "INDICATE attr=0x%04X, %d bytes", attr_handle, (int)len);
    return 0;
}

// =============================================================================
// NOTIFICATION HELPERS
// =============================================================================

int gatt_notify_battery_level(void) {
    uint8_t level = mock_data_get_battery_level();
    return gatt_send_notify(g_handle_table[HDL_BATTERY_LEVEL], &level, 1);
}

int gatt_notify_mock_event(void) {
    uint8_t event[10] = {
        0x04,
        0x00, 0x00, 0x00, 0x00,
        0x02,
        0x01, 0x02, 0x03, 0x04
    };
    return gatt_send_notify(g_handle_table[HDL_NOTIFICATION], event, sizeof(event));
}

// =============================================================================
// SENSOR NOTIFICATION HELPERS
// =============================================================================

int gatt_notify_sensor_status(const uint8_t *data, size_t len) {
    if (len != 2) return -1;
    return gatt_send_notify(g_handle_table[HDL_SENSOR_STATUS], data, len);
}

int gatt_notify_temperature(int16_t temp_celsius_x100) {
    uint8_t data[2] = {
        temp_celsius_x100 & 0xFF,
        (temp_celsius_x100 >> 8) & 0xFF
    };
    return gatt_send_notify(g_handle_table[HDL_TEMPERATURE], data, 2);
}

int gatt_notify_humidity(uint16_t humidity_x100) {
    uint8_t data[2] = {
        humidity_x100 & 0xFF,
        (humidity_x100 >> 8) & 0xFF
    };
    return gatt_send_notify(g_handle_table[HDL_HUMIDITY], data, 2);
}

int gatt_notify_motor_status(uint8_t current_pos, uint8_t target_pos,
                              uint8_t state, uint8_t error) {
    uint8_t data[4] = { current_pos, target_pos, state, error };
    return gatt_send_notify(g_handle_table[HDL_MOTOR_STATUS], data, 4);
}

int gatt_notify_lid_status(uint8_t is_open) {
    return gatt_send_notify(g_handle_table[HDL_LID_STATUS], &is_open, 1);
}

int gatt_notify_pill_detection(uint16_t presence_bitmap) {
    uint8_t data[2] = {
        presence_bitmap & 0xFF,
        (presence_bitmap >> 8) & 0xFF
    };
    return gatt_send_notify(g_handle_table[HDL_PILL_DETECTION], data, 2);
}

// =============================================================================
// SYNC NOTIFICATION HELPER
// =============================================================================

int gatt_notify_sync_status(uint8_t state, uint16_t pending, uint16_t synced, uint8_t progress) {
    uint8_t data[6] = {
        state,
        pending & 0xFF,
        (pending >> 8) & 0xFF,
        synced & 0xFF,
        (synced >> 8) & 0xFF,
        progress
    };
    return gatt_send_notify(g_handle_table[HDL_SYNC_STATUS], data, 6);
}

// =============================================================================
// GATT SERVER INITIALIZATION
// =============================================================================

int gatt_svr_init(void) {
    int rc;

    ble_svc_gatt_init();

    // Array of service definition pointers
    const struct ble_gatt_svc_def *all_services[] = {
        svc_dis_defs,
        svc_battery_defs,
        svc_ota_defs,
        svc_time_sync_defs,
        svc_terminal_defs,
        svc_sensors_defs,
        svc_control_defs,
        svc_extract_defs,
        svc_sub_drive_defs,
        svc_notif_defs,
        svc_sync_defs,
        svc_sound_defs,
        NULL,
    };

    // Register each service
    for (int i = 0; all_services[i] != NULL; i++) {
        rc = ble_gatts_count_cfg(all_services[i]);
        if (rc != 0) {
            ESP_LOGE(TAG, "ble_gatts_count_cfg failed for service %d: %d", i, rc);
            return rc;
        }

        rc = ble_gatts_add_svcs(all_services[i]);
        if (rc != 0) {
            ESP_LOGE(TAG, "ble_gatts_add_svcs failed for service %d: %d", i, rc);
            return rc;
        }
    }

    // Initialize mock data (sets time-based values)
    mock_data_init();

    ESP_LOGI(TAG, "GATT server initialized: 12 services");
    return 0;
}
