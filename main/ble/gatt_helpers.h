#ifndef GATT_HELPERS_H
#define GATT_HELPERS_H

#include <stdint.h>
#include <stddef.h>
#include "host/ble_gatt.h"
#include "gatt_defs.h"

// UUID extraction utility
uint16_t bq_uuid16_from_chr(const struct ble_gatt_access_ctxt *ctxt);

// Logging helpers
void log_read_response(const char *chr_name, uint16_t uuid_short,
                       const uint8_t *data, size_t len);
void log_write_request(const char *chr_name, uint16_t uuid_short,
                        const uint8_t *data, size_t len);
void log_notify_data(const char *chr_name, uint16_t uuid_short,
                     const uint8_t *data, size_t len);

// Read/write data helper
int gatt_read_data(struct ble_gatt_access_ctxt *ctxt,
                   const uint8_t *data, size_t len,
                   const char *chr_name, uint16_t uuid_short);

// Descriptor callback for Characteristic User Description (0x2901)
int gatt_dsc_access_name(uint16_t conn_handle, uint16_t attr_handle,
                         struct ble_gatt_access_ctxt *ctxt, void *arg);

// Helper macro: adds a Characteristic User Description descriptor with a label
#define DSC_NAME(label) \
    .descriptors = (struct ble_gatt_dsc_def[]) { \
        { \
            .uuid = BLE_UUID16_DECLARE(0x2901), \
            .att_flags = BLE_ATT_F_READ, \
            .access_cb = gatt_dsc_access_name, \
            .arg = (void *)(label), \
        }, \
        { 0 } \
    }

// Handle registry array (indexed by gatt_attr_idx_t)
extern uint16_t g_handle_table[HDL_COUNT];

#endif // GATT_HELPERS_H
