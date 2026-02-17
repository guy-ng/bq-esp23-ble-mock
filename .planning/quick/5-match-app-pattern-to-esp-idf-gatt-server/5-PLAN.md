---
phase: quick-5
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - main/ble/gatt_defs.h
  - main/ble/gatt_helpers.h
  - main/ble/gatt_helpers.c
  - main/ble/gatt_svr.h
  - main/ble/gatt_svr.c
  - main/ble/svc_dis.c
  - main/ble/svc_battery.c
  - main/ble/svc_ota.c
  - main/ble/svc_time_sync.c
  - main/ble/svc_terminal.c
  - main/ble/svc_sensors.c
  - main/ble/svc_control.c
  - main/ble/svc_extract.c
  - main/ble/svc_sub_drive.c
  - main/ble/svc_notif.c
  - main/ble/svc_sync.c
  - main/ble/svc_sound.c
  - main/CMakeLists.txt
autonomous: true
must_haves:
  truths:
    - "Project compiles with idf.py build without errors"
    - "All 12 GATT services and 45 characteristics remain functional (no BLE behavior change)"
    - "Handle lookup uses enum-indexed array instead of struct"
    - "Each service has its own file with callback + service definition"
    - "gatt_svr.c is reduced to assembly of per-service definitions into one array"
  artifacts:
    - path: "main/ble/gatt_defs.h"
      provides: "Enum-based attribute index and UUID constants"
      contains: "enum.*gatt_attr_idx"
    - path: "main/ble/gatt_helpers.h"
      provides: "Handle array declaration and accessor macros"
      contains: "g_handle_table"
    - path: "main/ble/gatt_svr.c"
      provides: "Service assembly and init"
    - path: "main/ble/svc_dis.c"
      provides: "DIS service definition and callback"
    - path: "main/ble/svc_battery.c"
      provides: "Battery service definition and callback"
    - path: "main/ble/svc_ota.c"
      provides: "OTA service definition and callback"
    - path: "main/ble/svc_time_sync.c"
      provides: "Time Sync service definition and callback"
    - path: "main/ble/svc_terminal.c"
      provides: "Terminal service definition and callback"
    - path: "main/ble/svc_sensors.c"
      provides: "Sensors service definition and callback"
    - path: "main/ble/svc_control.c"
      provides: "Control service definition and callback"
    - path: "main/ble/svc_extract.c"
      provides: "Extract service definition and callback"
    - path: "main/ble/svc_sub_drive.c"
      provides: "Sub Drive service definition and callback"
    - path: "main/ble/svc_notif.c"
      provides: "Notifications service definition and callback"
    - path: "main/ble/svc_sync.c"
      provides: "Offline Sync service definition and callback"
    - path: "main/ble/svc_sound.c"
      provides: "Sound service definition and callback"
  key_links:
    - from: "main/ble/svc_*.c"
      to: "main/ble/gatt_svr.c"
      via: "extern service definition arrays assembled into gatt_svr_svcs[]"
      pattern: "extern.*ble_gatt_svc_def"
    - from: "main/ble/svc_*.c"
      to: "main/ble/gatt_helpers.h"
      via: "g_handle_table[] indexed by enum"
      pattern: "g_handle_table\\[HDL_"
    - from: "main/ble/gatt_svr.c"
      to: "main/ble/gatt_helpers.c"
      via: "handle table definition and init"
      pattern: "g_handle_table"
---

<objective>
Restructure the GATT server to match the spirit of the ESP-IDF GATT Server Service Table example while staying NimBLE-native.

Purpose: The current gatt_svr.c is 1219 lines with all 12 services monolithically packed. The Bluedroid example uses enum-indexed handle arrays and clean separation. Applying this pattern (adapted for NimBLE) improves maintainability and matches ESP-IDF conventions.

Output: Per-service source files, enum-indexed handle array replacing the struct, slim gatt_svr.c that assembles everything.
</objective>

<execution_context>
@/Users/guyelisha/.claude/get-shit-done/workflows/execute-plan.md
@/Users/guyelisha/.claude/get-shit-done/templates/summary.md
</execution_context>

