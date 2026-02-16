# Pitfalls Research

**Domain:** ESP32-S3 BLE GATT Peripheral with NimBLE (Multi-Service Mock Device)
**Researched:** 2026-02-16
**Confidence:** HIGH

---

## Critical Pitfalls

### Pitfall 1: Service Registration After Stack Start

**What goes wrong:**
Attempting to add or modify GATT services after calling `ble_gatts_start()` fails with `BLE_HS_EBUSY`. Developers assume services can be dynamically added/removed during runtime, but NimBLE requires all services to be registered before stack initialization completes.

**Why it happens:**
NimBLE pre-allocates all GATT server resources at startup for memory efficiency. The documentation states: "All registration must occur before calling `ble_gatts_start()`" and both `ble_gatts_reset()` and `ble_gatts_start()` require no active connections and no running GAP procedures.

**How to avoid:**
- Define ALL 11 services in the `ble_gatt_svc_def` array before calling `ble_gatts_start()`
- Call `ble_gatts_count_cfg()` during initialization to ensure sufficient resources are allocated
- If service modification is needed, implement full BLE stack reset (disconnect all peers, stop GAP operations, reset, re-register, restart)

**Warning signs:**
- `BLE_HS_EBUSY` errors when attempting service operations
- Crashes or assertions when modifying service arrays after startup
- Services missing from client service discovery despite being defined in code

**Phase to address:**
Phase 1 (Core GATT Server Setup) — All 11 services must be defined upfront in the service definition array with proper null-termination.

---

### Pitfall 2: Service/Characteristic Array Termination

**What goes wrong:**
Forgetting to null-terminate `ble_gatt_svc_def` service arrays or characteristic arrays causes memory corruption, unpredictable behavior, or stack overflows during service registration. The parser continues reading past the array boundary into random memory.

**Why it happens:**
NimBLE uses sentinel-terminated arrays (marked with `{0}`) rather than passing array length. This is easy to forget when building large service definitions with 11 services and ~40 characteristics.

**How to avoid:**
```c
// Each service array MUST end with {0}
static const struct ble_gatt_svc_def gatt_svcs[] = {
    { /* Service 1 */ },
    { /* Service 2 */ },
    // ...
    { /* Service 11 */ },
    {0}  // ← REQUIRED TERMINATOR
};

// Each characteristic array MUST end with {0}
static const struct ble_gatt_chr_def battery_characteristics[] = {
    { /* Battery Level characteristic */ },
    {0}  // ← REQUIRED TERMINATOR
};
```

**Warning signs:**
- Random crashes during `ble_gatts_add_svcs()`
- Services appearing with corrupted UUIDs in client discovery
- Stack overflow errors during initialization
- Intermittent behavior that changes when adding/removing services

**Phase to address:**
Phase 1 (Core GATT Server Setup) — Validate all service/characteristic arrays have proper null-termination. Add compile-time or runtime checks.

---

### Pitfall 3: CCCD Double-Registration

**What goes wrong:**
Manually adding Client Characteristic Configuration Descriptors (CCCD) to characteristics that have `BLE_GATT_CHR_F_NOTIFY` or `BLE_GATT_CHR_F_INDICATE` flags causes descriptor duplication or registration failures. NimBLE automatically adds CCCDs for notification/indication characteristics.

**Why it happens:**
Documentation states: "Do not include CCCD; it gets added automatically if this characteristic's notify or indicate flag is set." Developers coming from other BLE stacks (like Bluedroid) expect to manually manage descriptors.

**How to avoid:**
- Never explicitly define CCCD descriptors in `ble_gatt_dsc_def` for characteristics with Notify/Indicate flags
- Only use the `descriptors` field for custom descriptors (e.g., Characteristic User Description)
- Let NimBLE handle CCCD subscription tracking via `BLE_GAP_EVENT_SUBSCRIBE` events

**Warning signs:**
- Service registration failing with descriptor-related errors
- Multiple CCCDs appearing for a single characteristic
- Notification/indication subscription not working despite correct flags

**Phase to address:**
Phase 2 (Read/Write Operations) or Phase 3 (Notifications/Indications) — When implementing characteristics with Notify/Indicate properties, verify no manual CCCD definitions exist.

---

### Pitfall 4: MTU Negotiation Not Initiated

**What goes wrong:**
Relying on the default 23-byte MTU causes notifications and read responses to be truncated. Binary data structures larger than 20 bytes (MTU - 3 bytes for ATT header) silently fail or require fragmentation that the app isn't expecting.

