#include "host/ble_hs.h"
#include "services/gatt/ble_svc_gatt.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "esp_log.h"

static const char *TAG = "GATT";

// =============================================================================
// STUB CALLBACK (Phase 2+ will implement real handlers)
// =============================================================================

static int gatt_chr_access_stub(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg) {
    // Phase 2+ will implement real read/write handlers
    // For now, reads return empty, writes are accepted silently
    return 0;
}

// =============================================================================
// CHARACTERISTIC VALUE HANDLES (for Notify/Indicate)
// =============================================================================

// Service 2: Battery Service
static uint16_t chr_handle_battery_level;

// Service 3: BLE OTA Service
static uint16_t chr_handle_ota_fw_receive;
static uint16_t chr_handle_ota_command;

// Service 5: Terminal Command Service
static uint16_t chr_handle_terminal_tx;
static uint16_t chr_handle_terminal_status;

// Service 6: Device Sensors Service
static uint16_t chr_handle_sensor_status;
static uint16_t chr_handle_temperature;
static uint16_t chr_handle_humidity;
static uint16_t chr_handle_motor_status;
static uint16_t chr_handle_lid_status;
static uint16_t chr_handle_pill_detection;

// Service 7: Device Control Service
static uint16_t chr_handle_control_command;
static uint16_t chr_handle_control_status;
static uint16_t chr_handle_position;

// Service 8: Extract Pill Service
static uint16_t chr_handle_extract_command;
static uint16_t chr_handle_extract_status;

// Service 9: Sub Drive Service
static uint16_t chr_handle_sub_drive_info;
static uint16_t chr_handle_sub_drive_status;
static uint16_t chr_handle_pill_count;

// Service 10: Notifications Service
static uint16_t chr_handle_notification;
static uint16_t chr_handle_alert_status;

// Service 11: Offline Sync Service
static uint16_t chr_handle_sync_control;
static uint16_t chr_handle_sync_data;
static uint16_t chr_handle_sync_status;

// Service 12: Sound File Service
static uint16_t chr_handle_sound_control;

// =============================================================================
// GATT SERVICE DEFINITIONS
// =============================================================================

static const struct ble_gatt_svc_def gatt_svr_svcs[] = {

    // =========================================================================
    // Service 1: Device Information Service (DIS)
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_DIS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MODEL_NUMBER),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_SERIAL_NUMBER),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_FW_REVISION),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_HW_REVISION),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MANUFACTURER),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 }, // No more characteristics in this service
        },
    },

    // =========================================================================
    // Service 2: Battery Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_BATTERY),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_BATTERY_LEVEL),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_battery_level,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 3: BLE OTA Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OTA),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_FW_RECEIVE),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_ota_fw_receive,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_COMMAND),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_ota_command,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 4: Time Sync Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TIME_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CURRENT_TIME),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TIME_ZONE),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_DST_OFFSET),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 5: Terminal Command Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TERMINAL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_TX),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_terminal_tx,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_RX),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_terminal_status,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 6: Device Sensors Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SENSORS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SENSOR_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sensor_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TEMPERATURE),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_temperature,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_HUMIDITY),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_humidity,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MOTOR_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_motor_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LID_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_lid_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_PILL_DETECTION),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_pill_detection,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 7: Device Control Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_CONTROL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_COMMAND),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_control_command,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_control_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_POSITION),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_position,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 8: Extract Pill Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_EXTRACT),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_COMMAND),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_extract_command,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_extract_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_HISTORY),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SCHEDULE),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 9: Sub Drive Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SUB_DRIVE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_INFO),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sub_drive_info,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sub_drive_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_PILL_COUNT),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_pill_count,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MEDICATION_INFO),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 10: Notifications Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_NOTIF),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_notification,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION_CONFIG),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ALERT_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_alert_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ACKNOWLEDGE),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 11: Offline Sync Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OFFLINE_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_CONTROL),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_sync_control,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_DATA),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sync_data,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_STATUS),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sync_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC_TIME),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 12: Sound File Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SOUND),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONTROL),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_sound_control,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_UPLOAD),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_LIST),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONFIG),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_VOLUME),
                .access_cb = gatt_chr_access_stub,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    { 0 }, // No more services
};

// =============================================================================
// GATT SERVER INITIALIZATION
// =============================================================================

int gatt_svr_init(void) {
    int rc;

    ble_svc_gatt_init();

    rc = ble_gatts_count_cfg(gatt_svr_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_count_cfg failed: %d", rc);
        return rc;
    }

    rc = ble_gatts_add_svcs(gatt_svr_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_add_svcs failed: %d", rc);
        return rc;
    }

    ESP_LOGI(TAG, "GATT server initialized: 12 services, 45 characteristics");
    return 0;
}
