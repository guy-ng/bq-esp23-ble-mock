#include "mock_engine.h"
#include "mock_data.h"
#include "gatt_svr.h"
#include "gatt_helpers.h"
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

// Sync state machine configuration
#define SYNC_RECORD_DELAY_MS 300   // 300ms between records for visible progress
#define SYNC_TOTAL_RECORDS 8       // Mix of extraction, telemetry, state change records

// Task handles
static TaskHandle_t battery_task_handle = NULL;
static TaskHandle_t sensor_task_handle = NULL;
static TaskHandle_t extraction_task_handle = NULL;
static TaskHandle_t sync_task_handle = NULL;

// Engine running state
static bool engine_running = false;

// Extraction state machine state
static volatile uint8_t extraction_current_state = EXTRACT_STATE_IDLE;
static volatile uint8_t extraction_target_position = 0;

// Sync state machine state
static volatile uint8_t sync_current_state = SYNC_STATE_IDLE;
static volatile uint32_t sync_start_timestamp = 0;
static volatile bool sync_paused = false;

// Forward declarations
static void battery_drain_task(void *param);
static void sensor_drift_task(void *param);
static void extraction_state_machine_task(void *param);
static void sync_state_machine_task(void *param);

// =============================================================================
// EXTRACTION STATE MACHINE
// =============================================================================