**Why it happens:**
ESP32 BLE defaults to 23-byte MTU. While the stack supports up to 517 bytes, the GATT server cannot initiate MTU exchange — only the client can. If the mobile app doesn't request MTU increase, data remains limited to 20-byte payloads.

**How to avoid:**
- Document in the protocol spec that clients MUST negotiate MTU to at least 247 bytes (per project context)
- Configure ESP32 to accept MTU requests: `ble_att_set_preferred_mtu(247)`
- Test with multiple client platforms (iOS, Android) to verify MTU negotiation behavior
- Design binary formats to gracefully handle default 20-byte MTU for initial handshake

**Warning signs:**
- Notifications containing only first 20 bytes of data
- Read responses truncated mid-struct
- Client receiving incomplete binary packets without fragmentation handling

**Phase to address:**
Phase 1 (Core GATT Server Setup) — Configure preferred MTU during stack initialization. Phase 4 (Binary Data Formats) — Verify all data structures fit within negotiated MTU or implement proper fragmentation.

---

### Pitfall 5: Memory Exhaustion from Indication Acknowledgments

**What goes wrong:**
Sending multiple simultaneous indications (which require ACK) causes "out of memory" errors and stack crashes. Issue #16769 documents indication failures with "Out of memory" status after sending indication data multiple times.

**Why it happens:**
Each indication allocates an mbuf (memory buffer) that isn't freed until the client sends an ACK. With 40+ characteristics and multiple notifications/indications firing simultaneously, mbuf pool exhaustion occurs. NimBLE's `ble_gatts_indicate()` consumes the mbuf regardless of outcome.

**How to avoid:**
- Use Notify instead of Indicate wherever ACK confirmation isn't critical
- Implement rate limiting for indication bursts (queue and throttle)
- Increase mbuf pool size in `sdkconfig`: `CONFIG_BTDM_CTRL_BLE_MAX_CONN_EFF` and `CONFIG_BT_NIMBLE_MSYS_1_BLOCK_COUNT`
- Monitor mbuf allocation and implement backpressure when pool is low
- For mock device: Use Notify for most data; reserve Indicate only for critical events (e.g., extraction complete)

**Warning signs:**
- `os_mbuf_get_pkthdr()` returning NULL
- Indication send failures with out-of-memory status
- Crashes during high-frequency notification bursts
- System resets when multiple clients subscribe to indications

**Phase to address:**
Phase 3 (Notifications/Indications) — Implement notification queue with rate limiting. Phase 5 (Multi-Service Integration) — Test simultaneous notifications across all 11 services under load.

---

### Pitfall 6: Blocking Operations in GATT Callbacks

**What goes wrong:**
Performing time-consuming operations (delays, heavy computation, I2C/SPI transactions) directly in `ble_gatt_access_ctxt` callbacks blocks the NimBLE host task, causing connection timeouts, missed events, and stack deadlocks.

**Why it happens:**
GATT callbacks execute in the NimBLE host task context (created by `nimble_port_freertos_init()`). Blocking this task prevents processing of all BLE events (connection, advertising, ATT operations). Documentation warns: "Care must be taken when calling certain operations" from the host task.

**How to avoid:**
- Keep GATT callbacks fast: copy data and return immediately
- Defer heavy operations to a separate application task using FreeRTOS queues
- Use non-blocking approaches for mock data generation
- For Write operations: ACK immediately, process data asynchronously
- For Read operations: Pre-compute mock data in background task

**Warning signs:**
- Connection parameter update timeouts
- Supervision timeout disconnections (typically 4-6 seconds)
- Other characteristics becoming unresponsive during long operations
- BLE stack freezing or watchdog resets

**Phase to address:**
Phase 2 (Read/Write Operations) — Implement async task pattern for callback handling. Phase 4 (Binary Data Formats) — Ensure mock data generation doesn't block callbacks.

---

### Pitfall 7: Characteristic Property Flags Not Applied

**What goes wrong:**
Setting characteristic flags (e.g., `BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY`) in `ble_gatt_chr_def` doesn't result in the expected properties appearing in client service discovery. Characteristics may have default properties or unexpected combinations (e.g., Notify gaining Read property).

**Why it happens:**
Cached service metadata on client devices (especially iOS) persists across reconnections based on peripheral MAC address. Even after updating service definitions, clients remember old properties until the cache is cleared (often requiring device reboot). Community reports: "iPhone remembers services and characteristics based on MAC address."

