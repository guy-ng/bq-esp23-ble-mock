---
phase: quick-1
plan: 01
subsystem: ble
tags: [ble, nimble, advertising, gatt, uuid128, esp32]

# Dependency graph
requires:
  - phase: 01-core-gatt-server-skeleton
    provides: "GAP advertising module (ble_gap.c) and GATT UUID definitions (gatt_defs.h)"
provides:
  - "BLE advertising with OTA 128-bit UUID in adv data"
  - "BLE scan response with Device Control 128-bit UUID"
  - "Protocol-compliant service advertisement (DIS + OTA + Control)"
affects: []

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Split 128-bit UUIDs across adv data and scan response to fit 31-byte BLE limit"
    - "Use BLE_UUID128_INIT for advertising fields (not BQ_UUID128_DECLARE which returns ble_uuid_t*)"

key-files:
  created: []
  modified:
    - main/ble_gap.c

key-decisions:
  - "OTA UUID in adv data, Control UUID in scan response - maximizes discoverable services within 31-byte limits"

patterns-established:
  - "Advertising packet split: flags + tx_power + 16-bit UUID + one 128-bit UUID in adv data; name + one 128-bit UUID in scan response"

# Metrics
duration: 2min
completed: 2026-02-17
---

# Quick Task 1: Fix BLE Service Advertisement Summary

**Added OTA and Device Control 128-bit UUIDs to BLE advertising using split adv-data/scan-response strategy within 31-byte limits**

## Performance

- **Duration:** 2 min
- **Started:** 2026-02-17T05:25:02Z
- **Completed:** 2026-02-17T05:26:46Z
- **Tasks:** 1
- **Files modified:** 1

## Accomplishments
- Added OTA 128-bit UUID (00008018-0000-1000-8000-00805f9b34fb) to advertising data
- Added Device Control 128-bit UUID (00001805-0000-1000-8000-00805f9b34fb) to scan response
- All three protocol-specified service UUIDs now advertised (DIS 16-bit + OTA 128-bit + Control 128-bit)
- Both packets within BLE limits: adv data 28/31 bytes, scan response 27/31 bytes

## Task Commits

Each task was committed atomically:

1. **Task 1: Add 128-bit OTA and Control UUIDs to BLE advertising and scan response** - `1f18890` (feat)

## Files Created/Modified
- `main/ble_gap.c` - Added 128-bit UUID arrays and fields for advertising data (OTA) and scan response (Control)

## Decisions Made
- OTA UUID placed in advertising data alongside DIS 16-bit UUID (28 bytes total)
- Device Control UUID placed in scan response alongside device name (27 bytes total)
- Used `BLE_UUID128_INIT` macro with raw little-endian bytes for advertising (not `BQ_UUID128_DECLARE` which returns `ble_uuid_t*` for GATT tables)
- Set `uuids128_is_complete = 0` on both packets to indicate more services discoverable after connection

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered
None

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- BLE advertising now matches protocol specification for service discovery
- No blockers for Phase 8 (LED indicators and polish) or further quick tasks

## Self-Check: PASSED

- FOUND: main/ble_gap.c
- FOUND: commit 1f18890
- FOUND: 1-SUMMARY.md

---
*Quick Task: 1-fix-ble-service-advertisement-to-match-g*
*Completed: 2026-02-17*
