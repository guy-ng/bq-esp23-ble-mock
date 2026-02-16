---
phase: 04-notifications-subscriptions
plan: 04
subsystem: notifications-status
tags: [notifications, status-updates, sensor-helpers, write-triggered-notifications]
dependency_graph:
  requires: [phase-04-01-notification-infrastructure, phase-04-02-command-responses]
  provides: [status-notifications, sensor-notification-helpers]
  affects: [gatt_svr]
tech_stack:
  added: []
  patterns: [write-triggered-notifications, sensor-helpers]
key_files:
  created: []
  modified:
    - main/gatt_svr.c
    - main/gatt_svr.h
decisions:
  - title: Status notifications sent in addition to command indications
    rationale: Commands with Indicate property get immediate acknowledgment, then status characteristics notify state progression. Separates command response from status updates.
  - title: Sensor helpers created but not actively called yet
    rationale: Phase 5 will implement background tasks that periodically call these helpers to simulate dynamic sensor data. Infrastructure ready for integration.
  - title: Instant state transitions in mock notifications
    rationale: Extract Status shows Rotating -> Complete in quick succession to demonstrate notification flow. Phase 7 state machine will add realistic timing.
metrics:
  duration_minutes: 8
  completed: 2026-02-16T22:50:44Z
---

# Phase 04 Plan 04: Write-Triggered Notifications Summary

**One-liner:** Status notifications triggered by command writes and sensor notification helpers for dynamic mock data.

## Overview

Implemented notification behavior for status characteristics that respond to command writes. When Extract, Sync, or Control commands are written, the device now sends notifications on corresponding status characteristics showing state changes. Also created helper functions for all 6 sensor characteristics, preparing the infrastructure for Phase 5's dynamic mock engine.

This plan complements the earlier indication responses (Plan 04-02) by adding asynchronous status updates that continue after the initial command acknowledgment.

## Tasks Completed

### Task 1: Extract Status and Sync Data Notifications
**Files:** main/gatt_svr.c
**Commit:** a0bf317

Added notification calls triggered by Extract Command and Sync Control writes:

**Extract Command notifications:**
- After sending Indicate response, sends Extract Status notifications showing state progression
- Success path: Rotating (0x01) → Complete (0x04)
- Failure path: Failed (0x05) with error code
- Status format: [state, current_pos, target_pos, error_code]

**Sync Control notifications:**
- Start command (0x01) triggers Sync Data notification with mock extraction record
- Record format: [record_type, timestamp(4), sequence, position, result, duration, battery]
- Sync Status notifications for Start (Syncing) and Complete (Idle) commands
- Status format: [state, pending_records(2), synced_records(2), progress]

### Task 2: Position and Control Status Notifications
**Files:** main/gatt_svr.c
**Commit:** 3c78439

Added notifications for Control Service and Terminal Service:

**Control Command notifications:**
- Rotate command (0x02) triggers Position notification with new slot number (0-11)
- All Control commands trigger Control Status notification
- Control Status format: [state, last_cmd, last_result, current_pos]
- Position format: single byte 0-11

**Terminal RX notifications:**
- Terminal RX write triggers Terminal Command Status notification
- Status format: [response_type, ascii_data...]
- Response type 0x01 = Command complete (success)

### Task 3: Sensor Notification Helpers
**Files:** main/gatt_svr.c, main/gatt_svr.h
**Commit:** 0d89d84

Created 6 sensor notification helper functions for Phase 5 integration:

1. `gatt_notify_sensor_status()` - 2 bytes [status_flags, error_flags]
2. `gatt_notify_temperature()` - int16 in 0.01°C units
3. `gatt_notify_humidity()` - uint16 in 0.01% units
4. `gatt_notify_motor_status()` - 4 bytes [current, target, state, error]
5. `gatt_notify_lid_status()` - 1 byte (0=closed, 1=open)
6. `gatt_notify_pill_detection()` - uint16 bitmap (bit N = slot N has pill)

All helpers:
- Accept high-level parameters (not raw bytes)
- Handle data formatting internally
- Return 0 on success, -1 on failure
- Ready for Phase 5 background tasks to call periodically

