---
phase: quick-2
plan: 01
type: execute
---

# Quick Task 2: Switch to custom UUID base to fix SIG naming conflicts

## Problem
Custom service UUIDs used the Bluetooth SIG base format (`0000XXXX-0000-1000-8000-00805F9B34FB`),
causing short codes 0x1802-0x1809 to collide with standard BLE service names in scanners.

## Solution
Switched to custom BQ base: `0000XXXX-BE5F-4B23-A088-B4F9C2D3E6A1`

## Files Modified
- `main/gatt_defs.h` - Updated BQ_UUID128_DECLARE macro base bytes
- `main/ble_gap.c` - Updated 2 hardcoded advertising UUIDs
- `BT GATT Protocol Specification BQ Device.md` - Updated all UUID references
