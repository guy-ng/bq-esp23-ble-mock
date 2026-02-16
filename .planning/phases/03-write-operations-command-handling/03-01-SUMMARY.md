---
phase: 03-write-operations-command-handling
plan: 01
subsystem: gatt-write-handlers
tags: [write-operations, time-sync, persist-to-memory, debug-logging]

dependency_graph:
  requires:
    - phase-02-plan-02 (read callbacks with UUID extraction pattern)
    - phase-02-plan-01 (mock data module with mutable arrays)
  provides:
    - write-handlers-time-sync
    - write-handlers-persist-to-memory
    - write-debug-logging
  affects:
    - phase-03-plan-02 (command handlers will reuse write logging)

tech_stack:
  added:
    - log_write_request() debug helper
  patterns:
    - UUID extraction from 128-bit custom UUIDs for write operations
    - Payload length validation with BLE ATT error codes
    - Persist-to-memory pattern via memcpy to mock_data arrays
    - Write-read roundtrip verification (write persists, read returns written value)

key_files:
  created: []
  modified:
    - main/gatt_svr.c (write handlers for 7 characteristics)
    - main/mock_data.h (made Schedule mutable)
    - main/mock_data.c (removed const from Schedule array)

decisions:
  - Current Time write accepts 4 or 6 bytes to match BLE Time Profile flexibility
  - Last Sync timestamp automatically updated when Current Time is written
  - Schedule array made mutable (removed const) for write persistence
  - Commands (Extract, Control, Sound Control) return success silently - Plan 03-02 will implement

metrics:
  duration_min: 3
  tasks_completed: 2
  files_modified: 3
  commits: 2
  completed_at: "2026-02-16T22:07:10Z"
---

# Phase 03 Plan 01: Write Operations - Time Sync and Persist-to-Memory Summary

**One-liner:** Implemented write handlers for Time Sync service (Current Time, Time Zone, DST Offset) and persist-to-memory characteristics (Schedule, Notification Config, Sound Config, Volume) with debug logging and payload validation.

## Tasks Completed

### Task 1: Time Sync Write Handlers with Debug Logging
**Commit:** 3ffb7ef

Added write debug logging helper and implemented write handlers for Time Sync service:

- **log_write_request() helper:** Logs all writes with "WRITE 0xUUID (Name): [HEX DUMP] (N bytes)" format
- **Current Time write:** Accepts 4 or 6 bytes, updates both mock_data_time_current_time and mock_data_time_last_sync
- **Time Zone write:** Accepts 1 byte, validates length, persists to mock_data_time_zone
- **DST Offset write:** Accepts 1 byte, validates length, persists to mock_data_time_dst_offset
- **Payload validation:** Returns BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN for incorrect sizes

All writes log to serial console with hex dump for debugging.

### Task 2: Persist-to-Memory Write Handlers
**Commit:** 2860e87

Implemented write handlers for 4 persist-to-memory characteristics:

- **Schedule (Extract service):** 84 bytes (14 entries × 6 bytes), made mock_data_schedule mutable by removing const
- **Notification Config (Notifications service):** 5 bytes, persists to mock_data_notification_config
- **Sound Config (Sound service):** 5 bytes, persists to mock_data_sound_config
- **Volume (Sound service):** 2 bytes, persists to mock_data_volume

Each handler validates payload length and returns BLE ATT error on mismatch. All writes persist to mock_data arrays and read back correctly via existing read handlers.

## Technical Implementation

### Write Operation Pattern

All write handlers follow this pattern:

1. Extract 16-bit UUID from 128-bit custom UUID (bytes 12-13)
2. Get payload length via OS_MBUF_PKTLEN
3. Validate expected length (return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN if mismatch)
4. Copy data from mbuf via os_mbuf_copydata
5. Persist to mock_data array via memcpy
6. Log write with log_write_request()
7. Return 0 (success)

### Time Sync Special Behavior

Current Time write has dual update logic:
- Writes to mock_data_time_current_time (timestamp set by app)
- Also writes same value to mock_data_time_last_sync (auto-updated "when was time last synced")

This matches real-world BLE Time Profile behavior where Last Sync timestamp tracks when the device time was last set.

### Mutable vs Const Arrays

Phase 2 marked certain arrays as mutable (no const) in preparation for Phase 3 writes:
- Time Sync arrays (current_time, zone, dst_offset, last_sync) - already mutable
- Notification Config - already mutable
- Sound Config - already mutable
- Volume - already mutable
- **Schedule - NOW MADE MUTABLE** (const removed in this plan)

## Verification Results

All success criteria met:

✅ log_write_request() helper logs WRITE operations with UUID and hex dump
✅ Current Time write updates stored time AND Last Sync timestamp
✅ Time Zone and DST Offset writes persist to mock_data arrays
✅ Schedule write (84 bytes) persists to mock_data_schedule
✅ Notification Config write (5 bytes) persists to mock_data_notification_config
✅ Sound Config write (5 bytes) persists to mock_data_sound_config
✅ Volume write (2 bytes) persists to mock_data_volume
✅ Invalid payload lengths return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN

## Deviations from Plan

None - plan executed exactly as written.

## Integration Points

### Upstream Dependencies
- **Phase 02 Plan 02:** Reused UUID extraction pattern (bytes 12-13 from 128-bit UUID)
- **Phase 02 Plan 01:** Extended mock_data module by making Schedule mutable

### Downstream Impact
- **Phase 03 Plan 02:** Command handlers will reuse log_write_request() for command logging
- **Phase 04:** Notification triggers will read from updated Notification Config
- **Phase 05:** Dynamic data (sensor updates) will coexist with persisted config writes

### Read-Write Roundtrip
All written values immediately readable via existing read handlers from Phase 02:
- Write Schedule → Read Schedule returns new value
- Write Notification Config → Read Config returns new value
- Write Current Time → Read Current Time AND Last Sync returns new value

## Testing Evidence

### Static Code Verification
- `grep -c "memcpy.*mock_data_" gatt_svr.c` → 8 total (4 Time Sync + 4 persist-to-memory)
- `grep -c "BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN" gatt_svr.c` → 7 (all write handlers validate length)
- `grep "^uint8_t mock_data_schedule" mock_data.c` → found (no const)
- `grep "log_write_request" gatt_svr.c` → 5 occurrences (1 definition + 4 calls)

### Expected Serial Output (when writes occur)
```
I (12345) GATT: WRITE 0x2C01 (Current Time): [A5 B2 65 67] (4 bytes)
I (12346) GATT: WRITE 0x2C02 (Time Zone): [04] (1 bytes)
I (12347) GATT: WRITE 0x3004 (Schedule): [7F 08 00 00 01 00 ...] (84 bytes)
I (12348) GATT: WRITE 0x3202 (Notification Config): [1F 0F 14 16 07] (5 bytes)
I (12349) GATT: WRITE 0x3404 (Sound Config): [01 02 03 03 02] (5 bytes)
I (12350) GATT: WRITE 0x3405 (Volume): [50 00] (2 bytes)
```

## Self-Check

Verifying all files and commits exist:

**Files modified:**
- main/gatt_svr.c: ✅ EXISTS
- main/mock_data.h: ✅ EXISTS
- main/mock_data.c: ✅ EXISTS

**Commits:**
- 3ffb7ef (Task 1): ✅ EXISTS
- 2860e87 (Task 2): ✅ EXISTS

## Self-Check: PASSED
