#include "host/ble_hs.h"
#include "services/gatt/ble_svc_gatt.h"
#include "gatt_svr.h"
#include "gatt_defs.h"
#include "mock_data.h"
#include "ble_gap.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "GATT";

// =============================================================================
// DEBUG LOGGING HELPER
// =============================================================================

static void log_read_response(const char *chr_name, uint16_t uuid_short,
                               const uint8_t *data, size_t len) {
    // Log format: "READ 0x2A24 (Model Number): [42 51 2D 31 30 30 30] (7 bytes)"
    char hex_buf[128];  // Enough for 40+ bytes as hex
    int pos = 0;
    for (size_t i = 0; i < len && pos < sizeof(hex_buf) - 4; i++) {
        pos += snprintf(hex_buf + pos, sizeof(hex_buf) - pos,
                       "%s%02X", i > 0 ? " " : "", data[i]);
    }
    ESP_LOGI(TAG, "READ 0x%04X (%s): [%s] (%d bytes)",
             uuid_short, chr_name, hex_buf, (int)len);
}

static void log_write_request(const char *chr_name, uint16_t uuid_short,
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

// =============================================================================
// READ DATA HELPER
// =============================================================================

static int gatt_read_data(struct ble_gatt_access_ctxt *ctxt,
                          const uint8_t *data, size_t len,
                          const char *chr_name, uint16_t uuid_short) {
    int rc = os_mbuf_append(ctxt->om, data, len);
    if (rc == 0) {
        log_read_response(chr_name, uuid_short, data, len);
    }
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

// =============================================================================
// NOTIFICATION/INDICATION HELPERS
// =============================================================================

static void log_notify_data(const char *chr_name, uint16_t uuid_short,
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

int gatt_send_notify(uint16_t attr_handle, const uint8_t *data, size_t len) {
    uint16_t conn_handle = bq_ble_get_conn_handle();
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE) {
        ESP_LOGW(TAG, "Cannot notify: no connection");
        return -1;
    }

    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
    if (om == NULL) {
        ESP_LOGE(TAG, "Cannot notify: mbuf alloc failed");
        return -1;
    }

    int rc = ble_gatts_notify_custom(conn_handle, attr_handle, om);
    if (rc != 0) {
        ESP_LOGE(TAG, "Notify failed: %d", rc);
        return rc;
    }

    ESP_LOGI(TAG, "NOTIFY attr=0x%04X, %d bytes", attr_handle, (int)len);
    return 0;
}

int gatt_send_indicate(uint16_t attr_handle, const uint8_t *data, size_t len) {
    uint16_t conn_handle = bq_ble_get_conn_handle();
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE) {
        ESP_LOGW(TAG, "Cannot indicate: no connection");
        return -1;
    }

    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
    if (om == NULL) {
        ESP_LOGE(TAG, "Cannot indicate: mbuf alloc failed");
        return -1;
    }

    int rc = ble_gatts_indicate_custom(conn_handle, attr_handle, om);
    if (rc != 0) {
        ESP_LOGE(TAG, "Indicate failed: %d", rc);
        return rc;
    }

    ESP_LOGI(TAG, "INDICATE attr=0x%04X, %d bytes", attr_handle, (int)len);
    return 0;
}

// =============================================================================
// PER-SERVICE ACCESS CALLBACKS
// =============================================================================

// Service 3: BLE OTA Service
static int gatt_chr_access_ota(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_OTA_COMMAND) {
                // OTA commands: 0x01=Start, 0x02=Stop
                if (len < 1) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[16];
                uint16_t copy_len = len > 16 ? 16 : len;
                os_mbuf_copydata(ctxt->om, 0, copy_len, buf);
                log_write_request("OTA Command", uuid16, buf, copy_len);
                ESP_LOGI(TAG, "OTA command: 0x%02X", buf[0]);

                // Send Accept/Reject notification
                // Format: [cmd_code, result] where result: 0x00=Accept, 0x01=Reject
                uint8_t response[2] = { buf[0], 0x00 };  // Always accept in mock
                gatt_send_notify(chr_handle_ota_command, response, 2);

                return 0;

            } else if (uuid16 == CHR_UUID_OTA_FW_RECEIVE) {
                // Firmware data packet - extract sector info and send ACK
                if (len < 4) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[8];
                os_mbuf_copydata(ctxt->om, 0, len > 8 ? 8 : len, buf);

                // Assume first 4 bytes contain sector/offset info
                uint32_t offset = buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
                ESP_LOGI(TAG, "OTA FW data: offset=0x%08lX, %d bytes", (unsigned long)offset, len);

                // Log only first 8 bytes to avoid spam
                log_write_request("OTA FW Receive", uuid16, buf, len > 8 ? 8 : len);

                // Send sector ACK notification
                // Format: [status, offset_bytes...] - echo offset with success
                uint8_t ack[5] = { 0x00, buf[0], buf[1], buf[2], buf[3] };  // 0x00 = success
                gatt_send_notify(chr_handle_ota_fw_receive, ack, 5);

                return 0;
            }
        }
    }
    return 0;
}

