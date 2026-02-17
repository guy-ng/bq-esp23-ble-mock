#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"

static const char *TAG = "SVC_DIS";

// =============================================================================
// DEVICE INFORMATION SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_dis(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

        if (uuid16 == CHR_UUID_MODEL_NUMBER) {
            return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_model_number,
                                 mock_data_dis_model_number_len, "Model Number", uuid16);
        } else if (uuid16 == CHR_UUID_SERIAL_NUMBER) {
            return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_serial_number,
                                 mock_data_dis_serial_number_len, "Serial Number", uuid16);
        } else if (uuid16 == CHR_UUID_FW_REVISION) {
            return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_fw_revision,
                                 mock_data_dis_fw_revision_len, "FW Revision", uuid16);
        } else if (uuid16 == CHR_UUID_HW_REVISION) {
            return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_hw_revision,
                                 mock_data_dis_hw_revision_len, "HW Revision", uuid16);
        } else if (uuid16 == CHR_UUID_MANUFACTURER) {
            return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_manufacturer,
                                 mock_data_dis_manufacturer_len, "Manufacturer", uuid16);
        }

        ESP_LOGW(TAG, "DIS: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// =============================================================================
// DEVICE INFORMATION SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_dis_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_DIS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MODEL_NUMBER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_SERIAL_NUMBER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_FW_REVISION),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_HW_REVISION),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MANUFACTURER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 },
};