## Deviations from Plan

None - plan executed exactly as written.

## Key Decisions

**1. Status notifications separate from command indications**
Command characteristics with Indicate property (Extract Command, Sync Control, Control Command) now send both:
- Immediate Indicate response acknowledging the command
- Subsequent Notify messages on status characteristics showing state progression

This separation follows BLE patterns where indications confirm receipt and notifications provide updates.

**2. Mock instant state transitions**
Extract Status notifications show Rotating → Complete in quick succession without realistic delays. This demonstrates the notification flow and provides immediate feedback for testing. Phase 7's state machine will add proper timing and state progression.

**3. Sensor helpers for future integration**
Created all 6 sensor notification helpers in Phase 4 even though Phase 5 will implement the background tasks that call them. This keeps notification infrastructure complete in one phase and allows Phase 5 to focus on dynamic behavior patterns.

## Testing Notes

**Build verification:** Not performed (ESP-IDF environment not available in execution context)

**Static verification performed:**
- ✓ Extract Status notifications after Extract Command indicate
- ✓ Sync Data notification on Sync Start command
- ✓ Sync Status notifications on Start and Complete
- ✓ Position notification on Rotate command
- ✓ Control Status notification on all Control commands
- ✓ Terminal Status notification after Terminal RX
- ✓ All 6 sensor helpers declared in header and defined in C file

**Runtime testing required:**
1. Write Extract Command with valid confirmation → verify Extract Status notifications (Rotating, Complete)
2. Write Extract Command with invalid confirmation → verify Failed status notification
3. Write Sync Start → verify Sync Data record and Sync Status (Syncing)
4. Write Sync Complete → verify Sync Status (Idle, 100%)
5. Write Control Rotate (pos=5) → verify Position notification (value=5) and Control Status
6. Write Terminal RX command → verify Terminal TX response and Terminal Status notification
7. Future Phase 5: Call sensor helpers → verify notifications received

## Impact on Future Work

**Phase 04 (remaining plans):**
- No more Phase 4 plans - notifications infrastructure complete

**Phase 05 (Dynamic Mock Data):**
- Will create background task that periodically calls `gatt_notify_temperature()`, `gatt_notify_humidity()`, etc.
- Will simulate realistic sensor value changes over time
- Will use `gatt_notify_motor_status()` to show motor movement progress
- Will trigger `gatt_notify_lid_status()` on simulated lid events

**Phase 07 (State Machine Integration):**
- Will replace instant Extract Status transitions with realistic state timing
- Will add state progression: Idle → Rotating → Extracting → Verifying → Complete
- Will integrate with mock delays to simulate real hardware behavior

## Files Changed

### main/gatt_svr.c
- Added Extract Status notifications to Extract Command handler
- Added Sync Data notification to Sync Control handler (Start command)
- Added Sync Status notifications to Sync Control handler (Start/Complete)
- Added Position notification to Control Command handler (Rotate command)
- Added Control Status notification to Control Command handler (all commands)
- Added Terminal Status notification to Terminal RX handler
- Added 6 sensor notification helper functions at end of file

### main/gatt_svr.h
- Added 6 sensor notification helper declarations

## Self-Check

**Verify created files exist:**
None - only modifications to existing files.

**Verify modified files exist:**
```bash
✓ main/gatt_svr.c exists
✓ main/gatt_svr.h exists
```

**Verify commits exist:**
```bash
✓ a0bf317: feat(04-04): add Extract Status and Sync Data notifications
✓ 3c78439: feat(04-04): add Position and Control Status notifications
✓ 0d89d84: feat(04-04): add sensor notification helper functions
```

**Verify key code patterns:**
```bash
✓ Extract Status notifications in Extract Command handler
✓ Sync Data notification in Sync Control handler
✓ Sync Status notifications in Sync Control handler
✓ Position notification in Control Command handler
✓ Control Status notification in Control Command handler
✓ Terminal Status notification in Terminal RX handler
✓ All 6 sensor helpers defined and declared
```

## Self-Check: PASSED

All claims verified. Write-triggered notifications implemented. Sensor helpers ready for Phase 5 integration.