// Service 1: Device Information Service (DIS)
static int gatt_chr_access_dis(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_16) {
            uint16_t uuid16 = BLE_UUID16(uuid)->value;

            if (uuid16 == CHR_UUID_MODEL_NUMBER) {
                return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_model_number,
                                     mock_data_dis_model_number_len, "Model Number", uuid16);
            } else if (uuid16 == CHR_UUID_SERIAL_NUMBER) {
                return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_serial_number,
                                     mock_data_dis_serial_number_len, "Serial Number", uuid16);
            } else if (uuid16 == CHR_UUID_FW_REVISION) {
                return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_fw_revision,
                                     mock_data_dis_fw_revision_len, "FW Revision", uuid16);
            } else if (uuid16 == CHR_UUID_HW_REVISION) {
                return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_hw_revision,
                                     mock_data_dis_hw_revision_len, "HW Revision", uuid16);
            } else if (uuid16 == CHR_UUID_MANUFACTURER) {
                return gatt_read_data(ctxt, (const uint8_t *)mock_data_dis_manufacturer,
                                     mock_data_dis_manufacturer_len, "Manufacturer", uuid16);
            }
        }
        ESP_LOGW(TAG, "DIS: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// Service 2: Battery Service
static int gatt_chr_access_battery(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_16) {
            uint16_t uuid16 = BLE_UUID16(uuid)->value;
            if (uuid16 == CHR_UUID_BATTERY_LEVEL) {
                return gatt_read_data(ctxt, mock_data_battery_level,
                                     mock_data_battery_level_len, "Battery Level", uuid16);
            }
        }
        ESP_LOGW(TAG, "Battery: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// Service 4: Time Sync Service
static int gatt_chr_access_time_sync(uint16_t conn_handle, uint16_t attr_handle,
                                      struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        // Extract 16-bit UUID from 128-bit custom UUID
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            // Bytes 12-13 contain the short UUID in little-endian
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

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
        }
        ESP_LOGW(TAG, "Time Sync: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        // Extract 16-bit UUID from 128-bit custom UUID
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_CURRENT_TIME) {
                if (len != 4 && len != 6) {
                    ESP_LOGW(TAG, "Time Sync: Current Time invalid len %d", len);
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[6];
                os_mbuf_copydata(ctxt->om, 0, len, buf);
                memcpy(mock_data_time_current_time, buf, 4);
                memcpy(mock_data_time_last_sync, buf, 4);  // Last sync = time just written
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
        }
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// Service 5: Terminal Command Service
static int gatt_chr_access_terminal(uint16_t conn_handle, uint16_t attr_handle,
                                     struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_TERMINAL_STATUS) {
                return gatt_read_data(ctxt, mock_data_terminal_status,
                                     mock_data_terminal_status_len, "Terminal Status", uuid16);
            }
        }
        ESP_LOGW(TAG, "Terminal: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_TERMINAL_RX) {
                if (len > 200) {
                    ESP_LOGW(TAG, "Terminal: RX too long %d", len);
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[201];
                os_mbuf_copydata(ctxt->om, 0, len, buf);
                buf[len] = '\0';  // Null-terminate for logging
                log_write_request("Terminal RX", uuid16, buf, len);
                ESP_LOGI(TAG, "Terminal command: %s", (char*)buf);

                // Send mock response on Terminal TX
                // Format: "OK: <echoed_command>\n" or "ACK\n" for simple commands
                char response[220];
                int resp_len = snprintf(response, sizeof(response), "OK: %s\n", (char*)buf);
                if (resp_len > 0 && resp_len < (int)sizeof(response)) {
                    gatt_send_notify(chr_handle_terminal_tx, (uint8_t*)response, resp_len);

                    // Notify Command Status - execution state
                    // Format per TERM-03: [response_type, ascii_data...]
                    // Types: 0x00=Output, 0x01=Complete(success), 0x02=Complete(error), 0x03=InProgress
                    uint8_t cmd_status[2] = {
                        0x01,  // Command complete (success)
                        0x00   // No additional data
                    };
                    gatt_send_notify(chr_handle_terminal_status, cmd_status, 2);
                }

                return 0;
            }
        }
        return 0;
    }
    return 0;
}

