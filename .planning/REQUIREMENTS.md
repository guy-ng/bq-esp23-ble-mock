# Requirements: BQ Mock BLE Peripheral

**Defined:** 2026-02-16
**Core Value:** Mobile app team can connect to a real BLE device and exercise every GATT service/characteristic in the spec with realistic simulated behavior — no hardware required.

## v1 Requirements

### BLE Connectivity

- [ ] **BLE-01**: Device advertises as "BQ-Mock" and is discoverable by mobile apps
- [ ] **BLE-02**: Device supports MTU 247 negotiation (configured via `ble_att_set_preferred_mtu`)
- [ ] **BLE-03**: Device maintains stable BLE connections without random disconnects
- [ ] **BLE-04**: Advertisement includes DIS (0x180A), OTA, and Control service UUIDs per spec
- [ ] **BLE-05**: No pairing or bonding required — connections work immediately

### GATT Structure

- [ ] **GATT-01**: All 11 services registered with correct UUIDs in static `ble_gatt_svc_def` array
- [ ] **GATT-02**: All ~45 characteristics registered with correct UUIDs and property flags (Read/Write/Notify/Indicate)
- [ ] **GATT-03**: Characteristic property enforcement — read-only chars reject writes, write-only reject reads

### Device Information & Battery (DIS 0x180A, Battery 0x180F)

- [ ] **DIS-01**: DIS characteristics return mock strings (Model: "BQ-1000", Serial: "MOCK-001", FW: "1.0.0", HW: "S3-Rev1", Manufacturer: "BQ")
- [ ] **DIS-02**: Battery Level (0x2A19) returns current level 0-100, supports Notify

### BLE OTA Service (00008018)

- [ ] **OTA-01**: OTA Command characteristic accepts Start/Stop commands, returns simulated Accept/Reject via Notify
- [ ] **OTA-02**: Firmware Receive accepts write data, returns simulated sector ACKs via Notify

### Time Sync Service (00001802)

- [ ] **TIME-01**: Current Time readable/writable as uint32 Unix timestamp + uint16 milliseconds (little-endian)
- [ ] **TIME-02**: Time Zone and DST Offset readable/writable per spec binary format
- [ ] **TIME-03**: Last Sync returns timestamp of most recent Current Time write

### Terminal Command Service (00001803)

- [ ] **TERM-01**: RX characteristic accepts ASCII command strings via Write
- [ ] **TERM-02**: TX characteristic sends mock responses via Notify
- [ ] **TERM-03**: Command Status reflects execution state (output/success/error/in-progress)

### Device Sensors Service (00001804)

- [ ] **SENS-01**: Sensor Status returns 2-byte bitmap with all-OK flags per spec format
- [ ] **SENS-02**: Temperature returns int16 value in 0.01 degree C units (little-endian)
- [ ] **SENS-03**: Humidity returns uint16 value per spec format
- [ ] **SENS-04**: Motor Status returns 4-byte struct (position, target, state, error code)
- [ ] **SENS-05**: Lid Status returns open/closed state
- [ ] **SENS-06**: Pill Detection returns uint16 bitmap (bit per slot, 12 slots)
- [ ] **SENS-07**: All 6 sensor characteristics support Notify when subscribed

### Device Control Service (00001805)

- [ ] **CTRL-01**: Control Command accepts Home/Rotate/Extract/Stop/Calibrate commands via Write
- [ ] **CTRL-02**: Control Command returns result via Indicate (command code + result code + data)
- [ ] **CTRL-03**: Control Status readable with device state, last command, and current position
- [ ] **CTRL-04**: Position characteristic readable/writable/notifiable with slot 0-11

### Extract Pill Service (00001806)

- [ ] **EXTR-01**: Extract Command accepts extract/cancel via Write, returns result via Indicate
- [ ] **EXTR-02**: Extract Status shows state transitions (Idle/Rotating/Extracting/Verifying/Complete) via Notify
- [ ] **EXTR-03**: Extract History returns up to 10 mock records in 8-byte format per spec
- [ ] **EXTR-04**: Schedule readable/writable with up to 14 entries in 6-byte format per spec

### Sub Drive Service (00001807)

