#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "esp_log.h"

static const char *TAG = "SVC_OTA";

// =============================================================================
// OTA SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_ota(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t uuid16 = bq_uuid16_from_chr(ctxt);
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_OTA_COMMAND) {
            if (len < 1) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[16];
            uint16_t copy_len = len > 16 ? 16 : len;
            os_mbuf_copydata(ctxt->om, 0, copy_len, buf);
            log_write_request("OTA Command", uuid16, buf, copy_len);
            ESP_LOGI(TAG, "OTA command: 0x%02X", buf[0]);

            // Send Accept/Reject notification
            uint8_t response[2] = { buf[0], 0x00 };
            gatt_send_notify(g_handle_table[HDL_OTA_COMMAND], response, 2);

            return 0;

        } else if (uuid16 == CHR_UUID_OTA_FW_RECEIVE) {
            if (len < 4) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[8];
            os_mbuf_copydata(ctxt->om, 0, len > 8 ? 8 : len, buf);

            uint32_t offset = buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
            ESP_LOGI(TAG, "OTA FW data: offset=0x%08lX, %d bytes", (unsigned long)offset, len);

            log_write_request("OTA FW Receive", uuid16, buf, len > 8 ? 8 : len);

            // Send sector ACK notification
            uint8_t ack[5] = { 0x00, buf[0], buf[1], buf[2], buf[3] };
            gatt_send_notify(g_handle_table[HDL_OTA_FW_RECEIVE], ack, 5);

            return 0;
        }
    }
    return 0;
}

// =============================================================================
// OTA SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_ota_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OTA),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_FW_RECEIVE),
                .access_cb = gatt_chr_access_ota,
                DSC_NAME("OTA Firmware Receive - Write firmware data packets for OTA update"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_OTA_FW_RECEIVE],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_COMMAND),
                .access_cb = gatt_chr_access_ota,
                DSC_NAME("OTA Command - Start/Stop firmware update"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_OTA_COMMAND],
            },
            { 0 },
        },
    },
    { 0 },
};