// Service 6: Device Sensors Service
static int gatt_chr_access_sensors(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_SENSOR_STATUS) {
                return gatt_read_data(ctxt, mock_data_sensor_status,
                                     mock_data_sensor_status_len, "Sensor Status", uuid16);
            } else if (uuid16 == CHR_UUID_TEMPERATURE) {
                return gatt_read_data(ctxt, mock_data_temperature,
                                     mock_data_temperature_len, "Temperature", uuid16);
            } else if (uuid16 == CHR_UUID_HUMIDITY) {
                return gatt_read_data(ctxt, mock_data_humidity,
                                     mock_data_humidity_len, "Humidity", uuid16);
            } else if (uuid16 == CHR_UUID_MOTOR_STATUS) {
                return gatt_read_data(ctxt, mock_data_motor_status,
                                     mock_data_motor_status_len, "Motor Status", uuid16);
            } else if (uuid16 == CHR_UUID_LID_STATUS) {
                return gatt_read_data(ctxt, mock_data_lid_status,
                                     mock_data_lid_status_len, "Lid Status", uuid16);
            } else if (uuid16 == CHR_UUID_PILL_DETECTION) {
                return gatt_read_data(ctxt, mock_data_pill_detection,
                                     mock_data_pill_detection_len, "Pill Detection", uuid16);
            }
        }
        ESP_LOGW(TAG, "Sensors: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// Service 7: Device Control Service
static int gatt_chr_access_control(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_CONTROL_STATUS) {
                return gatt_read_data(ctxt, mock_data_control_status,
                                     mock_data_control_status_len, "Control Status", uuid16);
            } else if (uuid16 == CHR_UUID_POSITION) {
                return gatt_read_data(ctxt, mock_data_position,
                                     mock_data_position_len, "Position", uuid16);
            }
        }
        ESP_LOGW(TAG, "Control: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_CONTROL_COMMAND) {
                if (len < 1 || len > 2) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[2];
                os_mbuf_copydata(ctxt->om, 0, len, buf);
                log_write_request("Control Command", uuid16, buf, len);
                // Commands: 0x01=Home, 0x02=Rotate, 0x03=Extract, 0x04=Stop, 0x05=Calibrate
                ESP_LOGI(TAG, "Control command: 0x%02X", buf[0]);

                // Send Indicate response: [cmd_code, result_code, optional_data]
                // Result codes: 0x00=Success, 0x01=Busy, 0x02=Invalid, 0x03=Failed
                uint8_t response[3] = {
                    buf[0],     // Echo command code
                    0x00,       // Result: Success (mock always succeeds)
                    0x00        // Reserved/data
                };
                gatt_send_indicate(chr_handle_control_command, response, 3);

                // If Rotate command, notify Position change
                if (buf[0] == 0x02 && len >= 2) {  // Rotate command with position
                    uint8_t new_position = buf[1];
                    if (new_position <= 11) {  // Valid position 0-11
                        // Position format per CTRL-04: single byte 0-11
                        gatt_send_notify(chr_handle_position, &new_position, 1);
                        ESP_LOGI(TAG, "Position notification: slot %d", new_position);
                    }
                }

                // Also notify Control Status for any command
                // Format per Control Status: [state, last_cmd, last_result, current_pos]
                // States: 0x00=Idle, 0x01=Executing, 0x02=Error, 0x03=Calibrating
                uint8_t ctrl_status[4] = {
                    0x00,      // Idle (mock completes instantly)
                    buf[0],    // Last command code
                    0x00,      // Last result: Success
                    (buf[0] == 0x02 && len >= 2) ? buf[1] : 0x00  // Current position
                };
                gatt_send_notify(chr_handle_control_status, ctrl_status, 4);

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
        }
        return 0;
    }
    return 0;
}

