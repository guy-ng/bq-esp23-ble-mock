# Project Research Summary

**Project:** ESP32-S3 BLE GATT Mock Peripheral (BQ Pill Dispenser Simulator)
**Domain:** BLE peripheral firmware / IoT development tool
**Researched:** 2026-02-16
**Confidence:** HIGH

## Executive Summary

This research covers building a BLE GATT mock peripheral on ESP32-S3 to simulate a BQ pill dispenser device for mobile app development. The recommended approach leverages ESP-IDF v5.5.2 with NimBLE stack to implement 11 GATT services (~40 characteristics) that mirror the real device's BLE protocol while providing configurable mock behaviors for comprehensive app testing.

**Key recommendation:** Use table-based GATT service definitions with event-driven mock data generation. The core value lies not in static protocol compliance (table stakes) but in dynamic behavior simulation—battery draining over time, realistic pill extraction sequences, configurable edge cases—that enables thorough mobile app development without hardware dependencies. This is a development tool, not production firmware, so prioritize developer velocity and observability over security and optimization.

**Primary risk:** With 40+ characteristics across 11 services, memory exhaustion and notification queue overflow are critical concerns. NimBLE's mbuf pool can be exhausted by simultaneous indications requiring acknowledgments. Mitigation strategy: prefer notifications over indications where possible, implement rate limiting with queuing, and increase mbuf pool allocation via sdkconfig. The table-based NimBLE architecture requires all services registered upfront before stack initialization—runtime service modification is not supported and requires full stack reset.

## Key Findings

### Recommended Stack

ESP-IDF v5.5.2 (Dec 2024 stable) with NimBLE provides the optimal foundation for BLE-only peripherals. NimBLE is significantly lighter than Bluedroid (~170KB less flash), offers cleaner APIs for GATT server development, and is explicitly recommended by Espressif for BLE-only use cases. ESP32-S3 support is mature with enhanced BLE TX power, RPA updates, and extended advertising fixes landing in v5.3+.

**Core technologies:**
- **ESP-IDF v5.5.2**: Production-ready framework with full ESP32-S3 support and active maintenance
- **NimBLE stack**: BLE-only host stack with ~170KB smaller footprint than Bluedroid, optimized for GATT peripheral roles
- **FreeRTOS**: Built-in RTOS essential for concurrent BLE operations (advertising, notifications, mock data generation)
- **NVS Flash**: Non-volatile storage required for NimBLE initialization and optional state persistence across reboots

**Critical version notes:** Avoid ESP-IDF v6.0 (beta), Bluedroid (unnecessary Classic BT overhead), and Arduino-ESP32 (insufficient control for 40+ characteristics). NimBLE automatically adds CCCDs for Notify/Indicate characteristics—manual descriptor addition causes conflicts.

### Expected Features

The differentiation between basic and valuable mock peripherals lies in dynamic behavior simulation, observability, and configuration flexibility—not just protocol compliance.

**Must have (table stakes):**
- Complete GATT structure (11 services, ~40 characteristics with correct UUIDs/properties)
- Read operations return valid binary data matching spec exactly (endianness, field sizes)
- Write operations accepted with format validation
- Notifications/Indications functional (both event-driven and time-based)
- Advertising with correct name/UUIDs, stable connections, MTU 247 support

**Should have (competitive differentiators):**
- Dynamic mock data with temporal changes (battery drains, temperature fluctuates, sensors evolve)
- State machine simulation for complex workflows (Extract Pill: Idle → Extracting → Success/Fail with realistic timing)
- Serial console logging for BLE events (connections, reads, writes, state changes) for debugging visibility
- Configurable behaviors via Terminal Command service (set battery level, inject errors, adjust rates)
- Generated event history for Offline Sync service (plausible past extractions)

**Defer (v2+):**
- Multiple device profiles (healthy/low-battery/fault presets)
- Real OTA firmware updates (accept commands but simulate success/failure without actual flash operations)
- Web dashboard (serial terminal sufficient for development tool)
- Pairing/bonding enforcement (adds friction, make optional via Terminal command)

**Anti-features to avoid:** Production-grade security (defeats easy-to-use mock purpose), multi-device simulation from single ESP32 (resource limits), exact hardware behavior replication (impossible without physical components, creates confusion).

