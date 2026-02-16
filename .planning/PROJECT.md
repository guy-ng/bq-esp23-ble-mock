# BQ Mock BLE Peripheral

## What This Is

An ESP32-S3 firmware that implements all 11 BLE GATT services defined in the BQ pill dispenser protocol specification. Returns dynamic mock data so the mobile app development team can build and test their app without needing real hardware. Advertises as "BQ-Mock".

## Core Value

The mobile app team can connect to a real BLE device and exercise every GATT service/characteristic in the spec with realistic simulated behavior — no hardware required.

## Requirements

### Validated

(None yet — ship to validate)

### Active

- [ ] All 11 GATT services from the BQ protocol spec exposed via BLE
- [ ] Dynamic mock data that simulates realistic device behavior (battery drain, temperature fluctuation, extraction sequences)
- [ ] ESP32-S3 target with ESP-IDF and NimBLE stack
- [ ] Device advertises as "BQ-Mock" with correct service UUIDs
- [ ] Read, Write, Notify, and Indicate properties work per the spec
- [ ] Mock pill extraction sequences with state transitions
- [ ] Mock sensor readings that change over time
- [ ] Mock offline sync with generated event history

### Out of Scope

- Real hardware drivers (motors, sensors, lid) — this is mock only
- Production security (bonding, encryption enforcement) — mock should be easy to connect to
- Real OTA firmware update capability — service exists but accepts/ignores data
- Real sound playback — service exists but no audio hardware
- Mobile app development — this is the peripheral side only

## Context

- The BQ device is a smart pill dispenser with 12 slots, motorized rotation, and multiple sensors
- Protocol spec defines 11 services: DIS, Battery, OTA, Time Sync, Terminal, Sensors, Control, Extract Pill, Sub Drive, Notifications, Offline Sync, Sound File
- ~40 characteristics with detailed binary formats (little-endian, bitmaps, packed structs)
- The BLEOTA library is used for OTA service structure
- BLE connection parameters: MTU 247, connection interval 30-50ms
- Mock device should be discoverable and connectable without pairing requirements (for ease of development)

## Constraints

- **Target**: ESP32-S3 — must use S3 variant specifically
- **Framework**: ESP-IDF with NimBLE BLE stack (not Bluedroid, not Arduino)
- **Build system**: ESP-IDF CMake (idf.py build/flash)
- **Protocol compliance**: Binary formats must match the spec exactly so the app can parse real and mock data identically
- **All services**: All 11 services must be implemented, no partial coverage

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| ESP-IDF + NimBLE over Arduino | Production-grade stack, better control over BLE parameters, closer to what real firmware will use | — Pending |
| Dynamic mocks over static | More useful for app testing — exercises state machines, notification flows, and edge cases | — Pending |
| Skip pairing/bonding for mock | Reduces friction for app developers — they can connect instantly | — Pending |
| All 11 services in v1 | App team needs full spec coverage to develop all features simultaneously | — Pending |

---
*Last updated: 2026-02-16 after initialization*
