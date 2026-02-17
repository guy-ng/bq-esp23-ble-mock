#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "SVC_TERMINAL";

// =============================================================================
// TERMINAL SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_terminal(uint16_t conn_handle, uint16_t attr_handle,
                                     struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_TERMINAL_STATUS) {
            return gatt_read_data(ctxt, mock_data_terminal_status,
                                 mock_data_terminal_status_len, "Terminal Status", uuid16);
        }
        ESP_LOGW(TAG, "Terminal: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_TERMINAL_RX) {
            if (len > 200) {
                ESP_LOGW(TAG, "Terminal: RX too long %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[201];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            buf[len] = '\0';
            log_write_request("Terminal RX", uuid16, buf, len);
            ESP_LOGI(TAG, "Terminal command: %s", (char*)buf);

            // Send mock response on Terminal TX
            char response[220];
            int resp_len = snprintf(response, sizeof(response), "OK: %s\n", (char*)buf);
            if (resp_len > 0 && resp_len < (int)sizeof(response)) {
                gatt_send_notify(g_handle_table[HDL_TERMINAL_TX], (uint8_t*)response, resp_len);

                // Notify Command Status
                uint8_t cmd_status[2] = { 0x01, 0x00 };
                gatt_send_notify(g_handle_table[HDL_TERMINAL_STATUS], cmd_status, 2);
            }

            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// TERMINAL SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_terminal_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TERMINAL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_TX),
                .access_cb = gatt_chr_access_terminal,
                DSC_NAME("Terminal TX - Device-to-app command output"),
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_TERMINAL_TX],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_RX),
                .access_cb = gatt_chr_access_terminal,
                DSC_NAME("Terminal RX - App-to-device command input"),
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_STATUS),
                .access_cb = gatt_chr_access_terminal,
                DSC_NAME("Terminal Status - Command execution state"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_TERMINAL_STATUS],
            },
            { 0 },
        },
    },
    { 0 },
};