### Architecture Approach

NimBLE uses a **table-based declarative architecture** where all services, characteristics, and descriptors are defined in static const arrays at compile time. Services cannot be added/removed at runtime—all 11 services must be registered before `ble_gatts_start()` is called.

**Major components:**
1. **GATT Services Layer** — Static `ble_gatt_svc_def` arrays with UUIDs, flags, and access callbacks. Modular approach: one file per service group in `main/services/` folder for maintainability with 11 services.
2. **Mock Data Engine** — FreeRTOS tasks running independently from BLE stack, updating shared state on timers/events. Callbacks read pre-computed values rather than generating data on-demand. Mutex-protected synchronization prevents race conditions.
3. **NimBLE Host Stack** — Runs in dedicated task via `nimble_port_freertos_init()`. Access callbacks execute in this task context—must be fast and non-blocking (no delays, short mutex timeouts). Long operations offloaded to application tasks via queues.
4. **Notification Manager** — Tracks subscription state per connection via `BLE_GAP_EVENT_SUBSCRIBE` events. NimBLE doesn't maintain subscription state automatically—application must track which conn_handle + chr_handle pairs are subscribed before sending notifications.

**Critical patterns:** Event-driven mock updates (background tasks update state, callbacks just read), per-characteristic or unified callbacks (switch on UUID), notification subscription tracking (manual bitmap/array), mbuf management for notifications (use `os_mbuf_from_flat()` correctly, check return codes).

### Critical Pitfalls

Research identified 10 critical pitfalls from official documentation and community issues:

1. **Service registration after stack start** — NimBLE pre-allocates resources at startup. All 11 services must be in `ble_gatt_svc_def` array before `ble_gatts_start()`. Runtime modification requires full stack reset (disconnect → stop GAP → reset → re-register → restart).

2. **Service/characteristic array null-termination** — NimBLE uses sentinel-terminated arrays (`{0}` marker). Forgetting terminators causes memory corruption, random crashes. Validate all arrays end with `{0}`.

3. **Memory exhaustion from indications** — Each indication allocates mbuf not freed until client ACKs. With 40+ characteristics, simultaneous indications exhaust mbuf pool. Mitigation: use Notify instead of Indicate where possible, rate limit bursts, increase `CONFIG_BT_NIMBLE_MSYS_1_BLOCK_COUNT`.

4. **Blocking operations in GATT callbacks** — Callbacks run in NimBLE host task. Delays block entire BLE stack causing connection timeouts. Keep callbacks fast: copy data, return immediately, defer work to application tasks.

5. **Little-endian binary format assumptions** — ESP32 is little-endian, but cross-platform issues arise. Explicitly serialize multi-byte values (LSB first) rather than struct casting. Document byte order in protocol spec, test on iOS and Android.

6. **MTU negotiation not initiated** — Default 23-byte MTU limits payloads to 20 bytes. Server cannot initiate MTU exchange—client must request. Configure `ble_att_set_preferred_mtu(247)`, document client-side requirement in protocol spec.

7. **CCCD double-registration** — NimBLE auto-adds CCCDs when `BLE_GATT_CHR_F_NOTIFY` or `BLE_GATT_CHR_F_INDICATE` flags set. Manual descriptor addition causes conflicts. Never explicitly define CCCDs.

8. **Notification subscription not tracked** — Sending notifications without verifying client subscription status causes silent failures. Track subscription state via `BLE_GAP_EVENT_SUBSCRIBE` events, only send to subscribed connections.

9. **Characteristic property flags cached by clients** — iOS/Android cache GATT metadata by MAC address. Property changes don't appear on reconnection until cache cleared (iOS: restart device; Android: clear BT cache). Change device name/MAC during development iterations.

10. **Advertisement data exceeding 31 bytes** — With 11 services, including all 128-bit UUIDs exceeds limit. Use scan response or advertise only primary services, expose full list via GATT discovery.

## Implications for Roadmap

Based on research findings, suggested phase structure optimizes for incremental validation while avoiding critical pitfalls:

### Phase 1: Core GATT Server Skeleton
**Rationale:** Establish table-based service registration pattern early. NimBLE's static architecture means all services must be defined upfront—runtime changes require full stack reset. Getting foundation right prevents costly refactoring.

