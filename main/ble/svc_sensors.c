#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"

static const char *TAG = "SVC_SENSORS";

// =============================================================================
// SENSORS SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_sensors(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

        if (uuid16 == CHR_UUID_SENSOR_STATUS) {
            return gatt_read_data(ctxt, mock_data_sensor_status,
                                 mock_data_sensor_status_len, "Sensor Status", uuid16);
        } else if (uuid16 == CHR_UUID_TEMPERATURE) {
            return gatt_read_data(ctxt, mock_data_temperature,
                                 mock_data_temperature_len, "Temperature", uuid16);
        } else if (uuid16 == CHR_UUID_HUMIDITY) {
            return gatt_read_data(ctxt, mock_data_humidity,
                                 mock_data_humidity_len, "Humidity", uuid16);
        } else if (uuid16 == CHR_UUID_MOTOR_STATUS) {
            return gatt_read_data(ctxt, mock_data_motor_status,
                                 mock_data_motor_status_len, "Motor Status", uuid16);
        } else if (uuid16 == CHR_UUID_LID_STATUS) {
            return gatt_read_data(ctxt, mock_data_lid_status,
                                 mock_data_lid_status_len, "Lid Status", uuid16);
        } else if (uuid16 == CHR_UUID_PILL_DETECTION) {
            return gatt_read_data(ctxt, mock_data_pill_detection,
                                 mock_data_pill_detection_len, "Pill Detection", uuid16);
        }
        ESP_LOGW(TAG, "Sensors: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// =============================================================================
// SENSORS SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_sensors_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SENSORS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SENSOR_STATUS),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Sensor Status - Aggregated sensor flags and errors"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_SENSOR_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TEMPERATURE),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Temperature - Device temperature in 0.01C units"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_TEMPERATURE],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_HUMIDITY),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Humidity - Relative humidity in 0.01% units"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_HUMIDITY],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MOTOR_STATUS),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Motor Status - Position, state, and error info"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_MOTOR_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LID_STATUS),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Lid Status - Open/closed state (0=closed, 1=open)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_LID_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_PILL_DETECTION),
                .access_cb = gatt_chr_access_sensors,
                DSC_NAME("Pill Detection - Slot presence bitmap (uint16)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_PILL_DETECTION],
            },
            { 0 },
        },
    },
    { 0 },
};