**How to avoid:**
- Change the device MAC address or advertising name during development iterations
- Document cache-clearing procedures for testers (iOS: restart device; Android: clear Bluetooth cache)
- Validate properties using multiple fresh client devices
- Use BLE sniffer tools (nRF Connect, Wireshark) to verify actual advertised properties
- Implement unique device names per build/developer (e.g., "BQ-Mock-Dev1")

**Warning signs:**
- Client apps reporting incorrect characteristic properties
- Properties working correctly on first connection but not subsequent ones
- iOS behavior differing from Android despite identical server code
- Properties working on one test device but not another

**Phase to address:**
Phase 2 (Read/Write Operations) and Phase 3 (Notifications/Indications) — Verify property flags are correctly applied. Document cache-clearing procedures in testing guide.

---

### Pitfall 8: Connection Parameter Updates Overriding Preferences

**What goes wrong:**
Setting preferred connection parameters via `esp_ble_gap_set_prefer_conn_params()` works initially, but the device automatically triggers parameter updates that override these settings shortly after connection, reverting to different (often suboptimal) values.

**Why it happens:**
ESP32 BLE stack internally triggers connection parameter updates post-connection with default values. Issue #1913 documents: "Device will connect with specified parameters but immediately sends a parameter update with default values right after connection." This happens automatically without application control.

**How to avoid:**
- Expect and handle `ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT` callback events
- Monitor actual negotiated parameters vs. requested preferences
- Document required connection parameters in protocol spec (30-50ms interval per project context)
- Test with multiple client platforms to understand negotiation behavior
- For mock device: Accept client-preferred parameters rather than enforcing server preferences

**Warning signs:**
- Connection interval different from configured preferences
- Two parameter update events firing shortly after connection
- Throughput lower than expected for configured interval
- Connection parameters varying between client platforms

**Phase to address:**
Phase 1 (Core GATT Server Setup) — Implement connection parameter event monitoring. Phase 6 (Testing & Validation) — Verify connection parameters with multiple client types.

---

### Pitfall 9: Notification Subscription State Not Tracked

**What goes wrong:**
Sending notifications/indications to characteristics without verifying client subscription status causes silent failures. Data is never received by the client, but no error is reported server-side.

**Why it happens:**
NimBLE requires explicit tracking of which connections have subscribed via CCCD write events (`BLE_GAP_EVENT_SUBSCRIBE`). The stack doesn't maintain subscription state automatically — applications must track which conn_handle + chr_handle pairs are subscribed.

**How to avoid:**
```c
// Track subscription state per connection
static uint16_t subscribed_conn_handles[MAX_CONNECTIONS];
static int subscription_count = 0;

// In GAP event callback:
case BLE_GAP_EVENT_SUBSCRIBE:
    if (event->subscribe.cur_notify) {
        // Client subscribed - add to tracking
        subscribed_conn_handles[subscription_count++] = conn_handle;
    } else {
        // Client unsubscribed - remove from tracking
    }
    break;

// Before sending notification:
for (int i = 0; i < subscription_count; i++) {
    ble_gatts_notify(subscribed_conn_handles[i], chr_handle);
}
```

**Warning signs:**
- Notifications sent but not received by client
- No errors in server logs despite client reporting missing data
- Notifications working inconsistently across reconnections
- Client apps showing subscription enabled but receiving no data

**Phase to address:**
Phase 3 (Notifications/Indications) — Implement subscription tracking for all Notify/Indicate characteristics. With 40+ characteristics, use a structured approach (bitmap or hash map).

---

### Pitfall 10: Little-Endian Binary Format Assumptions

**What goes wrong:**
Multi-byte binary values (uint16, uint32, floats) are transmitted in little-endian format by ESP32, but client apps assume big-endian or platform-native byte order, resulting in corrupted data (e.g., 0x000A appears as 0x0A00).

**Why it happens:**
BLE specification mandates little-endian for multi-byte values, and ESP32 is natively little-endian. However, developers often overlook explicit byte ordering when designing binary formats, leading to cross-platform compatibility issues (especially with iOS which has historically been big-endian).