<context>
@main/ble/gatt_svr.c (current 1219-line monolith to split)
@main/ble/gatt_svr.h (public API)
@main/ble/gatt_helpers.h (handle struct to replace with enum array)
@main/ble/gatt_helpers.c (handle instance + utility functions)
@main/ble/gatt_defs.h (UUID constants - add enum here)
@main/main.c (entry point - no changes needed)
@main/CMakeLists.txt (must add new svc_*.c files)
@main/mock/mock_data.h (used by service callbacks)
@main/mock/mock_engine.h (used by extract/sync callbacks)
@main/ble/ble_gap.h (used for conn handle)
</context>

<tasks>

<task type="auto">
  <name>Task 1: Create enum-indexed handle array and per-service file skeleton</name>
  <files>
    main/ble/gatt_defs.h
    main/ble/gatt_helpers.h
    main/ble/gatt_helpers.c
  </files>
  <action>
Replace the struct-based handle registry with an enum-indexed handle array, following the Bluedroid service table example pattern adapted for NimBLE.

**In gatt_defs.h**, add a `gatt_attr_idx_t` enum after the UUID constants section. Every attribute that needs a handle gets an enum entry. Use the naming convention `HDL_{SERVICE}_{CHARACTERISTIC}`:

```c
typedef enum {
    // Battery Service
    HDL_BATTERY_LEVEL,
    // OTA Service
    HDL_OTA_FW_RECEIVE,
    HDL_OTA_COMMAND,
    // Terminal Service
    HDL_TERMINAL_TX,
    HDL_TERMINAL_STATUS,
    // Sensors Service
    HDL_SENSOR_STATUS,
    HDL_TEMPERATURE,
    HDL_HUMIDITY,
    HDL_MOTOR_STATUS,
    HDL_LID_STATUS,
    HDL_PILL_DETECTION,
    // Control Service
    HDL_CONTROL_COMMAND,
    HDL_CONTROL_STATUS,
    HDL_POSITION,
    // Extract Service
    HDL_EXTRACT_COMMAND,
    HDL_EXTRACT_STATUS,
    // Sub Drive Service
    HDL_SUB_DRIVE_INFO,
    HDL_SUB_DRIVE_STATUS,
    HDL_PILL_COUNT,
    // Notifications Service
    HDL_NOTIFICATION,
    HDL_ALERT_STATUS,
    // Sync Service
    HDL_SYNC_CONTROL,
    HDL_SYNC_DATA,
    HDL_SYNC_STATUS,
    // Sound Service
    HDL_SOUND_CONTROL,

    HDL_COUNT  // Must be last - array size
} gatt_attr_idx_t;
```

This enum exactly mirrors the 26 handles currently in the `gatt_handles_t` struct.

**In gatt_helpers.h:**
- Remove the entire `gatt_handles_t` typedef struct
- Remove `extern gatt_handles_t g_handles;`
- Add `extern uint16_t g_handle_table[HDL_COUNT];`
- Include `gatt_defs.h` (for the enum) if not already included
- Keep all existing function declarations unchanged (bq_uuid16_from_chr, log_read_response, log_write_request, log_notify_data, gatt_read_data)

**In gatt_helpers.c:**
- Replace `gatt_handles_t g_handles = {0};` with `uint16_t g_handle_table[HDL_COUNT] = {0};`
- All other code (UUID extraction, logging helpers, gatt_read_data) stays identical

This is a drop-in replacement: `g_handles.battery_level` becomes `g_handle_table[HDL_BATTERY_LEVEL]`, etc. The enum provides the same named access but via array indexing.
  </action>
  <verify>
Run `source ~/.espressif/tools/activate_idf_v5.5.2.sh && cd /Users/guyelisha/NGWorkshopContext/BQ/esp32 && idf.py build 2>&1 | tail -5` -- will have errors because gatt_svr.c still uses old g_handles.xxx syntax. That is expected. Verify gatt_defs.h, gatt_helpers.h, gatt_helpers.c have no syntax errors by checking the compiler output for those specific files.
  </verify>
  <done>