// Service 8: Extract Pill Service
static int gatt_chr_access_extract(uint16_t conn_handle, uint16_t attr_handle,
                                    struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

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
        }
        ESP_LOGW(TAG, "Extract: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_SCHEDULE) {
                if (len != 84) {  // 14 entries x 6 bytes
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
                // buf[0]=cmd_type, buf[1]=position, buf[2]=confirmation (0x5A)
                ESP_LOGI(TAG, "Extract command: type=0x%02X pos=%d confirm=0x%02X",
                         buf[0], buf[1], buf[2]);

                // Validate confirmation byte (0x5A expected)
                uint8_t result = (buf[2] == 0x5A) ? 0x00 : 0x02;  // 0x00=Accept, 0x02=Invalid

                // Send Indicate response: [cmd_type, position, result]
                uint8_t response[3] = {
                    buf[0],     // Command type
                    buf[1],     // Position
                    result      // Result code
                };
                gatt_send_indicate(chr_handle_extract_command, response, 3);

                // Send Extract Status notification showing state transition
                // Format per EXTR-02: [state, current_pos, target_pos, error_code]
                // States: 0x00=Idle, 0x01=Rotating, 0x02=Extracting, 0x03=Verifying, 0x04=Complete, 0x05=Failed
                uint8_t status[4];
                if (result == 0x00) {  // Command accepted
                    // Simulate state progression: Rotating -> Complete
                    // First notify: Rotating to position
                    status[0] = 0x01;  // Rotating
                    status[1] = 0x00;  // Current position (start)
                    status[2] = buf[1]; // Target position
                    status[3] = 0x00;  // No error
                    gatt_send_notify(chr_handle_extract_status, status, 4);

                    // Second notify: Complete (mock instant completion)
                    status[0] = 0x04;  // Complete (success)
                    status[1] = buf[1]; // Current = target
                    status[2] = buf[1]; // Target position
                    status[3] = 0x00;  // No error
                    gatt_send_notify(chr_handle_extract_status, status, 4);
                } else {
                    // Command rejected - notify Failed state
                    status[0] = 0x05;  // Failed
                    status[1] = 0x00;
                    status[2] = buf[1];
                    status[3] = result;  // Error code from validation
                    gatt_send_notify(chr_handle_extract_status, status, 4);
                }

                return 0;
            }
        }
        return 0;
    }
    return 0;
}

// Service 9: Sub Drive Service
static int gatt_chr_access_sub_drive(uint16_t conn_handle, uint16_t attr_handle,
                                      struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_SUB_DRIVE_INFO) {
                return gatt_read_data(ctxt, mock_data_sub_drive_info,
                                     mock_data_sub_drive_info_len, "Sub Drive Info", uuid16);
            } else if (uuid16 == CHR_UUID_SUB_DRIVE_STATUS) {
                return gatt_read_data(ctxt, mock_data_sub_drive_status,
                                     mock_data_sub_drive_status_len, "Sub Drive Status", uuid16);
            } else if (uuid16 == CHR_UUID_PILL_COUNT) {
                return gatt_read_data(ctxt, mock_data_pill_count,
                                     mock_data_pill_count_len, "Pill Count", uuid16);
            } else if (uuid16 == CHR_UUID_MEDICATION_INFO) {
                return gatt_read_data(ctxt, mock_data_medication_info,
                                     mock_data_medication_info_len, "Medication Info", uuid16);
            }
        }
        ESP_LOGW(TAG, "Sub Drive: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    }
    return 0;
}

// Service 10: Notifications Service
static int gatt_chr_access_notif(uint16_t conn_handle, uint16_t attr_handle,
                                  struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_NOTIFICATION_CONFIG) {
                return gatt_read_data(ctxt, mock_data_notification_config,
                                     mock_data_notification_config_len, "Notification Config", uuid16);
            } else if (uuid16 == CHR_UUID_ALERT_STATUS) {
                return gatt_read_data(ctxt, mock_data_alert_status,
                                     mock_data_alert_status_len, "Alert Status", uuid16);
            }
        }
        ESP_LOGW(TAG, "Notifications: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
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
                // buf[0] = alert type to ack, or 0xFF for all
                ESP_LOGI(TAG, "Acknowledge alert: 0x%02X%s", buf[0],
                         buf[0] == 0xFF ? " (all)" : "");
                return 0;
            }
        }
        return 0;
    }
    return 0;
}

