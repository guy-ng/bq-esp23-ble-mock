#include "mock_engine.h"
#include "mock_data.h"
#include "gatt_svr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"

static const char *TAG = "MOCK_ENGINE";

// Battery drain interval: 6 seconds for demo (600ms would be 10x speed for testing)
// Production would use 60000ms (1 minute) for realistic 1% per minute drain
#define MOCK_ENGINE_BATTERY_INTERVAL_MS 6000

// Sensor drift interval: 5 seconds for realistic gradual changes
#define MOCK_ENGINE_SENSOR_INTERVAL_MS 5000

// Temperature drift configuration (values in 0.01 C units)
#define TEMP_MIN 2200   // 22.00 C
#define TEMP_MAX 2600   // 26.00 C
#define TEMP_STEP 10    // 0.10 C max change per tick

// Humidity drift configuration (values in 0.01% units)
#define HUMIDITY_MIN 4000   // 40.00%
#define HUMIDITY_MAX 6000   // 60.00%
#define HUMIDITY_STEP 50    // 0.50% max change per tick

// Extraction state machine timing (milliseconds)
#define EXTRACT_ROTATE_MS 1500    // 1.5 seconds rotating
#define EXTRACT_EXTRACT_MS 2000   // 2 seconds extracting
#define EXTRACT_VERIFY_MS 1000    // 1 second verifying

// Task handles
static TaskHandle_t battery_task_handle = NULL;
static TaskHandle_t sensor_task_handle = NULL;
static TaskHandle_t extraction_task_handle = NULL;

// Engine running state
static bool engine_running = false;

// Extraction state machine state
static volatile uint8_t extraction_current_state = EXTRACT_STATE_IDLE;
static volatile uint8_t extraction_target_position = 0;

// Forward declarations
static void battery_drain_task(void *param);
static void sensor_drift_task(void *param);
static void extraction_state_machine_task(void *param);

// =============================================================================
// EXTRACTION STATE MACHINE
// =============================================================================

static void send_extract_status(uint8_t state, uint8_t current_pos, uint8_t target_pos, uint8_t error) {
    uint8_t status[4] = {state, current_pos, target_pos, error};
    gatt_send_notify(gatt_get_handle_extract_status(), status, 4);
    ESP_LOGI(TAG, "Extract status: state=%d pos=%d/%d err=%d", state, current_pos, target_pos, error);
}

static void extraction_state_machine_task(void *param) {
    uint8_t target = extraction_target_position;
    ESP_LOGI(TAG, "Extraction state machine started for position %d", target);

    // State 1: Rotating (1.5s)
    extraction_current_state = EXTRACT_STATE_ROTATING;
    send_extract_status(EXTRACT_STATE_ROTATING, 0, target, 0);
    vTaskDelay(pdMS_TO_TICKS(EXTRACT_ROTATE_MS));

    // State 2: Extracting (2s)
    extraction_current_state = EXTRACT_STATE_EXTRACTING;
    send_extract_status(EXTRACT_STATE_EXTRACTING, target, target, 0);
    vTaskDelay(pdMS_TO_TICKS(EXTRACT_EXTRACT_MS));

    // State 3: Verifying (1s)
    extraction_current_state = EXTRACT_STATE_VERIFYING;
    send_extract_status(EXTRACT_STATE_VERIFYING, target, target, 0);
    vTaskDelay(pdMS_TO_TICKS(EXTRACT_VERIFY_MS));

    // State 4: Complete or Failed (~10% failure rate)
    uint32_t rand = esp_random() % 100;
    if (rand < 10) {
        // Failure (10% chance)
        extraction_current_state = EXTRACT_STATE_FAILED;
        send_extract_status(EXTRACT_STATE_FAILED, target, target, 0x01); // Error: mechanical
    } else {
        // Success (90% chance)
        extraction_current_state = EXTRACT_STATE_COMPLETE;
        send_extract_status(EXTRACT_STATE_COMPLETE, target, target, 0);
    }

    // Brief delay then return to idle
    vTaskDelay(pdMS_TO_TICKS(500));
    extraction_current_state = EXTRACT_STATE_IDLE;

    // Clean up task
    extraction_task_handle = NULL;
    vTaskDelete(NULL);
}

void mock_engine_start_extraction(uint8_t target_position) {
    if (extraction_current_state != EXTRACT_STATE_IDLE) {
        ESP_LOGW(TAG, "Extraction already in progress (state=%d)", extraction_current_state);
        return;
    }

    extraction_target_position = target_position;
    extraction_current_state = EXTRACT_STATE_ROTATING;

    BaseType_t result = xTaskCreate(
        extraction_state_machine_task,
        "extract_sm",
        2048,
        NULL,
        6,  // Higher priority than sensor tasks
        &extraction_task_handle
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create extraction state machine task");
        extraction_current_state = EXTRACT_STATE_IDLE;
        extraction_task_handle = NULL;
    } else {
        ESP_LOGI(TAG, "Starting extraction to position %d", target_position);
    }
}

