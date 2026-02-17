---
phase: quick-3
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - main/gatt_svr.c
autonomous: true
must_haves:
  truths:
    - "BLE scanner apps (nRF Connect, LightBlue) show human-readable names for all custom 128-bit UUID characteristics"
    - "Standard 16-bit UUID characteristics (DIS, Battery) continue to work unchanged"
    - "Firmware compiles and flashes without errors"
  artifacts:
    - path: "main/gatt_svr.c"
      provides: "Descriptor callback + 0x2901 descriptors on all 39 custom characteristics"
      contains: "gatt_dsc_access_name"
  key_links:
    - from: "descriptor .arg field"
      to: "gatt_dsc_access_name callback"
      via: "const char* name passed through arg pointer"
      pattern: "arg.*name"
---

<objective>
Add Characteristic User Description descriptors (UUID 0x2901) to all 39 custom 128-bit UUID characteristics so BLE scanner apps display human-readable names instead of "Unknown Characteristic".

Purpose: BLE scanner apps cannot look up custom 128-bit UUIDs in the Bluetooth SIG database. The BLE standard solution is the 0x2901 Characteristic User Description descriptor.
Output: Updated gatt_svr.c with descriptor arrays and a single shared callback.
</objective>

<context>
@main/gatt_svr.c
@main/gatt_defs.h
</context>

<tasks>

<task type="auto">
  <name>Task 1: Add descriptor callback and descriptor arrays for all custom characteristics</name>
  <files>main/gatt_svr.c</files>
  <action>
Add a single descriptor access callback near the top of gatt_svr.c (after the existing helper functions, before the per-service callbacks around line 170):

```c
// =============================================================================
// DESCRIPTOR CALLBACK: Characteristic User Description (0x2901)
// =============================================================================

static int gatt_dsc_access_name(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg) {
    const char *name = (const char *)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_DSC) {
        int rc = os_mbuf_append(ctxt->om, name, strlen(name));
        return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return 0;
}
```

Then define a helper macro right after the callback to reduce repetition:

```c
#define DSC_NAME(label) \
    (struct ble_gatt_dsc_def[]) { \
        { \
            .uuid = BLE_UUID16_DECLARE(0x2901), \
            .att_flags = BLE_ATT_F_READ, \
            .access_cb = gatt_dsc_access_name, \
            .arg = (void *)(label), \
        }, \
        { 0 } \
    }
```

Then add `.descriptors = DSC_NAME("Name Here"),` to each custom 128-bit characteristic definition in the `gatt_svr_svcs[]` array (lines 891-1276). Do NOT add descriptors to Service 1 (DIS) or Service 2 (Battery) -- those use standard 16-bit UUIDs that scanners already recognize.

The exact names for each characteristic (39 total):

**Service 3 - BLE OTA Service:**
- CHR_UUID_OTA_FW_RECEIVE: "OTA FW Receive"
- CHR_UUID_OTA_COMMAND: "OTA Command"

**Service 4 - Time Sync Service:**
- CHR_UUID_CURRENT_TIME: "Current Time"
- CHR_UUID_TIME_ZONE: "Time Zone"
- CHR_UUID_DST_OFFSET: "DST Offset"
- CHR_UUID_LAST_SYNC: "Last Sync Time"

**Service 5 - Terminal Command Service:**
- CHR_UUID_TERMINAL_TX: "Terminal TX"
- CHR_UUID_TERMINAL_RX: "Terminal RX"
- CHR_UUID_TERMINAL_STATUS: "Terminal Status"

**Service 6 - Device Sensors Service:**
- CHR_UUID_SENSOR_STATUS: "Sensor Status"
- CHR_UUID_TEMPERATURE: "Temperature"
- CHR_UUID_HUMIDITY: "Humidity"
- CHR_UUID_MOTOR_STATUS: "Motor Status"
- CHR_UUID_LID_STATUS: "Lid Status"
- CHR_UUID_PILL_DETECTION: "Pill Detection"

**Service 7 - Device Control Service:**
- CHR_UUID_CONTROL_COMMAND: "Control Command"
- CHR_UUID_CONTROL_STATUS: "Control Status"
- CHR_UUID_POSITION: "Position"

**Service 8 - Extract Pill Service:**
- CHR_UUID_EXTRACT_COMMAND: "Extract Command"
- CHR_UUID_EXTRACT_STATUS: "Extract Status"
- CHR_UUID_EXTRACT_HISTORY: "Extract History"
- CHR_UUID_SCHEDULE: "Schedule"

**Service 9 - Sub Drive Service:**
- CHR_UUID_SUB_DRIVE_INFO: "Sub Drive Info"
- CHR_UUID_SUB_DRIVE_STATUS: "Sub Drive Status"
- CHR_UUID_PILL_COUNT: "Pill Count"
- CHR_UUID_MEDICATION_INFO: "Medication Info"