// Service 11: Offline Sync Service
static int gatt_chr_access_sync(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

            if (uuid16 == CHR_UUID_SYNC_STATUS) {
                return gatt_read_data(ctxt, mock_data_sync_status,
                                     mock_data_sync_status_len, "Sync Status", uuid16);
            } else if (uuid16 == CHR_UUID_LAST_SYNC_TIME) {
                return gatt_read_data(ctxt, mock_data_last_sync_time,
                                     mock_data_last_sync_time_len, "Last Sync Time", uuid16);
            }
        }
        ESP_LOGW(TAG, "Offline Sync: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_SYNC_CONTROL) {
                if (len < 1 || len > 5) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[5];
                os_mbuf_copydata(ctxt->om, 0, len, buf);
                log_write_request("Sync Control", uuid16, buf, len);
                // Commands: 0x01=Start, 0x02=Pause, 0x03=Resume, 0x04=Abort, 0x05=Complete
                ESP_LOGI(TAG, "Sync command: 0x%02X", buf[0]);

                // If Start command, stream a mock sync record via Sync Data
                if (buf[0] == 0x01) {  // Start Sync command
                    // Format per SYNC-02: [record_type, timestamp(4), sequence, payload...]
                    // Record types: 0x01=Extraction, 0x02=Error, 0x03=Telemetry, 0x04=State
                    uint8_t record[12] = {
                        0x01,              // Type: Extraction event
                        0x00, 0x00, 0x00, 0x00, // Timestamp placeholder
                        0x01,              // Sequence number
                        0x05,              // Position
                        0x00,              // Result: success
                        0x03,              // Duration: 3 seconds
                        75,                // Battery level
                        0x00, 0x00         // Padding
                    };
                    // Fill mock timestamp (could use time() if available)
                    uint32_t now = 1700000000;  // Mock Unix timestamp
                    record[1] = now & 0xFF;
                    record[2] = (now >> 8) & 0xFF;
                    record[3] = (now >> 16) & 0xFF;
                    record[4] = (now >> 24) & 0xFF;

                    gatt_send_notify(chr_handle_sync_data, record, 10);
                    ESP_LOGI(TAG, "Sync Data: sent mock extraction record");
                }

                // Sync Status notification: [state, pending(2), synced(2), progress]
                // States: 0x00=Idle, 0x01=Syncing, 0x02=Paused, 0x03=Error
                uint8_t sync_status[6] = {0};
                if (buf[0] == 0x01) {  // Start
                    sync_status[0] = 0x01;  // Syncing
                    sync_status[1] = 0x05;  // 5 records pending (mock)
                    sync_status[5] = 0;     // 0% progress
                    gatt_send_notify(chr_handle_sync_status, sync_status, 6);
                } else if (buf[0] == 0x05) {  // Complete
                    sync_status[0] = 0x00;  // Idle
                    sync_status[3] = 0x05;  // 5 records synced (mock)
                    sync_status[5] = 100;   // 100% progress
                    gatt_send_notify(chr_handle_sync_status, sync_status, 6);
                }

                // Send Indicate response: [cmd_code, result]
                uint8_t response[2] = {
                    buf[0],     // Echo command code
                    0x00        // Result: Success
                };
                gatt_send_indicate(chr_handle_sync_control, response, 2);

                return 0;
            }
        }
        return 0;
    }
    return 0;
}

