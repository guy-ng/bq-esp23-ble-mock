#ifndef LED_INDICATOR_H
#define LED_INDICATOR_H

#include <stdint.h>

/**
 * LED state enumeration
 * Represents the connection status of the BLE peripheral
 */
typedef enum {
    LED_STATE_OFF = 0,        // Not connected, not advertising (host not synced)
    LED_STATE_BLINKING = 1,   // Advertising for connections
    LED_STATE_SOLID = 2       // Client connected
} led_state_t;

/**
 * Initialize LED indicator module
 * Configures GPIO and creates FreeRTOS blink task
 */
void led_indicator_init(void);

/**
 * Set LED state
 * @param state New LED state (OFF, BLINKING, or SOLID)
 */
void led_indicator_set_state(led_state_t state);

#endif // LED_INDICATOR_H