**How to avoid:**
- Document byte order explicitly in protocol spec for every multi-byte field
- Use explicit byte serialization rather than struct casting:
```c
// WRONG: Relies on platform endianness
uint16_t value = 0x1234;
ble_gatts_notify(conn, handle, &value, sizeof(value));

// CORRECT: Explicit little-endian serialization
uint8_t buf[2];
buf[0] = value & 0xFF;        // LSB first
buf[1] = (value >> 8) & 0xFF; // MSB second
ble_gatts_notify(conn, handle, buf, 2);
```
- Test with client apps on both iOS and Android
- Consider providing example parsing code in protocol documentation

**Warning signs:**
- Integer values appearing byte-swapped in client apps
- Values like 256 (0x0100) appearing as 1 (0x0001)
- iOS and Android clients interpreting data differently
- Binary structs parsing correctly in ESP32 but incorrectly in mobile apps

**Phase to address:**
Phase 4 (Binary Data Formats) — Implement explicit byte serialization for all multi-byte fields. Add unit tests comparing serialized bytes to expected little-endian format.

---

## Technical Debt Patterns

Shortcuts that seem reasonable but create long-term problems.

| Shortcut | Immediate Benefit | Long-term Cost | When Acceptable |
|----------|-------------------|----------------|-----------------|
| Using hardcoded static data instead of dynamic mocks | Faster initial implementation | App team can't test state transitions, edge cases, or realistic data changes | Never — defeats purpose of mock device |
| Skipping characteristic access callback implementation | Services register without errors | Reads/writes fail silently or return garbage data | Never for this project |
| Using single global mbuf for all notifications | Simpler memory management | Race conditions, data corruption with simultaneous notifications | Never with 40+ characteristics |
| Commenting out services to reduce complexity | Faster initial testing | App team can't test full protocol, leads to integration failures later | Only during Phase 1 bring-up, must implement all 11 eventually |
| Using Notify everywhere instead of Indicate | Avoids acknowledgment complexity | Can't guarantee critical events delivered (e.g., pill extraction complete) | Acceptable for mock, but document which should be Indicate in production |
| Ignoring MTU negotiation | Works with default 23-byte MTU | Data truncation when binary structs exceed 20 bytes | Never — project requires 247-byte MTU |
| Sharing characteristic buffers across connections | Reduced memory usage | Data corruption when multiple clients connect | Only if enforcing single-connection limit (not in requirements) |

---

## Integration Gotchas

Common mistakes when connecting to external services.

| Integration | Common Mistake | Correct Approach |
|-------------|----------------|------------------|
| BLEOTA Library | Assuming library handles service registration automatically | Must manually define OTA service in `ble_gatt_svc_def` array using BLEOTA UUIDs and call BLEOTA callbacks from access handlers |
| Multiple simultaneous clients | Not tracking per-connection subscription state | Maintain subscription bitmap/array indexed by conn_handle for each characteristic |
| Dynamic mock data updates | Generating mock data in GATT callbacks | Pre-generate mock data in background FreeRTOS task, callbacks just read latest values |
| Advertisement data with 11 service UUIDs | Including all 128-bit UUIDs in advertisement packet | Exceeds 31-byte limit; use scan response or advertise only primary services, full list in GATT |
| Connection interval optimization | Setting aggressive intervals (7.5ms) for high throughput | Drains battery; use spec-recommended 30-50ms interval, rely on MTU for throughput |

---

## Performance Traps

Patterns that work at small scale but fail as usage grows.

| Trap | Symptoms | Prevention | When It Breaks |
|------|----------|------------|----------------|
| Linear search through 40 characteristics in callbacks | Slow response times | Use hash map or switch statement on attr_handle | >10 characteristics |
| Allocating new mbuf for every notification | Memory pool exhaustion | Pre-allocate mbuf pool, reuse where possible, use `ble_gatts_notify_custom()` with careful ownership | Multiple simultaneous notifications |
| Sending notifications without rate limiting | mbuf pool exhaustion, stack crashes | Implement queue with max N notifications/sec per characteristic | High-frequency sensor data |
| Creating new FreeRTOS task for each GATT operation | Task stack exhaustion | Use single worker task with queue for async operations | >5 concurrent operations |
| Using `sprintf()` for binary serialization | Slow, error-prone | Direct byte manipulation or optimized serialization library | Critical path operations |
| Not monitoring free heap during operation | Unexpected crashes | Periodically log `esp_get_free_heap_size()`, set minimum threshold alerts | After hours of operation |

---

## Security Mistakes

Domain-specific security issues beyond general web security.

