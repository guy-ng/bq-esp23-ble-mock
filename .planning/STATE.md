# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-02-16)

**Core value:** Mobile app team can connect to a real BLE device and exercise every GATT service/characteristic in the spec with realistic simulated behavior -- no hardware required.
**Current focus:** Phase 9 complete — Phase 8 (LED Indicators) remaining

## Current Position

Phase: 9 of 9 (Refactor GATT to Standard Format)
Plan: 2 of 2 in current phase
Status: Complete
Last activity: 2026-02-17 - Completed quick task 5: Match app pattern to ESP-IDF GATT server service table example

Progress: [██████████] 94.1% (16/17 plans complete)

## Performance Metrics

**Velocity:**
- Total plans completed: 16
- Average duration: 4.4 min
- Total execution time: 1.18 hours

**By Phase:**

| Phase | Plans | Total | Avg/Plan |
|-------|-------|-------|----------|
| 01 | 2 | 9 min | 4.5 min |
| 02 | 2 | 17 min | 8.5 min |
| 03 | 2 | 7 min | 3.5 min |
| 04 | 4 | 18 min | 4.5 min |
| 05 | 2 | 6 min | 3.0 min |
| 06 | 1 | 3 min | 3.0 min |
| 07 | 1 | 4 min | 4.0 min |
| 09 | 2 | 14 min | 7.0 min |

**Recent Trend:**
- Last 5 plans: 3m, 4m, 11m, 3m
- Trend: Excellent (Phase 9 complete - refactoring and verification done)

*Updated after each plan completion*

**Execution Details:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 01 P01 | 4 min | 2 | 9 |
| Phase 01 P02 | 5 min | 3 | 2 |
| Phase 02 P01 | 5 min | 2 | 3 |
| Phase 02 P02 | 12 min | 2 | 1 |
| Phase 03 P01 | 3 min | 2 | 3 |
| Phase 03 P02 | 4 min | 3 | 1 |
| Phase 04 P01 | 3 min | 3 | 4 |
| Phase 04 P02 | 3 min | 3 | 1 |
| Phase 04 P03 | 4 min | 3 | 4 |
| Phase 04 P04 | 8 min | 3 | 2 |
| Phase 05 P01 | 2 min | 3 | 4 |
| Phase 05 P02 | 4 min | 3 | 3 |
| Phase 06 P01 | 3 min | 3 | 3 |
| Phase 07 P01 | 4 | 3 tasks | 6 files |
| Phase 09 P01 | 11 | 2 tasks | 7 files |
| Phase 09 P02 | 3 | 2 tasks | 1 files |

## Accumulated Context

### Decisions

Decisions are logged in PROJECT.md Key Decisions table.
Recent decisions affecting current work:

