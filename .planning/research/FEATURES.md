# Feature Research: BLE GATT Mock Peripheral

**Domain:** BLE GATT Mock Peripheral / Development Testing Device
**Researched:** 2026-02-16
**Confidence:** HIGH

## Executive Summary

BLE GATT mock peripherals serve as development-time stand-ins for physical BLE devices, enabling mobile app teams to develop, test, and debug without hardware dependencies. Based on analysis of commercial tools (LightBlue, nRF Connect, BleuIO), open-source simulators (BLE Peripheral Simulator, Bumble, bleno), and ESP32-based development approaches, this research identifies critical features that separate functional mocks from production-ready development tools.

**Key finding:** The differentiation between basic and valuable mock peripherals lies not in protocol compliance (table stakes) but in **dynamic behavior simulation**, **observability**, and **configuration flexibility**. Static GATT tables are trivial; realistic state machines, temporal behaviors, and developer-friendly debugging features create value.

## Feature Landscape

### Table Stakes (Users Expect These)

Features mobile app developers assume exist. Missing these = mock device is unusable for development.

| Feature | Why Expected | Complexity | Notes |
|---------|--------------|------------|-------|
| **Complete GATT structure** | App needs to exercise all services/characteristics defined in spec | LOW | All 11 services, ~40 characteristics with correct UUIDs, properties (Read/Write/Notify/Indicate) |
| **Read operations return valid data** | App needs parseable responses to avoid crashes during development | LOW | Binary formats match spec exactly (endianness, field sizes, ranges) |
| **Write operations accepted** | App needs to test command flows without errors | LOW | Accept writes, validate basic formats, return appropriate errors |
| **Notifications/Indications work** | Critical for event-driven BLE apps (battery updates, sensor changes, events) | MEDIUM | Triggered by writes OR time-based (e.g., sensor data every 5s) |
| **Advertising with correct name/UUIDs** | App needs to discover the mock device | LOW | "BQ-Mock" name, advertise primary service UUIDs |
| **Connection stability** | Mock must stay connected for multi-step workflows | LOW | No random disconnects, handle MTU negotiation, reasonable connection params |
| **MTU negotiation support** | Modern apps use larger MTU for efficiency | LOW | Support MTU 247 (spec requirement), handle negotiation |
| **Characteristic property enforcement** | App expects Read/Write/Notify to work per spec | MEDIUM | Read-only chars reject writes, Notify chars send notifications, etc. |

**Implementation priority:** ALL table stakes must be in v1. Without these, app team cannot develop.

---

### Differentiators (Competitive Advantage)

Features that set this mock apart from "just implement the spec" approaches. Not required, but highly valuable.

| Feature | Value Proposition | Complexity | Notes |
|---------|-------------------|------------|-------|
| **Dynamic mock data (temporal changes)** | Realistic testing: battery drains over time, temperature fluctuates, sensors change | MEDIUM | Background tasks update values periodically; app sees realistic data evolution |
| **State machine simulation** | Complex workflows testable: pill extraction sequences, motor states, multi-step operations | HIGH | Extract Pill service with states (Idle → Extracting → Success/Fail), realistic timing |
| **Serial console logging (debugging visibility)** | Developers see BLE events in real-time: connections, reads, writes, state changes | LOW | ESP-IDF logging via UART; critical for understanding what app is doing |
| **Configurable behaviors** | Test edge cases: set battery level, force sensor failures, trigger errors | MEDIUM | Terminal Command service for runtime config: "SET BATTERY 15", "FAIL_NEXT_EXTRACTION" |
| **Generated event history** | Offline Sync service returns realistic event log (past extractions, errors) | MEDIUM | Pre-generate or dynamically create plausible event sequences |
| **Error injection** | Test app error handling: CRC errors in OTA, invalid commands, out-of-range values | MEDIUM | Terminal commands trigger specific failures |
| **Connection metrics logging** | Track connection quality: RSSI, packet counts, disconnects | LOW | Log to console for debugging connection issues |
| **Persistence (NVS)** | Settings survive reboot: battery level, timezone, device state | MEDIUM | Use ESP-IDF NVS; useful for long-term testing scenarios |
| **Multiple device profiles** | Switch between "healthy device", "low battery", "fault state" presets | HIGH | Load different configurations without reflashing firmware |
| **Notification rate control** | Adjust frequency for load testing app | LOW | Terminal command: "SET NOTIFY_RATE 100ms" |
| **Reset to defaults command** | Quickly return to known state | LOW | Terminal command clears NVS, resets all mocks |

