# Roadmap: BQ Mock BLE Peripheral

## Overview

This roadmap delivers an ESP32-S3 BLE peripheral that implements all 11 GATT services from the BQ pill dispenser spec with realistic mock behaviors. The build progresses from a bootable GATT skeleton (all services registered upfront per NimBLE's static architecture) through read/write/notify layers, culminating in dynamic simulation engines that produce temporal sensor data, state machine workflows, and generated event history. Eight phases deliver incremental, testable capabilities -- the mobile app team gains a functional mock device by Phase 4 and a realistic simulator by Phase 6.

## Phases

- [x] **Phase 1: Core GATT Server Skeleton** - Bootable ESP32-S3 advertising as "BQ-Mock" with all 11 services registered and connectable (completed 2026-02-16)
- [x] **Phase 2: Read Operations & Static Data** - All read-only characteristics return valid binary data matching spec formats (completed 2026-02-16)
- [x] **Phase 3: Write Operations & Command Handling** - All writable characteristics accept and validate data per spec binary formats (completed 2026-02-17)
- [x] **Phase 4: Notifications & Subscriptions** - All Notify/Indicate characteristics push data to subscribed clients (completed 2026-02-17)
- [x] **Phase 5: Dynamic Mock Data Engine** - Background tasks generate realistic temporal data (battery drain, sensor drift, periodic notifications) (completed 2026-02-17)
- [x] **Phase 6: State Machine Simulation** - Extract Pill service runs full state machine with realistic timing (completed 2026-02-17)
- [x] **Phase 7: Offline Sync Simulation** - Sync service generates plausible event history and streams it (completed 2026-02-17)
- [ ] **Phase 8: LED Indicators & Polish** - LED connection status and final integration validation
- [x] **Phase 9: Refactor GATT to standard service format** - Extract helpers, centralize handles, remove non-standard patterns (completed 2026-02-17)

## Phase Details

### Phase 1: Core GATT Server Skeleton
**Goal**: A mobile app can discover "BQ-Mock", connect, and see all 11 services with their characteristics listed in a BLE scanner
**Depends on**: Nothing (first phase)
**Requirements**: BLE-01, BLE-02, BLE-03, BLE-04, BLE-05, GATT-01, GATT-02, DBG-01
**Success Criteria** (what must be TRUE):
  1. A BLE scanner (nRF Connect or LightBlue) discovers a device named "BQ-Mock" with advertised service UUIDs
  2. The scanner connects and enumerates all 11 services with correct UUIDs and ~45 characteristics with correct property flags
  3. Connection is stable (no random disconnects over 60 seconds), MTU negotiates to 247, and no pairing prompt appears
  4. Serial console prints connection, disconnection, and MTU negotiation events
**Plans**: 2 plans

Plans:
- [x] 01-01-PLAN.md -- ESP-IDF project setup, NimBLE init, GAP advertising as "BQ-Mock"
- [x] 01-02-PLAN.md -- All 12 GATT service/characteristic definitions (45 characteristics)

### Phase 2: Read Operations & Static Data
**Goal**: Every readable characteristic returns valid binary data that a BLE scanner can display and that matches the protocol spec byte layouts exactly
**Depends on**: Phase 1
**Requirements**: DIS-01, SENS-01, SENS-02, SENS-03, SENS-04, SENS-05, SENS-06, CTRL-03, EXTR-03, SDRV-01, SDRV-02, SDRV-03, SDRV-04, NTFY-03, SYNC-03, SYNC-04, SND-03, DBG-02
**Success Criteria** (what must be TRUE):
  1. Reading DIS characteristics returns correct mock strings (Model "BQ-1000", Serial "MOCK-001", FW "1.0.0", HW "S3-Rev1", Manufacturer "BQ")
  2. Reading any sensor characteristic (temperature, humidity, motor, lid, pill detection, sensor status) returns a valid binary payload with correct byte length and little-endian encoding
  3. Reading Sub Drive characteristics returns valid cartridge info (26 bytes), status, pill counts (13 bytes), and medication info (53 bytes)
  4. Reading Extract History returns up to 10 mock records in 8-byte format; Schedule, Sync Status, Sound List, Alert Status, and Control Status all return valid payloads
  5. Serial console logs every read operation with the characteristic UUID and hex dump of returned data
**Plans**: 2 plans

Plans:
- [x] 02-01-PLAN.md -- Mock data module with all static byte arrays for every readable characteristic
- [x] 02-02-PLAN.md -- Per-service GATT read callbacks replacing stubs, debug hex dump logging

### Phase 3: Write Operations & Command Handling
**Goal**: All writable characteristics accept data, validate formats, and update internal state -- the app team can send commands and configure the mock device
**Depends on**: Phase 2
**Requirements**: GATT-03, TIME-01, TIME-02, TIME-03, TERM-01, CTRL-01, EXTR-04, NTFY-02, NTFY-04, SND-02, SND-04, SND-05, DBG-03
**Success Criteria** (what must be TRUE):
  1. Writing a Unix timestamp to Current Time updates the stored time; reading it back returns the written value; Last Sync reflects the write timestamp
  2. Writing to Time Zone/DST, Notification Config, Schedule, Sound Config, and Volume characteristics persists in memory and reads back correctly
  3. Writing to Terminal RX, Control Command, Extract Command (write-accept only), and Sound Upload characteristics accepts data without error
  4. Writing to a read-only characteristic returns BLE ATT error (property enforcement); writing an incorrectly sized payload returns an appropriate error
  5. Serial console logs every write operation with characteristic UUID and hex dump of received data
**Plans**: 2 plans

Plans:
- [x] 03-01-PLAN.md -- Write debug logging helper, Time Sync writes, persist-to-memory writes (Schedule, Notification Config, Sound Config, Volume)
- [x] 03-02-PLAN.md -- Command-accept writes (Terminal RX, Control Command, Extract Command, Sync Control, Sound Control, Sound Upload, Acknowledge)

### Phase 4: Notifications & Subscriptions
**Goal**: All Notify/Indicate characteristics push data to subscribed clients -- the app team receives server-initiated updates for battery, sensors, status changes, and command responses
**Depends on**: Phase 3
**Requirements**: DIS-02, OTA-01, OTA-02, TERM-02, TERM-03, SENS-07, CTRL-02, CTRL-04, EXTR-01, EXTR-02, NTFY-01, SYNC-01, SYNC-02, SND-01
**Success Criteria** (what must be TRUE):
  1. Subscribing to Battery Level and reading it returns 0-100; subscribing triggers periodic notifications with the current level
  2. Writing an OTA Start command triggers an Accept/Reject notification; writing firmware data triggers sector ACK notifications
  3. Subscribing to sensor characteristics and then triggering a value change causes notification delivery to the subscriber
  4. Writing Control Command triggers an Indicate response with command code + result; writing Extract Command triggers Indicate response; writing Sync Control triggers Indicate response; writing Sound Control triggers Indicate response
  5. Terminal TX sends mock response notifications after RX write; Extract Status sends state transition notifications; Notification service sends mock event notifications
**Plans**: 4 plans

Plans:
- [x] 04-01-PLAN.md -- Notification infrastructure: connection handle tracking, notify/indicate helpers, subscription logging
- [x] 04-02-PLAN.md -- Command response indications for Control, Extract, Sync, and Sound commands
- [x] 04-03-PLAN.md -- Terminal TX notifications, OTA mock responses, Battery and Notification service helpers
- [x] 04-04-PLAN.md -- Write-triggered status notifications, sensor notification helpers for Phase 5

### Phase 5: Dynamic Mock Data Engine
**Goal**: Background FreeRTOS tasks produce temporal data changes -- battery drains, sensors fluctuate, and subscribed clients receive periodic notifications without any writes needed
**Depends on**: Phase 4
**Requirements**: MOCK-01, MOCK-02, MOCK-03, MOCK-07
**Success Criteria** (what must be TRUE):
  1. Battery level decreases over time (~1% per minute) and resets at threshold; subscribed clients see the drain via notifications
  2. Temperature fluctuates within 22-26 C range with gradual drift (not random jumps); humidity fluctuates within 40-60%
  3. All sensor characteristics with subscribed clients receive periodic notification updates without any client-initiated action
**Plans**: 2 plans

Plans:
- [x] 05-01-PLAN.md -- Mock engine module with FreeRTOS task infrastructure and battery drain task
- [x] 05-02-PLAN.md -- Sensor drift tasks for temperature and humidity with gradual fluctuation

### Phase 6: State Machine Simulation
**Goal**: Extract Pill service runs a realistic multi-step state machine (Idle -> Rotating -> Extracting -> Verifying -> Complete/Failed) with timing that exercises the app's async handling
**Depends on**: Phase 5
**Requirements**: MOCK-04, MOCK-05
**Success Criteria** (what must be TRUE):
  1. Writing an extract command triggers state transitions (Idle -> Rotating -> Extracting -> Verifying -> Complete) visible via Extract Status notifications
  2. The full extraction sequence takes 5-10 seconds with distinct timing per state; the app sees each transition as a separate notification
  3. Extraction can result in success or failure; failure triggers appropriate error state notification
**Plans**: 1 plan

Plans:
- [x] 06-01-PLAN.md -- FreeRTOS extraction state machine with timed transitions (Rotating 1.5s, Extracting 2s, Verifying 1s)

### Phase 7: Offline Sync Simulation
**Goal**: Sync service generates plausible event history (past extractions, telemetry snapshots, state changes) and streams it to the client on demand
**Depends on**: Phase 6
**Requirements**: MOCK-06
**Success Criteria** (what must be TRUE):
  1. Writing Sync Start triggers generation of mock event history records (extractions, temperature readings, state changes) with plausible timestamps
  2. Generated records stream to the client via Sync Data notifications with progress updates via Sync Status
**Plans**: 1 plan

Plans:
- [x] 07-01-PLAN.md -- Sync state machine with mock event generation (extractions, telemetry, state changes) and streaming via Sync Data/Status notifications

### Phase 8: LED Indicators & Polish
**Goal**: LED provides visual connection status and all debug logging is comprehensive -- the device is a complete, polished development tool
**Depends on**: Phase 7
**Requirements**: DBG-04
**Success Criteria** (what must be TRUE):
  1. LED is off when idle, blinks during advertising, and goes solid when a client is connected
  2. End-to-end test: connect, read all services, write commands, receive notifications, observe state machine, run sync -- all work together without errors
**Plans**: 1 plan

Plans:
- [ ] 08-01-PLAN.md -- LED indicator module with FreeRTOS task, BLE GAP integration, end-to-end validation checkpoint

## Progress

**Execution Order:**
Phases execute in numeric order: 1 -> 2 -> 3 -> 4 -> 5 -> 6 -> 7 -> 8

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 1. Core GATT Server Skeleton | 2/2 | Complete | 2026-02-16 |
| 2. Read Operations & Static Data | 2/2 | Complete | 2026-02-16 |
| 3. Write Operations & Command Handling | 2/2 | Complete | 2026-02-17 |
| 4. Notifications & Subscriptions | 4/4 | Complete | 2026-02-17 |
| 5. Dynamic Mock Data Engine | 2/2 | Complete | 2026-02-17 |
| 6. State Machine Simulation | 1/1 | Complete | 2026-02-17 |
| 7. Offline Sync Simulation | 1/1 | Complete | 2026-02-17 |
| 8. LED Indicators & Polish | 0/1 | Not started | - |
| 9. Refactor GATT | 2/2 | Complete | 2026-02-17 |

### Phase 9: Refactor GATT to standard service format with proper UUIDs and best practices

**Goal:** gatt_svr.c is cleanly organized with shared helper modules, centralized handle management, and no non-standard patterns -- reducing code duplication and improving maintainability
**Depends on:** Phase 8
**Plans:** 2 plans

Plans:
- [x] 09-01-PLAN.md -- Extract helpers module, centralize handle registry, remove SVC_NAME_CHR pattern
- [x] 09-02-PLAN.md -- Build, flash, and verify BLE functionality end-to-end
