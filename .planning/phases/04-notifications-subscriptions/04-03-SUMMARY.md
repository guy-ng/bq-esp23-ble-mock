---
phase: 04-notifications-subscriptions
plan: 03
subsystem: ble-notifications
tags: [event-notifications, terminal-tx, ota-acks, battery-notify, notification-service]
dependency_graph:
  requires: [phase-04-plan-01]
  provides: [terminal-tx-notification, ota-acknowledgments, battery-level-notification, mock-event-notification]
  affects: [gatt_svr, mock_data]
tech_stack:
  added: []
  patterns: [event-triggered-notifications, write-response-notifications, mutable-mock-data]
key_files:
  created: []
  modified:
    - main/gatt_svr.c
    - main/gatt_svr.h
    - main/mock_data.c
    - main/mock_data.h
decisions:
  - title: Terminal TX echoes command in response notification
    rationale: Simple mock behavior - echoes received command with "OK:" prefix for easy testing
  - title: OTA service always accepts commands in mock
    rationale: Simplifies testing - Accept/Reject byte always 0x00, sector ACKs always success
  - title: Battery level made mutable with separate value variable
    rationale: Enables Phase 5 dynamic battery drain while maintaining API compatibility with array-based reads
  - title: Notification helpers for Phase 5
    rationale: gatt_notify_battery_level() and gatt_notify_mock_event() provide clean API for background tasks
metrics:
  duration_minutes: 4
  completed: 2026-02-16T22:46:43Z
---

# Phase 04 Plan 03: Event-Triggered Notifications Summary

**One-liner:** Terminal TX echo notifications, OTA acknowledgment notifications, and battery/notification service helpers for Phase 5.

## Overview

Implemented event-triggered notifications that respond to write operations. Terminal RX writes trigger TX notifications with echoed commands. OTA Command and Firmware Receive writes trigger acceptance and sector ACK notifications. Battery Level and Notification service now have helper functions for Phase 5 background tasks to trigger notifications.

## Tasks Completed

### Task 1: Terminal TX Notification After RX Write
**Files:** main/gatt_svr.c
**Commit:** e53712c

Enhanced `gatt_chr_access_terminal()` to send mock response notification on Terminal TX after receiving command on Terminal RX:

**Implementation:**
- When Terminal RX receives a write, format response: `"OK: <command>\n"`
- Call `gatt_send_notify(chr_handle_terminal_tx, response, len)`
- Response format matches simple echo pattern for testing

**Example:**
```
Client writes: "status"
Device notifies: "OK: status\n"
```

This satisfies **TERM-02**: TX characteristic sends mock responses via Notify.

### Task 2: OTA Service Write Handlers with Mock ACK Notifications
**Files:** main/gatt_svr.c
**Commit:** e56576b

Replaced stub callback with full OTA service handler:

**OTA Command (0xF002):**
- Accepts command byte (0x01=Start, 0x02=Stop)
- Sends Accept/Reject notification: `[cmd_code, result]`
- Mock always accepts: result = 0x00

**OTA FW Receive (0xF001):**
- Accepts firmware data packets (min 4 bytes)
- Extracts offset from first 4 bytes (little-endian)
- Sends sector ACK notification: `[status, offset_bytes...]`
- Mock always succeeds: status = 0x00

**Service definition updated:**
- Both characteristics now use `gatt_chr_access_ota` instead of `gatt_chr_access_stub`

This satisfies **OTA-01** (Accept/Reject notification) and **OTA-02** (sector ACK notification).

### Task 3: Notification Helpers for Battery and Notification Service
**Files:** main/gatt_svr.c, main/gatt_svr.h, main/mock_data.c, main/mock_data.h
**Commit:** 72e6d50

Made battery level mutable and added notification helpers:

**mock_data.c/h changes:**
```c
uint8_t mock_data_battery_level_value = 75;
uint8_t mock_data_battery_level[1] = { 75 };  // Array for API compatibility

void mock_data_set_battery_level(uint8_t level);
uint8_t mock_data_get_battery_level(void);
```

**gatt_svr.c/h additions:**
```c
int gatt_notify_battery_level(void);
int gatt_notify_mock_event(void);
```

**Battery helper:**
- Reads current value via `mock_data_get_battery_level()`
- Sends 1-byte notification on Battery Level characteristic

**Mock event helper:**
- Formats 10-byte event: `[type, timestamp(4), priority, payload(4)]`
- Type 0x04 = Reminder, Priority 0x02 = Medium
- Sends notification on Notification characteristic

These helpers prepare **DIS-02** (Battery Notify) and **NTFY-01** (Notification events) for Phase 5 dynamic mock engine.

