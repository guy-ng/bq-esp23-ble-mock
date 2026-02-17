#include "ble_gap.h"
#include "esp_log.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "services/gap/ble_svc_gap.h"
#include "led_indicator.h"

static const char *TAG = "BLE";

// Connection handle tracking
static uint16_t g_conn_handle = BLE_HS_CONN_HANDLE_NONE;

// Forward declarations
static int ble_gap_event_handler(struct ble_gap_event *event, void *arg);

void bq_ble_gap_init(void) {
    // Set preferred MTU to 247
    ble_att_set_preferred_mtu(247);
    ESP_LOGI(TAG, "GAP initialized, MTU preference set to 247");
}

void bq_ble_gap_advertise_start(void) {
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;
    struct ble_hs_adv_fields rsp_fields;
    int rc;

    // Prepare advertising data (flags + 16-bit DIS UUID + TX power)
    memset(&fields, 0, sizeof(fields));
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.tx_pwr_lvl_is_present = 1;
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;

    // Add DIS 16-bit UUID
    fields.uuids16 = (ble_uuid16_t[]){
        BLE_UUID16_INIT(0x180A)  // Device Information Service
    };
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 0;

    // Add OTA 128-bit UUID to advertising data
    // BQ base: 0000XXXX-BE5F-4B23-A088-B4F9C2D3E6A1, short=0x8018
    static const ble_uuid128_t adv_uuids128[] = {
        BLE_UUID128_INIT(0xa1, 0xe6, 0xd3, 0xc2, 0xf9, 0xb4, 0x88, 0xa0,
                         0x23, 0x4b, 0x5f, 0xbe, 0x18, 0x80, 0x00, 0x00)
    };
    fields.uuids128 = adv_uuids128;
    fields.num_uuids128 = 1;
    fields.uuids128_is_complete = 0;  // More services available after connection

    rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "Failed to set advertising data: %d", rc);
        return;
    }

    // Prepare scan response data (name + Device Control 128-bit UUID)
    // Split strategy: OTA UUID in adv data, Control UUID in scan response
    // Adv data: flags(3) + tx_power(3) + uuid16(4) + uuid128(18) = 28 bytes
    // Scan rsp: name(9) + uuid128(18) = 27 bytes
    memset(&rsp_fields, 0, sizeof(rsp_fields));
    rsp_fields.name = (uint8_t *)"BQ-Mock";
    rsp_fields.name_len = strlen("BQ-Mock");
    rsp_fields.name_is_complete = 1;

    // Add Device Control 128-bit UUID to scan response
    // BQ base: 0000XXXX-BE5F-4B23-A088-B4F9C2D3E6A1, short=0x1805
    static const ble_uuid128_t rsp_uuids128[] = {
        BLE_UUID128_INIT(0xa1, 0xe6, 0xd3, 0xc2, 0xf9, 0xb4, 0x88, 0xa0,
                         0x23, 0x4b, 0x5f, 0xbe, 0x05, 0x18, 0x00, 0x00)
    };
    rsp_fields.uuids128 = rsp_uuids128;
    rsp_fields.num_uuids128 = 1;
    rsp_fields.uuids128_is_complete = 0;  // More services available after connection

    rc = ble_gap_adv_rsp_set_fields(&rsp_fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "Failed to set scan response data: %d", rc);
        return;
    }

    // Configure advertising parameters
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;  // Connectable undirected
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;  // General discoverable
    adv_params.itvl_min = BLE_GAP_ADV_ITVL_MS(100);
    adv_params.itvl_max = BLE_GAP_ADV_ITVL_MS(200);

    // Start advertising
    rc = ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, BLE_HS_FOREVER,
                           &adv_params, ble_gap_event_handler, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "Failed to start advertising: %d", rc);
        return;
    }

    ESP_LOGI(TAG, "Advertising started");
}

static int ble_gap_event_handler(struct ble_gap_event *event, void *arg) {
    struct ble_gap_conn_desc desc;
    int rc;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        // Connection established
        ESP_LOGI(TAG, "Connected (handle=%d, status=%d)",
                 event->connect.conn_handle, event->connect.status);

        if (event->connect.status == 0) {
            // Connection successful, store handle and log peer address
            g_conn_handle = event->connect.conn_handle;
            rc = ble_gap_conn_find(event->connect.conn_handle, &desc);
            if (rc == 0) {
                ESP_LOGI(TAG, "Peer address: %02x:%02x:%02x:%02x:%02x:%02x",
                         desc.peer_id_addr.val[5], desc.peer_id_addr.val[4],
                         desc.peer_id_addr.val[3], desc.peer_id_addr.val[2],
                         desc.peer_id_addr.val[1], desc.peer_id_addr.val[0]);
            }
            // Set LED solid (connected)
            led_indicator_set_state(LED_STATE_SOLID);
        } else {
            // Connection failed, restart advertising
            ESP_LOGW(TAG, "Connection failed, restarting advertising");
            bq_ble_gap_advertise_start();
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        // Disconnected, clear connection handle
        g_conn_handle = BLE_HS_CONN_HANDLE_NONE;
        ESP_LOGI(TAG, "Disconnected (reason=%d), restarting advertising",
                 event->disconnect.reason);
        // Set LED blinking (advertising restarts)
        led_indicator_set_state(LED_STATE_BLINKING);
        bq_ble_gap_advertise_start();
        break;

    case BLE_GAP_EVENT_MTU:
        // MTU negotiated
        ESP_LOGI(TAG, "MTU negotiated to %d (handle=%d)",
                 event->mtu.value, event->mtu.conn_handle);
        break;

    case BLE_GAP_EVENT_SUBSCRIBE:
        // Client subscribed/unsubscribed to notifications/indications
        if (event->subscribe.cur_notify || event->subscribe.cur_indicate) {
            ESP_LOGI(TAG, "Subscribed: attr_handle=0x%04X (notify=%d, indicate=%d)",
                     event->subscribe.attr_handle,
                     event->subscribe.cur_notify, event->subscribe.cur_indicate);
        } else {
            ESP_LOGI(TAG, "Unsubscribed: attr_handle=0x%04X",
                     event->subscribe.attr_handle);
        }
        break;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        // Advertising completed (timeout or manual stop)
        ESP_LOGI(TAG, "Advertising complete, restarting");
        // Ensure LED stays blinking
        led_indicator_set_state(LED_STATE_BLINKING);
        bq_ble_gap_advertise_start();
        break;

    case BLE_GAP_EVENT_CONN_UPDATE:
        // Connection parameters updated
        rc = ble_gap_conn_find(event->conn_update.conn_handle, &desc);
        if (rc == 0) {
            ESP_LOGI(TAG, "Connection updated (handle=%d, interval=%d, latency=%d, timeout=%d)",
                     event->conn_update.conn_handle,
                     desc.conn_itvl, desc.conn_latency, desc.supervision_timeout);
        } else {
            ESP_LOGI(TAG, "Connection updated (handle=%d, status=%d)",
                     event->conn_update.conn_handle, event->conn_update.status);
        }
        break;

    default:
        ESP_LOGD(TAG, "Unhandled GAP event: %d", event->type);
        break;
    }

    return 0;
}

uint16_t bq_ble_get_conn_handle(void) {
    return g_conn_handle;
}