- [ ] **SDRV-01**: Sub Drive Info returns 26-byte cartridge identification (UUID, dates, type)
- [ ] **SDRV-02**: Sub Drive Status returns cartridge state, extraction counts per spec format
- [ ] **SDRV-03**: Pill Count returns 13-byte per-slot counts (12 slots + total)
- [ ] **SDRV-04**: Medication Info returns mock medication data (name, NDC, dosage) in 53-byte format

### Notifications Service (00001808)

- [ ] **NTFY-01**: Notification characteristic sends mock events via Notify (type, timestamp, priority, payload)
- [ ] **NTFY-02**: Notification Config readable/writable (enabled bitmap, thresholds, quiet hours)
- [ ] **NTFY-03**: Alert Status returns active alerts bitmap with timestamp
- [ ] **NTFY-04**: Acknowledge accepts alert type or 0xFF for acknowledge-all

### Offline Sync Service (00001809)

- [ ] **SYNC-01**: Sync Control accepts Start/Pause/Resume/Abort/Mark Complete via Write with Indicate response
- [ ] **SYNC-02**: Sync Data streams generated mock records via Notify (extraction events, telemetry, state changes)
- [ ] **SYNC-03**: Sync Status returns progress (state, records pending/synced, percentage)
- [ ] **SYNC-04**: Last Sync Time returns uint32 timestamp of last completed sync

### Sound File Service (0000180b)

- [ ] **SND-01**: Sound Control accepts Play/Stop/Upload Start/Upload End/Delete via Write with Indicate response
- [ ] **SND-02**: Sound Upload accepts write-without-response data packets (sequence + payload)
- [ ] **SND-03**: Sound List returns mock entries (ID, name, duration, type) in 20-byte format
- [ ] **SND-04**: Sound Config readable/writable (sound IDs mapped to events)
- [ ] **SND-05**: Volume readable/writable (level 0-100, mute flag)

### Dynamic Mock Behaviors

- [ ] **MOCK-01**: Battery level drains over time (~1% per minute, resets at threshold)
- [ ] **MOCK-02**: Temperature fluctuates within realistic range (22-26 C) with gradual drift
- [ ] **MOCK-03**: Humidity fluctuates within realistic range (40-60%) with gradual drift
- [ ] **MOCK-04**: Extract Pill state machine: Idle -> Rotating -> Extracting -> Verifying -> Complete/Failed
- [ ] **MOCK-05**: Extraction has realistic timing (~5-10 seconds total with state transition notifications)
- [ ] **MOCK-06**: Offline Sync generates plausible event history (past extractions, telemetry) on sync start
- [ ] **MOCK-07**: Sensor values update periodically and send notifications to subscribed clients

### Debug & Observability

- [ ] **DBG-01**: Serial console logs all BLE events (connect, disconnect, MTU negotiation, subscribe)
- [ ] **DBG-02**: Serial console logs all Read operations with characteristic UUID and returned data
- [ ] **DBG-03**: Serial console logs all Write operations with characteristic UUID and received data
- [ ] **DBG-04**: LED indicates connection state (off=idle, blinking=advertising, solid=connected)

## v2 Requirements

### Runtime Configuration

- **CFG-01**: Terminal Command service parses runtime config commands (SET BATTERY, SET TEMP, etc.)
- **CFG-02**: Error injection via commands (FAIL_NEXT_EXTRACTION, CRC_ERROR, etc.)
- **CFG-03**: Notification rate control (SET NOTIFY_RATE [ms])
- **CFG-04**: NVS persistence — settings survive reboot (battery level, timezone, config)
- **CFG-05**: Reset to factory defaults command (clears NVS, resets all mock state)

### Advanced Features

- **ADV-01**: Multiple device profiles (healthy/low-battery/fault presets)
- **ADV-02**: OTA simulation modes (accept data, simulate success/CRC error/signature fail)
- **ADV-03**: Connection metrics logging (RSSI, packet counts, latency)

## Out of Scope