static void send_extract_status(uint8_t state, uint8_t current_pos, uint8_t target_pos, uint8_t error) {
    uint8_t status[4] = {state, current_pos, target_pos, error};
    gatt_send_notify(g_handle_table[HDL_EXTRACT_STATUS], status, 4);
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
// SYNC STATE MACHINE
// =============================================================================

static void sync_state_machine_task(void *param) {
    ESP_LOGI(TAG, "Sync state machine started from timestamp %u", (unsigned)sync_start_timestamp);

    sync_current_state = SYNC_STATE_SYNCING;

    // Generate SYNC_TOTAL_RECORDS mock records with varied types
    // Record format: [type, timestamp(4), sequence, payload...]
    // Types: 0x01=Extraction, 0x03=Telemetry, 0x04=State change

    uint16_t records_pending = SYNC_TOTAL_RECORDS;
    uint16_t records_synced = 0;

    // Get base timestamp (24 hours ago from sync start)
    uint32_t base_timestamp = sync_start_timestamp > 86400 ? sync_start_timestamp - 86400 : 0;

    for (uint8_t i = 0; i < SYNC_TOTAL_RECORDS; i++) {
        // Check if paused
        while (sync_paused && sync_current_state == SYNC_STATE_SYNCING) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        // Check if aborted
        if (sync_current_state != SYNC_STATE_SYNCING) {
            ESP_LOGI(TAG, "Sync aborted at record %d", i);
            break;
        }

        // Generate timestamp spread across past 24 hours
        uint32_t time_offset = (esp_random() % 86400);  // Random offset within 24 hours
        uint32_t record_timestamp = base_timestamp + time_offset;

        uint8_t record[20];
        uint8_t record_len = 0;

        // Generate different record types based on index
        if (i % 3 == 0) {
            // Extraction event (type 0x01)
            // Payload: position(1), result(1), duration(1), battery(1)
            record[0] = 0x01;  // Type: Extraction
            record[1] = (uint8_t)(record_timestamp & 0xFF);
            record[2] = (uint8_t)((record_timestamp >> 8) & 0xFF);
            record[3] = (uint8_t)((record_timestamp >> 16) & 0xFF);
            record[4] = (uint8_t)((record_timestamp >> 24) & 0xFF);
            record[5] = i + 1;  // Sequence number
            record[6] = (i / 3) % 12;  // Position (0-11)
            record[7] = (esp_random() % 100) < 90 ? 0x00 : 0x01;  // Result (90% success)
            record[8] = 3 + (esp_random() % 3);  // Duration (3-5 seconds)
            record[9] = 60 + (esp_random() % 40);  // Battery (60-100%)
            record_len = 10;
        } else if (i % 3 == 1) {
            // Telemetry event (type 0x03)
            // Payload: temp(2), humidity(2), battery(1), motor(1)
            record[0] = 0x03;  // Type: Telemetry
            record[1] = (uint8_t)(record_timestamp & 0xFF);
            record[2] = (uint8_t)((record_timestamp >> 8) & 0xFF);
            record[3] = (uint8_t)((record_timestamp >> 16) & 0xFF);
            record[4] = (uint8_t)((record_timestamp >> 24) & 0xFF);
            record[5] = i + 1;  // Sequence number
            int16_t temp = 2200 + (esp_random() % 400);  // 22.00-26.00 C
            record[6] = (uint8_t)(temp & 0xFF);
            record[7] = (uint8_t)((temp >> 8) & 0xFF);
            uint16_t humidity = 4000 + (esp_random() % 2000);  // 40-60%
            record[8] = (uint8_t)(humidity & 0xFF);
            record[9] = (uint8_t)((humidity >> 8) & 0xFF);
            record[10] = 60 + (esp_random() % 40);  // Battery
            record[11] = 0x00;  // Motor idle
            record_len = 12;
        } else {
            // State change event (type 0x04)
            // Payload: old_state(1), new_state(1)
            record[0] = 0x04;  // Type: State change
            record[1] = (uint8_t)(record_timestamp & 0xFF);
            record[2] = (uint8_t)((record_timestamp >> 8) & 0xFF);
            record[3] = (uint8_t)((record_timestamp >> 16) & 0xFF);
            record[4] = (uint8_t)((record_timestamp >> 24) & 0xFF);
            record[5] = i + 1;  // Sequence number
            record[6] = 0x00;  // Old state: Idle
            record[7] = 0x01;  // New state: Active
            record_len = 8;
        }

        // Send Sync Data notification
        gatt_send_notify(g_handle_table[HDL_SYNC_DATA], record, record_len);
        ESP_LOGI(TAG, "Sync Data: sent record %d (type=0x%02X, seq=%d)",
                 i, record[0], record[5]);

        // Update progress
        records_pending--;
        records_synced++;
        uint8_t progress = (uint8_t)((records_synced * 100) / SYNC_TOTAL_RECORDS);

        // Send Sync Status notification
        gatt_notify_sync_status(SYNC_STATE_SYNCING, records_pending, records_synced, progress);
        ESP_LOGI(TAG, "Sync Status: pending=%d synced=%d progress=%d%%",
                 records_pending, records_synced, progress);

        // Delay between records for visible progress
        vTaskDelay(pdMS_TO_TICKS(SYNC_RECORD_DELAY_MS));
    }

    // On completion or abort
    if (sync_current_state == SYNC_STATE_SYNCING) {
        // Completed successfully - update last sync time
        ESP_LOGI(TAG, "Sync completed: %d records synced", records_synced);
        mock_data_set_last_sync_time(sync_start_timestamp);
    }

    // Return to idle
    sync_current_state = SYNC_STATE_IDLE;
    sync_paused = false;

    // Clean up task
    sync_task_handle = NULL;
    vTaskDelete(NULL);
}

void mock_engine_start_sync(uint32_t start_timestamp) {
    if (sync_current_state != SYNC_STATE_IDLE) {
        ESP_LOGW(TAG, "Sync already in progress (state=%d)", sync_current_state);
        return;
    }

    sync_start_timestamp = start_timestamp;
    sync_current_state = SYNC_STATE_SYNCING;
    sync_paused = false;

    BaseType_t result = xTaskCreate(
        sync_state_machine_task,
        "sync_sm",
        3072,  // Larger stack for multiple record types
        NULL,
        6,  // Higher priority (same as extraction)
        &sync_task_handle
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sync state machine task");
        sync_current_state = SYNC_STATE_IDLE;
        sync_task_handle = NULL;
    } else {
        ESP_LOGI(TAG, "Starting sync from timestamp %u", (unsigned)start_timestamp);
    }
}

void mock_engine_pause_sync(void) {
    if (sync_current_state == SYNC_STATE_SYNCING && !sync_paused) {
        sync_paused = true;
        ESP_LOGI(TAG, "Sync paused");
    } else {
        ESP_LOGW(TAG, "Cannot pause: sync not active or already paused");
    }
}

void mock_engine_resume_sync(void) {
    if (sync_current_state == SYNC_STATE_SYNCING && sync_paused) {
        sync_paused = false;
        ESP_LOGI(TAG, "Sync resumed");
    } else {
        ESP_LOGW(TAG, "Cannot resume: sync not paused");
    }
}

void mock_engine_abort_sync(void) {
    if (sync_current_state != SYNC_STATE_IDLE) {
        ESP_LOGI(TAG, "Aborting sync");
        sync_current_state = SYNC_STATE_IDLE;
        sync_paused = false;
        // Task will detect abort and clean up
    } else {
        ESP_LOGW(TAG, "No sync to abort");
    }
}

uint8_t mock_engine_get_sync_state(void) {
    return sync_current_state;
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
    sync_task_handle = NULL;
    extraction_current_state = EXTRACT_STATE_IDLE;
    sync_current_state = SYNC_STATE_IDLE;
    sync_paused = false;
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
        4096,  // Stack size (needs room for NimBLE notify + ESP_LOG)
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
        4096,  // Stack size (needs room for NimBLE notify + ESP_LOG)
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