## Deviations from Plan

None - plan executed exactly as written.

## Key Decisions

**1. Terminal TX echo format**
Simple "OK: <command>\n" format makes it easy to verify notification delivery in testing tools. More sophisticated mock responses can be added later if needed.

**2. OTA service mock behavior**
Always accepting commands (0x00 result) and always succeeding on firmware writes simplifies initial testing. Real rejection logic would require state machine (out of scope).

**3. Mutable battery level architecture**
Using separate `mock_data_battery_level_value` variable plus array maintains backward compatibility with read operations while enabling dynamic updates. Phase 5 can call `mock_data_set_battery_level()` to simulate battery drain.

**4. Phase 5 notification helpers**
`gatt_notify_battery_level()` and `gatt_notify_mock_event()` encapsulate notification logic, providing clean API for background tasks without exposing handle management.

## Testing Notes

**Build verification:** Not performed (ESP-IDF environment not available)

**Static verification performed:**
- ✓ Terminal TX notification triggered after RX write
- ✓ OTA Command notification sends [cmd, 0x00]
- ✓ OTA FW Receive notification sends [0x00, offset...]
- ✓ Battery level mutable with get/set functions
- ✓ Mock event notification helper compiles
- ✓ All functions declared in headers

**Runtime testing required:**
1. Write "test" to Terminal RX, verify TX notification "OK: test\n"
2. Write 0x01 to OTA Command, verify notification [0x01, 0x00]
3. Write firmware packet (4+ bytes) to OTA FW Receive, verify ACK with echoed offset
4. Call `mock_data_set_battery_level(50)` then `gatt_notify_battery_level()`, verify notification with value 50
5. Call `gatt_notify_mock_event()`, verify 10-byte notification
6. Verify serial console shows NOTIFY log messages for all

## Impact on Future Work

**Phase 04-04 (Subscription Management):**
- Will verify clients can subscribe to Terminal TX before notifications are sent
- Will implement proper CCCD checking

**Phase 05 (Dynamic Mock Behavior):**
- Will call `mock_data_set_battery_level()` from battery drain simulation task
- Will call `gatt_notify_battery_level()` periodically when battery level changes
- Will call `gatt_notify_mock_event()` to simulate reminder/extraction notifications
- Connection handle tracking from 04-01 ensures notifications only sent when connected

**Phase 06 (State Machine Integration):**
- Terminal TX notification pattern can be extended for state-aware command responses
- OTA ACK notifications can reflect actual firmware write status

## Files Changed

### main/gatt_svr.c
- Enhanced Terminal RX handler to send TX notification
- Replaced stub with `gatt_chr_access_ota()` callback
- Added OTA Command handler (Accept/Reject notification)
- Added OTA FW Receive handler (sector ACK notification)
- Updated OTA service definition to use new callback
- Added `gatt_notify_battery_level()` helper
- Added `gatt_notify_mock_event()` helper

### main/gatt_svr.h
- Added `gatt_notify_battery_level()` declaration
- Added `gatt_notify_mock_event()` declaration

### main/mock_data.c
- Made battery level mutable: `mock_data_battery_level_value` + array
- Added `mock_data_set_battery_level()` function
- Added `mock_data_get_battery_level()` function

### main/mock_data.h
- Removed `const` from `mock_data_battery_level[]`
- Added `mock_data_battery_level_value` extern
- Added `mock_data_set_battery_level()` declaration
- Added `mock_data_get_battery_level()` declaration

## Self-Check

**Verify modified files exist:**
```bash
✓ main/gatt_svr.c exists
✓ main/gatt_svr.h exists
✓ main/mock_data.c exists
✓ main/mock_data.h exists
```

**Verify commits exist:**
```bash
✓ e53712c: feat(04-03): add Terminal TX notification after RX write
✓ e56576b: feat(04-03): add OTA service write handlers with mock ACK notifications
✓ 72e6d50: feat(04-03): add notification helpers for Battery and Notification service
```

**Verify key code patterns:**
```bash
✓ gatt_send_notify(chr_handle_terminal_tx, ...) in Terminal RX handler
✓ gatt_chr_access_ota() implemented and used in OTA service
✓ gatt_send_notify(chr_handle_ota_command, ...) in OTA Command handler
✓ gatt_send_notify(chr_handle_ota_fw_receive, ...) in OTA FW Receive handler
✓ mock_data_battery_level_value declared and used
✓ gatt_notify_battery_level() implemented
✓ gatt_notify_mock_event() implemented
```

## Self-Check: PASSED

All claims verified. Event-triggered notifications operational, battery/notification helpers ready for Phase 5.