| Mistake | Risk | Prevention |
|---------|------|------------|
| Disabling pairing/bonding for convenience | Anyone can connect to device and control pill dispenser | Acceptable for MOCK ONLY; production must enforce secure pairing |
| Not validating Write payload lengths | Buffer overflows in access callback handlers | Always check `ctxt->om->om_len` before accessing data |
| Exposing Terminal Command service without authentication | Debug commands accessible to any connected device | Mock can skip; production must restrict or remove |
| Not validating binary struct format before parsing | Crashes from malformed client data | Check magic bytes, length fields, CRC before struct casting |
| Allowing unbounded OTA firmware uploads | Denial of service via storage exhaustion | Validate firmware size header, enforce maximum size limit |
| Returning sensitive data in error responses | Information leakage | Use generic error codes, avoid exposing internal state in GATT errors |

---

## UX Pitfalls

Common user experience mistakes in this domain.

| Pitfall | User Impact | Better Approach |
|---------|-------------|-----------------|
| No indication when client writes succeed | App developers don't know if command worked | Send notification/indication after processing write to confirm state change |
| Battery service not updating | App shows stale battery level | Implement background task that updates battery characteristic every N seconds and sends notification |
| Extraction sequence not reflecting realistic timing | App can't test loading states | Mock extraction should take realistic time (e.g., 5 seconds) with state notifications |
| Sensor values never changing | App can't test threshold alerts | Background task varies temperature, lid state, slot position over time |
| All pills always available | App can't test error handling | Randomly mark some slots as empty or jammed |
| Time always synchronized | App can't test time sync flow | Start with incorrect time, only sync when client writes to Time Sync service |

---

## "Looks Done But Isn't" Checklist

Things that appear complete but are missing critical pieces.

- [ ] **Service registration:** Often missing null-terminator on service/characteristic arrays — verify with `{0}` at end
- [ ] **Notification characteristics:** Often missing subscription tracking — verify `BLE_GAP_EVENT_SUBSCRIBE` handler implemented
- [ ] **Write characteristics:** Often missing payload validation — verify length/format checks before processing
- [ ] **Indicate characteristics:** Often missing acknowledgment handling — verify mbuf management and backpressure
- [ ] **Multi-byte values:** Often missing explicit endianness handling — verify little-endian serialization
- [ ] **Connection handling:** Often missing disconnection cleanup — verify subscription tracking cleared on disconnect
- [ ] **MTU negotiation:** Often missing server-side acceptance — verify `ble_att_set_preferred_mtu()` called
- [ ] **Binary formats:** Often missing struct alignment/padding — verify packed structs match spec exactly
- [ ] **Advertisement data:** Often exceeding 31-byte limit — verify with BLE sniffer before testing with apps
- [ ] **Characteristic properties:** Often cached incorrectly by clients — verify with fresh device or MAC address change
- [ ] **BLEOTA integration:** Often missing callback wiring — verify access handlers call BLEOTA library functions
- [ ] **Mock data realism:** Often using fixed values — verify background task updates values over time

---

## Recovery Strategies

When pitfalls occur despite prevention, how to recover.

| Pitfall | Recovery Cost | Recovery Steps |
|---------|---------------|----------------|
| Service array not null-terminated | LOW | Add `{0}` terminator, reflash firmware, reconnect client |
| CCCD double-registration | LOW | Remove explicit CCCD descriptors, rely on automatic addition, reflash |
| Client cached wrong properties | LOW | Change device name/MAC, or instruct client to restart device (iOS) / clear Bluetooth cache (Android) |
| MTU not negotiated | LOW | Document client-side MTU request requirement, provide example code |
| Memory exhaustion from indications | MEDIUM | Convert Indicate to Notify where possible, increase mbuf pool in sdkconfig, reflash |
| Blocking operations in callbacks | MEDIUM | Refactor to async task pattern, requires code restructure and retest |
| Service registration after start | MEDIUM | Implement full stack reset sequence: disconnect → stop GAP → reset → re-register → restart |
| Subscription state not tracked | MEDIUM | Add subscription tracking data structure, handle SUBSCRIBE events, update all notify call sites |
| Binary endianness incorrect | HIGH | Redesign serialization layer, update protocol spec, coordinate with app team for client-side changes |
| Notification queue overflow | HIGH | Implement rate limiting + queue, requires architectural change to notification dispatch |
| Advertisement exceeds 31 bytes | MEDIUM | Redesign advertisement payload, move some UUIDs to scan response or GATT discovery only |