gatt_defs.h has the gatt_attr_idx_t enum with 26 handle entries + HDL_COUNT. gatt_helpers.h declares g_handle_table[HDL_COUNT] (no struct). gatt_helpers.c defines the array.
  </done>
</task>

<task type="auto">
  <name>Task 2: Split gatt_svr.c into per-service files and update handle references</name>
  <files>
    main/ble/svc_dis.c
    main/ble/svc_battery.c
    main/ble/svc_ota.c
    main/ble/svc_time_sync.c
    main/ble/svc_terminal.c
    main/ble/svc_sensors.c
    main/ble/svc_control.c
    main/ble/svc_extract.c
    main/ble/svc_sub_drive.c
    main/ble/svc_notif.c
    main/ble/svc_sync.c
    main/ble/svc_sound.c
    main/ble/gatt_svr.c
    main/ble/gatt_svr.h
    main/CMakeLists.txt
  </files>
  <action>
Split the monolithic gatt_svr.c into 12 per-service files. Each file follows the same pattern:

**Each svc_{name}.c contains:**
1. Includes: ble_hs.h, gatt_svr.h, gatt_defs.h, gatt_helpers.h, mock_data.h, ble_gap.h, esp_log.h (only those needed)
2. Static TAG for logging
3. The static callback function(s) for that service (moved from gatt_svr.c)
4. The DSC_NAME macro (define it in gatt_helpers.h so all files share it, along with the gatt_dsc_access_name callback)
5. An **extern** `struct ble_gatt_svc_def` array for that service (just the single service entry + null terminator)

**Handle reference migration:** In every callback, replace ALL `g_handles.xxx` references with `g_handle_table[HDL_XXX]`:
- `g_handles.battery_level` -> `g_handle_table[HDL_BATTERY_LEVEL]`
- `g_handles.ota_fw_receive` -> `g_handle_table[HDL_OTA_FW_RECEIVE]`
- `g_handles.ota_command` -> `g_handle_table[HDL_OTA_COMMAND]`
- `g_handles.terminal_tx` -> `g_handle_table[HDL_TERMINAL_TX]`
- `g_handles.terminal_status` -> `g_handle_table[HDL_TERMINAL_STATUS]`
- `g_handles.sensor_status` -> `g_handle_table[HDL_SENSOR_STATUS]`
- `g_handles.temperature` -> `g_handle_table[HDL_TEMPERATURE]`
- `g_handles.humidity` -> `g_handle_table[HDL_HUMIDITY]`
- `g_handles.motor_status` -> `g_handle_table[HDL_MOTOR_STATUS]`
- `g_handles.lid_status` -> `g_handle_table[HDL_LID_STATUS]`
- `g_handles.pill_detection` -> `g_handle_table[HDL_PILL_DETECTION]`
- `g_handles.control_command` -> `g_handle_table[HDL_CONTROL_COMMAND]`
- `g_handles.control_status` -> `g_handle_table[HDL_CONTROL_STATUS]`
- `g_handles.position` -> `g_handle_table[HDL_POSITION]`
- `g_handles.extract_command` -> `g_handle_table[HDL_EXTRACT_COMMAND]`
- `g_handles.extract_status` -> `g_handle_table[HDL_EXTRACT_STATUS]`
- `g_handles.sub_drive_info` -> `g_handle_table[HDL_SUB_DRIVE_INFO]`
- `g_handles.sub_drive_status` -> `g_handle_table[HDL_SUB_DRIVE_STATUS]`
- `g_handles.pill_count` -> `g_handle_table[HDL_PILL_COUNT]`
- `g_handles.notification` -> `g_handle_table[HDL_NOTIFICATION]`
- `g_handles.alert_status` -> `g_handle_table[HDL_ALERT_STATUS]`
- `g_handles.sync_control` -> `g_handle_table[HDL_SYNC_CONTROL]`
- `g_handles.sync_data` -> `g_handle_table[HDL_SYNC_DATA]`
- `g_handles.sync_status` -> `g_handle_table[HDL_SYNC_STATUS]`
- `g_handles.sound_control` -> `g_handle_table[HDL_SOUND_CONTROL]`

