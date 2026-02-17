#include "gatt_helpers.h"
#include "gatt_defs.h"
#include "host/ble_hs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "GATT_HELPERS";

// Global handle registry array
uint16_t g_handle_table[HDL_COUNT] = {0};

// =============================================================================
// DESCRIPTOR CALLBACK: Characteristic User Description (0x2901)
// =============================================================================

int gatt_dsc_access_name(uint16_t conn_handle, uint16_t attr_handle,
                         struct ble_gatt_access_ctxt *ctxt, void *arg) {
    const char *name = (const char *)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_DSC) {
        int rc = os_mbuf_append(ctxt->om, name, strlen(name));
        return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return 0;
}

// =============================================================================
// UUID EXTRACTION UTILITY
// =============================================================================

uint16_t bq_uuid16_from_chr(const struct ble_gatt_access_ctxt *ctxt) {
    ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;

    if (uuid->type == BLE_UUID_TYPE_16) {
        // Standard 16-bit UUID
        return BLE_UUID16(uuid)->value;
    } else if (uuid->type == BLE_UUID_TYPE_128) {
        // Custom 128-bit UUID - extract bytes 12-13 as uint16 (little-endian)
        ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
        return uuid128->value[12] | (uuid128->value[13] << 8);
    }

    return 0; // Unknown UUID type
}

// =============================================================================
// LOGGING HELPERS
// =============================================================================

void log_read_response(const char *chr_name, uint16_t uuid_short,
                        const uint8_t *data, size_t len) {
    char hex_buf[128];
    int pos = 0;
    for (size_t i = 0; i < len && pos < sizeof(hex_buf) - 4; i++) {
        pos += snprintf(hex_buf + pos, sizeof(hex_buf) - pos,
                       "%s%02X", i > 0 ? " " : "", data[i]);
    }
    ESP_LOGI(TAG, "READ 0x%04X (%s): [%s] (%d bytes)",
             uuid_short, chr_name, hex_buf, (int)len);
}

void log_write_request(const char *chr_name, uint16_t uuid_short,
                        const uint8_t *data, size_t len) {
    char hex_buf[128];
    int pos = 0;
    for (size_t i = 0; i < len && pos < sizeof(hex_buf) - 4; i++) {
        pos += snprintf(hex_buf + pos, sizeof(hex_buf) - pos,
                       "%s%02X", i > 0 ? " " : "", data[i]);
    }
    ESP_LOGI(TAG, "WRITE 0x%04X (%s): [%s] (%d bytes)",
             uuid_short, chr_name, hex_buf, (int)len);
}

void log_notify_data(const char *chr_name, uint16_t uuid_short,
                     const uint8_t *data, size_t len) {
    char hex_buf[128];
    int pos = 0;
    for (size_t i = 0; i < len && pos < sizeof(hex_buf) - 4; i++) {
        pos += snprintf(hex_buf + pos, sizeof(hex_buf) - pos,
                       "%s%02X", i > 0 ? " " : "", data[i]);
    }
    ESP_LOGI(TAG, "NOTIFY 0x%04X (%s): [%s] (%d bytes)",
             uuid_short, chr_name, hex_buf, (int)len);
}

// =============================================================================
// READ DATA HELPER
// =============================================================================

int gatt_read_data(struct ble_gatt_access_ctxt *ctxt,
                   const uint8_t *data, size_t len,
                   const char *chr_name, uint16_t uuid_short) {
    int rc = os_mbuf_append(ctxt->om, data, len);
    if (rc == 0) {
        log_read_response(chr_name, uuid_short, data, len);
    }
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}