**Service 10 - Notifications Service:**
- CHR_UUID_NOTIFICATION: "Notification"
- CHR_UUID_NOTIFICATION_CONFIG: "Notification Config"
- CHR_UUID_ALERT_STATUS: "Alert Status"
- CHR_UUID_ACKNOWLEDGE: "Acknowledge"

**Service 11 - Offline Sync Service:**
- CHR_UUID_SYNC_CONTROL: "Sync Control"
- CHR_UUID_SYNC_DATA: "Sync Data"
- CHR_UUID_SYNC_STATUS: "Sync Status"
- CHR_UUID_LAST_SYNC_TIME: "Last Sync Time"

**Service 12 - Sound File Service:**
- CHR_UUID_SOUND_CONTROL: "Sound Control"
- CHR_UUID_SOUND_UPLOAD: "Sound Upload"
- CHR_UUID_SOUND_LIST: "Sound List"
- CHR_UUID_SOUND_CONFIG: "Sound Config"
- CHR_UUID_VOLUME: "Volume"

For each characteristic struct in gatt_svr_svcs[], add the `.descriptors` field. Example transformation:

BEFORE:
```c
{
    .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_FW_RECEIVE),
    .access_cb = gatt_chr_access_ota,
    .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
    .val_handle = &chr_handle_ota_fw_receive,
},
```

AFTER:
```c
{
    .uuid = BQ_UUID128_DECLARE(CHR_UUID_OTA_FW_RECEIVE),
    .access_cb = gatt_chr_access_ota,
    .descriptors = DSC_NAME("OTA FW Receive"),
    .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
    .val_handle = &chr_handle_ota_fw_receive,
},
```

IMPORTANT: The `descriptors` field must be placed AFTER `arg` and BEFORE `flags` in the struct literal ordering (matching the struct definition order: uuid, access_cb, arg, descriptors, flags, min_key_size, val_handle). Place it right after `.access_cb` (and `.arg` if present), before `.flags`.

Do NOT touch Service 1 (DIS - lines 896-927) or Service 2 (Battery - lines 932-944).
Do NOT add a 0x2903 CCCD descriptor -- NimBLE adds those automatically for NOTIFY/INDICATE characteristics.
  </action>
  <verify>
Build the firmware:
```bash
source ~/.espressif/tools/activate_idf_v5.5.2.sh && cd /Users/guyelisha/NGWorkshopContext/BQ/esp32 && idf.py build
```
Build must succeed with no errors. Warnings about unused variables are acceptable but there should be no new warnings related to descriptor types or initialization.
  </verify>
  <done>
All 39 custom 128-bit UUID characteristics have a 0x2901 Characteristic User Description descriptor with their human-readable name. DIS and Battery service characteristics are unchanged. Firmware compiles cleanly.
  </done>
</task>

<task type="auto">
  <name>Task 2: Flash and verify characteristic names appear in BLE scanner</name>
  <files>main/gatt_svr.c</files>
  <action>
Flash the firmware to the ESP32-S3:

```bash
source ~/.espressif/tools/activate_idf_v5.5.2.sh && cd /Users/guyelisha/NGWorkshopContext/BQ/esp32 && idf.py -p /dev/cu.usbmodem5B3D1007131 flash monitor
```

Verify via serial monitor output that:
1. "GATT server initialized: 12 services, 45 characteristics" appears (no crash)
2. GAP advertising starts successfully
3. No NimBLE errors about descriptor registration

If the device boots and advertises successfully, the descriptors are registered correctly. The user can then verify in nRF Connect or LightBlue that names appear.
  </action>
  <verify>
Serial monitor shows successful boot:
- "GATT server initialized" log line appears
- "Advertising started" log line appears
- No panic/crash/reboot loop
  </verify>
  <done>
Firmware flashed, device boots cleanly, GATT server initializes with all 12 services and descriptors, advertising starts. Characteristic User Description descriptors are served to BLE scanners.
  </done>
</task>

</tasks>

<verification>
1. `idf.py build` succeeds with no errors
2. Device boots without crash after flash
3. GATT server initializes all 12 services
4. BLE scanner apps show characteristic names instead of "Unknown Characteristic" for custom UUID characteristics
</verification>

<success_criteria>
- All 39 custom 128-bit UUID characteristics have 0x2901 descriptors with readable names
- Standard 16-bit UUID characteristics (DIS, Battery) remain unchanged
- Firmware builds, flashes, and runs without errors
- BLE scanner apps display human-readable names for custom characteristics
</success_criteria>

<output>
After completion, create `.planning/quick/3-fix-ble-service-and-characteristic-namin/3-SUMMARY.md`
</output>