**Similarly, in each service's ble_gatt_chr_def, replace `.val_handle = &g_handles.xxx` with `.val_handle = &g_handle_table[HDL_XXX]`.**

**Service definition pattern for each svc_{name}.c:**
```c
// Each service file exports its service definition
const struct ble_gatt_svc_def svc_{name}_defs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = ...,
        .characteristics = (struct ble_gatt_chr_def[]) {
            // ... moved from gatt_svr.c ...
            { 0 },
        },
    },
    { 0 },  // Null terminator
};
```

**Move DSC_NAME macro and gatt_dsc_access_name callback to gatt_helpers.h/.c:**
- Move the `gatt_dsc_access_name` static function to gatt_helpers.c (make it non-static, declared in gatt_helpers.h)
- Move the `DSC_NAME` macro to gatt_helpers.h

**Slim down gatt_svr.c to ~120 lines:**
1. Remove ALL callback functions (moved to svc_*.c)
2. Remove the DSC_NAME macro and gatt_dsc_access_name (moved to helpers)
3. Keep: gatt_send_notify, gatt_send_indicate (shared by all services)
4. Keep: All notification helpers (gatt_notify_battery_level, gatt_notify_mock_event, gatt_notify_sensor_status, gatt_notify_temperature, gatt_notify_humidity, gatt_notify_motor_status, gatt_notify_lid_status, gatt_notify_pill_detection, gatt_notify_sync_status)
5. Replace the inline gatt_svr_svcs[] with assembly from per-service externs. Since NimBLE's `ble_gatts_add_svcs()` takes a null-terminated array, call it multiple times (once per service) in gatt_svr_init(). Alternatively, build a combined static array. The simplest approach: call `ble_gatts_count_cfg()` and `ble_gatts_add_svcs()` for each service definition in sequence. NimBLE supports multiple `ble_gatts_add_svcs()` calls before `ble_gatts_start()`.

Actually, the cleanest NimBLE pattern: keep a single combined array but build it by referencing extern arrays. However, NimBLE `ble_gatt_svc_def` arrays must be contiguous with a null terminator. So the simplest correct approach is:

**Option A (preferred):** Call `ble_gatts_count_cfg()` + `ble_gatts_add_svcs()` in a loop for each service. This is perfectly valid in NimBLE -- you can call add_svcs multiple times before start.

```c
// In gatt_svr_init():
extern const struct ble_gatt_svc_def svc_dis_defs[];
extern const struct ble_gatt_svc_def svc_battery_defs[];
// ... etc for all 12 services

const struct ble_gatt_svc_def *all_services[] = {
    svc_dis_defs,
    svc_battery_defs,
    svc_ota_defs,
    svc_time_sync_defs,
    svc_terminal_defs,
    svc_sensors_defs,
    svc_control_defs,
    svc_extract_defs,
    svc_sub_drive_defs,
    svc_notif_defs,
    svc_sync_defs,
    svc_sound_defs,
    NULL,
};

for (int i = 0; all_services[i] != NULL; i++) {
    rc = ble_gatts_count_cfg(all_services[i]);
    if (rc != 0) { ESP_LOGE(...); return rc; }
    rc = ble_gatts_add_svcs(all_services[i]);
    if (rc != 0) { ESP_LOGE(...); return rc; }
}
```

6. Update notification helpers to use `g_handle_table[HDL_XXX]` instead of `g_handles.xxx`

**Update gatt_svr.h:**
- Remove `const gatt_handles_t *gatt_get_handles(void);` (struct is gone)
- Keep all notification helper declarations unchanged

**Update CMakeLists.txt:**
Add all 12 new svc_*.c files to SRCS list.

**Detailed file list for each svc file:**