**Recommendation:** Prioritize **dynamic mock data**, **state machine simulation**, and **serial console logging** for v1 — these provide 80% of differentiating value. Error injection and configurable behaviors can follow in v1.1.

---

### Anti-Features (Commonly Requested, Often Problematic)

Features that seem good but create problems for a development mock device.

| Anti-Feature | Why Requested | Why Problematic | Alternative |
|--------------|---------------|-----------------|-------------|
| **Real OTA firmware update** | "Let's test OTA flow" | OTA library complexity, update/reboot cycles break mock continuity, signature verification overhead | Accept OTA commands, log them, simulate success/failure without actual update. App team tests protocol; production tests real OTA. |
| **Pairing/bonding enforcement** | "Production will require it" | Adds friction during development — every connection requires pairing, slows iteration, complicates debugging | Make pairing optional (default off). Enable via Terminal command when specifically testing auth flows. |
| **Web dashboard/UI** | "Nice to configure mock" | Scope creep, adds complexity (web server, HTML/CSS/JS), diverts from core value (BLE protocol compliance) | Serial terminal is sufficient. Developers already have serial monitor open for logs. |
| **Multi-device simulation (appear as multiple devices)** | "Test app with multiple BQ devices" | Complexity explosion (manage multiple BLE instances), ESP32 resource limits, rarely needed in practice | Build/flash to multiple ESP32 boards if needed. Focus on single-device excellence. |
| **Identical behavior to real hardware** | "Make it exactly like production" | Impossible without real hardware components (motors, sensors). Divergence creates confusion about "correct" behavior. | Clearly document as MOCK with simulated behaviors. Focus on protocol compliance, not physical accuracy. |
| **Mobile app integration** | "Build a companion app to control mock" | Diverts effort from core value; now maintaining two projects; creates dependency for app team | Serial terminal + documentation is cleaner. App team controls mock via BLE Terminal Command service if needed. |
| **Production-grade security** | "Encrypt everything, validate signatures" | Overhead slows development; defeats purpose of easy-to-use mock; complicates debugging (can't sniff traffic) | Clearly mark as DEVELOPMENT ONLY. Disable security by default. |

**Key principle:** This is a **development tool**, not a production device. Optimize for developer velocity, observability, and ease of use — not production-grade security, reliability, or feature completeness.

---

## Feature Dependencies

```
[Complete GATT structure]
    └──requires──> [Characteristic property enforcement]
                        └──requires──> [Read/Write/Notify operations]

[Dynamic mock data]
    └──requires──> [Notifications work]
    └──enhances──> [State machine simulation]

[State machine simulation]
    └──requires──> [Notifications work]
    └──requires──> [Dynamic mock data]

[Configurable behaviors]
    └──requires──> [Terminal Command service implemented]
    └──enhances──> [Error injection]

[Persistence (NVS)]
    └──enhances──> [Configurable behaviors]
    └──enhances──> [Multiple device profiles]

[Multiple device profiles]
    └──requires──> [Persistence (NVS)]
    └──conflicts──> [Real OTA firmware update] (profiles lost on OTA)

[Serial console logging]
    └──independent──> (no dependencies)

[Error injection]
    └──requires──> [Terminal Command service]
    └──enhances──> [State machine simulation]
```

### Critical Path for MVP

1. **Complete GATT structure** (all 11 services, all characteristics)
2. **Read/Write/Notify operations** (functional protocol)
3. **Serial console logging** (observability)
4. **Dynamic mock data** (realistic testing)
5. **State machine simulation** (complex workflows)

Everything else builds on this foundation.

---

## MVP Definition

### Launch With (v1 - Core Mock)

Minimum viable mock — what app team needs to start development without blockers.

- [x] **Complete GATT structure** — All 11 services, ~40 characteristics, correct UUIDs/properties
- [x] **Protocol compliance** — Binary formats match spec exactly (endianness, field sizes)
- [x] **Read operations** — All Read characteristics return valid mock data
- [x] **Write operations** — Accept writes, validate formats, return errors when appropriate
- [x] **Notifications** — Battery, sensors, and event characteristics send notifications
- [x] **Advertising** — Discoverable as "BQ-Mock" with service UUIDs
- [x] **Connection stability** — MTU 247, stable connection, no random disconnects
- [x] **Serial console logging** — Log all BLE events (connect, disconnect, read, write, notify) to UART
- [x] **Dynamic mock data** — Battery drains, temperature fluctuates, sensor values change over time
- [x] **State machine simulation** — Extract Pill service with realistic sequence (Idle → Extracting → Success/Fail)

**Success criteria:** App team can discover, connect, read all characteristics, write commands, receive notifications, and test pill extraction workflow. All behaviors logged to console for debugging.

### Add After Validation (v1.1 - Enhanced Configurability)

Features to add once core mock is working and app team provides feedback.

- [ ] **Terminal Command service** — Runtime configuration via BLE (set battery, trigger errors, adjust rates)
- [ ] **Configurable behaviors** — Commands like "SET BATTERY 15", "FAIL_NEXT_EXTRACTION"
- [ ] **Error injection** — Force CRC errors, invalid responses, out-of-range values
- [ ] **Persistence (NVS)** — Settings survive reboot (battery level, timezone, device state)
- [ ] **Generated event history** — Offline Sync service returns plausible event sequences
- [ ] **Notification rate control** — Adjust frequency for load testing
- [ ] **Reset to defaults** — Command to clear NVS and return to known state

**Trigger for adding:** App team requests ability to test edge cases (low battery, errors) without reflashing firmware.

### Future Consideration (v2+ - Advanced Features)

Features to defer until proven valuable through app development.

- [ ] **Multiple device profiles** — Load presets: "healthy", "low_battery", "fault_state"
- [ ] **Connection metrics** — Track RSSI, packet counts, latency, disconnects
- [ ] **OTA simulation modes** — Accept OTA data, simulate success/CRC error/signature fail
- [ ] **Web dashboard** — Browser-based configuration (only if serial terminal proves insufficient)
- [ ] **Scripted scenarios** — Playback sequences: "simulate 24-hour usage", "battery drain test"
- [ ] **Optional pairing** — Enable bonding via Terminal command for auth testing

**Why defer:** Uncertain value. Wait for app team to request these. Focus v1 on protocol compliance and basic dynamics.

---

## Feature Prioritization Matrix

| Feature | User Value | Implementation Cost | Priority |
|---------|------------|---------------------|----------|
| Complete GATT structure | HIGH | MEDIUM | **P1** (MVP blocker) |
| Read/Write/Notify operations | HIGH | MEDIUM | **P1** (MVP blocker) |
| Protocol compliance (binary formats) | HIGH | MEDIUM | **P1** (MVP blocker) |
| Serial console logging | HIGH | LOW | **P1** (MVP blocker) |
| Dynamic mock data | HIGH | MEDIUM | **P1** (differentiator) |
| State machine simulation | HIGH | HIGH | **P1** (differentiator) |
| Advertising & connection | HIGH | LOW | **P1** (MVP blocker) |
| Terminal Command service | MEDIUM | MEDIUM | **P2** (v1.1) |
| Configurable behaviors | MEDIUM | MEDIUM | **P2** (v1.1) |
| Error injection | MEDIUM | MEDIUM | **P2** (v1.1) |
| Persistence (NVS) | MEDIUM | MEDIUM | **P2** (v1.1) |
| Generated event history | MEDIUM | MEDIUM | **P2** (v1.1) |
| Notification rate control | LOW | LOW | **P2** (v1.1) |
| Reset to defaults | LOW | LOW | **P2** (v1.1) |
| Multiple device profiles | LOW | HIGH | **P3** (future) |
| Connection metrics | LOW | LOW | **P3** (future) |
| OTA simulation modes | LOW | MEDIUM | **P3** (future) |
| Web dashboard | LOW | HIGH | **P3** (future, likely never) |
| Scripted scenarios | LOW | HIGH | **P3** (future) |
| Optional pairing | LOW | LOW | **P3** (future) |

**Priority key:**
- **P1:** Must have for v1 — app team blocked without this
- **P2:** Should have for v1.1 — app team requests after initial use
- **P3:** Nice to have — defer until proven valuable

---

## Competitor Feature Analysis

Analysis of commercial and open-source BLE mock tools to understand ecosystem norms.

| Feature | LightBlue Virtual Devices | nRF Connect (Android) | BLE Peripheral Simulator | ESP32 Custom Mock (This Project) |
|---------|---------------------------|------------------------|--------------------------|----------------------------------|
| **Complete GATT definition** | ✅ Import from spec | ✅ Manual config + XML import | ✅ Predefined profiles | ✅ All 11 services, ~40 chars |
| **Read/Write/Notify** | ✅ Full support | ✅ Full support | ✅ Full support | ✅ Full support (P1) |
| **Dynamic data** | ⚠️ Manual updates only | ⚠️ Manual updates only | ⚠️ Manual updates only | ✅ Automatic temporal changes |
| **State machines** | ❌ No | ❌ No | ❌ No | ✅ Extract Pill sequence |
| **Logging/Observability** | ✅ Detailed logs | ✅ Event logs | ⚠️ Basic logs | ✅ Serial console (all events) |
| **Error injection** | ⚠️ Manual only | ⚠️ Manual only | ❌ No | ✅ Via Terminal commands (P2) |
| **Configuration persistence** | ✅ Saved profiles | ✅ XML export/import | ❌ No | ✅ NVS persistence (P2) |
| **Runtime config** | ⚠️ Manual UI updates | ⚠️ Manual UI updates | ❌ No | ✅ Terminal Command service (P2) |
| **Multiple profiles** | ✅ Save/load | ✅ XML profiles | ❌ No | ⚠️ Future (P3) |
| **Protocol compliance** | ⚠️ Generic BLE only | ⚠️ Generic BLE only | ⚠️ Generic BLE only | ✅ BQ-specific binary formats |
| **Platform** | iOS/Mac | Android only | Android | ESP32 hardware |
| **Cost** | Free (app) | Free (app) | Free (open source) | Hardware cost (~$10) |

**Key differentiator:** Existing tools (LightBlue, nRF Connect) excel at **generic BLE debugging** but require **manual intervention** to update values. They cannot simulate temporal behaviors (battery drain over hours) or complex state machines (extraction sequences). This ESP32 mock provides **automated, protocol-specific, dynamic simulation** — closer to real hardware behavior without manual updates.

**Trade-off:** Existing tools run on mobile/desktop (no hardware needed). ESP32 mock requires physical board but provides richer, more realistic simulation.

---

## Implementation Insights from Research

### Critical Success Factors

1. **Binary format precision:** Mobile apps will parse responses byte-by-byte. Endianness errors, field size mismatches, or incorrect bit packing will cause crashes. Use struct packing, verify with hex dumps.

2. **Notification reliability:** Event-driven apps depend on notifications. Missing or delayed notifications break workflows. Use NimBLE queues, avoid blocking in callbacks.

3. **Logging granularity:** Developers need to see every BLE interaction. Log: connection events, MTU negotiation, reads (which char, value returned), writes (which char, bytes received), notifications sent. Without this, debugging is blind.

4. **State persistence across testing sessions:** If testing multi-day scenarios (battery drain), state must persist across power cycles. Use NVS for critical state (battery level, timezone, last sync time).

5. **Realistic timing:** Extract Pill sequence should take ~5-10 seconds (like real hardware). Instant responses feel fake, don't exercise app's async handling.

### Common Pitfalls (from research)

- **Too many characteristics in one service:** Slows discovery. BQ spec already defines service boundaries — use them.
- **Static data:** App team will quickly hit "it works once" then can't test edge cases. Dynamic data + configuration is essential.
- **No error cases:** Apps crash on unexpected responses. Mock must simulate errors (CRC fail, out-of-range, invalid state transitions).
- **Ignoring connection parameters:** MTU negotiation, connection interval affect throughput. Mock must handle these correctly or app performance testing is invalid.
- **No reset mechanism:** Once mock gets into weird state (failed OTA, corrupted NVS), no way to recover without reflash. Reset command is critical.

### ESP32-Specific Considerations

- **NimBLE vs Bluedroid:** NimBLE preferred (lighter, cleaner API, better for custom GATT). Spec requires NimBLE.
- **FreeRTOS tasks for dynamics:** Background task updates battery, temperature, sensors on timers. Don't block BLE callbacks.
- **NVS for persistence:** Built-in ESP-IDF; use for battery, timezone, config. Handle initialization (erase on version change).
- **UART logging:** ESP-IDF logging to serial console. App developers already have serial monitor open.
- **MTU 247:** Spec requirement. NimBLE supports; verify negotiation logs.

---

## Sources

### Commercial Tools
- [LightBlue Virtual Devices: Test BLE Without Hardware](https://punchthrough.com/lightblue-virtual-devices/)
- [How To Use LightBlue: The Go-To BLE Development Tool](https://punchthrough.com/how-to-use-lightblue/)
- [LightBlue: BLE Development Tool For Faster, Easier Debugging](https://punchthrough.com/lightblue-ble-development-tool/)
- [Debugging BLE Peripherals with LightBlue](https://punchthrough.com/debug-ble-peripheral-lightblue/)
- [nRF Connect for Mobile - Nordic Semiconductor](https://www.nordicsemi.com/Products/Development-tools/nRF-Connect-for-mobile)
- [Configuring server setup - nRF Connect](https://infocenter.nordicsemi.com/topic/ug_nrfconnect_ble/UG/nRF_Connect_BLE/nRF_Connect_Maintaining_server_setup.html)
- [Emulate BLE device using nRF Connect for Mobile app](https://citrusdev.com.ua/emulate-ble-device-using-nrf-connect-for-mobile-app/)

### Open Source Simulators
- [GitHub - WebBluetoothCG/ble-test-peripheral-android: A BLE Peripheral Simulator App](https://github.com/WebBluetoothCG/ble-test-peripheral-android)
- [BLE simulator - Apps on Google Play](https://play.google.com/store/apps/details?id=com.withintent.ble.simulator&hl=en_US)
- [GitHub - Polidea/blemulator_flutter: BLEmulator Flutter](https://github.com/Polidea/blemulator_flutter)
- [GitHub - rwslinkman/SimDeviceBLE: Simulate a BLE device](https://github.com/rwslinkman/SimDeviceBLE)
- [Bumble - Google BLE Testing Framework](https://google.github.io/bumble/)

### Development Approaches & Best Practices
- [BLE Peripheral Emulation for Testing: Three Methods Compared](https://medium.com/@allion.thumesh/ble-peripheral-emulation-for-testing-three-methods-compared-906f057a7e6f)
- [Testing Bluetooth Low Energy Devices – Punch Through](https://punchthrough.com/testing-bluetooth-low-energy-devices/)
- [Testing Bluetooth Low Energy Peripherals Using A Python Script](https://punchthrough.com/bluetooth-low-energy-peripheral-testing/)
- [How To Use Node.js To Speed Up BLE App Development](https://punchthrough.com/how-to-use-node-js-to-speed-up-ble-app-development/)
- [Ultimate Guide to Debugging Bluetooth Smart / BLE Products](https://argenox.com/library/bluetooth-low-energy/ultimate-guide-to-debugging-bluetooth-smart-ble-products)

### ESP32-Specific Resources
- [Create an ESP32 BLE peripheral for iOS #1](https://robkerr.com/ble-peripheral-ios-development-part1/)
- [Create an ESP32 BLE peripheral for iOS #2](https://robkerr.com/create-an-esp32-ble-peripheral-for-ios-2/)
- [GitHub - marcboeker/esp32-ble-ios-demo: Arduino ESP32 BLE server demo](https://github.com/marcboeker/esp32-ble-ios-demo)
- [ESP32 with Bluetooth and Bluetooth Low Energy: Ultimate Guide](https://randomnerdtutorials.com/esp32-bluetooth-guide/)
- [How to Create Profiles, Services, and Characteristics in ESP-IDF's GATT Server](https://medium.com/@tabreztalks/how-to-create-profiles-services-and-characteristics-in-esp-idfs-gatt-server-example-using-tables-b14d7be7c1ef)

### GATT Protocol & Configuration
- [Bluetooth GATT: Designing Custom Services and Characteristics](https://novelbits.io/bluetooth-gatt-services-characteristics/)
- [How Bluetooth Low Energy Devices Work: GATT Services and Characteristics Explained](https://www.freecodecamp.org/news/how-bluetooth-low-energy-devices-work-gatt-services-and-characteristics-explained/)
- [No-Code BLE GATT Mock Server with NCP Commander](https://www.krasamo.com/ble-gatt-server/)
- [GATT Server and Client Roles - Silicon Labs](https://docs.silabs.com/bluetooth/2.13/general/gatt-protocol/gatt-server-and-client-roles)

---

*Feature research for: ESP32-S3 BLE GATT Mock Peripheral (BQ Pill Dispenser)*
*Researched: 2026-02-16*
*Confidence: HIGH (verified with commercial tools, open-source examples, ESP32 documentation)*