| Feature | Reason |
|---------|--------|
| Real OTA firmware update | Mock only — accept commands, simulate responses, no actual flash |
| Pairing/bonding enforcement | Adds friction for app developers, defeats easy-connect mock purpose |
| Web dashboard/UI | Scope creep — serial terminal sufficient for development tool |
| Multi-device simulation | ESP32 resource limits, complexity explosion, rarely needed |
| Production security (encryption) | Development tool — optimize for ease of use, not security |
| Mobile companion app | Out of scope — this is the peripheral side only |
| Real sound playback | No audio hardware — service exists but simulates only |
| Real sensor/motor hardware | Mock only — no physical components |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| BLE-01 | Phase 1 | Pending |
| BLE-02 | Phase 1 | Pending |
| BLE-03 | Phase 1 | Pending |
| BLE-04 | Phase 1 | Pending |
| BLE-05 | Phase 1 | Pending |
| GATT-01 | Phase 1 | Pending |
| GATT-02 | Phase 1 | Pending |
| GATT-03 | Phase 3 | Pending |
| DIS-01 | Phase 2 | Pending |
| DIS-02 | Phase 4 | Pending |
| OTA-01 | Phase 4 | Pending |
| OTA-02 | Phase 4 | Pending |
| TIME-01 | Phase 3 | Pending |
| TIME-02 | Phase 3 | Pending |
| TIME-03 | Phase 3 | Pending |
| TERM-01 | Phase 3 | Pending |
| TERM-02 | Phase 4 | Pending |
| TERM-03 | Phase 4 | Pending |
| SENS-01 | Phase 2 | Pending |
| SENS-02 | Phase 2 | Pending |
| SENS-03 | Phase 2 | Pending |
| SENS-04 | Phase 2 | Pending |
| SENS-05 | Phase 2 | Pending |
| SENS-06 | Phase 2 | Pending |
| SENS-07 | Phase 4 | Pending |
| CTRL-01 | Phase 3 | Pending |
| CTRL-02 | Phase 4 | Pending |
| CTRL-03 | Phase 2 | Pending |
| CTRL-04 | Phase 4 | Pending |
| EXTR-01 | Phase 4 | Pending |
| EXTR-02 | Phase 4 | Pending |
| EXTR-03 | Phase 2 | Pending |
| EXTR-04 | Phase 3 | Pending |
| SDRV-01 | Phase 2 | Pending |
| SDRV-02 | Phase 2 | Pending |
| SDRV-03 | Phase 2 | Pending |
| SDRV-04 | Phase 2 | Pending |
| NTFY-01 | Phase 4 | Pending |
| NTFY-02 | Phase 3 | Pending |
| NTFY-03 | Phase 2 | Pending |
| NTFY-04 | Phase 3 | Pending |
| SYNC-01 | Phase 4 | Pending |
| SYNC-02 | Phase 4 | Pending |
| SYNC-03 | Phase 2 | Pending |
| SYNC-04 | Phase 2 | Pending |
| SND-01 | Phase 4 | Pending |
| SND-02 | Phase 3 | Pending |
| SND-03 | Phase 2 | Pending |
| SND-04 | Phase 3 | Pending |
| SND-05 | Phase 3 | Pending |
| MOCK-01 | Phase 5 | Pending |
| MOCK-02 | Phase 5 | Pending |
| MOCK-03 | Phase 5 | Pending |
| MOCK-04 | Phase 6 | Pending |
| MOCK-05 | Phase 6 | Pending |
| MOCK-06 | Phase 7 | Pending |
| MOCK-07 | Phase 5 | Pending |
| DBG-01 | Phase 1 | Pending |
| DBG-02 | Phase 2 | Pending |
| DBG-03 | Phase 3 | Pending |
| DBG-04 | Phase 8 | Pending |

**Coverage:**
- v1 requirements: 61 total
- Mapped to phases: 61/61
- Unmapped: 0

**Per-phase distribution:**
| Phase | Count | Categories |
|-------|-------|------------|
| Phase 1: Core GATT Server Skeleton | 8 | BLE, GATT, DBG |
| Phase 2: Read Operations & Static Data | 18 | DIS, SENS, CTRL, EXTR, SDRV, NTFY, SYNC, SND, DBG |
| Phase 3: Write Operations & Command Handling | 13 | GATT, TIME, TERM, CTRL, EXTR, NTFY, SND, DBG |
| Phase 4: Notifications & Subscriptions | 14 | DIS, OTA, TERM, SENS, CTRL, EXTR, NTFY, SYNC, SND |
| Phase 5: Dynamic Mock Data Engine | 4 | MOCK |
| Phase 6: State Machine Simulation | 2 | MOCK |
| Phase 7: Offline Sync Simulation | 1 | MOCK |
| Phase 8: LED Indicators & Polish | 1 | DBG |

---
*Requirements defined: 2026-02-16*
*Last updated: 2026-02-16 after roadmap creation — traceability populated*
