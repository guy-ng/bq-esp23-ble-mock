#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "SVC_NOTIF";

// =============================================================================
// NOTIFICATIONS SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_notif(uint16_t conn_handle, uint16_t attr_handle,
                                  struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_NOTIFICATION_CONFIG) {
            return gatt_read_data(ctxt, mock_data_notification_config,
                                 mock_data_notification_config_len, "Notification Config", uuid16);
        } else if (uuid16 == CHR_UUID_ALERT_STATUS) {
            return gatt_read_data(ctxt, mock_data_alert_status,
                                 mock_data_alert_status_len, "Alert Status", uuid16);
        }
        ESP_LOGW(TAG, "Notifications: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_NOTIFICATION_CONFIG) {
            if (len != 5) {
                ESP_LOGW(TAG, "Notifications: Config invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[5];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_notification_config, buf, 5);
            log_write_request("Notification Config", uuid16, buf, len);
            return 0;
        } else if (uuid16 == CHR_UUID_ACKNOWLEDGE) {
            if (len != 1) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[1];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            log_write_request("Acknowledge", uuid16, buf, len);
            ESP_LOGI(TAG, "Acknowledge alert: 0x%02X%s", buf[0],
                     buf[0] == 0xFF ? " (all)" : "");
            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// NOTIFICATIONS SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_notif_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_NOTIF),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION),
                .access_cb = gatt_chr_access_notif,
                DSC_NAME("Notification - Push notifications/events to app"),
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_NOTIFICATION],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION_CONFIG),
                .access_cb = gatt_chr_access_notif,
                DSC_NAME("Notification Config - Notification filtering settings"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ALERT_STATUS),
                .access_cb = gatt_chr_access_notif,
                DSC_NAME("Alert Status - Active alert flags bitmap"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &g_handle_table[HDL_ALERT_STATUS],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ACKNOWLEDGE),
                .access_cb = gatt_chr_access_notif,
                DSC_NAME("Acknowledge - Acknowledge/dismiss alert by ID"),
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },
    { 0 },
};
