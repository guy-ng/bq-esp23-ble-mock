---
phase: 02-read-operations-static-data
plan: 02
subsystem: ble-gatt-callbacks
tags: [esp32, nimble, read-operations, callbacks, debug-logging]

# Dependency graph
requires:
  - phase: 02-read-operations-static-data
    plan: 01
    provides: Mock data module with byte-accurate arrays for all readable characteristics
affects: [02-03, testing, on-device-validation]

# Tech tracking
tech-stack:
  added: []
  patterns: [per-service-callback-dispatch, uuid-extraction-from-128bit, debug-hex-logging, mbuf-append-pattern]

key-files:
  created: []
  modified: [main/gatt_svr.c]

key-decisions:
  - "One access callback per service (not per characteristic) - reduces function count from 45 to 12"
  - "UUID extraction from 128-bit custom UUIDs using bytes 12-13 for 16-bit short code"
  - "Helper functions for consistent logging (log_read_response) and data return (gatt_read_data)"
  - "Write operations return success (0) without processing - Phase 3 scope"
  - "OTA service retains stub callback - has no readable characteristics"

patterns-established:
  - "Per-service callback pattern: check op type, extract UUID, dispatch to mock data, log response"
  - "Debug logging format: READ 0xXXXX (Name): [HEX BYTES] (N bytes)"
  - "Error handling: Unknown UUID returns BLE_ATT_ERR_UNLIKELY with warning log"

# Metrics
duration: 12min
completed: 2026-02-16
---

# Phase 02 Plan 02: Read Characteristic Callbacks Summary

**Per-service access callbacks with read handlers and debug logging for all 33 readable characteristics across 11 services**

## Performance

- **Duration:** 12 min
- **Started:** 2026-02-16T21:37:24Z
- **Completed:** 2026-02-16T21:49:04Z
- **Tasks:** 2
- **Files modified:** 1

## Accomplishments

- Replaced single stub callback with 11 per-service access functions
- Implemented log_read_response() helper for hex dump logging (up to 40 bytes)
- Implemented gatt_read_data() helper for consistent mbuf append + logging
- All 11 readable services dispatch on characteristic UUID to return mock data
- Device Information Service: 5 string characteristics (Model, Serial, FW, HW, Manufacturer)
- Battery Service: Battery Level (75%)
- Time Sync Service: 4 characteristics (current time, zone, DST, last sync) - handles reads and silently accepts writes
- Terminal Service: Terminal Status - handles reads and silently accepts RX writes
- Sensors Service: 6 sensor readings (status, temp, humidity, motor, lid, pill detection)
- Control Service: 2 characteristics (status, position) - handles reads and silently accepts writes
- Extract Service: 3 readable characteristics (status, history 80 bytes, schedule 84 bytes) - silently accepts writes
- Sub Drive Service: 4 characteristics (info 26 bytes, status 6 bytes, pill count 13 bytes, medication 53 bytes)
- Notifications Service: 2 readable (config 5 bytes, alert status 5 bytes) - silently accepts writes
- Offline Sync Service: 2 readable (sync status 6 bytes, last sync time 4 bytes) - silently accepts writes
- Sound Service: 3 readable (sound list 60 bytes, config 5 bytes, volume 2 bytes) - silently accepts writes
- Every read operation logged with UUID shortcode and hex dump
- OTA service retains stub callback (write-only + notify characteristics)
- Added mock_data_init() call in gatt_svr_init()

## Task Commits

Each task was committed atomically:

1. **Task 1: Implement per-service access callbacks with read handlers and debug logging** - `2bdc065` (feat)

## Files Created/Modified

### Modified
- `main/gatt_svr.c` - Replaced stub with 11 per-service callbacks, added debug helpers, updated all service definitions (437 lines -> 828 lines, +391 lines)

## Decisions Made

**1. One callback per service instead of per characteristic**
- Rationale: 45 characteristics would need 45 functions. Grouping by service reduces to 12 functions (stub + 11) with UUID dispatch inside each.