uint8_t mock_engine_get_extraction_state(void) {
    return extraction_current_state;
}

// =============================================================================
// MOCK ENGINE LIFECYCLE
// =============================================================================

void mock_engine_init(void) {
    ESP_LOGI(TAG, "Initializing mock engine");
    engine_running = false;
    battery_task_handle = NULL;
    sensor_task_handle = NULL;
    extraction_task_handle = NULL;
    extraction_current_state = EXTRACT_STATE_IDLE;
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
        return;
    } else {
        ESP_LOGI(TAG, "Battery drain task started");
    }

    // Create sensor drift task
    result = xTaskCreate(
        sensor_drift_task,
        "sensor_drift",
        2048,  // Stack size
        NULL,  // Parameters
        4,     // Priority
        &sensor_task_handle
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sensor drift task");
        sensor_task_handle = NULL;
    } else {
        ESP_LOGI(TAG, "Sensor drift task started");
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

    // Delete sensor task if running
    if (sensor_task_handle != NULL) {
        vTaskDelete(sensor_task_handle);
        sensor_task_handle = NULL;
        ESP_LOGI(TAG, "Sensor drift task stopped");
    }
}

static void battery_drain_task(void *param) {
    ESP_LOGI(TAG, "Battery drain task running");

    while (engine_running) {
        // Get current battery level
        uint8_t level = mock_data_get_battery_level();

        // Drain or reset logic
        if (level > 5) {
            // Decrement battery level
            level = level - 1;
            mock_data_set_battery_level(level);
            ESP_LOGI(TAG, "Battery: %d%%", level);
        } else {
            // Reset to 100% when reaching threshold
            mock_data_set_battery_level(100);
            ESP_LOGI(TAG, "Battery: 100%% (reset from low)");
        }

        // Notify subscribed clients of battery level change
        gatt_notify_battery_level();

        // Wait for next drain interval
        vTaskDelay(pdMS_TO_TICKS(MOCK_ENGINE_BATTERY_INTERVAL_MS));
    }

    // Clean up on exit
    battery_task_handle = NULL;
    vTaskDelete(NULL);
}

static void sensor_drift_task(void *param) {
    ESP_LOGI(TAG, "Sensor drift task running");

    while (engine_running) {
        // Get current temperature
        int16_t current_temp = mock_data_get_temperature();

        // Generate drift using esp_random(): drift in range [-TEMP_STEP, +TEMP_STEP]
        uint32_t rand_val = esp_random() % (2 * TEMP_STEP + 1);
        int16_t temp_drift = (int16_t)rand_val - TEMP_STEP;
        int16_t new_temp = current_temp + temp_drift;

        // Clamp to range
        if (new_temp < TEMP_MIN) new_temp = TEMP_MIN;
        if (new_temp > TEMP_MAX) new_temp = TEMP_MAX;

        // Update temperature
        mock_data_set_temperature(new_temp);

        // Notify subscribed clients
        gatt_notify_temperature(new_temp);

        // Get current humidity
        uint16_t current_humidity = mock_data_get_humidity();

        // Generate drift using esp_random(): drift in range [-HUMIDITY_STEP, +HUMIDITY_STEP]
        rand_val = esp_random() % (2 * HUMIDITY_STEP + 1);
        int16_t humidity_drift = (int16_t)rand_val - HUMIDITY_STEP;
        int16_t new_humidity = (int16_t)current_humidity + humidity_drift;

        // Clamp to range
        if (new_humidity < HUMIDITY_MIN) new_humidity = HUMIDITY_MIN;
        if (new_humidity > HUMIDITY_MAX) new_humidity = HUMIDITY_MAX;

        // Update humidity
        mock_data_set_humidity((uint16_t)new_humidity);

        // Notify subscribed clients
        gatt_notify_humidity((uint16_t)new_humidity);

        // Log sensor values
        ESP_LOGI(TAG, "Sensors: T=%.2fC H=%.2f%%", new_temp / 100.0, new_humidity / 100.0);

        // Wait for next drift interval
        vTaskDelay(pdMS_TO_TICKS(MOCK_ENGINE_SENSOR_INTERVAL_MS));
    }

    // Clean up on exit
    sensor_task_handle = NULL;
    vTaskDelete(NULL);
}
