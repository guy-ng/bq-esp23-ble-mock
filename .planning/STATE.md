# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-02-16)

**Core value:** Mobile app team can connect to a real BLE device and exercise every GATT service/characteristic in the spec with realistic simulated behavior -- no hardware required.
**Current focus:** Phase 2 - Read Operations (Static Data)

## Current Position

Phase: 2 of 8 (Read Operations - Static Data)
Plan: 1 of 2 in current phase
Status: In Progress
Last activity: 2026-02-16 -- Completed Plan 02-01: Mock Data Module

Progress: [██░░░░░░░░] 19% (3/16 plans complete)

## Performance Metrics

**Velocity:**
- Total plans completed: 3
- Average duration: 4.7 min
- Total execution time: 0.23 hours

**By Phase:**

| Phase | Plans | Total | Avg/Plan |
|-------|-------|-------|----------|
| 01 | 2 | 9 min | 4.5 min |
| 02 | 1 | 5 min | 5.0 min |

**Recent Trend:**
- Last 5 plans: 4m, 5m, 5m
- Trend: Steady

*Updated after each plan completion*

**Execution Details:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 01 P01 | 4 min | 2 | 9 |
| Phase 01 P02 | 5 min | 3 | 2 |
| Phase 02 P01 | 5 min | 2 | 3 |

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

### Pending Todos

None yet.

### Blockers/Concerns

- Binary format spec completeness: Phase 2 requires exact byte layouts for all ~45 characteristics. Verify spec coverage before planning Phase 2.
- Multi-connection behavior: Requirements unclear on simultaneous connections. Default to single connection; revisit if needed.

## Session Continuity

Last session: 2026-02-16
Stopped at: Completed Phase 02 Plan 01 (Mock Data Module). Ready for Plan 02-02 (Read Characteristic Callbacks).
Resume file: None
