#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"

static const char *TAG = "SVC_CONTROL";

// =============================================================================
// CONTROL SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_control(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_CONTROL_STATUS) {
            return gatt_read_data(ctxt, mock_data_control_status,
                                 mock_data_control_status_len, "Control Status", uuid16);
        } else if (uuid16 == CHR_UUID_POSITION) {
            return gatt_read_data(ctxt, mock_data_position,
                                 mock_data_position_len, "Position", uuid16);
        }
        ESP_LOGW(TAG, "Control: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_CONTROL_COMMAND) {
            if (len < 1 || len > 2) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[2];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            log_write_request("Control Command", uuid16, buf, len);
            ESP_LOGI(TAG, "Control command: 0x%02X", buf[0]);

            // Send Indicate response
            uint8_t response[3] = { buf[0], 0x00, 0x00 };
            gatt_send_indicate(g_handle_table[HDL_CONTROL_COMMAND], response, 3);

            // If Rotate command, notify Position change
            if (buf[0] == 0x02 && len >= 2) {
                uint8_t new_position = buf[1];
                if (new_position <= 11) {
                    gatt_send_notify(g_handle_table[HDL_POSITION], &new_position, 1);
                    ESP_LOGI(TAG, "Position notification: slot %d", new_position);
                }
            }

            // Notify Control Status
            uint8_t ctrl_status[4] = {
                0x00,
                buf[0],
                0x00,
                (buf[0] == 0x02 && len >= 2) ? buf[1] : 0x00
            };
            gatt_send_notify(g_handle_table[HDL_CONTROL_STATUS], ctrl_status, 4);

            return 0;
        } else if (uuid16 == CHR_UUID_POSITION) {
            if (len != 1) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[1];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            if (buf[0] > 11) {
                ESP_LOGW(TAG, "Control: Position out of range %d", buf[0]);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            log_write_request("Position", uuid16, buf, len);
            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// CONTROL SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_control_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_CONTROL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_COMMAND),
                .access_cb = gatt_chr_access_control,
                DSC_NAME("Control Command - Home/Rotate/Extract/Stop/Calibrate"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &g_handle_table[HDL_CONTROL_COMMAND],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_STATUS),
                .access_cb = gatt_chr_access_control,
                DSC_NAME("Control Status - Current control state/progress"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_CONTROL_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_POSITION),
                .access_cb = gatt_chr_access_control,
                DSC_NAME("Position - Current cartridge slot (0-11)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_POSITION],
            },
            { 0 },
        },
    },
    { 0 },
};
