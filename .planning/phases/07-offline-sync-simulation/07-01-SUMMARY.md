---
phase: 07-offline-sync-simulation
plan: 01
subsystem: offline-sync
tags: [sync, state-machine, notifications, mock-data, freertos]
dependency_graph:
  requires:
    - 06-01  # Extraction state machine pattern
    - 04-01  # Notification infrastructure
  provides:
    - sync-state-machine
    - sync-record-generation
    - sync-progress-tracking
  affects:
    - mock_engine
    - gatt_svr
    - mock_data
tech_stack:
  added:
    - FreeRTOS sync state machine task
    - Multi-type record generation (extraction, telemetry, state change)
  patterns:
    - Background task with pause/resume support
    - Progress notification streaming
    - Random timestamp generation for realistic history
key_files:
  created: []
  modified:
    - main/mock_engine.h  # Sync state enum and API declarations
    - main/mock_engine.c  # Sync state machine task implementation
    - main/gatt_svr.h     # Sync notification helper declarations
    - main/gatt_svr.c     # Sync Control handler delegation, notification helpers
    - main/mock_data.h    # Last Sync Time setters/getters
    - main/mock_data.c    # Last Sync Time implementation, current time getter
decisions:
  - "8 mock records (not 5-10) for consistent progress percentages"
  - "300ms delay between records for visible but not slow progress"
  - "Record timestamps spread across past 24 hours using esp_random for variation"
  - "Three record types: 0x01=Extraction (4-byte payload), 0x03=Telemetry (6-byte payload), 0x04=State change (2-byte payload)"
  - "Pause/Resume use boolean flag checked between records (not separate task state)"
  - "Mark Complete command updates last sync time only if sync is idle"
  - "Start command accepts optional timestamp in bytes 1-4 (defaults to current time)"
metrics:
  duration: 4
  completed_date: 2026-02-17
---

# Phase 07 Plan 01: Offline Sync Simulation Summary

**One-liner:** FreeRTOS-based sync state machine generating 8 varied mock records (extraction, telemetry, state change) with 300ms streaming delays and progress notifications

## What Was Built

Implemented offline sync simulation that generates plausible event history on demand and streams it to the client with realistic timing and progress updates.

### Core Components

1. **Sync State Machine (mock_engine.c)**
   - FreeRTOS task generating SYNC_TOTAL_RECORDS=8 mock records
   - Three record types with varied payloads:
     - Type 0x01 (Extraction): position, result, duration, battery
     - Type 0x03 (Telemetry): temperature, humidity, battery, motor status
     - Type 0x04 (State change): old_state, new_state
   - Timestamps spread across past 24 hours using esp_random
   - 300ms delay between records for visible progress
   - Pause/resume support via boolean flag
   - Abort support via state check
   - Updates last sync time on successful completion

2. **Sync API (mock_engine.h)**
   - `sync_state_t` enum: IDLE, SYNCING, PAUSED, ERROR
   - `mock_engine_start_sync(timestamp)` - starts background task
   - `mock_engine_pause_sync()` - sets pause flag
   - `mock_engine_resume_sync()` - clears pause flag
   - `mock_engine_abort_sync()` - sets state to IDLE
   - `mock_engine_get_sync_state()` - returns current state

3. **Notification Helpers (gatt_svr.c)**
   - `gatt_get_handle_sync_data()` - exposes sync_data handle for record notifications
   - `gatt_notify_sync_status(state, pending, synced, progress)` - sends 6-byte progress updates

4. **Last Sync Time Support (mock_data.c)**
   - Changed `mock_data_last_sync_time` from const to mutable
   - `mock_data_set_last_sync_time(timestamp)` - updates 4-byte LE array
   - `mock_data_get_last_sync_time()` - reads 4-byte LE array as uint32
   - `mock_data_get_current_time()` - reads current_time array as uint32 for timestamp defaults

5. **Sync Control Handler (gatt_svr.c)**
   - Command 0x01 (Start): extracts optional timestamp from bytes 1-4, calls mock_engine_start_sync
   - Command 0x02 (Pause): calls mock_engine_pause_sync
   - Command 0x03 (Resume): calls mock_engine_resume_sync
   - Command 0x04 (Abort): calls mock_engine_abort_sync
   - Command 0x05 (Mark Complete): updates last sync time if sync is idle
   - All commands send Indicate responses with command echo and result

## Implementation Details

### Record Generation Logic

Each record includes:
- Type byte (0x01, 0x03, or 0x04)
- 4-byte timestamp (LE) - base_timestamp + random offset within 24 hours
- Sequence number (1-8)
- Type-specific payload

Record type distribution (based on index % 3):
- i % 3 == 0: Extraction event (10 bytes total)
- i % 3 == 1: Telemetry event (12 bytes total)
- i % 3 == 2: State change event (8 bytes total)

### Progress Tracking

After each record:
1. Decrement records_pending
2. Increment records_synced
3. Calculate progress = (records_synced * 100) / SYNC_TOTAL_RECORDS
4. Send Sync Status notification with updated values

### Pause/Resume Mechanism

- Pause: sets `sync_paused = true`
- Task loop checks `sync_paused` between records and waits if true
- Resume: clears `sync_paused = false`
- Abort: sets `sync_current_state = SYNC_STATE_IDLE` (task detects and exits)

## Testing Notes

Mobile app can test:
1. Subscribe to Sync Data (handle 0x?????) and Sync Status (handle 0x?????)
2. Write [0x01] to Sync Control → expect 8 notifications over ~2.4 seconds
3. Verify progress: 0% → 12.5% → 25% → 37.5% → 50% → 62.5% → 75% → 87.5% → 100%
4. Read Last Sync Time → should show recent Unix timestamp
5. Pause/Resume mid-sync → verify pause stops streaming, resume continues
6. Abort mid-sync → verify immediate stop, last sync time NOT updated

## Deviations from Plan

None - plan executed exactly as written.

## Files Modified

| File | Lines Changed | Purpose |
|------|--------------|---------|
| main/mock_engine.h | +30 | Sync state enum and API declarations |
| main/mock_engine.c | +205 | Sync state machine task and control functions |
| main/gatt_svr.h | +3 | Sync notification helper declarations |
| main/gatt_svr.c | +19, -41 | Replaced inline logic with mock_engine delegation |
| main/mock_data.h | +4 | Last sync time and current time getters/setters |
| main/mock_data.c | +18 | Last sync time and current time implementations |

## Commits

| Hash | Message | Files |
|------|---------|-------|
| 69f82f0 | feat(07-01): add sync state machine API to mock_engine | mock_engine.h, mock_engine.c |
| 2f27a96 | feat(07-01): add sync notification helpers and last sync time setters | gatt_svr.h, gatt_svr.c, mock_data.h, mock_data.c |
| f92d6f4 | feat(07-01): wire Sync Control handler to mock_engine state machine | gatt_svr.c, mock_data.h, mock_data.c |

## Self-Check: PASSED

All claimed files exist:
- main/mock_engine.h
- main/mock_engine.c
- main/gatt_svr.h
- main/gatt_svr.c
- main/mock_data.h
- main/mock_data.c

All claimed commits exist:
- 69f82f0
- 2f27a96
- f92d6f4
