#include "mock_engine.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "MOCK_ENGINE";

// Battery drain interval: 6 seconds for demo (600ms would be 10x speed for testing)
// Production would use 60000ms (1 minute) for realistic 1% per minute drain
#define MOCK_ENGINE_BATTERY_INTERVAL_MS 6000

// Task handle for battery drain task
static TaskHandle_t battery_task_handle = NULL;

// Engine running state
static bool engine_running = false;

// Forward declarations
static void battery_drain_task(void *param);

void mock_engine_init(void) {
    ESP_LOGI(TAG, "Initializing mock engine");
    engine_running = false;
    battery_task_handle = NULL;
}

void mock_engine_start(void) {
    if (engine_running) {
        ESP_LOGW(TAG, "Mock engine already running");
        return;
    }

    ESP_LOGI(TAG, "Starting mock engine tasks");
    engine_running = true;

    // Create battery drain task
    BaseType_t result = xTaskCreate(
        battery_drain_task,
        "battery_drain",
        2048,  // Stack size
        NULL,  // Parameters
        5,     // Priority
        &battery_task_handle
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create battery drain task");
        engine_running = false;
        battery_task_handle = NULL;
    } else {
        ESP_LOGI(TAG, "Battery drain task started");
    }
}

void mock_engine_stop(void) {
    if (!engine_running) {
        ESP_LOGW(TAG, "Mock engine not running");
        return;
    }

    ESP_LOGI(TAG, "Stopping mock engine tasks");
    engine_running = false;

    // Delete battery task if running
    if (battery_task_handle != NULL) {
        vTaskDelete(battery_task_handle);
        battery_task_handle = NULL;
        ESP_LOGI(TAG, "Battery drain task stopped");
    }
}

static void battery_drain_task(void *param) {
    ESP_LOGI(TAG, "Battery drain task running");

    // Task implementation will be added in Task 2
    while (engine_running) {
        vTaskDelay(pdMS_TO_TICKS(MOCK_ENGINE_BATTERY_INTERVAL_MS));
    }

    // Clean up on exit
    battery_task_handle = NULL;
    vTaskDelete(NULL);
}
