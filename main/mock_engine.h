#ifndef MOCK_ENGINE_H
#define MOCK_ENGINE_H

/**
 * Mock Engine - Background Task Infrastructure
 *
 * Provides FreeRTOS task-based simulation of dynamic device behavior.
 * Phase 5 Plan 01: Battery drain task that decrements level over time.
 */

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

#endif // MOCK_ENGINE_H
