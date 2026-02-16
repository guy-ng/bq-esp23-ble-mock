---
phase: 04-notifications-subscriptions
plan: 01
subsystem: ble-notifications
tags: [infrastructure, notifications, indications, connection-tracking]
dependency_graph:
  requires: [phase-03-write-operations]
  provides: [notification-helpers, connection-handle-tracking, subscription-logging]
  affects: [ble_gap, gatt_svr]
tech_stack:
  added: []
  patterns: [connection-state-tracking, notification-helpers]
key_files:
  created: []
  modified:
    - main/ble_gap.c
    - main/ble_gap.h
    - main/gatt_svr.c
    - main/gatt_svr.h
decisions:
  - title: Connection handle stored in ble_gap module
    rationale: Centralized connection state management, accessible via getter function
  - title: Separate notify and indicate helper functions
    rationale: Clear API separation matching BLE spec distinction between notifications (no ack) and indications (with ack)
  - title: Handle getters for key characteristics
    rationale: Enables future command handlers to send notifications/indications without tight coupling to GATT internals
metrics:
  duration_minutes: 3
  completed: 2026-02-17T00:38:39Z
---

# Phase 04 Plan 01: Notification Infrastructure Summary

**One-liner:** Connection handle tracking and notification/indication helper functions for server-initiated BLE messaging.

## Overview

Established the foundational infrastructure for BLE notifications and indications. This plan created helper functions that abstract away the complexity of NimBLE's notification APIs and added connection state tracking to support them. Future plans will use these helpers to implement actual notification behavior.

## Tasks Completed

### Task 1: Connection Handle Tracking
**Files:** main/ble_gap.c, main/ble_gap.h
**Commit:** 9129051

Added static connection handle management:
- Static variable `g_conn_handle` initialized to `BLE_HS_CONN_HANDLE_NONE`
- Updated on successful connection in `BLE_GAP_EVENT_CONNECT`
- Cleared on disconnect in `BLE_GAP_EVENT_DISCONNECT`
- Exported via `bq_ble_get_conn_handle()` getter function

This provides a single source of truth for the current connection state, eliminating the need for callers to track connection handles separately.

### Task 2: Notification/Indication Helpers
**Files:** main/gatt_svr.c, main/gatt_svr.h
**Commit:** 550ddd6

Implemented helper functions for sending notifications and indications:

**Core helpers:**
- `gatt_send_notify()` - Send notification to subscribed client
- `gatt_send_indicate()` - Send indication (with confirmation) to subscribed client
- `log_notify_data()` - Debug logging helper (mirrors existing `log_read_response` pattern)

**Handle getters (for command handlers):**
- `gatt_get_handle_battery_level()`
- `gatt_get_handle_terminal_tx()`
- `gatt_get_handle_terminal_status()`
- `gatt_get_handle_control_command()`
- `gatt_get_handle_control_status()`
- `gatt_get_handle_extract_command()`
- `gatt_get_handle_extract_status()`
- `gatt_get_handle_sync_control()`
- `gatt_get_handle_sync_status()`
- `gatt_get_handle_sound_control()`

All helpers include proper error handling:
- Check for active connection (return error if none)
- Validate mbuf allocation
- Log failures with error codes
- Return 0 on success, negative on failure

### Task 3: Enhanced Subscription Logging
**Files:** main/ble_gap.c
**Commit:** 9b59bee

Improved `BLE_GAP_EVENT_SUBSCRIBE` handler logging:
- Clear distinction between "Subscribed" and "Unsubscribed" messages
- attr_handle displayed in hex format (0x%04X) for easier characteristic identification
- Show notify/indicate flags when subscribing
- Simplified unsubscribe message (no redundant flag display)

Example output:
```
Subscribed: attr_handle=0x002B (notify=1, indicate=0)
Unsubscribed: attr_handle=0x002B
```

## Deviations from Plan

None - plan executed exactly as written.

## Key Decisions

**1. Connection handle in ble_gap module**
Storing the connection handle in the GAP event handler module keeps connection state centralized. The getter function provides clean access without exposing the static variable directly.

**2. Separate notify/indicate functions**
Although the implementations are similar, keeping them separate makes the API clearer and matches the BLE specification's distinction between notifications (fire-and-forget) and indications (require client acknowledgment).

**3. Handle getters instead of extern variables**
Using getter functions instead of exposing handle variables directly provides better encapsulation and allows for future validation or state checks if needed.

## Testing Notes

**Build verification:** Not performed (ESP-IDF environment not available in execution context)

**Static verification performed:**
- ✓ All functions declared in headers
- ✓ Connection handle tracking verified via grep
- ✓ Notification helpers use correct NimBLE APIs (`ble_gatts_notify_custom`, `ble_gatts_indicate_custom`)
- ✓ All getter functions implemented for key handles
- ✓ Subscription logging enhanced with clear messages

**Runtime testing required:**
1. Connect BLE client and verify connection handle is stored
2. Subscribe to a characteristic and verify "Subscribed" log appears
3. Call `gatt_send_notify()` with test data and verify client receives it
4. Call `gatt_send_indicate()` and verify client sends confirmation
5. Disconnect and verify connection handle is cleared

## Impact on Future Work

**Phase 04-02 (Command Response Notifications):**
- Will use `gatt_send_indicate()` for Control Command, Extract Command, and Sync Control responses
- Will use handle getters to obtain characteristic handles

**Phase 04-03 (State Change Notifications):**
- Will use `gatt_send_notify()` for sensor status, battery level, and other state updates
- Connection handle tracking ensures notifications only sent when client connected

**Phase 04-04 (Terminal TX Notifications):**
- Will use `gatt_send_notify()` with `gatt_get_handle_terminal_tx()` for command responses

## Files Changed

### main/ble_gap.c
- Added `g_conn_handle` static variable
- Updated connect/disconnect handlers to track connection state
- Added `bq_ble_get_conn_handle()` getter
- Enhanced subscription event logging

### main/ble_gap.h
- Added `bq_ble_get_conn_handle()` declaration
- Added `<stdint.h>` include

### main/gatt_svr.c
- Added `ble_gap.h` include
- Implemented `gatt_send_notify()` helper
- Implemented `gatt_send_indicate()` helper
- Added `log_notify_data()` debug helper
- Added 10 characteristic handle getter functions

### main/gatt_svr.h
- Added notification helper declarations
- Added characteristic handle getter declarations
- Added `<stdint.h>` and `<stddef.h>` includes

## Self-Check

**Verify created files exist:**
None - only modifications to existing files.

**Verify modified files exist:**
```bash
✓ main/ble_gap.c exists
✓ main/ble_gap.h exists
✓ main/gatt_svr.c exists
✓ main/gatt_svr.h exists
```

**Verify commits exist:**
```bash
✓ 9129051: feat(04-01): add connection handle tracking in ble_gap
✓ 550ddd6: feat(04-01): create notification/indication helper functions
✓ 9b59bee: feat(04-01): enhance subscription event logging
```

**Verify key code patterns:**
```bash
✓ g_conn_handle declared and used in ble_gap.c
✓ bq_ble_get_conn_handle() implemented
✓ gatt_send_notify() calls ble_gatts_notify_custom()
✓ gatt_send_indicate() calls ble_gatts_indicate_custom()
✓ Subscription logging shows "Subscribed:" and "Unsubscribed:"
```

## Self-Check: PASSED

All claims verified. Infrastructure ready for use by subsequent notification implementation plans.