**Delivers:**
- ESP-IDF v5.5.2 + NimBLE initialization sequence
- All 11 services registered in static `ble_gatt_svc_def` array with proper null-termination
- Advertising with device name "BQ-Mock", discoverable by mobile apps
- MTU 247 negotiation support configured
- Basic connection handling and GAP event logging

**Addresses:**
- Table stakes: advertising, connection stability, MTU support
- Pitfall #1: service registration after start (all services defined upfront)
- Pitfall #2: array null-termination (validation from start)
- Pitfall #4: MTU negotiation (configure preferred MTU early)

**Research needs:** Standard patterns, skip phase research. Well-documented in ESP-IDF examples (bleprph).

### Phase 2: Read Operations & Static Mock Data
**Rationale:** Implement characteristic access callbacks for all Read characteristics with static mock data. Validates service structure before adding complexity of dynamic data or write operations.

**Delivers:**
- Access callbacks for all Read characteristics across 11 services
- Static mock data matching binary format spec (correct endianness, field sizes)
- Characteristic property enforcement (Read-only chars reject writes)
- Serial console logging for all read operations (debugging visibility)

**Addresses:**
- Table stakes: Read operations return valid data, protocol compliance
- Differentiator: Serial console logging (observability)
- Pitfall #6: blocking callbacks (implement fast callback pattern)
- Pitfall #10: endianness (explicit little-endian serialization from start)

**Research needs:** Standard patterns, skip phase research. Binary format validation straightforward.

### Phase 3: Write Operations & Command Handling
**Rationale:** Implement write callbacks with format validation, enabling client apps to send commands. Validates bidirectional communication before adding asynchronous notifications.

**Delivers:**
- Write callbacks for all writable characteristics
- Payload length and format validation (prevent buffer overflows)
- Command processing logic (Terminal Command service, Control service, etc.)
- Error response handling (return appropriate BLE ATT error codes)

**Addresses:**
- Table stakes: Write operations accepted
- Pitfall #6: blocking callbacks (defer heavy processing to application task)
- Security: validate Write payload lengths (prevent buffer overflows)

**Research needs:** Standard patterns, skip phase research. Similar to bleprph example.

### Phase 4: Notifications & Subscription Tracking
**Rationale:** Enable server-initiated data push for event-driven characteristics. Critical for battery updates, sensor changes, status notifications. Subscription tracking is complex with 40+ characteristics.

**Delivers:**
- Subscription state tracking (bitmap or hash map for all Notify/Indicate characteristics)
- `BLE_GAP_EVENT_SUBSCRIBE` event handler
- Notification sending logic (check subscription before sending)
- Indication acknowledgment handling (mbuf management)
- Rate limiting with queue (prevent mbuf exhaustion)

**Addresses:**
- Table stakes: Notifications/Indications work
- Pitfall #3: memory exhaustion from indications (rate limiting, prefer Notify)
- Pitfall #7: CCCD double-registration (verify auto-added CCCDs only)
- Pitfall #9: subscription tracking (manual state management)

**Research needs:** Moderate complexity. May need phase research for multi-connection subscription patterns and mbuf pool tuning.

### Phase 5: Dynamic Mock Data Engine
**Rationale:** Transform static mock into realistic simulator with temporal behaviors. This is the key differentiator—without dynamic data, mock has limited value beyond basic protocol testing.

**Delivers:**
- FreeRTOS background tasks for mock data generation
- Battery draining over time (1% per minute simulation)
- Temperature/sensor fluctuations (randomized within ranges)
- Event history generation (plausible past extractions for Offline Sync service)
- Mutex-protected state synchronization with GATT callbacks

**Addresses:**
- Differentiator: Dynamic mock data (temporal changes)
- Differentiator: Realistic testing (state evolution without reflashing)
- Pitfall #6: blocking callbacks (pre-compute in background tasks)

**Research needs:** Standard patterns, skip phase research. FreeRTOS task patterns well-documented.

### Phase 6: State Machine Simulation (Extract Pill)
**Rationale:** Implement complex multi-step workflow simulation. Extract Pill service is critical for app testing—must model realistic sequences with states, timing, success/failure modes.

