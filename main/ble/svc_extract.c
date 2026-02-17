#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "mock_engine.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "SVC_EXTRACT";

// =============================================================================
// EXTRACT SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_extract(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_EXTRACT_STATUS) {
            return gatt_read_data(ctxt, mock_data_extract_status,
                                 mock_data_extract_status_len, "Extract Status", uuid16);
        } else if (uuid16 == CHR_UUID_EXTRACT_HISTORY) {
            return gatt_read_data(ctxt, mock_data_extract_history,
                                 mock_data_extract_history_len, "Extract History", uuid16);
        } else if (uuid16 == CHR_UUID_SCHEDULE) {
            return gatt_read_data(ctxt, mock_data_schedule,
                                 mock_data_schedule_len, "Schedule", uuid16);
        }
        ESP_LOGW(TAG, "Extract: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_SCHEDULE) {
            if (len != 84) {
                ESP_LOGW(TAG, "Extract: Schedule invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[84];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_schedule, buf, 84);
            log_write_request("Schedule", uuid16, buf, len);
            return 0;
        } else if (uuid16 == CHR_UUID_EXTRACT_COMMAND) {
            if (len != 3) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[3];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            log_write_request("Extract Command", uuid16, buf, len);
            ESP_LOGI(TAG, "Extract command: type=0x%02X pos=%d confirm=0x%02X",
                     buf[0], buf[1], buf[2]);

            // Validate confirmation byte
            uint8_t result = (buf[2] == 0x5A) ? 0x00 : 0x02;

            // Send Indicate response
            uint8_t response[3] = { buf[0], buf[1], result };
            gatt_send_indicate(g_handle_table[HDL_EXTRACT_COMMAND], response, 3);

            if (result == 0x00) {
                mock_engine_start_extraction(buf[1]);
            } else {
                // Command rejected - notify Failed state
                uint8_t status[4] = { 0x05, 0x00, buf[1], result };
                gatt_send_notify(g_handle_table[HDL_EXTRACT_STATUS], status, 4);
            }

            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// EXTRACT SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_extract_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_EXTRACT),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_COMMAND),
                .access_cb = gatt_chr_access_extract,
                DSC_NAME("Extract Command - Trigger pill extraction"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &g_handle_table[HDL_EXTRACT_COMMAND],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_STATUS),
                .access_cb = gatt_chr_access_extract,
                DSC_NAME("Extract Status - State/position/error during extraction"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_EXTRACT_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_HISTORY),
                .access_cb = gatt_chr_access_extract,
                DSC_NAME("Extract History - Last 10 extract results"),
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SCHEDULE),
                .access_cb = gatt_chr_access_extract,
                DSC_NAME("Schedule - 12-slot extraction schedule (7 bytes x 12)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },
    { 0 },
};
