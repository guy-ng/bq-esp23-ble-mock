#include "host/ble_hs.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "gatt_helpers.h"
#include "mock_data.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "SVC_SOUND";

// =============================================================================
// SOUND SERVICE CALLBACK
// =============================================================================

static int gatt_chr_access_sound(uint16_t conn_handle, uint16_t attr_handle,
                                  struct ble_gatt_access_ctxt *ctxt, void *arg) {
    uint16_t uuid16 = bq_uuid16_from_chr(ctxt);

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (uuid16 == CHR_UUID_SOUND_LIST) {
            return gatt_read_data(ctxt, mock_data_sound_list,
                                 mock_data_sound_list_len, "Sound List", uuid16);
        } else if (uuid16 == CHR_UUID_SOUND_CONFIG) {
            return gatt_read_data(ctxt, mock_data_sound_config,
                                 mock_data_sound_config_len, "Sound Config", uuid16);
        } else if (uuid16 == CHR_UUID_VOLUME) {
            return gatt_read_data(ctxt, mock_data_volume,
                                 mock_data_volume_len, "Volume", uuid16);
        }
        ESP_LOGW(TAG, "Sound: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

        if (uuid16 == CHR_UUID_SOUND_CONTROL) {
            if (len < 1 || len > 6) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[6];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            log_write_request("Sound Control", uuid16, buf, len);
            ESP_LOGI(TAG, "Sound command: 0x%02X", buf[0]);

            // Send Indicate response
            uint8_t response[2] = { buf[0], 0x00 };
            gatt_send_indicate(g_handle_table[HDL_SOUND_CONTROL], response, 2);

            return 0;
        } else if (uuid16 == CHR_UUID_SOUND_UPLOAD) {
            if (len < 2) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[250];
            uint16_t copy_len = len > 250 ? 250 : len;
            os_mbuf_copydata(ctxt->om, 0, copy_len, buf);
            uint16_t seq = buf[0] | (buf[1] << 8);
            ESP_LOGI(TAG, "Sound Upload: seq=%d, %d bytes data", seq, len - 2);
            log_write_request("Sound Upload", uuid16, buf, copy_len > 10 ? 10 : copy_len);
            return 0;
        } else if (uuid16 == CHR_UUID_SOUND_CONFIG) {
            if (len != 5) {
                ESP_LOGW(TAG, "Sound: Config invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[5];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_sound_config, buf, 5);
            log_write_request("Sound Config", uuid16, buf, len);
            return 0;
        } else if (uuid16 == CHR_UUID_VOLUME) {
            if (len != 2) {
                ESP_LOGW(TAG, "Sound: Volume invalid len %d", len);
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            uint8_t buf[2];
            os_mbuf_copydata(ctxt->om, 0, len, buf);
            memcpy(mock_data_volume, buf, 2);
            log_write_request("Volume", uuid16, buf, len);
            return 0;
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// SOUND SERVICE DEFINITION
// =============================================================================

const struct ble_gatt_svc_def svc_sound_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SOUND),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONTROL),
                .access_cb = gatt_chr_access_sound,
                DSC_NAME("Sound Control - Play/Stop/Delete/Rename sound files"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &g_handle_table[HDL_SOUND_CONTROL],
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_UPLOAD),
                .access_cb = gatt_chr_access_sound,
                DSC_NAME("Sound Upload - Upload sound file chunks (write-only)"),
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_LIST),
                .access_cb = gatt_chr_access_sound,
                DSC_NAME("Sound List - List of available sound files"),
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONFIG),
                .access_cb = gatt_chr_access_sound,
                DSC_NAME("Sound Config - Sound playback settings"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_VOLUME),
                .access_cb = gatt_chr_access_sound,
                DSC_NAME("Volume - Volume level (0-100, uint16)"),
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },
    { 0 },
};
