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

// Handle registry array (indexed by gatt_attr_idx_t)
extern uint16_t g_handle_table[HDL_COUNT];

#endif // GATT_HELPERS_H
