---
phase: 04-notifications-subscriptions
plan: 02
subsystem: command-responses
tags: [indications, command-acknowledgment, validation]
dependency_graph:
  requires: [phase-04-01-notification-infrastructure, phase-03-write-operations]
  provides: [command-indications, command-validation]
  affects: [gatt_svr]
tech_stack:
  added: []
  patterns: [command-response-indications, confirmation-validation]
key_files:
  created: []
  modified:
    - main/gatt_svr.c
decisions:
  - title: Indicate responses for all command characteristics
    rationale: BLE spec requires Indicate (with ACK) for command responses to ensure mobile app receives acknowledgment
  - title: Extract Command validates confirmation byte
    rationale: Protocol requires 0x5A confirmation byte to prevent accidental extractions, returns error code 0x02 if invalid
  - title: Mock responses always return success
    rationale: Phase 4 focuses on communication infrastructure; actual command execution logic deferred to later phases
metrics:
  duration_minutes: 3
  completed: 2026-02-16T22:46:25Z
---

# Phase 04 Plan 02: Command Response Indications Summary

**One-liner:** Indicate responses for Control, Extract, Sync, and Sound command characteristics with validation.

## Overview

Implemented Indicate responses for all four command characteristics in the BLE protocol. Per the BLE specification and BQ protocol requirements, command characteristics with the Indicate property must send confirmation responses after accepting commands. This enables the mobile app to receive acknowledgment that commands were processed successfully.

All responses use the Indicate mechanism (not Notify), which requires client acknowledgment, ensuring reliable command-response communication.

## Tasks Completed

### Task 1: Control Command Indicate Response
**Files:** main/gatt_svr.c
**Commit:** 45cc6ea

Added Indicate response to Control Command (Service 7: Device Control) write handler:

**Response format:** `[cmd_code, result_code, optional_data]` (3 bytes)
- Byte 0: Echo of command code (0x01=Home, 0x02=Rotate, 0x03=Extract, 0x04=Stop, 0x05=Calibrate)
- Byte 1: Result code (0x00=Success, 0x01=Busy, 0x02=Invalid, 0x03=Failed)
- Byte 2: Reserved/optional data

Mock implementation always returns success (0x00). Matches CTRL-02 requirement.

**Key change:**
```c
uint8_t response[3] = {
    buf[0],     // Echo command code
    0x00,       // Result: Success (mock always succeeds)
    0x00        // Reserved/data
};
gatt_send_indicate(chr_handle_control_command, response, 3);
```

### Task 2: Extract Command Indicate Response
**Files:** main/gatt_svr.c
**Commit:** 188ddbe

Added Indicate response to Extract Command (Service 8: Extract Pill) write handler:

**Response format:** `[cmd_type, position, result]` (3 bytes)
- Byte 0: Command type (echoed from write)
- Byte 1: Position (echoed from write)
- Byte 2: Result code (0x00=Accept, 0x02=Invalid)

**Validation logic:**
- Checks confirmation byte (buf[2]) against expected value 0x5A
- Returns 0x00 (Accept) if confirmation byte is valid
- Returns 0x02 (Invalid) if confirmation byte is incorrect

This prevents accidental extractions by requiring a specific confirmation value. Matches EXTR-01 requirement.

**Key change:**
```c
// Validate confirmation byte (0x5A expected)
uint8_t result = (buf[2] == 0x5A) ? 0x00 : 0x02;  // 0x00=Accept, 0x02=Invalid

uint8_t response[3] = {
    buf[0],     // Command type
    buf[1],     // Position
    result      // Result code
};
gatt_send_indicate(chr_handle_extract_command, response, 3);
```

### Task 3: Sync Control and Sound Control Indicate Responses
**Files:** main/gatt_svr.c
**Commit:** f52cc59

Added Indicate responses to both Sync Control (Service 11: Offline Sync) and Sound Control (Service 12: Sound File) write handlers:

**Response format (both):** `[cmd_code, result]` (2 bytes)
- Byte 0: Echo of command code
- Byte 1: Result code (0x00=Success)

**Sync Control commands:**
- 0x01=Start, 0x02=Pause, 0x03=Resume, 0x04=Abort, 0x05=Complete

**Sound Control commands:**
- 0x01=Play, 0x02=Stop, 0x03=Upload Start, 0x04=Upload End, 0x05=Delete

