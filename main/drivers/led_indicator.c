#include "led_indicator.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LED";

// LED GPIO configuration
// ESP32-S3 DevKitC typically uses GPIO 48 for addressable RGB LED
// If no LED on GPIO 48, fallback to GPIO 2 (common onboard LED)
// Active-high logic (GPIO high = LED on)
#define LED_GPIO 2

// Blink timing
#define LED_BLINK_PERIOD_MS 250  // 250ms half-period = 2Hz blink rate

// Static state
static volatile led_state_t led_current_state = LED_STATE_OFF;
static TaskHandle_t led_task_handle = NULL;

/**
 * LED blink task
 * Runs continuously, toggling GPIO based on current state
 */
static void led_blink_task(void *param) {
    bool led_on = false;
    uint8_t blink_counter = 0;

    ESP_LOGI(TAG, "LED blink task started");

    while (true) {
        switch (led_current_state) {
            case LED_STATE_OFF:
                // LED off - ensure GPIO is low
                gpio_set_level(LED_GPIO, 0);
                led_on = false;
                vTaskDelay(pdMS_TO_TICKS(100));
                break;

            case LED_STATE_BLINKING:
                // Toggle LED every BLINK_PERIOD_MS
                led_on = !led_on;
                gpio_set_level(LED_GPIO, led_on ? 1 : 0);
                vTaskDelay(pdMS_TO_TICKS(LED_BLINK_PERIOD_MS));
                break;

            case LED_STATE_SOLID:
                // LED solid on - ensure GPIO is high
                gpio_set_level(LED_GPIO, 1);
                led_on = true;
                vTaskDelay(pdMS_TO_TICKS(100));
                break;

            default:
                // Invalid state - turn off
                gpio_set_level(LED_GPIO, 0);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
        }
    }
}

/**
 * Initialize LED indicator module
 */
void led_indicator_init(void) {
    ESP_LOGI(TAG, "Initializing LED indicator (GPIO %d)", LED_GPIO);

    // Configure GPIO as output
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // Set initial state to OFF
    led_current_state = LED_STATE_OFF;
    gpio_set_level(LED_GPIO, 0);

    // Create FreeRTOS task
    BaseType_t result = xTaskCreate(
        led_blink_task,
        "led_task",
        2048,          // Stack size
        NULL,          // Parameters
        3,             // Priority (lower than mock engine tasks)
        &led_task_handle
    );

    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create LED blink task");
        led_task_handle = NULL;
    } else {
        ESP_LOGI(TAG, "LED indicator initialized");
    }
}

/**
 * Set LED state
 */
void led_indicator_set_state(led_state_t state) {
    if (state != led_current_state) {
        led_current_state = state;

        const char *state_name;
        switch (state) {
            case LED_STATE_OFF:      state_name = "OFF"; break;
            case LED_STATE_BLINKING: state_name = "BLINKING"; break;
            case LED_STATE_SOLID:    state_name = "SOLID"; break;
            default:                 state_name = "UNKNOWN"; break;
        }

        ESP_LOGI(TAG, "LED: %s", state_name);
    }
}
