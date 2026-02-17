---
phase: quick-1
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - main/ble_gap.c
autonomous: true
must_haves:
  truths:
    - "BLE advertising data includes DIS 16-bit UUID (0x180A) AND OTA 128-bit UUID"
    - "BLE scan response includes device name AND Device Control 128-bit UUID"
    - "Device still advertises and connects successfully after changes"
  artifacts:
    - path: "main/ble_gap.c"
      provides: "Updated advertising with 128-bit service UUIDs"
      contains: "uuids128"
  key_links:
    - from: "main/ble_gap.c"
      to: "main/gatt_defs.h"
      via: "BQ_UUID128_DECLARE or BLE_UUID128_INIT macros for OTA and Control UUIDs"
      pattern: "0x8018|0x1805"
---

<objective>
Fix BLE service advertisement to include OTA and Device Control 128-bit UUIDs per the BT GATT Protocol Specification.

Purpose: The spec requires advertising DIS (0x180A), OTA (00008018-0000-1000-8000-00805f9b34fb), and Control (00001805-0000-1000-8000-00805f9b34fb) service UUIDs so that scanning clients can identify the device's capabilities before connecting.

Output: Updated `main/ble_gap.c` with both 128-bit UUIDs advertised across advertising data and scan response packets.
</objective>

<execution_context>
@/Users/guyelisha/.claude/get-shit-done/workflows/execute-plan.md
@/Users/guyelisha/.claude/get-shit-done/templates/summary.md
</execution_context>

<context>
@main/ble_gap.c — GAP advertising logic to modify (lines 22-77)
@main/gatt_defs.h — UUID constants (SVC_UUID_OTA=0x8018, SVC_UUID_CONTROL=0x1805, BQ_UUID128_DECLARE macro)
</context>

<tasks>

<task type="auto">
  <name>Task 1: Add 128-bit OTA and Control UUIDs to BLE advertising and scan response</name>
  <files>main/ble_gap.c</files>
  <action>
Modify `bq_ble_gap_advertise_start()` in `main/ble_gap.c` to advertise the two 128-bit service UUIDs required by the protocol specification.

Include `gatt_defs.h` at the top of ble_gap.c (it is needed for SVC_UUID_OTA and SVC_UUID_CONTROL constants).

**Advertising data packet** (must fit in 31 bytes):
Current: flags(3) + tx_power(3) + uuid16(4) = 10 bytes.
Add OTA 128-bit UUID: +18 bytes = 28 bytes total. Fits.

After the existing `uuids16` setup (line 39), add:

```c
// Add OTA 128-bit UUID to advertising data
static const ble_uuid128_t adv_uuids128[] = {
    BLE_UUID128_INIT(0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80,
                     0x00, 0x10, 0x00, 0x00, 0x18, 0x80, 0x00, 0x00)
};
fields.uuids128 = adv_uuids128;
fields.num_uuids128 = 1;
fields.uuids128_is_complete = 0;  // More services available after connection
```

Note on byte order: The 128-bit UUID for OTA (00008018-0000-1000-8000-00805f9b34fb) in little-endian is: fb 34 9b 5f 80 00 00 80 00 10 00 00 18 80 00 00. Bytes 12-13 are `0x18, 0x80` which is `0x8018` in little-endian.

**Scan response packet** (must fit in 31 bytes):
Current: name "BQ-Mock"(9 bytes: 1 len + 1 type + 7 chars).
Add Control 128-bit UUID: +18 bytes = 27 bytes total. Fits.

After the existing name setup (line 53), add:

```c
// Add Device Control 128-bit UUID to scan response
static const ble_uuid128_t rsp_uuids128[] = {
    BLE_UUID128_INIT(0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80,
                     0x00, 0x10, 0x00, 0x00, 0x05, 0x18, 0x00, 0x00)
};
rsp_fields.uuids128 = rsp_uuids128;
rsp_fields.num_uuids128 = 1;
rsp_fields.uuids128_is_complete = 0;  // More services available after connection
```

Note on byte order: The 128-bit UUID for Control (00001805-0000-1000-8000-00805f9b34fb) in little-endian is: fb 34 9b 5f 80 00 00 80 00 10 00 00 05 18 00 00. Bytes 12-13 are `0x05, 0x18` which is `0x1805` in little-endian.

Also update the comment on line 47-49 that currently says "128-bit UUIDs don't fit alongside name" — this is no longer accurate. Replace with a comment explaining the split strategy: OTA UUID in adv data, Control UUID in scan response.

Remove the old comment "More services available after connection" on the existing `uuids16_is_complete` line and keep `uuids16_is_complete = 0` since we still have more services than what fits in the advertisement.

**Do NOT** change the `BQ_UUID128_DECLARE` macro or `gatt_defs.h` — those are for GATT table registration (they return `ble_uuid_t*`). For advertising fields we need `ble_uuid128_t` structs directly, so use `BLE_UUID128_INIT` with raw bytes.
  </action>
  <verify>
Build the project to confirm no compilation errors:
```
source ~/.espressif/tools/activate_idf_v5.5.2.sh && cd /Users/guyelisha/NGWorkshopContext/BQ/esp32 && idf.py build
```

Visually inspect the advertising data setup to confirm:
1. `fields.uuids128` is set with OTA UUID (bytes 12-13 = 0x18, 0x80)
2. `rsp_fields.uuids128` is set with Control UUID (bytes 12-13 = 0x05, 0x18)
3. `fields.uuids16` still has DIS 0x180A
4. Total advertising data <= 31 bytes (flags:3 + tx_power:3 + uuid16:4 + uuid128:18 = 28)
5. Total scan response <= 31 bytes (name:9 + uuid128:18 = 27)
  </verify>
  <done>
`main/ble_gap.c` compiles successfully. Advertising data contains DIS 16-bit UUID and OTA 128-bit UUID. Scan response contains device name "BQ-Mock" and Device Control 128-bit UUID. All three service UUIDs from the protocol specification are advertised.
  </done>
</task>

</tasks>

<verification>
- `idf.py build` completes without errors
- `ble_gap.c` advertises exactly: DIS (0x180A) as 16-bit, OTA (0x8018 base) as 128-bit in adv data, Control (0x1805 base) as 128-bit in scan response
- Both packets remain under 31-byte BLE advertising limit
</verification>

<success_criteria>
- Build succeeds with no warnings related to advertising changes
- All three protocol-specified service UUIDs are present in the advertisement (split across adv data and scan response)
- Device name "BQ-Mock" still present in scan response
</success_criteria>

<output>
After completion, create `.planning/quick/1-fix-ble-service-advertisement-to-match-g/1-SUMMARY.md`
</output>
