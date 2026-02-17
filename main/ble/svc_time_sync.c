#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "SVC_TIME_SYNC";

// =============================================================================
// TIME SYNC SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_time_sync(uint16_t conn_handle, uint16_t attr_handle,
                                      struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_CURRENT_TIME) {
            return gatt_read_data(ctxt, mock_data_time_current_time, 4,
                                 "Current Time", uuid16);
        } else if (uuid16 == CHR_UUID_TIME_ZONE) {
            return gatt_read_data(ctxt, mock_data_time_zone, 1,
                                 "Time Zone", uuid16);
        } else if (uuid16 == CHR_UUID_DST_OFFSET) {
            return gatt_read_data(ctxt, mock_data_time_dst_offset, 1,
                                 "DST Offset", uuid16);
        } else if (uuid16 == CHR_UUID_LAST_SYNC) {
            return gatt_read_data(ctxt, mock_data_time_last_sync, 4,
                                 "Last Sync Time", uuid16);
        }
        ESP_LOGW(TAG, "Time Sync: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_CURRENT_TIME) {
            if (len != 4 && len != 6) {
                ESP_LOGW(TAG, "Time Sync: Current Time invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[6];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_time_current_time, buf, 4);
            memcpy(mock_data_time_last_sync, buf, 4);
            log_write_request("Current Time", uuid16, buf, len);
            return 0;
        } else if (uuid16 == CHR_UUID_TIME_ZONE) {
            if (len != 1) {
                ESP_LOGW(TAG, "Time Sync: Time Zone invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[1];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_time_zone, buf, 1);
            log_write_request("Time Zone", uuid16, buf, len);
            return 0;
        } else if (uuid16 == CHR_UUID_DST_OFFSET) {
            if (len != 1) {
                ESP_LOGW(TAG, "Time Sync: DST Offset invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[1];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_time_dst_offset, buf, 1);
            log_write_request("DST Offset", uuid16, buf, len);
            return 0;
        }
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// =============================================================================
// TIME SYNC SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_time_sync_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TIME_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CURRENT_TIME),
                .access_cb = gatt_chr_access_time_sync,
                DSC_NAME("Current Time - Unix timestamp (4 bytes)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TIME_ZONE),
                .access_cb = gatt_chr_access_time_sync,
                DSC_NAME("Time Zone - UTC offset (1 byte, signed)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_DST_OFFSET),
                .access_cb = gatt_chr_access_time_sync,
                DSC_NAME("DST Offset - Daylight saving offset (1 byte)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC),
                .access_cb = gatt_chr_access_time_sync,
                DSC_NAME("Last Sync Time - Last successful sync timestamp"),
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 },
};