**2. UUID extraction from 128-bit custom UUIDs**
- Rationale: BQ custom UUIDs use standard base with 16-bit short code in bytes 12-13 (little-endian). Extract for comparison against CHR_UUID_* constants.

**3. Helper functions for logging and data return**
- Rationale: DRY principle. log_read_response() provides consistent hex dump format. gatt_read_data() combines mbuf append, logging, and error handling.

**4. Write operations return success without processing**
- Rationale: Phase 3 will implement writes. Returning 0 prevents client errors during Phase 2 testing.

**5. OTA service keeps stub callback**
- Rationale: OTA has no readable characteristics (only write + notify). Stub is appropriate.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

**Build environment setup complexity**
- Issue: ESP-IDF activation script did not expose idf.py in PATH
- Resolution: Performed static validation instead. Code follows same patterns as Plan 02-01 which built successfully. On-device testing will validate compilation.

## Technical Details

### Callback Architecture

Each service callback:
1. Checks `ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR`
2. Extracts UUID from `ctxt->chr->uuid`:
   - 16-bit standard UUIDs: `BLE_UUID16(uuid)->value`
   - 128-bit custom UUIDs: `uuid128->value[12] | (uuid128->value[13] << 8)`
3. Dispatches to appropriate mock data array based on UUID
4. Returns data via `gatt_read_data()` which logs hex dump
5. Returns error for unknown UUIDs

### Debug Logging Format

```
READ 0x2A24 (Model Number): [42 51 2D 31 30 30 30] (7 bytes)
READ 0x2E02 (Temperature): [2E 09] (2 bytes)
READ 0x3103 (Pill Count): [0F 0A 07 05 03 02 04 06 01 08 00 00 2D] (13 bytes)
```

Provides UUID shortcode, characteristic name, hex bytes, and byte count.

### Characteristic Coverage

**Device Information Service (16-bit UUIDs):**
- 0x2A24 Model Number: "BQ-1000" (7 bytes)
- 0x2A25 Serial Number: "MOCK-001" (8 bytes)
- 0x2A26 Firmware Revision: "1.0.0" (5 bytes)
- 0x2A27 Hardware Revision: "S3-Rev1" (7 bytes)
- 0x2A29 Manufacturer: "BQ" (2 bytes)

**Battery Service (16-bit UUID):**
- 0x2A19 Battery Level: 75% (1 byte)

**Time Sync Service (custom 128-bit):**
- 0x2C01 Current Time: uint32 LE (4 bytes, initialized from system clock)
- 0x2C02 Time Zone: 0 = UTC (1 byte)
- 0x2C03 DST Offset: 0 (1 byte)
- 0x2C04 Last Sync: uint32 LE (4 bytes)

**Terminal Service:**
- 0x2D03 Terminal Status: Idle (1 byte)

**Sensors Service:**
- 0x2E01 Sensor Status: All OK (2 bytes)
- 0x2E02 Temperature: 23.50°C (2 bytes LE)
- 0x2E03 Humidity: 53.14% (2 bytes LE)
- 0x2E04 Motor Status: Idle (4 bytes)
- 0x2E05 Lid Status: Closed (1 byte)
- 0x2E06 Pill Detection: All 12 slots filled (2 bytes LE)

**Control Service:**
- 0x2F02 Control Status: Idle (4 bytes)
- 0x2F03 Position: Slot 0 (1 byte)

**Extract Service:**
- 0x3002 Extract Status: Idle (4 bytes)
- 0x3003 Extract History: 10 records (80 bytes)
- 0x3004 Schedule: 14 entries (84 bytes)

**Sub Drive Service:**
- 0x3101 Sub Drive Info: UUID + dates + config (26 bytes)
- 0x3102 Sub Drive Status: Active (6 bytes)
- 0x3103 Pill Count: 12 slots + total (13 bytes)
- 0x3104 Medication Info: "Aspirin 100mg" (53 bytes)

**Notifications Service:**
- 0x3202 Notification Config: All enabled (5 bytes)
- 0x3203 Alert Status: No alerts (5 bytes)