**Delivers:**
- Extract Pill state machine: Idle → Extracting → Success/Fail
- Realistic timing (5-10 second extraction duration like real hardware)
- State transition notifications (notify client of each step)
- Configurable success/failure probability (via Terminal Command service)

**Addresses:**
- Differentiator: State machine simulation (complex workflows testable)
- Differentiator: Realistic timing (exercises app's async handling)

**Research needs:** Low complexity but domain-specific. May need phase research to understand real device's extraction sequence timing and failure modes if not documented in spec.

### Phase 7: Configurable Behaviors (Terminal Command Service)
**Rationale:** Enable runtime configuration without reflashing firmware. Critical for testing edge cases (low battery, errors, unusual states) that require specific mock configurations.

**Delivers:**
- Terminal Command characteristic with command parser
- Commands: SET BATTERY, FAIL_NEXT_EXTRACTION, SET_NOTIFY_RATE, RESET
- Error injection capabilities (CRC errors, invalid responses, out-of-range values)
- Notification rate control (adjust frequency for load testing)

**Addresses:**
- Differentiator: Configurable behaviors (test edge cases without reflash)
- Differentiator: Error injection (app error handling testable)

**Research needs:** Standard patterns, skip phase research. Command parsing straightforward.

### Phase 8: Persistence & Polish
**Rationale:** Add NVS persistence for settings that should survive reboots (battery level, timezone, device state). Final quality improvements and edge case handling.

**Delivers:**
- NVS storage for persistent settings
- Connection parameter monitoring and logging
- BLEOTA service implementation (accept commands, simulate responses without real flash operations)
- Comprehensive testing with multiple client platforms (iOS, Android)
- Documentation: usage guide, terminal command reference, testing procedures

**Addresses:**
- Differentiator: Persistence (long-term testing scenarios)
- Anti-feature: Real OTA (simulate only)
- Pitfall #8: connection parameter updates (monitor actual vs. requested)
- Pitfall #9: property flags cached (document cache-clearing procedures)

**Research needs:** Moderate complexity for BLEOTA integration. May need phase research for BLEOTA library API patterns.

### Phase Ordering Rationale

1. **Dependency-driven:** GATT skeleton must exist before implementing callbacks. Read operations before writes establishes validation patterns. Notifications require service structure in place.

2. **Risk-mitigation:** Critical pitfalls (service registration, array termination, MTU) addressed in Phase 1 before building on foundation. Memory exhaustion concerns addressed in Phase 4 (notifications) with rate limiting.

3. **Value delivery:** By Phase 3, app team has functional bidirectional communication. Phase 5 unlocks key differentiator (dynamic data). Phase 6 enables complex workflow testing.

4. **Incremental validation:** Each phase delivers testable milestone. Phase 1 = discoverable device. Phase 2 = readable characteristics. Phase 3 = writable commands. Phase 4 = notifications working. Phase 5 = realistic data evolution.

5. **Architectural constraints:** Table-based NimBLE architecture forces upfront service definition (Phase 1). Event-driven mock data (Phase 5) depends on callback structure from Phases 2-4.

### Research Flags

**Phases needing deeper research during planning:**
- **Phase 4 (Notifications):** Multi-connection subscription tracking patterns, mbuf pool sizing for 40+ characteristics
- **Phase 6 (State Machine):** Real device extraction sequence timing and failure modes if not in spec
- **Phase 8 (BLEOTA):** BLEOTA library API integration patterns, callback wiring

**Phases with standard patterns (skip research-phase):**
- **Phase 1 (Core GATT):** Well-documented in bleprph example
- **Phase 2 (Read Ops):** Standard callback pattern
- **Phase 3 (Write Ops):** Standard validation pattern
- **Phase 5 (Mock Engine):** Standard FreeRTOS task pattern
- **Phase 7 (Terminal Cmds):** Standard command parsing

## Confidence Assessment

| Area | Confidence | Notes |
|------|------------|-------|
| Stack | HIGH | ESP-IDF v5.5.2 officially released Dec 2024, NimBLE explicitly recommended for BLE-only by Espressif, extensive documentation |
| Features | HIGH | Based on commercial tools (LightBlue, nRF Connect), open-source simulators (Bumble, BLE Peripheral Simulator), and ESP32 best practices |
| Architecture | HIGH | NimBLE patterns verified in official examples (bleprph, NimBLE_GATT_Server), Apache Mynewt documentation comprehensive |
| Pitfalls | HIGH | All 10 critical pitfalls sourced from official docs, verified GitHub issues, and ESP32 forum consensus |

**Overall confidence:** HIGH

### Gaps to Address

**Binary format specification completeness:** Research assumes binary data structures are fully specified for all 40+ characteristics (endianness, field sizes, value ranges). If spec is incomplete, Phase 2 and Phase 4 will require collaboration with protocol designer to define exact byte layouts. Validation strategy: Request complete binary format documentation before Phase 2 planning.

**Real device timing behaviors:** State machine simulation (Phase 6) assumes realistic timing can be inferred or is documented. If extraction sequence timing, motor operation durations, or multi-step workflow delays are unknown, mock may feel unrealistic. Validation strategy: Capture real device logs or consult hardware team during Phase 6 planning.

**BLEOTA library integration:** Research verified BLEOTA library exists for ESP32 but didn't deep-dive integration patterns. Phase 8 may uncover API complexity or limitations. Validation strategy: Allocate buffer time in Phase 8 for BLEOTA experimentation; treat as "simulate OTA" if library proves too complex.

**Multi-connection behavior:** Requirements unclear on whether mock should support multiple simultaneous connections (multiple app instances testing concurrently). Subscription tracking (Phase 4) complexity increases significantly. Validation strategy: Clarify max connections requirement before Phase 4 planning—default to single connection for simplicity.

**MTU negotiation client-side implementation:** Mock configures preferred MTU, but relies on client apps to request negotiation. If mobile app team doesn't implement MTU request, data will be truncated. Validation strategy: Provide example MTU negotiation code for iOS/Android during Phase 1, coordinate with app team early.

## Sources

### Primary (HIGH confidence)

**Official Documentation:**
- ESP-IDF v5.5.2 Documentation — NimBLE Host APIs, BLE Data Exchange Guide, BLE Connection Guide, Build System
- ESP-IDF GitHub Releases — v5.5.2 release notes, ESP32-S3 BLE enhancements documentation
- Apache Mynewt NimBLE Documentation — GATT Server API reference, Service Registration tutorials, Characteristic Access tutorials
- ESP-IDF Example Code — bleprph (GATT peripheral), bleprph_walkthrough (tutorial), gatt_svr.c (reference implementation), NimBLE_GATT_Server example

**Verified Issues:**
- ESP-IDF GitHub Issues #16769 (indication memory exhaustion), #8945 (multi-client notifications), #12124 (memory leak), #167 (buffer overflow)
- Arduino-ESP32 GitHub Issue #1913 (connection parameter updates)
- Apache Mynewt NimBLE Issues #552 (notification truncation), MicroPython #7654 (indication cross-talk)
- h2zero/NimBLE-Arduino Issue #135 (advertisement size limit)

### Secondary (MEDIUM confidence)

**Community Resources:**
- ESP32 Forum threads — Characteristic properties (topic 39405), Connection parameters (topic 1857), MTU size (topic 2455), Endianness (topic 24288)
- ESP32 Bluetooth FAQ — Official Espressif FAQ covering common BLE issues
- Punch Through Blog — BLE testing methodologies, LightBlue usage guides, debugging best practices
- Medium Articles — BLE peripheral emulation comparison (Allion), ESP-IDF GATT Server guide (Tabrez)

**Commercial Tool Analysis:**
- LightBlue Virtual Devices documentation and feature set
- nRF Connect for Mobile configuration guides
- BLE Peripheral Simulator apps (Android) feature analysis

### Tertiary (LOW confidence)

**Open Source Examples:**
- GitHub repos for BLE simulators (WebBluetoothCG/ble-test-peripheral-android, Polidea/blemulator_flutter, rwslinkman/SimDeviceBLE) — feature inspiration
- Node.js BLE libraries (bleno) — architecture patterns
- Google Bumble framework — advanced testing approaches

---
*Research completed: 2026-02-16*
*Ready for roadmap: yes*
