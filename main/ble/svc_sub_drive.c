#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"

static const char *TAG = "SVC_SUB_DRIVE";

// =============================================================================
// SUB DRIVE SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_sub_drive(uint16_t conn_handle, uint16_t attr_handle,
                                      struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

        if (uuid16 == CHR_UUID_SUB_DRIVE_INFO) {
            return gatt_read_data(ctxt, mock_data_sub_drive_info,
                                 mock_data_sub_drive_info_len, "Sub Drive Info", uuid16);
        } else if (uuid16 == CHR_UUID_SUB_DRIVE_STATUS) {
            return gatt_read_data(ctxt, mock_data_sub_drive_status,
                                 mock_data_sub_drive_status_len, "Sub Drive Status", uuid16);
        } else if (uuid16 == CHR_UUID_PILL_COUNT) {
            return gatt_read_data(ctxt, mock_data_pill_count,
                                 mock_data_pill_count_len, "Pill Count", uuid16);
        } else if (uuid16 == CHR_UUID_MEDICATION_INFO) {
            return gatt_read_data(ctxt, mock_data_medication_info,
                                 mock_data_medication_info_len, "Medication Info", uuid16);
        }
        ESP_LOGW(TAG, "Sub Drive: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// =============================================================================
// SUB DRIVE SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_sub_drive_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SUB_DRIVE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_INFO),
                .access_cb = gatt_chr_access_sub_drive,
                DSC_NAME("Sub Drive Info - 12-slot metadata (5 bytes x 12)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_SUB_DRIVE_INFO],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_STATUS),
                .access_cb = gatt_chr_access_sub_drive,
                DSC_NAME("Sub Drive Status - Jammed slots bitmap (uint16)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_SUB_DRIVE_STATUS],
            },
            {
                .uuid = BLE_UUID128_DECLARE(CHR_UUID_PILL_COUNT),
                .access_cb = gatt_chr_access_sub_drive,
                DSC_NAME("Pill Count - Pill count per slot (12 bytes)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_PILL_COUNT],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MEDICATION_INFO),
                .access_cb = gatt_chr_access_sub_drive,
                DSC_NAME("Medication Info - Medication metadata (variable)"),
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 },
};
