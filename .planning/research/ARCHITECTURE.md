# Architecture Research

**Domain:** ESP32-S3 BLE GATT Peripheral Firmware
**Researched:** 2026-02-16
**Confidence:** HIGH

## Standard Architecture

### System Overview

```
┌─────────────────────────────────────────────────────────────┐
│                    Application Layer                         │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐          │
│  │   GATT      │  │ Mock Data   │  │  Business   │          │
│  │  Services   │  │  Generator  │  │   Logic     │          │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘          │
│         │                 │                 │                │
├─────────┴─────────────────┴─────────────────┴────────────────┤
│                     NimBLE Host Stack                         │
│  ┌─────────────────────────────────────────────────────┐     │
│  │  GAP (Advertising/Connection) │ GATT (Services)     │     │
│  │  SMP (Security/Pairing)       │ L2CAP              │     │
│  └──────────────────┬──────────────────────────────────┘     │
│                     │                                         │
├─────────────────────┴─────────────────────────────────────────┤
│               ESP Custom Transport Layer (HCI)                │
│                 (NimBLE ↔ ESP Controller)                     │
├───────────────────────────────────────────────────────────────┤
│                 ESP BLE Controller (VHCI)                     │
│            Link Layer │ Physical Layer │ HCI                  │
└───────────────────────────────────────────────────────────────┘

┌───────────────────────────────────────────────────────────────┐
│                      FreeRTOS Layer                            │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐        │
│  │ NimBLE Host  │  │ Application  │  │   Mock Data  │        │
│  │     Task     │  │  Task(s)     │  │     Task     │        │
│  └──────────────┘  └──────────────┘  └──────────────┘        │
└───────────────────────────────────────────────────────────────┘
```

### Component Responsibilities

| Component | Responsibility | Typical Implementation |
|-----------|----------------|------------------------|
| **GATT Services** | Define service/characteristic tables, handle read/write callbacks | Static `ble_gatt_svc_def` arrays with UUIDs, flags, and callbacks |
| **Mock Data Generator** | Generate realistic dynamic data for characteristics | FreeRTOS task(s) updating shared state based on timers/events |
| **NimBLE Host** | BLE protocol stack (GAP, GATT, SMP, L2CAP) | Runs in dedicated FreeRTOS task via `nimble_port_freertos_init()` |
| **ESP Transport** | Bridge NimBLE host to ESP controller using VHCI | ESP-IDF custom layer (`esp_nimble_hci_init()`) |
| **ESP Controller** | Low-level BLE radio control (PHY, Link Layer) | ESP32-S3 hardware + binary blob controller |
| **NVS (Non-Volatile Storage)** | Persist bonding info, device state | ESP-IDF NVS flash APIs |
| **Advertising Manager** | Configure and start BLE advertising | Part of GAP layer with custom advertising data |

## Recommended Project Structure

```
esp32-mock-peripheral/
├── CMakeLists.txt              # Top-level build configuration
├── sdkconfig                   # ESP-IDF configuration (generated)
├── main/
│   ├── CMakeLists.txt          # Main component build
│   ├── main.c                  # Entry point (app_main), initialization
│   ├── gatt_svr.c              # GATT service table registration
│   ├── gatt_svr.h              # GATT service public API
│   ├── services/               # Individual service implementations
│   │   ├── device_info.c       # Device Info Service callbacks
│   │   ├── device_info.h
│   │   ├── battery.c           # Battery Service callbacks
│   │   ├── battery.h
│   │   ├── time_sync.c         # Time Sync Service callbacks
│   │   ├── sensors.c           # Sensors Service callbacks
│   │   └── ...                 # One file per service or service group
│   ├── mock/                   # Mock data generation
│   │   ├── mock_engine.c       # Core mock data engine
│   │   ├── mock_engine.h
│   │   ├── mock_battery.c      # Battery-specific mock logic
│   │   ├── mock_sensors.c      # Sensor-specific mock logic
│   │   └── ...
│   ├── advertising.c           # Advertising configuration
│   └── advertising.h
└── components/                 # Optional custom components
    └── (empty or custom libs)
```