// Service 12: Sound File Service
static int gatt_chr_access_sound(uint16_t conn_handle, uint16_t attr_handle,
                                  struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);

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
        }
        ESP_LOGW(TAG, "Sound: Unknown characteristic UUID");
        return BLE_ATT_ERR_UNLIKELY;
    } else if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        ble_uuid_t *uuid = (ble_uuid_t *)ctxt->chr->uuid;
        if (uuid->type == BLE_UUID_TYPE_128) {
            ble_uuid128_t *uuid128 = (ble_uuid128_t *)uuid;
            uint16_t uuid16 = uuid128->value[12] | (uuid128->value[13] << 8);
            uint16_t len = OS_MBUF_PKTLEN(ctxt->om);

            if (uuid16 == CHR_UUID_SOUND_CONTROL) {
                if (len < 1 || len > 6) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[6];
                os_mbuf_copydata(ctxt->om, 0, len, buf);
                log_write_request("Sound Control", uuid16, buf, len);
                // Commands: 0x01=Play, 0x02=Stop, 0x03=Upload Start, 0x04=Upload End, 0x05=Delete
                ESP_LOGI(TAG, "Sound command: 0x%02X", buf[0]);

                // Send Indicate response: [cmd_code, result]
                uint8_t response[2] = {
                    buf[0],     // Echo command code
                    0x00        // Result: Success
                };
                gatt_send_indicate(chr_handle_sound_control, response, 2);

                return 0;
            } else if (uuid16 == CHR_UUID_SOUND_UPLOAD) {
                // Write-without-response for streaming audio data
                // Packet: bytes 0-1 = sequence (uint16 LE), bytes 2-N = PCM data
                if (len < 2) {
                    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
                }
                uint8_t buf[250];  // Max packet size
                uint16_t copy_len = len > 250 ? 250 : len;
                os_mbuf_copydata(ctxt->om, 0, copy_len, buf);
                uint16_t seq = buf[0] | (buf[1] << 8);
                ESP_LOGI(TAG, "Sound Upload: seq=%d, %d bytes data", seq, len - 2);
                // Log only first few bytes to avoid spam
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
        }
        return 0;
    }
    return 0;
}

// =============================================================================
// CHARACTERISTIC VALUE HANDLES (for Notify/Indicate)
// =============================================================================

// Service 2: Battery Service
static uint16_t chr_handle_battery_level;

// Service 3: BLE OTA Service
static uint16_t chr_handle_ota_fw_receive;
static uint16_t chr_handle_ota_command;

// Service 5: Terminal Command Service
static uint16_t chr_handle_terminal_tx;
static uint16_t chr_handle_terminal_status;

// Service 6: Device Sensors Service
static uint16_t chr_handle_sensor_status;
static uint16_t chr_handle_temperature;
static uint16_t chr_handle_humidity;
static uint16_t chr_handle_motor_status;
static uint16_t chr_handle_lid_status;
static uint16_t chr_handle_pill_detection;

// Service 7: Device Control Service
static uint16_t chr_handle_control_command;
static uint16_t chr_handle_control_status;
static uint16_t chr_handle_position;

// Service 8: Extract Pill Service
static uint16_t chr_handle_extract_command;
static uint16_t chr_handle_extract_status;

// Service 9: Sub Drive Service
static uint16_t chr_handle_sub_drive_info;
static uint16_t chr_handle_sub_drive_status;
static uint16_t chr_handle_pill_count;

// Service 10: Notifications Service
static uint16_t chr_handle_notification;
static uint16_t chr_handle_alert_status;

// Service 11: Offline Sync Service
static uint16_t chr_handle_sync_control;
static uint16_t chr_handle_sync_data;
static uint16_t chr_handle_sync_status;

// Service 12: Sound File Service
static uint16_t chr_handle_sound_control;

// =============================================================================
// GATT SERVICE DEFINITIONS
// =============================================================================

// NOTE: Read-only characteristics (DIS, Battery, Last Sync, Sensors, Control Status,
// Extract Status/History, Sub Drive, Alert Status, Sync Status/Data/Time, Sound List)
// are protected by NimBLE's GATT property enforcement. Attempting to write to them
// returns BLE_ATT_ERR_WRITE_NOT_PERMITTED automatically. (GATT-03 requirement)