- `svc_dis.c`: gatt_chr_access_dis callback + svc_dis_defs[] (DIS has no handles needed since read-only with no notifications)
- `svc_battery.c`: gatt_chr_access_battery + svc_battery_defs[] (val_handle for battery_level)
- `svc_ota.c`: gatt_chr_access_ota + svc_ota_defs[] (val_handles for ota_fw_receive, ota_command). Needs gatt_send_notify.
- `svc_time_sync.c`: gatt_chr_access_time_sync + svc_time_sync_defs[] (no val_handles since no notify)
- `svc_terminal.c`: gatt_chr_access_terminal + svc_terminal_defs[] (val_handles for terminal_tx, terminal_status). Needs gatt_send_notify.
- `svc_sensors.c`: gatt_chr_access_sensors + svc_sensors_defs[] (val_handles for all 6 sensors)
- `svc_control.c`: gatt_chr_access_control + svc_control_defs[] (val_handles for control_command, control_status, position). Needs gatt_send_indicate and gatt_send_notify.
- `svc_extract.c`: gatt_chr_access_extract + svc_extract_defs[] (val_handles for extract_command, extract_status). Needs gatt_send_indicate, gatt_send_notify. Calls mock_engine_start_extraction.
- `svc_sub_drive.c`: gatt_chr_access_sub_drive + svc_sub_drive_defs[] (val_handles for sub_drive_info, sub_drive_status, pill_count)
- `svc_notif.c`: gatt_chr_access_notif + svc_notif_defs[] (val_handles for notification, alert_status)
- `svc_sync.c`: gatt_chr_access_sync + svc_sync_defs[] (val_handles for sync_control, sync_data, sync_status). Needs gatt_send_indicate. Calls mock_engine sync functions.
- `svc_sound.c`: gatt_chr_access_sound + svc_sound_defs[] (val_handle for sound_control). Needs gatt_send_indicate.

CRITICAL: Do NOT change any callback logic, UUID values, property flags, or mock data interactions. This is purely a structural refactor. Every callback body must be byte-for-byte identical in logic to the current gatt_svr.c.
  </action>
  <verify>
Build the project:
```
source ~/.espressif/tools/activate_idf_v5.5.2.sh
cd /Users/guyelisha/NGWorkshopContext/BQ/esp32
idf.py build
```
Must compile with zero errors. Warnings about unused variables are acceptable but no errors.

Then verify no g_handles references remain:
```
grep -r "g_handles\." main/ble/ --include="*.c" --include="*.h"
```
Should return zero matches.

Verify enum is used:
```
grep -r "g_handle_table\[HDL_" main/ble/ --include="*.c" | wc -l
```
Should return 26+ matches (one per handle reference in callbacks and notification helpers).

Verify gatt_svr.c line count:
```
wc -l main/ble/gatt_svr.c
```
Should be under 200 lines (down from 1219).

Count service files:
```
ls main/ble/svc_*.c | wc -l
```
Should be 12.
  </verify>
  <done>
12 per-service files exist in main/ble/svc_*.c. gatt_svr.c is under 200 lines containing only: service assembly loop, gatt_svr_init, gatt_send_notify/indicate, and notification helpers. All g_handles.xxx references replaced with g_handle_table[HDL_XXX]. Project compiles successfully.
  </done>
</task>

</tasks>

<verification>
1. `idf.py build` completes with zero errors
2. `grep -r "g_handles\." main/ble/` returns no matches (old struct pattern fully removed)
3. `grep -r "gatt_handles_t" main/` returns no matches (struct type fully removed)
4. `ls main/ble/svc_*.c | wc -l` returns 12
5. `wc -l main/ble/gatt_svr.c` is under 200
6. All service callbacks are identical in logic to the pre-refactor versions (no BLE behavior changes)
</verification>

<success_criteria>
- Project compiles cleanly with idf.py build
- gatt_svr.c reduced from 1219 lines to under 200
- 12 per-service svc_*.c files in main/ble/
- Handle registry uses enum-indexed uint16_t array (not struct)
- No functional BLE changes -- all services, characteristics, callbacks, and notification behavior identical
- Code organization matches the spirit of ESP-IDF GATT Server Service Table example
</success_criteria>

<output>
After completion, create `.planning/quick/5-match-app-pattern-to-esp-idf-gatt-server/5-SUMMARY.md`
</output>