- [Roadmap]: 8-phase structure derived from requirements -- foundation -> read -> write -> notify -> dynamic -> state machine -> sync -> polish
- [Roadmap]: NimBLE static architecture requires all 11 services registered before ble_gatts_start() -- Phase 1 must be complete before any callback work
- [01-01]: Split BLE advertisement data (flags + 16-bit DIS) and scan response (name + 128-bit OTA/Control UUIDs) to fit 31-byte limit
- [01-01]: Set MTU to 247 via both sdkconfig and API for consistency
- [01-01]: Created stub gatt_svr.c with empty service array - Plan 01-02 will populate with all 11 services
- [Phase 01-02]: BQ_UUID128_DECLARE helper macro converts 16-bit short codes to little-endian 128-bit UUIDs
- [Phase 01-02]: All 45 characteristics use stub callbacks - Phase 2 will implement real handlers
- [Phase 02-01]: Separate mock data into dedicated module for clean isolation from GATT callbacks
- [Phase 02-01]: Mark Time Sync, Notification Config, Sound Config, and Volume arrays as mutable (no const) since Phase 3 will write to them
- [Phase 02-01]: DIS strings use char* (not uint8_t[]) for natural C string handling
- [Phase 02-01]: mock_data_init() initializes current time from system clock with fallback to hardcoded epoch
- [Phase 02-02]: One callback per service (not per characteristic) - reduces function count from 45 to 12
- [Phase 02-02]: UUID extraction from 128-bit custom UUIDs using bytes 12-13 for 16-bit short code
- [Phase 02-02]: Helper functions for consistent logging (log_read_response) and data return (gatt_read_data)
- [Phase 02-02]: Write operations return success without processing - Phase 3 scope
- [Phase 03-01]: Current Time write accepts 4 or 6 bytes to match BLE Time Profile flexibility
- [Phase 03-01]: Last Sync timestamp automatically updated when Current Time is written
- [Phase 04-01]: Connection handle tracked in ble_gap module, accessible via bq_ble_get_conn_handle()
- [Phase 04-01]: Notification/indication helpers abstract NimBLE APIs for command handlers
- [Phase 04-02]: All command characteristics send Indicate responses (with ACK) for reliable command acknowledgment
- [Phase 04-02]: Extract Command validates confirmation byte (0x5A) to prevent accidental extractions
- [Phase 04-03]: Terminal TX echoes commands with "OK:" prefix for simple mock response testing
- [Phase 04-03]: OTA service mock always accepts commands for simplified testing flow
- [Phase 04-03]: Battery level made mutable with separate value variable for Phase 5 dynamic updates
- [Phase 04-03]: Notification helpers (gatt_notify_battery_level, gatt_notify_mock_event) provide clean API for Phase 5 background tasks
- [Phase 04-04]: Status notifications sent in addition to command indications to separate acknowledgment from state updates
- [Phase 04-04]: Mock instant state transitions (Extract Rotating→Complete) demonstrate notification flow for testing
- [Phase 04-04]: All 6 sensor notification helpers created for Phase 5 dynamic mock engine integration
- [Phase 05-01]: Battery drains while advertising (not just connected) for realistic behavior
- [Phase 05-01]: 6 second interval for demo vs 60 second production rate
- [Phase 05-01]: Reset to 100% at 5% threshold instead of 0% to maintain usability
- [Phase 05-02]: Temperature fluctuates within 22-26 C range with gradual drift (±0.10 C per tick)
- [Phase 05-02]: Humidity fluctuates within 40-60% range with gradual drift (±0.50% per tick)
- [Phase 05-02]: 5 second interval for realistic environmental changes
- [Phase 05-02]: Mid-range initial values (24.00 C, 50.00%) for balanced starting point
- [Phase 06-01]: Extraction state machine uses 4.5s timing (1.5s+2s+1s) for realistic visible transitions
- [Phase 06-01]: 10% random failure rate using esp_random() for error handling testing
- [Phase 06-01]: Extraction task priority 6 (higher than sensors) for user-facing responsiveness
- [Phase 07-01]: 8 mock records (not 5-10) for consistent progress percentages
- [Phase 07-01]: 300ms delay between records for visible but not slow progress
- [Phase 07-01]: Record timestamps spread across past 24 hours using esp_random for variation
- [Phase 07-01]: Three record types: 0x01=Extraction, 0x03=Telemetry, 0x04=State change with varied payloads
- [Phase 07-01]: Pause/Resume use boolean flag checked between records (not separate task state)
- [Phase 07-01]: Start command accepts optional timestamp in bytes 1-4 (defaults to current time)
- [Phase 09-01]: Extract common UUID boilerplate into bq_uuid16_from_chr() for cleaner callbacks
- [Phase 09-01]: Replace 30+ individual handle variables with single gatt_handles_t struct
- [Phase 09-01]: Remove non-standard SVC_NAME_CHR pattern (0xFF01) - 0x2901 descriptors already provide naming
- [Phase 09-01]: Extract common UUID boilerplate into bq_uuid16_from_chr() for cleaner callbacks
- [Phase 09-01]: Replace 30+ individual handle variables with single gatt_handles_t struct
- [Phase 09-01]: Remove non-standard SVC_NAME_CHR pattern (0xFF01) - 0x2901 descriptors already provide naming
- [Phase 09-02]: Custom UUID services showing as 'Unknown Service' in scanners is expected and acceptable

### Pending Todos

None yet.

### Roadmap Evolution

- Phase 9 added: Refactor GATT to standard service format with proper UUIDs and best practices

### Blockers/Concerns

- Binary format spec completeness: Phase 2 requires exact byte layouts for all ~45 characteristics. Verify spec coverage before planning Phase 2.
- Multi-connection behavior: Requirements unclear on simultaneous connections. Default to single connection; revisit if needed.

### Quick Tasks Completed

| # | Description | Date | Commit | Directory |
|---|-------------|------|--------|-----------|
| 1 | Fix BLE service advertisement to match GATT Protocol Specification | 2026-02-17 | a76f8c6 | [1-fix-ble-service-advertisement-to-match-g](./quick/1-fix-ble-service-advertisement-to-match-g/) |
| 2 | Switch to custom UUID base to fix SIG naming conflicts | 2026-02-17 | 14e1336 | [2-switch-to-custom-uuid-base-to-fix-sig-na](./quick/2-switch-to-custom-uuid-base-to-fix-sig-na/) |
| 3 | Fix BLE service/characteristic naming (0x2901 descriptors + UUID collision fix) | 2026-02-17 | ece5c97 | [3-fix-ble-service-and-characteristic-namin](./quick/3-fix-ble-service-and-characteristic-namin/) |
| 4 | Reorganize main/ into ble/, mock/, drivers/ subdirectories | 2026-02-17 | 41b88f4 | [4-arrange-code-make-file-structure-more-ma](./quick/4-arrange-code-make-file-structure-more-ma/) |
| 5 | Match app pattern to ESP-IDF GATT server service table example | 2026-02-17 | 28d8c44 | [5-match-app-pattern-to-esp-idf-gatt-server](./quick/5-match-app-pattern-to-esp-idf-gatt-server/) |

## Session Continuity

Last session: 2026-02-17
Stopped at: Completed quick task 5: Match app pattern to ESP-IDF GATT server service table example
Resume file: None