static const struct ble_gatt_svc_def gatt_svr_svcs[] = {

    // =========================================================================
    // Service 1: Device Information Service (DIS)
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_DIS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MODEL_NUMBER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_SERIAL_NUMBER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_FW_REVISION),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_HW_REVISION),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_MANUFACTURER),
                .access_cb = gatt_chr_access_dis,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 }, // No more characteristics in this service
        },
    },

    // =========================================================================
    // Service 2: Battery Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(SVC_UUID_BATTERY),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(CHR_UUID_BATTERY_LEVEL),
                .access_cb = gatt_chr_access_battery,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_battery_level,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 3: BLE OTA Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OTA),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_FW_RECEIVE),
                .access_cb = gatt_chr_access_ota,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_ota_fw_receive,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_COMMAND),
                .access_cb = gatt_chr_access_ota,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_ota_command,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 4: Time Sync Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TIME_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CURRENT_TIME),
                .access_cb = gatt_chr_access_time_sync,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TIME_ZONE),
                .access_cb = gatt_chr_access_time_sync,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_DST_OFFSET),
                .access_cb = gatt_chr_access_time_sync,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC),
                .access_cb = gatt_chr_access_time_sync,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 5: Terminal Command Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_TERMINAL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_TX),
                .access_cb = gatt_chr_access_terminal,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_terminal_tx,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_RX),
                .access_cb = gatt_chr_access_terminal,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TERMINAL_STATUS),
                .access_cb = gatt_chr_access_terminal,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_terminal_status,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 6: Device Sensors Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SENSORS),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SENSOR_STATUS),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sensor_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_TEMPERATURE),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_temperature,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_HUMIDITY),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_humidity,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MOTOR_STATUS),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_motor_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LID_STATUS),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_lid_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_PILL_DETECTION),
                .access_cb = gatt_chr_access_sensors,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_pill_detection,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 7: Device Control Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_CONTROL),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_COMMAND),
                .access_cb = gatt_chr_access_control,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_control_command,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_CONTROL_STATUS),
                .access_cb = gatt_chr_access_control,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_control_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_POSITION),
                .access_cb = gatt_chr_access_control,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_position,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 8: Extract Pill Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_EXTRACT),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_COMMAND),
                .access_cb = gatt_chr_access_extract,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_extract_command,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_STATUS),
                .access_cb = gatt_chr_access_extract,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_extract_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_EXTRACT_HISTORY),
                .access_cb = gatt_chr_access_extract,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SCHEDULE),
                .access_cb = gatt_chr_access_extract,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 9: Sub Drive Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SUB_DRIVE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_INFO),
                .access_cb = gatt_chr_access_sub_drive,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sub_drive_info,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SUB_DRIVE_STATUS),
                .access_cb = gatt_chr_access_sub_drive,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sub_drive_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_PILL_COUNT),
                .access_cb = gatt_chr_access_sub_drive,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_pill_count,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_MEDICATION_INFO),
                .access_cb = gatt_chr_access_sub_drive,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 10: Notifications Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_NOTIF),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION),
                .access_cb = gatt_chr_access_notif,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_notification,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_NOTIFICATION_CONFIG),
                .access_cb = gatt_chr_access_notif,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ALERT_STATUS),
                .access_cb = gatt_chr_access_notif,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_alert_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_ACKNOWLEDGE),
                .access_cb = gatt_chr_access_notif,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 11: Offline Sync Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_OFFLINE_SYNC),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_CONTROL),
                .access_cb = gatt_chr_access_sync,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_sync_control,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_DATA),
                .access_cb = gatt_chr_access_sync,
                .flags = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sync_data,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SYNC_STATUS),
                .access_cb = gatt_chr_access_sync,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &chr_handle_sync_status,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_LAST_SYNC_TIME),
                .access_cb = gatt_chr_access_sync,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },

    // =========================================================================
    // Service 12: Sound File Service
    // =========================================================================
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BQ_UUID128_DECLARE(SVC_UUID_SOUND),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONTROL),
                .access_cb = gatt_chr_access_sound,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_INDICATE,
                .val_handle = &chr_handle_sound_control,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_UPLOAD),
                .access_cb = gatt_chr_access_sound,
                .flags = BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_LIST),
                .access_cb = gatt_chr_access_sound,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_SOUND_CONFIG),
                .access_cb = gatt_chr_access_sound,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BQ_UUID128_DECLARE(CHR_UUID_VOLUME),
                .access_cb = gatt_chr_access_sound,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 },
        },
    },

    { 0 }, // No more services
};

// =============================================================================
// GATT SERVER INITIALIZATION
// =============================================================================

int gatt_svr_init(void) {
    int rc;

    ble_svc_gatt_init();

    rc = ble_gatts_count_cfg(gatt_svr_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_count_cfg failed: %d", rc);
        return rc;
    }

    rc = ble_gatts_add_svcs(gatt_svr_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_add_svcs failed: %d", rc);
        return rc;
    }

    // Initialize mock data (sets time-based values)
    mock_data_init();

    ESP_LOGI(TAG, "GATT server initialized: 12 services, 45 characteristics");
    return 0;
}

