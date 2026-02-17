---
phase: quick-4
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - main/CMakeLists.txt
  - main/ble/ble_gap.c
  - main/ble/ble_gap.h
  - main/ble/gatt_svr.c
  - main/ble/gatt_svr.h
  - main/ble/gatt_defs.h
  - main/ble/gatt_helpers.c
  - main/ble/gatt_helpers.h
  - main/mock/mock_data.c
  - main/mock/mock_data.h
  - main/mock/mock_engine.c
  - main/mock/mock_engine.h
  - main/drivers/led_indicator.c
  - main/drivers/led_indicator.h
  - main/main.c
autonomous: true
must_haves:
  truths:
    - "Project compiles cleanly with idf.py build after restructure"
    - "All 15 source files are organized into logical subdirectories"
    - "No functional behavior changes - binary is identical in behavior"
  artifacts:
    - path: "main/ble/"
      provides: "BLE/GATT layer: gap, gatt server, gatt defs, gatt helpers"
    - path: "main/mock/"
      provides: "Simulation layer: mock data, mock engine"
    - path: "main/drivers/"
      provides: "Hardware abstraction: LED indicator"
    - path: "main/CMakeLists.txt"
      provides: "Updated build registration with subdirectory paths"
  key_links:
    - from: "main/main.c"
      to: "main/ble/ble_gap.h, main/ble/gatt_svr.h, main/mock/mock_engine.h, main/drivers/led_indicator.h"
      via: "#include with unchanged header names"
      pattern: '#include "ble_gap.h"'
    - from: "main/CMakeLists.txt"
      to: "all .c files in subdirectories"
      via: "idf_component_register SRCS and INCLUDE_DIRS"
      pattern: "INCLUDE_DIRS.*ble.*mock.*drivers"
---

<objective>
Reorganize the flat main/ directory into logical subdirectories for better maintainability.

Purpose: 15 files flat in main/ is hard to navigate. Grouping by concern (BLE, mock simulation, hardware drivers) makes the codebase easier to understand and maintain.

Output: Same 15 files in 3 subdirectories + root, updated CMakeLists.txt, clean build.
</objective>

<execution_context>
@/Users/guyelisha/.claude/get-shit-done/workflows/execute-plan.md
@/Users/guyelisha/.claude/get-shit-done/templates/summary.md
</execution_context>

<context>
Target structure:
```
main/
  main.c                    (app entry point - stays at root)
  CMakeLists.txt            (updated SRCS + INCLUDE_DIRS)
  ble/
    ble_gap.c
    ble_gap.h
    gatt_svr.c
    gatt_svr.h
    gatt_defs.h
    gatt_helpers.c
    gatt_helpers.h
  mock/
    mock_data.c
    mock_data.h
    mock_engine.c
    mock_engine.h
  drivers/
    led_indicator.c
    led_indicator.h
```

Include dependency map (all includes use bare filenames, no paths):
- main.c -> ble_gap.h, gatt_svr.h, mock_engine.h, led_indicator.h
- gatt_svr.c -> gatt_svr.h, gatt_defs.h, gatt_helpers.h, mock_data.h, mock_engine.h, ble_gap.h
- gatt_helpers.c -> gatt_helpers.h (+ NimBLE system headers)
- ble_gap.c -> ble_gap.h, led_indicator.h
- mock_engine.c -> mock_engine.h, mock_data.h, gatt_svr.h
- mock_data.c -> mock_data.h
- led_indicator.c -> led_indicator.h

Critical: Because all #include directives use bare filenames (e.g., `#include "ble_gap.h"`)
and ESP-IDF's `INCLUDE_DIRS` adds directories to the compiler search path, NO source
file include statements need to change. Only CMakeLists.txt needs updating.

ESP-IDF build: `source ~/.espressif/tools/activate_idf_v5.5.2.sh && idf.py build`
Or direct: `/Users/guyelisha/esp/v5.5.2/esp-idf/tools/idf.py build`
</context>

<tasks>