Both handlers return success for all commands. Matches SYNC-01 and SND-01 requirements.

**Key changes:**
```c
// Sync Control
uint8_t response[2] = {
    buf[0],     // Echo command code
    0x00        // Result: Success
};
gatt_send_indicate(chr_handle_sync_control, response, 2);

// Sound Control
uint8_t response[2] = {
    buf[0],     // Echo command code
    0x00        // Result: Success
};
gatt_send_indicate(chr_handle_sound_control, response, 2);
```

## Deviations from Plan

None - plan executed exactly as written.

## Key Decisions

**1. Indicate vs Notify for command responses**
Used Indicate (with client acknowledgment) instead of Notify (fire-and-forget) to ensure reliable command-response communication. This matches BLE specification best practices for command acknowledgments.

**2. Extract Command confirmation validation**
Implemented validation of the confirmation byte (0x5A) before accepting Extract commands. This safety feature prevents accidental extractions and demonstrates proper protocol validation.

**3. Uniform response formats**
- Control Command: 3-byte response with optional data field
- Extract Command: 3-byte response with position echo
- Sync/Sound Control: 2-byte compact response

Each format optimized for its use case while maintaining consistency in command code echo + result code pattern.

## Testing Notes

**Build verification:** Not performed (ESP-IDF environment not available in execution context)

**Static verification performed:**
- ✓ All four command handlers send Indicate responses
- ✓ Control Command response: 3 bytes, format [cmd, result, data]
- ✓ Extract Command response: 3 bytes, format [type, pos, result]
- ✓ Extract Command validates confirmation byte (0x5A)
- ✓ Sync Control response: 2 bytes, format [cmd, result]
- ✓ Sound Control response: 2 bytes, format [cmd, result]
- ✓ All handlers use gatt_send_indicate() helper

**Runtime testing required:**
1. **Control Command:** Write 0x01 (Home), verify Indicate response [0x01, 0x00, 0x00]
2. **Extract Command valid:** Write [0x02, 0x05, 0x5A], verify Indicate response [0x02, 0x05, 0x00]
3. **Extract Command invalid:** Write [0x02, 0x05, 0xFF], verify Indicate response [0x02, 0x05, 0x02]
4. **Sync Control:** Write 0x01 (Start), verify Indicate response [0x01, 0x00]
5. **Sound Control:** Write 0x01 (Play), verify Indicate response [0x01, 0x00]
6. Serial console shows "INDICATE attr=0xXXXX" log messages for each command

## Impact on Future Work

**Phase 04-03 (State Change Notifications):**
- Will implement actual state updates triggered by these commands
- Command handlers may evolve to update mock data before sending responses

**Phase 05 (Dynamic Behavior):**
- Command responses may return actual status codes based on device state
- Extract Command confirmation validation provides foundation for safety checks

**Phase 06 (State Machine):**
- Command handlers will integrate with state machine
- Result codes will reflect actual state transitions

## Files Changed

### main/gatt_svr.c
- Added Indicate response to `gatt_chr_access_control()` for Control Command
- Added Indicate response to `gatt_chr_access_extract()` for Extract Command with confirmation validation
- Added Indicate response to `gatt_chr_access_sync()` for Sync Control
- Added Indicate response to `gatt_chr_access_sound()` for Sound Control

## Self-Check

**Verify modified files exist:**
```bash
✓ main/gatt_svr.c exists
```

**Verify commits exist:**
```bash
✓ 45cc6ea: feat(04-02): add Indicate response to Control Command handler
✓ 188ddbe: feat(04-02): add Indicate response to Extract Command handler
✓ f52cc59: feat(04-02): add Indicate responses to Sync and Sound Control handlers
```

**Verify key code patterns:**
```bash
✓ gatt_send_indicate(chr_handle_control_command, ...) in Control handler
✓ gatt_send_indicate(chr_handle_extract_command, ...) in Extract handler
✓ Extract Command validates buf[2] == 0x5A
✓ gatt_send_indicate(chr_handle_sync_control, ...) in Sync handler
✓ gatt_send_indicate(chr_handle_sound_control, ...) in Sound handler
```

## Self-Check: PASSED

All claims verified. Command response indications implemented and ready for runtime testing.