// =============================================================================
// CHARACTERISTIC HANDLE GETTERS (for notifications/indications)
// =============================================================================

uint16_t gatt_get_handle_battery_level(void) {
    return chr_handle_battery_level;
}

uint16_t gatt_get_handle_terminal_tx(void) {
    return chr_handle_terminal_tx;
}

uint16_t gatt_get_handle_terminal_status(void) {
    return chr_handle_terminal_status;
}

uint16_t gatt_get_handle_control_command(void) {
    return chr_handle_control_command;
}

uint16_t gatt_get_handle_control_status(void) {
    return chr_handle_control_status;
}

uint16_t gatt_get_handle_extract_command(void) {
    return chr_handle_extract_command;
}

uint16_t gatt_get_handle_extract_status(void) {
    return chr_handle_extract_status;
}

uint16_t gatt_get_handle_sync_control(void) {
    return chr_handle_sync_control;
}

uint16_t gatt_get_handle_sync_status(void) {
    return chr_handle_sync_status;
}

uint16_t gatt_get_handle_sound_control(void) {
    return chr_handle_sound_control;
}

// =============================================================================
// NOTIFICATION HELPERS (for Phase 5 background tasks)
// =============================================================================

// Send battery level notification (callable from dynamic mock engine in Phase 5)
int gatt_notify_battery_level(void) {
    uint8_t level = mock_data_get_battery_level();
    return gatt_send_notify(chr_handle_battery_level, &level, 1);
}

// Send mock notification event (callable for testing notification service)
int gatt_notify_mock_event(void) {
    // Mock event format: [type, timestamp(4), priority, payload(4)]
    // Type: 0x01=Extraction, 0x02=Battery, 0x03=Alert, 0x04=Reminder
    uint8_t event[10] = {
        0x04,                   // Type: Reminder
        0x00, 0x00, 0x00, 0x00, // Timestamp (placeholder)
        0x02,                   // Priority: Medium
        0x01, 0x02, 0x03, 0x04  // Payload
    };
    return gatt_send_notify(chr_handle_notification, event, sizeof(event));
}

// =============================================================================
// SENSOR NOTIFICATION HELPERS (for Phase 5 dynamic mock engine)
// =============================================================================

int gatt_notify_sensor_status(const uint8_t *data, size_t len) {
    // Sensor Status: 2 bytes [status_flags, error_flags]
    if (len != 2) return -1;
    return gatt_send_notify(chr_handle_sensor_status, data, len);
}

int gatt_notify_temperature(int16_t temp_celsius_x100) {
    // Temperature: 2 bytes int16 in 0.01C units
    uint8_t data[2] = {
        temp_celsius_x100 & 0xFF,
        (temp_celsius_x100 >> 8) & 0xFF
    };
    return gatt_send_notify(chr_handle_temperature, data, 2);
}

int gatt_notify_humidity(uint16_t humidity_x100) {
    // Humidity: 2 bytes uint16 in 0.01% units
    uint8_t data[2] = {
        humidity_x100 & 0xFF,
        (humidity_x100 >> 8) & 0xFF
    };
    return gatt_send_notify(chr_handle_humidity, data, 2);
}

int gatt_notify_motor_status(uint8_t current_pos, uint8_t target_pos,
                              uint8_t state, uint8_t error) {
    // Motor Status: 4 bytes [current, target, state, error]
    // States: 0x00=Idle, 0x01=Moving, 0x02=Homing, 0x03=Error
    uint8_t data[4] = { current_pos, target_pos, state, error };
    return gatt_send_notify(chr_handle_motor_status, data, 4);
}

int gatt_notify_lid_status(uint8_t is_open) {
    // Lid Status: 1 byte (0=closed, 1=open)
    return gatt_send_notify(chr_handle_lid_status, &is_open, 1);
}

int gatt_notify_pill_detection(uint16_t presence_bitmap) {
    // Pill Detection: 2 bytes uint16 bitmap (bit N = slot N has pill)
    uint8_t data[2] = {
        presence_bitmap & 0xFF,
        (presence_bitmap >> 8) & 0xFF
    };
    return gatt_send_notify(chr_handle_pill_detection, data, 2);
}