<task type="auto">
  <name>Task 1: Move files into subdirectories</name>
  <files>
    main/ble/ble_gap.c
    main/ble/ble_gap.h
    main/ble/gatt_svr.c
    main/ble/gatt_svr.h
    main/ble/gatt_defs.h
    main/ble/gatt_helpers.c
    main/ble/gatt_helpers.h
    main/mock/mock_data.c
    main/mock/mock_data.h
    main/mock/mock_engine.c
    main/mock/mock_engine.h
    main/drivers/led_indicator.c
    main/drivers/led_indicator.h
  </files>
  <action>
    Create three subdirectories under main/ and move files using git mv (preserves history):

    1. Create directories:
       - main/ble/
       - main/mock/
       - main/drivers/

    2. Move BLE layer files (git mv):
       - main/ble_gap.c -> main/ble/ble_gap.c
       - main/ble_gap.h -> main/ble/ble_gap.h
       - main/gatt_svr.c -> main/ble/gatt_svr.c
       - main/gatt_svr.h -> main/ble/gatt_svr.h
       - main/gatt_defs.h -> main/ble/gatt_defs.h
       - main/gatt_helpers.c -> main/ble/gatt_helpers.c
       - main/gatt_helpers.h -> main/ble/gatt_helpers.h

    3. Move mock simulation files (git mv):
       - main/mock_data.c -> main/mock/mock_data.c
       - main/mock_data.h -> main/mock/mock_data.h
       - main/mock_engine.c -> main/mock/mock_engine.c
       - main/mock_engine.h -> main/mock/mock_engine.h

    4. Move driver files (git mv):
       - main/led_indicator.c -> main/drivers/led_indicator.c
       - main/led_indicator.h -> main/drivers/led_indicator.h

    Do NOT move main.c or CMakeLists.txt - they stay at main/ root.
    Do NOT modify any #include statements in any source file. The INCLUDE_DIRS in CMakeLists.txt
    will add all subdirectories to the compiler search path, so bare includes like
    `#include "ble_gap.h"` will continue to resolve correctly.
  </action>
  <verify>
    Run: `ls main/ble/ main/mock/ main/drivers/ main/main.c main/CMakeLists.txt`
    Confirm: 7 files in ble/, 4 files in mock/, 2 files in drivers/, main.c and CMakeLists.txt at root.
    Confirm: No .c or .h files remain directly in main/ (only main.c).
  </verify>
  <done>All 13 movable files are in their subdirectories via git mv. main.c and CMakeLists.txt remain at main/ root.</done>
</task>

<task type="auto">
  <name>Task 2: Update CMakeLists.txt and verify build</name>
  <files>main/CMakeLists.txt</files>
  <action>
    Update main/CMakeLists.txt to reference files in their new subdirectory locations.

    Replace the current content with:

    ```cmake
    idf_component_register(SRCS "main.c"
                                "ble/ble_gap.c"
                                "ble/gatt_svr.c"
                                "ble/gatt_helpers.c"
                                "mock/mock_data.c"
                                "mock/mock_engine.c"
                                "drivers/led_indicator.c"
                           INCLUDE_DIRS "." "ble" "mock" "drivers")
    ```

    Key changes from original:
    - SRCS paths now include subdirectory prefixes (e.g., "ble/ble_gap.c")
    - INCLUDE_DIRS expanded from just "." to ". ble mock drivers"
      This ensures all #include "foo.h" directives resolve without changing source files.

    After writing the file, do a full clean build to verify:
    1. Delete the build directory to force full rebuild: `rm -rf build/`
    2. Build using direct idf.py path with required env vars:
       ```
       export IDF_PATH=/Users/guyelisha/esp/v5.5.2/esp-idf
       export IDF_TOOLS_PATH=/Users/guyelisha/.espressif
       /Users/guyelisha/.espressif/tools/python/v5.5.2/venv/bin/python3 /Users/guyelisha/esp/v5.5.2/esp-idf/tools/idf.py build
       ```
    3. Confirm build succeeds with zero errors and zero warnings related to missing headers.
  </action>
  <verify>
    Build output contains "Project build complete" with no errors.
    Run: `ls -la build/bq-mock-ble.elf` to confirm binary was produced.
  </verify>
  <done>CMakeLists.txt updated with subdirectory paths. Clean build succeeds. Project compiles identically to before the restructure.</done>
</task>

</tasks>

<verification>
1. `ls main/ble/` shows 7 files: ble_gap.c, ble_gap.h, gatt_svr.c, gatt_svr.h, gatt_defs.h, gatt_helpers.c, gatt_helpers.h
2. `ls main/mock/` shows 4 files: mock_data.c, mock_data.h, mock_engine.c, mock_engine.h
3. `ls main/drivers/` shows 2 files: led_indicator.c, led_indicator.h
4. `ls main/*.c main/*.h` shows only main.c (no stale .h files in main/ root)
5. Build succeeds: `idf.py build` produces build/bq-mock-ble.elf
6. `git status` shows renames detected (not delete+add) thanks to git mv
</verification>

<success_criteria>
- All source files organized into main/ble/, main/mock/, main/drivers/ subdirectories
- main.c remains at main/ root as ESP-IDF convention
- CMakeLists.txt correctly registers all SRCS with subdirectory paths
- CMakeLists.txt INCLUDE_DIRS lists all subdirectories so bare #includes resolve
- Zero source file modifications (no #include changes needed)
- Clean build succeeds producing bq-mock-ble.elf
- Git history preserved via git mv
</success_criteria>

<output>
After completion, create `.planning/quick/4-arrange-code-make-file-structure-more-ma/4-SUMMARY.md`
</output>
