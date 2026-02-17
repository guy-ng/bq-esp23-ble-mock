#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "mock_engine.h"
#include "esp_log.h"

static const char *TAG = "SVC_SYNC";

// =============================================================================
// OFFLINE SYNC SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_sync(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_SYNC_STATUS) {
            return gatt_read_data(ctxt, mock_data_sync_status,
                                 mock_data_sync_status_len, "Sync Status", uuid16);
        } else if (uuid16 == CHR_UUID_LAST_SYNC_TIME) {
            return gatt_read_data(ctxt, mock_data_last_sync_time,
                                 mock_data_last_sync_time_len, "Last Sync Time", uuid16);
        }
        ESP_LOGW(TAG, "Offline Sync: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_SYNC_CONTROL) {
            if (len < 1 || len > 5) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[5];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            log_write_request("Sync Control", uuid16, buf, len);

            uint8_t cmd = buf[0];
            uint8_t result = 0x00;

            if (cmd == 0x01) {
                uint32_t start_timestamp;
                if (len >= 5) {
                    start_timestamp = (uint32_t)buf[1] |
                                    ((uint32_t)buf[2] << 8) |
                                    ((uint32_t)buf[3] << 16) |
                                    ((uint32_t)buf[4] << 24);
                } else {
                    start_timestamp = mock_data_get_current_time();
                }
                ESP_LOGI(TAG, "Sync Control: Start from timestamp %u", (unsigned)start_timestamp);
                mock_engine_start_sync(start_timestamp);

            } else if (cmd == 0x02) {
                ESP_LOGI(TAG, "Sync Control: Pause");
                mock_engine_pause_sync();

            } else if (cmd == 0x03) {
                ESP_LOGI(TAG, "Sync Control: Resume");
                mock_engine_resume_sync();

            } else if (cmd == 0x04) {
                ESP_LOGI(TAG, "Sync Control: Abort");
                mock_engine_abort_sync();

            } else if (cmd == 0x05) {
                if (mock_engine_get_sync_state() == SYNC_STATE_IDLE) {
                    uint32_t current_time = mock_data_get_current_time();
                    mock_data_set_last_sync_time(current_time);
                    ESP_LOGI(TAG, "Sync Control: Mark Complete - updated last sync time to %u",
                            (unsigned)current_time);
                } else {
                    ESP_LOGW(TAG, "Sync Control: Cannot mark complete - sync still active");
                }

            } else {
                ESP_LOGW(TAG, "Sync Control: Unknown command 0x%02X", cmd);
                result = 0x01;
            }

            // Send Indicate response
            uint8_t response[2] = { cmd, result };
            gatt_send_indicate(g_handle_table[HDL_SYNC_CONTROL], response, 2);

            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// OFFLINE SYNC SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_sync_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OFFLINE_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_CONTROL),
                .access_cb = gatt_chr_access_sync,
                DSC_NAME("Sync Control - Start/Pause/Resume/Abort/Complete sync"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &g_handle_table[HDL_SYNC_CONTROL],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_DATA),
                .access_cb = gatt_chr_access_sync,
                DSC_NAME("Sync Data - Offline records stream (notify-only)"),
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_SYNC_DATA],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_STATUS),
                .access_cb = gatt_chr_access_sync,
                DSC_NAME("Sync Status - State/pending/synced count/progress"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_SYNC_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC_TIME),
                .access_cb = gatt_chr_access_sync,
                DSC_NAME("Last Sync Time - Timestamp of last successful sync"),
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 },
};
