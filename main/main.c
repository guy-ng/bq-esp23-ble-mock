#include "esp_log.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "ble_gap.h"
#include "gatt_svr.h"
#include "mock_engine.h"
#include "led_indicator.h"

static const char *TAG = "MAIN";

static void ble_host_task(void *param) {
    ESP_LOGI(TAG, "BLE host task started");
    nimble_port_run();  // Blocks until nimble_port_stop()
    nimble_port_freertos_deinit();
}

static void on_sync(void) {
    // Called when NimBLE host and controller sync
    ESP_LOGI(TAG, "NimBLE host synced");
    ble_gap_advertise_start();

    // Start LED blinking (advertising)
    led_indicator_set_state(LED_STATE_BLINKING);

    // Start mock engine - battery drains while advertising (realistic behavior)
    mock_engine_start();
}

static void on_reset(int reason) {
    ESP_LOGW(TAG, "NimBLE reset (reason=%d)", reason);
}

void app_main(void) {
    ESP_LOGI(TAG, "BQ-Mock BLE Peripheral starting...");

    // Initialize NVS (required for NimBLE)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize NimBLE
    ret = nimble_port_init();
    ESP_ERROR_CHECK(ret);

    // Configure NimBLE host
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sm_bonding = 0;       // No bonding
    ble_hs_cfg.sm_mitm = 0;          // No MITM
    ble_hs_cfg.sm_sc = 0;            // No secure connections
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;  // No IO capability

    // Initialize GAP and GATT services
    ble_svc_gap_init();
    ble_svc_gap_device_name_set("BQ-Mock");
    ble_gap_init();
    gatt_svr_init();  // Register all GATT services (stub for now, Plan 01-02 will populate)

    // Initialize mock engine
    mock_engine_init();

    // Initialize LED indicator
    led_indicator_init();

    // Start NimBLE host task
    nimble_port_freertos_init(ble_host_task);

    ESP_LOGI(TAG, "BQ-Mock initialization complete");
}