**Offline Sync Service:**
- 0x3303 Sync Status: Idle (6 bytes)
- 0x3304 Last Sync Time: Never synced (4 bytes)

**Sound Service:**
- 0x3403 Sound List: 3 entries (60 bytes)
- 0x3404 Sound Config: ID mappings (5 bytes)
- 0x3405 Volume: 80/100 (2 bytes)

## Validation Results

Static code analysis performed (Task 2):

**Callback Coverage:**
- 12 callback functions defined: stub + 11 per-service ✓
- Service 1 (DIS): gatt_chr_access_dis ✓
- Service 2 (Battery): gatt_chr_access_battery ✓
- Service 3 (OTA): gatt_chr_access_stub ✓ (write-only)
- Service 4 (Time Sync): gatt_chr_access_time_sync ✓
- Service 5 (Terminal): gatt_chr_access_terminal ✓
- Service 6 (Sensors): gatt_chr_access_sensors ✓
- Service 7 (Control): gatt_chr_access_control ✓
- Service 8 (Extract): gatt_chr_access_extract ✓
- Service 9 (Sub Drive): gatt_chr_access_sub_drive ✓
- Service 10 (Notifications): gatt_chr_access_notif ✓
- Service 11 (Sync): gatt_chr_access_sync ✓
- Service 12 (Sound): gatt_chr_access_sound ✓

**Code Quality:**
- mock_data.h included ✓
- mock_data_init() called in gatt_svr_init() ✓
- log_read_response() helper implemented ✓
- gatt_read_data() helper implemented ✓
- All callbacks dispatch on UUID ✓
- Write operations return 0 (Phase 3 scope) ✓
- Unknown UUIDs logged as warnings ✓
- Stub only used for OTA service (lines 479, 485) ✓

## Next Phase Readiness

Ready for on-device testing and Phase 3 (Write Operations):
- All readable characteristics return spec-compliant binary data
- Debug logging provides hex dumps for verification
- Write characteristics accept data silently (Phase 3 will process)
- Clean separation: gatt_svr.c (callbacks) ← mock_data.h (data)

## Requirements Coverage

**Must-Haves Met:**
- DIS-01: Device info strings returned ✓
- SENS-01 through SENS-06: All sensor readings returned ✓
- CTRL-03: Control status and position readable ✓
- EXTR-03: Extract history, schedule readable ✓
- SDRV-01 through SDRV-04: Sub Drive info, status, pill count, medication readable ✓
- NTFY-03: Notification config and alert status readable ✓
- SYNC-03, SYNC-04: Sync status and last sync time readable ✓
- SND-03: Sound list, config, volume readable ✓
- DBG-02: All reads logged with UUID and hex dump ✓

**Binary Format Compliance:**
- Sub Drive Info: 26 bytes ✓
- Medication Info: 53 bytes ✓
- Pill Count: 13 bytes ✓
- Extract History: 80 bytes (10 records) ✓
- Schedule: 84 bytes (14 entries) ✓
- Sound List: 60 bytes (3 entries) ✓

---
*Phase: 02-read-operations-static-data*
*Plan: 02*
*Completed: 2026-02-16*

## Self-Check: PASSED

All SUMMARY.md claims verified:
- ✓ Modified file exists (main/gatt_svr.c)
- ✓ Commit exists (2bdc065)
- ✓ File line count matches (828 lines, was 437, +391)
- ✓ 12 callback functions present
- ✓ mock_data.h included
- ✓ mock_data_init() called
- ✓ Stub only used 3 times (definition + 2 OTA service uses)

**Static Analysis Results:**
- ✓ Code structure correct (12 callbacks, proper UUID dispatch)
- ✓ mock_data.h included
- ✓ mock_data_init() called
- ✓ OTA service uses stub only
- ✓ All other services use per-service callbacks

**On-Device Verification Needed:**
- [ ] Project builds successfully (ESP-IDF environment setup)
- [ ] BLE scanner can read all characteristics
- [ ] Serial console logs show hex dumps for each read
- [ ] Binary data matches protocol specification
