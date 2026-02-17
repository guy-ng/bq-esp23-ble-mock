# Quick Task 3: Fix BLE Service and Characteristic Naming

## Problem
BLE scanner apps (nRF Connect, LightBlue) showed "Unknown Service" and "Unknown Characteristic" for all custom 128-bit UUID services/characteristics. Only standard 16-bit UUIDs (DIS, Battery) were recognized.

## Solution
Added **Characteristic User Description** descriptors (UUID 0x2901) to all 39 custom 128-bit UUID characteristics. This is the BLE standard mechanism for providing human-readable names to BLE scanners.

### Implementation
1. Added `gatt_dsc_access_name()` - single shared callback that reads the name from the `arg` pointer
2. Added `DSC_NAME(label)` macro - reduces descriptor definition to a one-liner per characteristic
3. Added `.descriptors = DSC_NAME("Name - Description")` to all 39 custom characteristics across services 3-12
4. Standard 16-bit UUID characteristics (DIS, Battery) left unchanged - scanners already recognize them

### Characteristics with Descriptors (39 total)
- **OTA Service (2)**: OTA FW Receive, OTA Command
- **Time Sync Service (4)**: Current Time, Time Zone, DST Offset, Last Sync Time
- **Terminal Service (3)**: Terminal TX, Terminal RX, Terminal Status
- **Device Sensors (6)**: Sensor Status, Temperature, Humidity, Motor Status, Lid Status, Pill Detection
- **Device Control (3)**: Control Command, Control Status, Position
- **Extract Pill (4)**: Extract Command, Extract Status, Extract History, Schedule
- **Sub Drive (4)**: Sub Drive Info, Sub Drive Status, Pill Count, Medication Info
- **Notifications (4)**: Notification, Notification Config, Alert Status, Acknowledge
- **Offline Sync (4)**: Sync Control, Sync Data, Sync Status, Last Sync Time
- **Sound File (5)**: Sound Control, Sound Upload, Sound List, Sound Config, Volume

### Service UUID Collision Fix
Service short codes 0x1802-0x1809 collided with SIG-assigned service UUIDs, causing scanners to show wrong names (e.g., "Immediate Alert", "Glucose"). Moved all custom service UUIDs to 0xA001-0xA009 range. Updated both `gatt_defs.h` and the hardcoded UUID in `ble_gap.c` scan response.

## Files Modified
- `main/gatt_svr.c` - Added descriptor callback, DSC_NAME macro, and descriptors on all custom characteristics
- `main/gatt_defs.h` - Changed service UUID short codes from 0x1802-0x180B to 0xA001-0xA009
- `main/ble_gap.c` - Updated hardcoded Control service UUID in scan response

## Verification
- Build: Success (no errors)
- Flash: Success
- BLE scan via bleak: All 39 characteristics show names/descriptions via 0x2901 descriptors
- No more SIG name collisions on service UUIDs (all show "Unknown" as expected for custom UUIDs)
- Device boots and runs mock engine normally