### Structure Rationale

- **main/main.c**: Central initialization sequence (NVS → Controller → NimBLE → Services → Advertising). Keeps app_main() clean and readable.
- **main/gatt_svr.c**: Monolithic GATT service table (`ble_gatt_svc_def[]`) as recommended by NimBLE docs. Single file makes attribute handle management simpler.
- **main/services/**: Modular service implementation files. Each contains characteristic access callbacks for related characteristics. Improves maintainability for 11 services.
- **main/mock/**: Isolates mock data generation logic from BLE protocol handling. Allows independent testing of data generation vs. BLE stack.
- **Flat main/ structure for small projects**: For simple peripherals, keeping everything in main/ is fine. Only create components/ for reusable libraries.

## Architectural Patterns

### Pattern 1: Table-Based GATT Service Registration

**What:** NimBLE uses a compile-time declarative approach where all services, characteristics, and descriptors are defined in static const arrays.

**When to use:** Always with NimBLE. This is the standard NimBLE pattern.

**Trade-offs:**
- **Pros**: Simple, efficient, compile-time validation, no dynamic allocation
- **Cons**: Services cannot be added/removed at runtime, table can become large with many services

**Example:**
```c
// gatt_svr.c
static const ble_uuid128_t gatt_svr_svc_uuid =
    BLE_UUID128_INIT(0x01, 0x23, 0x45, ...);

static int gatt_svr_chr_access(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg);

static const struct ble_gatt_svc_def gatt_svr_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &gatt_svr_svc_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &gatt_svr_chr_uuid.u,
                .access_cb = gatt_svr_chr_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_NOTIFY,
            },
            { 0 } // Terminator
        }
    },
    { 0 } // Terminator
};

void gatt_svr_register_cb(struct ble_gatt_register_ctxt *ctxt, void *arg) {
    // Called when services are registered
}

int gatt_svr_init(void) {
    return ble_gatts_count_cfg(gatt_svr_svcs) ||
           ble_gatts_add_svcs(gatt_svr_svcs);
}
```

### Pattern 2: Unified Callback with UUID Switching

**What:** A single characteristic access callback handles multiple characteristics by switching on UUID.

**When to use:** When characteristics in a service share similar access patterns or when grouping related functionality.

**Trade-offs:**
- **Pros**: Less callback function boilerplate, easier to share helper functions
- **Cons**: Large switch statements can become unwieldy, harder to modularize

**Example:**
```c
static int device_info_access(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg) {
    const ble_uuid_t *uuid = ctxt->chr->uuid;

    if (ble_uuid_cmp(uuid, &manufacturer_name_uuid.u) == 0) {
        return handle_manufacturer_name(ctxt);
    }
    if (ble_uuid_cmp(uuid, &model_number_uuid.u) == 0) {
        return handle_model_number(ctxt);
    }
    return BLE_ATT_ERR_UNLIKELY;
}
```

### Pattern 3: Per-Characteristic Callback Functions

**What:** Each characteristic has its own dedicated access callback function.

**When to use:** For complex characteristics with significant access logic, or when callbacks are implemented in separate files.

**Trade-offs:**
- **Pros**: Maximum modularity, easier to test individual characteristics, clearer separation
- **Cons**: More function declarations, slightly higher callback overhead

**Example:**
```c
// services/battery.c
static int battery_level_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    switch (ctxt->op) {
        case BLE_GATT_ACCESS_OP_READ_CHR:
            return read_battery_level(ctxt);
        default:
            return BLE_ATT_ERR_UNLIKELY;
    }
}

// In service table:
.characteristics = (struct ble_gatt_chr_def[]) {
    { .uuid = &battery_level_uuid.u, .access_cb = battery_level_access, ... },
    { 0 }
}
```

### Pattern 4: Event-Driven Mock Data Updates

**What:** Mock data generation is decoupled from BLE callbacks. A FreeRTOS task updates shared state periodically, BLE callbacks simply read current state.

**When to use:** For dynamic data that simulates real device behavior (sensors, battery drain, etc.).

**Trade-offs:**
- **Pros**: Clean separation of concerns, realistic timing behavior, easy to test mock logic independently
- **Cons**: Requires thread synchronization (mutexes/semaphores), additional task overhead

**Example:**
```c
// mock/mock_engine.c
static uint8_t battery_level = 100;
static SemaphoreHandle_t battery_mutex;

void mock_battery_task(void *param) {
    while (1) {
        xSemaphoreTake(battery_mutex, portMAX_DELAY);
        if (battery_level > 0) battery_level--;
        xSemaphoreGive(battery_mutex);

        vTaskDelay(pdMS_TO_TICKS(60000)); // 1% per minute
    }
}

// services/battery.c
static int read_battery_level(struct ble_gatt_access_ctxt *ctxt) {
    xSemaphoreTake(battery_mutex, portMAX_DELAY);
    uint8_t level = battery_level;
    xSemaphoreGive(battery_mutex);

    return os_mbuf_append(ctxt->om, &level, sizeof(level));
}
```

### Pattern 5: Notification/Indication Management

**What:** Track which clients have subscribed to notifications/indications, send updates when data changes.

**When to use:** For characteristics that push data to clients (sensors, status changes, etc.).

**Trade-offs:**
- **Pros**: Efficient (only send when subscribed), follows BLE spec correctly
- **Cons**: Must track subscription state, handle connection/disconnection cleanup

**Example:**
```c
static uint16_t conn_handle_subscribed = BLE_HS_CONN_HANDLE_NONE;
static uint16_t battery_val_handle;

static int battery_level_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    switch (ctxt->op) {
        case BLE_GATT_ACCESS_OP_READ_CHR:
            return read_battery_level(ctxt);
        default:
            return BLE_ATT_ERR_UNLIKELY;
    }
}

// In GAP event callback:
case BLE_GAP_EVENT_SUBSCRIBE:
    if (event->subscribe.attr_handle == battery_val_handle) {
        conn_handle_subscribed = (event->subscribe.cur_notify) ?
            conn_handle : BLE_HS_CONN_HANDLE_NONE;
    }
    break;

// In mock task:
void send_battery_notification(void) {
    if (conn_handle_subscribed != BLE_HS_CONN_HANDLE_NONE) {
        struct os_mbuf *om = ble_hs_mbuf_from_flat(&battery_level, 1);
        ble_gatts_notify_custom(conn_handle_subscribed, battery_val_handle, om);
    }
}
```

## Data Flow

### Initialization Flow

```
app_main()
    ↓
nvs_flash_init()                    # Initialize non-volatile storage
    ↓
nimble_port_init()                  # Initialize BT controller + NimBLE
    ↓
ble_hs_cfg setup
    ↓                               # Configure host callbacks:
ble_hs_cfg.reset_cb = on_reset         - Device reset handler
ble_hs_cfg.sync_cb = on_sync            - Stack sync (ready) handler
ble_hs_cfg.gatts_register_cb = ...      - Service registration callback
ble_hs_cfg.store_status_cb = ...        - NVS bonding storage
    ↓
gatt_svr_init()                     # Register all GATT services
    ↓
ble_svc_gap_init()                  # Initialize GAP service (device name, appearance)
ble_svc_gatt_init()                 # Initialize GATT service (required)
    ↓
nimble_port_freertos_init()         # Spawn NimBLE host task
    ↓
on_sync() callback fires            # Stack ready
    ↓
bleprph_advertise()                 # Start advertising
    ↓
[Device is discoverable]
```

### Connection and Read Flow

```
[Central connects]
    ↓
BLE_GAP_EVENT_CONNECT → GAP callback
    ↓
[Central reads characteristic]
    ↓
NimBLE Host → characteristic access_cb()
    ↓
    ├─→ Check ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR
    ├─→ Retrieve current value (from mock state/static data)
    ├─→ os_mbuf_append(ctxt->om, data, len)
    └─→ return 0 (success)
    ↓
NimBLE Host → Send ATT Read Response to Central
```

### Write Flow

```
[Central writes characteristic]
    ↓
NimBLE Host → characteristic access_cb()
    ↓
    ├─→ Check ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR
    ├─→ ble_hs_mbuf_to_flat(ctxt->om, buffer, len, &copied)
    ├─→ Validate data (length, format, range)
    ├─→ Update internal state / trigger action
    └─→ return 0 (success) or error code
    ↓
NimBLE Host → Send ATT Write Response to Central
```

### Notification/Indication Flow

```
[Mock task generates new data]
    ↓
Update shared state (with mutex protection)
    ↓
Check if client is subscribed (conn_handle != NONE)
    ↓
ble_hs_mbuf_from_flat(&data, len)
    ↓
ble_gatts_notify_custom(conn_handle, val_handle, mbuf)
    ↓
NimBLE Host → Send ATT Handle Value Notification
    ↓
[Central receives notification]
```

### Key Data Flows

1. **Advertising Data Flow**: Application → `bleprph_advertise()` → GAP layer → Controller → Radio (broadcasts)
2. **Characteristic Value Storage**: Application maintains state → Access callbacks read from state → No automatic caching by stack
3. **Subscription State**: GAP event handler → Track in application state → Used to gate notification sends
4. **Bonding/Pairing Data**: Security Manager → NVS callbacks → Persistent flash storage

## Threading Model

### FreeRTOS Task Architecture

| Task | Created By | Priority | Purpose | Stack Size |
|------|------------|----------|---------|------------|
| **NimBLE Host Task** | `nimble_port_freertos_init()` | Medium-High | Run BLE protocol stack, handle callbacks | 4KB+ |
| **Application Task(s)** | User code | Medium | Business logic, UI, sensor polling | 2-4KB |
| **Mock Data Task(s)** | User code | Low-Medium | Generate realistic dynamic data | 2KB |

### Threading Considerations

1. **NimBLE Host Task**:
   - Runs `nimble_port_run()` in a loop
   - Handles all BLE events (connections, reads, writes)
   - Invokes characteristic access callbacks **in NimBLE task context**
   - **Critical**: Access callbacks must not block for long periods (no delays, use mutexes carefully)

2. **Access Callback Context**:
   - Callbacks run in NimBLE host task
   - Must be fast and non-blocking
   - Use mutexes to protect shared data, but ensure timeouts are short
   - For long operations, signal another task and return quickly

3. **Mock Data Tasks**:
   - Run independently of BLE stack
   - Update shared state on timers/events
   - Use mutexes/semaphores to synchronize with access callbacks
   - Can use `vTaskDelay()` freely

4. **Synchronization Pattern**:
   ```c
   // Shared state
   static SemaphoreHandle_t data_mutex;
   static sensor_data_t sensor_state;

   // Mock task (LOW priority)
   void mock_sensor_task(void *param) {
       while (1) {
           sensor_data_t new_data = generate_mock_sensor_data();
           xSemaphoreTake(data_mutex, portMAX_DELAY);
           sensor_state = new_data;
           xSemaphoreGive(data_mutex);
           vTaskDelay(pdMS_TO_TICKS(1000)); // Update every 1s
       }
   }

   // Access callback (runs in NimBLE task)
   static int sensor_read(struct ble_gatt_access_ctxt *ctxt) {
       sensor_data_t data;
       if (xSemaphoreTake(data_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
           return BLE_ATT_ERR_UNLIKELY; // Timeout
       }
       data = sensor_state;
       xSemaphoreGive(data_mutex);
       return os_mbuf_append(ctxt->om, &data, sizeof(data));
   }
   ```

## Scaling Considerations

| Scale | Architecture Adjustments |
|-------|--------------------------|
| 1-5 services | Single gatt_svr.c file with all callbacks inline |
| 6-15 services | Modular services/ folder with one file per service, unified callback per service |
| 16+ services | Per-characteristic callbacks, consider dynamic service registration (advanced) |
| High notification rate (>10 Hz) | Increase NimBLE task stack size, optimize mbuf usage, batch notifications |
| Complex binary formats | Create dedicated serialization/deserialization functions, add unit tests |

### Scaling Priorities

1. **First bottleneck (10+ services)**: gatt_svr.c becomes hard to read
   - **Fix**: Split into services/ folder, one file per service
   - Group related characteristics (e.g., all sensor characteristics in sensors.c)

2. **Second bottleneck (high notification rate)**: Stack overflow in NimBLE task or callback delays
   - **Fix**: Increase NimBLE task stack size via `esp_nimble_cfg_stack_size`
   - Profile callback execution time, optimize slow paths
   - Use ring buffers for high-frequency data, reduce mbuf allocations

3. **Memory pressure (40+ characteristics)**: Attribute table RAM usage
   - **Fix**: NimBLE is efficient, but monitor with `heap_caps_get_free_size()`
   - Consider using 16-bit UUIDs where possible (vs 128-bit custom UUIDs)
   - Reduce descriptor count (auto-generated CCCDs are fine)

## Anti-Patterns

### Anti-Pattern 1: Blocking Operations in Access Callbacks

**What people do:** Perform I2C reads, delays, or long computations directly in characteristic access callbacks.

**Why it's wrong:** Access callbacks run in NimBLE host task. Blocking delays the entire BLE stack, causing connection timeouts, dropped packets, and poor responsiveness.

**Do this instead:**
```c
// BAD
static int sensor_read_bad(struct ble_gatt_access_ctxt *ctxt) {
    vTaskDelay(pdMS_TO_TICKS(100)); // BLOCKS NimBLE task!
    uint8_t value = read_i2c_sensor();
    return os_mbuf_append(ctxt->om, &value, 1);
}

// GOOD
static uint8_t cached_sensor_value = 0;

void sensor_task(void *param) {
    while (1) {
        cached_sensor_value = read_i2c_sensor();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static int sensor_read_good(struct ble_gatt_access_ctxt *ctxt) {
    return os_mbuf_append(ctxt->om, &cached_sensor_value, 1);
}
```

### Anti-Pattern 2: Manual CCCD Descriptor Addition

**What people do:** Manually add Client Characteristic Configuration Descriptor (CCCD) entries for characteristics with notifications/indications.

**Why it's wrong:** NimBLE automatically adds CCCDs when `BLE_GATT_CHR_F_NOTIFY` or `BLE_GATT_CHR_F_INDICATE` flags are set. Manual addition creates duplicates or conflicts.

**Do this instead:**
```c
// BAD - manual CCCD
{
    .uuid = &my_char_uuid.u,
    .flags = BLE_GATT_CHR_F_NOTIFY,
    .access_cb = my_access,
    .descriptors = (struct ble_gatt_dsc_def[]) {
        { .uuid = BLE_UUID16_DECLARE(0x2902), ... }, // Manual CCCD
        { 0 }
    }
}

// GOOD - automatic CCCD
{
    .uuid = &my_char_uuid.u,
    .flags = BLE_GATT_CHR_F_NOTIFY, // NimBLE adds CCCD automatically
    .access_cb = my_access,
}
```

### Anti-Pattern 3: Ignoring Return Codes from mbuf Operations

**What people do:** Call `os_mbuf_append()` without checking return value, assume it always succeeds.

**Why it's wrong:** mbuf operations can fail (out of memory, invalid size). Returning 0 from callback despite failure causes undefined behavior or crashes.

**Do this instead:**
```c
// BAD
static int read_bad(struct ble_gatt_access_ctxt *ctxt) {
    os_mbuf_append(ctxt->om, data, len); // Ignores failure
    return 0;
}

// GOOD
static int read_good(struct ble_gatt_access_ctxt *ctxt) {
    int rc = os_mbuf_append(ctxt->om, data, len);
    if (rc != 0) {
        return BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return 0;
}
```

### Anti-Pattern 4: Dynamic Service Registration After Stack Init

**What people do:** Attempt to add services after `nimble_port_freertos_init()` has been called.

**Why it's wrong:** NimBLE uses static table-based service definition. Services must be registered before the host task starts. Runtime changes are not supported.

**Do this instead:** Define all services upfront in the static table. For features that may be disabled, include services unconditionally but return errors from callbacks when feature is off, OR use conditional compilation (`#ifdef`) to exclude services at build time.

### Anti-Pattern 5: Large Stack Allocations in Callbacks

**What people do:** Declare large arrays on stack in access callbacks (e.g., `uint8_t buffer[1024];`).

**Why it's wrong:** NimBLE task stack is limited (default 4KB). Large stack allocations can overflow, causing crashes or memory corruption.

**Do this instead:** Use static buffers, heap allocation, or increase NimBLE stack size via menuconfig.

```c
// BAD
static int write_bad(struct ble_gatt_access_ctxt *ctxt) {
    uint8_t buffer[2048]; // Huge stack allocation!
    ble_hs_mbuf_to_flat(ctxt->om, buffer, sizeof(buffer), NULL);
    return 0;
}

// GOOD - static buffer
static uint8_t shared_buffer[2048];

static int write_good(struct ble_gatt_access_ctxt *ctxt) {
    ble_hs_mbuf_to_flat(ctxt->om, shared_buffer, sizeof(shared_buffer), NULL);
    return 0;
}

// OR increase stack size in menuconfig:
// Component config → Bluetooth → NimBLE Options → NimBLE Host task stack size
```

## Build System Integration

### CMakeLists.txt Structure

**Top-level CMakeLists.txt:**
```cmake
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(bq-mock-peripheral)
```

**main/CMakeLists.txt:**
```cmake
idf_component_register(
    SRCS
        "main.c"
        "gatt_svr.c"
        "advertising.c"
        "services/device_info.c"
        "services/battery.c"
        "services/time_sync.c"
        "services/sensors.c"
        "services/control.c"
        "services/extract_pill.c"
        "mock/mock_engine.c"
        "mock/mock_battery.c"
        "mock/mock_sensors.c"
    INCLUDE_DIRS
        "."
        "services"
        "mock"
    REQUIRES
        nvs_flash
        bt
)
```

### Configuration (sdkconfig)

Key NimBLE options to configure via `idf.py menuconfig`:

```
Component config → Bluetooth
├─ Bluetooth → Enabled
├─ Bluetooth Host → NimBLE - BLE only
└─ NimBLE Options
   ├─ Maximum number of concurrent connections: 1 (or more if needed)
   ├─ ACL Buffer count: 12 (increase for high throughput)
   ├─ NimBLE Host task stack size: 4096 (increase if complex callbacks)
   ├─ Enable BLE SM feature: Yes (if pairing/bonding needed)
   └─ Security manager legacy pairing: Config-dependent
```

## Integration Points

### External Services

| Service | Integration Pattern | Notes |
|---------|---------------------|-------|
| **NVS (Flash Storage)** | `nvs_flash_init()` + NimBLE store callbacks | Used for bonding data persistence, device config |
| **FreeRTOS** | `xTaskCreate()` for mock tasks, mutexes for sync | NimBLE task created automatically |
| **ESP Timer** | `esp_timer_create()` for periodic events | Alternative to FreeRTOS timers, more accurate |
| **Logging** | `ESP_LOGI()`, `ESP_LOGE()` macros | Configure log levels via menuconfig or `esp_log_level_set()` |

### Internal Boundaries

| Boundary | Communication | Notes |
|----------|---------------|-------|
| **Application ↔ NimBLE Host** | Callback functions, mbuf buffers | App provides callbacks, NimBLE invokes them in host task |
| **GATT Services ↔ Mock Engine** | Shared state + mutexes | Mock tasks update state, callbacks read state |
| **Advertising ↔ GAP** | `ble_gap_adv_set_data()` API | Advertising data set before starting, can be updated dynamically |
| **Security ↔ NVS** | `ble_hs_cfg.store_*_cb` callbacks | NimBLE calls app-provided store callbacks for bonding persistence |

## Dependency Graph

### Build Order

```
1. NVS Flash Init
   └─→ Required for: Bonding storage

2. ESP BT Controller Init
   └─→ Required for: NimBLE transport layer

3. NimBLE Port Init
   └─→ Required for: Host stack configuration

4. Host Configuration
   ├─→ Set callbacks (reset, sync, store)
   └─→ Configure security parameters

5. GATT Service Registration
   ├─→ Register custom services
   ├─→ Initialize standard services (GAP, GATT)
   └─→ Required for: Advertising (service UUIDs)

6. NimBLE Host Task Creation
   └─→ Spawns task that runs stack

7. Stack Sync Event (async callback)
   └─→ Triggers advertising start

8. Mock Task Creation
   └─→ Can be done anytime after NVS/GATT init
```

**Suggested Implementation Order:**

1. **Phase 1 - Skeleton**: Basic init sequence, single test service, advertising
2. **Phase 2 - GATT Core**: Add all service definitions (read-only first), test with nRF Connect
3. **Phase 3 - Write Handlers**: Implement write callbacks, add validation
4. **Phase 4 - Mock Engine**: Build dynamic data generation, notifications
5. **Phase 5 - Polish**: Add security, NVS persistence, error handling

This order minimizes rework and allows incremental testing.

## Sources

**Official Documentation:**
- [NimBLE-based Host APIs - ESP-IDF v5.5.2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/bluetooth/nimble/index.html)
- [BLE Data Exchange - ESP-IDF v5.5.2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/get-started/ble-data-exchange.html)
- [BLE Introduction - ESP-IDF v5.5.2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/get-started/ble-introduction.html)

**NimBLE Documentation (Apache Mynewt):**
- [NimBLE GATT Server Reference](https://mynewt.apache.org/latest/network/ble_hs/ble_gatts.html)
- [Service Registration Tutorial](https://mynewt.apache.org/latest/tutorials/ble/bleprph/bleprph-sections/bleprph-svc-reg.html)
- [Characteristic Access Tutorial](https://mynewt.apache.org/latest/tutorials/ble/bleprph/bleprph-sections/bleprph-chr-access.html)

**Examples and Tutorials:**
- [bleprph Example - ESP-IDF GitHub](https://github.com/espressif/esp-idf/tree/master/examples/bluetooth/nimble/bleprph)
- [bleprph Walkthrough - ESP-IDF GitHub](https://github.com/espressif/esp-idf/blob/master/examples/bluetooth/nimble/bleprph/tutorial/bleprph_walkthrough.md)
- [gatt_svr.c Example - ESP-IDF GitHub](https://github.com/espressif/esp-idf/blob/master/examples/bluetooth/nimble/bleprph/main/gatt_svr.c)
- [NimBLE GATT Server Tutorial - DMC Inc.](https://www.dmcinfo.com/blog/19377/creating-a-gatt-server-with-esp-idfs-latest-bluetooth-le-stack-nimble/)

**Build System:**
- [ESP-IDF Build System - v5.5.2](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/build-system.html)

---
*Architecture research for: ESP32-S3 BLE GATT Peripheral Firmware*
*Researched: 2026-02-16*
