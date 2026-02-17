#ifndef MOCK_ENGINE_H
#define MOCK_ENGINE_H

#include <stdint.h>

/**
 * Mock Engine - Background Task Infrastructure
 *
 * Provides FreeRTOS task-based simulation of dynamic device behavior.
 * Phase 5 Plan 01: Battery drain task that decrements level over time.
 * Phase 6 Plan 01: Extraction state machine with realistic timed transitions.
 */

/**
 * Extraction state machine states
 */
typedef enum {
    EXTRACT_STATE_IDLE = 0,
    EXTRACT_STATE_ROTATING = 1,
    EXTRACT_STATE_EXTRACTING = 2,
    EXTRACT_STATE_VERIFYING = 3,
    EXTRACT_STATE_COMPLETE = 4,
    EXTRACT_STATE_FAILED = 5
} extraction_state_t;

/**
 * Sync state machine states
 */
typedef enum {
    SYNC_STATE_IDLE = 0,
    SYNC_STATE_SYNCING = 1,
    SYNC_STATE_PAUSED = 2,
    SYNC_STATE_ERROR = 3
} sync_state_t;

/**
 * Initialize the mock engine state.
 * Call once during app startup, before BLE initialization.
 */
void mock_engine_init(void);

/**
 * Start all background simulation tasks.
 * Call after BLE sync to begin dynamic mock data generation.
 */
void mock_engine_start(void);

/**
 * Stop all background simulation tasks.
 * Call on BLE disconnect or shutdown.
 */
void mock_engine_stop(void);

/**
 * Start extraction state machine for given target position.
 * Creates FreeRTOS task that progresses through timed states.
 * @param target_position Target slot position (0-11)
 */
void mock_engine_start_extraction(uint8_t target_position);

/**
 * Get current extraction state.
 * @return Current extraction_state_t value
 */
uint8_t mock_engine_get_extraction_state(void);

/**
 * Start sync state machine from given timestamp.
 * Creates FreeRTOS task that generates and streams mock sync records.
 * @param start_timestamp Unix timestamp to sync from (0 = sync all)
 */
void mock_engine_start_sync(uint32_t start_timestamp);

/**
 * Pause sync state machine.
 * Sync will pause between records.
 */
void mock_engine_pause_sync(void);

/**
 * Resume paused sync state machine.
 */
void mock_engine_resume_sync(void);

/**
 * Abort sync state machine.
 * Sync will stop immediately and return to idle.
 */
void mock_engine_abort_sync(void);

/**
 * Get current sync state.
 * @return Current sync_state_t value
 */
uint8_t mock_engine_get_sync_state(void);

#endif // MOCK_ENGINE_H
