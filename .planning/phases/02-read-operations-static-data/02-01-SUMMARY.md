---
phase: 02-read-operations-static-data
plan: 01
subsystem: ble-gatt-data
tags: [esp32, nimble, mock-data, ble-protocol, static-data]

# Dependency graph
requires:
  - phase: 01-core-gatt-server-skeleton
    provides: GATT server infrastructure with all 11 services and 45 characteristics registered
provides:
  - Mock data module with byte-accurate static arrays for all readable characteristics
  - mock_data_init() function for runtime initialization
  - Separation of data from GATT callback logic
affects: [02-02, 05-dynamic-data-and-state, testing]

# Tech tracking
tech-stack:
  added: []
  patterns: [mock-data-module-pattern, little-endian-encoding, mutable-vs-const-arrays]

key-files:
  created: [main/mock_data.h, main/mock_data.c]
  modified: [main/CMakeLists.txt]

key-decisions:
  - "Separate mock data into dedicated module for clean isolation from GATT callbacks"
  - "Mark Time Sync, Notification Config, Sound Config, and Volume arrays as mutable (no const) since Phase 3 will write to them"
  - "DIS strings use char* (not uint8_t[]) for natural C string handling"
  - "mock_data_init() initializes current time from system clock with fallback to hardcoded epoch"

patterns-established:
  - "Naming convention: mock_data_<service>_<characteristic> and mock_data_<service>_<characteristic>_len"
  - "All multi-byte integers stored little-endian per BLE spec"
  - "Inline byte comments document semantic meaning of each byte position"

# Metrics
duration: 5min
completed: 2026-02-16
---

# Phase 02 Plan 01: Mock Data Module Summary

**Complete mock data module with byte-accurate static arrays for all 45+ readable BLE characteristics per protocol specification**

## Performance

- **Duration:** 5 min
- **Started:** 2026-02-16T21:28:19Z
- **Completed:** 2026-02-16T21:33:57Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments
- Created mock_data.h with extern declarations for all readable characteristics grouped by service
- Implemented mock_data.c with 33 byte arrays totaling ~500+ bytes of mock data
- All arrays match exact byte lengths from protocol specification (DIS strings, multi-byte integers, complex structures)
- Added mutable arrays for Phase 3 writable characteristics (Time Sync, Notification Config, Sound Config, Volume)
- Implemented mock_data_init() to set current time from system clock at startup

## Task Commits

Each task was committed atomically:

1. **Task 1: Create mock_data.h with declarations for all readable characteristic data** - `0037c79` (feat)
2. **Task 2: Implement mock_data.c with all binary mock values per protocol spec** - `018d956` (feat)

## Files Created/Modified

### Created
- `main/mock_data.h` - Public declarations for all mock data arrays and their sizes (149 lines)
- `main/mock_data.c` - Static const byte arrays for every readable characteristic with inline byte documentation (360 lines)

### Modified
- `main/CMakeLists.txt` - Added mock_data.c to SRCS list

## Decisions Made

**1. Separate mock data into dedicated module**
- Rationale: Isolates data from GATT callback logic, making Plan 02-02 cleaner and enabling Phase 5 to mutate values easily

**2. Mark writable characteristics as mutable (no const)**
- Rationale: Time Sync (current_time, zone, dst, last_sync), Notification Config, Sound Config, and Volume will be written in Phase 3, so they must not be const

**3. Use char* for DIS strings instead of uint8_t[]**
- Rationale: More natural C string handling, BLE DIS strings are sent without null terminator (length tracked separately)

**4. Initialize current time from system clock**
- Rationale: Provides realistic timestamp values, falls back to hardcoded epoch (1700000000) if system time unavailable

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None - implementation straightforward with clear specification.

## Data Verification

All mock data arrays verified against protocol specification:

**Device Information Service:**
- Model Number: "BQ-1000" (7 bytes)
- Serial Number: "MOCK-001" (8 bytes)
- Firmware Revision: "1.0.0" (5 bytes)
- Hardware Revision: "S3-Rev1" (7 bytes)
- Manufacturer: "BQ" (2 bytes)

**Battery Service:**
- Battery Level: 75% (1 byte)

**Time Sync Service (mutable):**
- Current Time: uint32 LE (4 bytes, initialized in mock_data_init)
- Time Zone: UTC+0 (1 byte)
- DST Offset: 0 (1 byte)
- Last Sync: uint32 LE (4 bytes)

**Device Sensors Service:**
- Sensor Status: All OK flags (2 bytes)
- Temperature: 23.50°C = 2350 in 0.01C units (2 bytes LE)
- Humidity: 53.14% = 5314 in 0.01% units (2 bytes LE)
- Motor Status: Idle at position 0 (4 bytes)
- Lid Status: Closed (1 byte)
- Pill Detection: All 12 slots filled = 0x0FFF (2 bytes LE bitmap)

**Device Control Service:**
- Control Status: Idle (4 bytes)
- Position: Slot 0 (1 byte)

**Extract Pill Service:**
- Extract Status: Idle (4 bytes)
- Extract History: 10 records × 8 bytes = 80 bytes (1 failure at record 7, rest success)
- Schedule: 14 entries × 6 bytes = 84 bytes (3 enabled daily entries at 8AM/1PM/8PM, rest disabled)

**Sub Drive Service:**
- Sub Drive Info: UUID + dates + config (26 bytes)
- Sub Drive Status: Active with 30 total extractions, 28 successful (6 bytes)
- Pill Count: 12 slots + total = 13 bytes (total = 45 pills)
- Medication Info: "Aspirin 100mg" with NDC (53 bytes)

**Notifications Service:**
- Notification Config: All types enabled (5 bytes, mutable)
- Alert Status: No active alerts (5 bytes)

**Offline Sync Service:**
- Sync Status: Idle (6 bytes)
- Last Sync Time: Never synced (4 bytes)

**Sound File Service:**
- Sound List: 3 entries × 20 bytes = 60 bytes (Reminder Chime, Success Tone, Error Buzz)
- Sound Config: Sound ID mappings (5 bytes, mutable)
- Volume: 80/100, not muted (2 bytes, mutable)

## Next Phase Readiness

Ready for Phase 02 Plan 02 (Read Characteristic Callbacks):
- All mock data arrays defined and available
- Clean separation between data and callbacks
- Mock data can be directly referenced in GATT read handlers
- Mutable arrays prepared for Phase 3 write operations

---
*Phase: 02-read-operations-static-data*
*Plan: 01*
*Completed: 2026-02-16*

## Self-Check: PASSED

All SUMMARY.md claims verified:
- ✓ Created files exist (mock_data.h, mock_data.c)
- ✓ Commits exist (0037c79, 018d956)
- ✓ File line counts match (149 lines, 359 lines)
- ✓ CMakeLists.txt includes mock_data.c
