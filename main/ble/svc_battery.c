#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"

static const char *TAG = "SVC_BATTERY";

// =============================================================================
// BATTERY SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_battery(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint16_t uuid16 = bq_uuid16_from_chr(ctxt);
        if (uuid16 == CHR_UUID_BATTERY_LEVEL) {
            return gatt_read_data(ctxt, mock_data_battery_level,
                                 mock_data_battery_level_len, "Battery Level", uuid16);
        }
        ESP_LOGW(TAG, "Battery: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// =============================================================================
// BATTERY SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_battery_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_BATTERY),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_BATTERY_LEVEL),
                .access_cb = gatt_chr_access_battery,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_BATTERY_LEVEL],
            },
            { 0 },
        },
    },
    { 0 },
};