---

## Pitfall-to-Phase Mapping

How roadmap phases should address these pitfalls.

| Pitfall | Prevention Phase | Verification |
|---------|------------------|--------------|
| Service registration after start | Phase 1 (Core GATT Server) | All 11 services register successfully before `ble_gatts_start()` |
| Array null-termination | Phase 1 (Core GATT Server) | Service discovery returns all expected services with correct UUIDs |
| CCCD double-registration | Phase 2 (Read/Write) + Phase 3 (Notify/Indicate) | Client can subscribe/unsubscribe without errors |
| MTU negotiation | Phase 1 (Core GATT Server) | Client MTU request succeeds, `ble_att_mtu()` returns 247 |
| Memory exhaustion from indications | Phase 3 (Notify/Indicate) | Stress test: send 100 indications/sec for 1 minute without crashes |
| Blocking callbacks | Phase 2 (Read/Write) | Connection remains stable during heavy read/write operations |
| Property flags not applied | Phase 2 + Phase 3 | Verify with multiple fresh clients and BLE sniffer |
| Connection parameter overrides | Phase 1 (Core GATT Server) | Monitor `UPDATE_CONN_PARAMS_EVT`, log actual vs. requested |
| Subscription not tracked | Phase 3 (Notify/Indicate) | Multiple clients connect, only subscribed ones receive notifications |
| Endianness assumptions | Phase 4 (Binary Data) | Unit tests: serialize known values, verify byte-by-byte match |
| Advertisement size limit | Phase 1 (Core GATT Server) | Advertisement packet analyzed with BLE sniffer, ≤31 bytes |

---

## Sources

### Official Documentation
- [ESP-IDF BLE Data Exchange Guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/get-started/ble-data-exchange.html)
- [ESP-IDF BLE Connection Guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/get-started/ble-connection.html)
- [NimBLE Host GATT Server Reference — Apache Mynewt](https://mynewt.apache.org/latest/network/ble_hs/ble_gatts.html)
- [NimBLE Service Registration — Apache Mynewt](https://mynewt.apache.org/latest/tutorials/ble/bleprph/bleprph-sections/bleprph-svc-reg.html)

### Community Issues & Forums
- [ESP32C2 Nimble GATT server indicate data failed - Out of memory (Issue #16769)](https://github.com/espressif/esp-idf/issues/16769)
- [NimBLE Characteristics Properties Flags Not Applying (ESP32 Forum)](https://esp32.com/viewtopic.php?t=39405)
- [Buffer overflow on GATT BLE (Issue #167)](https://github.com/espressif/esp-idf/issues/167)
- [BLE GATT Server Memory Leak (Issue #12124)](https://github.com/espressif/esp-idf/issues/12124)
- [NimBLE cannot send notification when multiple clients connected (Issue #8945)](https://github.com/espressif/esp-idf/issues/8945)
- [esp_ble_gap_set_prefer_conn_params not working as intended (Issue #1913)](https://github.com/espressif/arduino-esp32/issues/1913)
- [BLE connection parameters update (ESP32 Forum)](https://esp32.com/viewtopic.php?t=1857)
- [ESP32 inverted byte order - Little Endian (ESP32 Forum)](https://esp32.com/viewtopic.php?t=24288)
- [ble_gattc_notify_custom cuts off message (Issue #552)](https://github.com/apache/mynewt-nimble/issues/552)
- [Indicating characteristic sends indications for other characteristics (Issue #7654)](https://github.com/micropython/micropython/issues/7654)
- [How to increase MTU size on GATT Server (ESP32 Forum)](https://esp32.com/viewtopic.php?t=2455)
- [Advertisement data size limit (Issue #135)](https://github.com/h2zero/NimBLE-Arduino/issues/135)

### Technical References
- [ESP32 Bluetooth FAQ](https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/bt/ble.html)
- [ESP-IDF NimBLE GATT Server Example](https://github.com/espressif/esp-idf/blob/master/examples/bluetooth/ble_get_started/nimble/NimBLE_GATT_Server/README.md)
- [NimBLE GATT Server Example Source](https://github.com/espressif/esp-idf/blob/master/examples/bluetooth/nimble/bleprph/main/gatt_svr.c)

---

*Pitfalls research for: ESP32-S3 BLE GATT Mock Peripheral (BQ Device)*
*Researched: 2026-02-16*
*Research confidence: HIGH (official docs + verified community issues)*
