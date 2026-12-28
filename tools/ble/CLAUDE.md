# C++ to Python Struct Alignment Guide

This document provides essential guidance for maintaining data structure alignment between the ESP32 C++ firmware and Python BLE data processing tools. **Following this guide prevents parsing failures and data corruption during binary data exchange.**

## Critical Warning: Data Structure Changes Require Purge

After modifying any struct in `grind_logging.h`, purge the logs on the device (Menu → Logs & Data → Purge Logs) before testing. Files written with the old layout misparse and give false debugging results.

Purging deletes the session files but keeps the `next_session_id` counter, so IDs continue from where they were. Only a factory reset restarts them at 1.

## Struct Alignment Process

### Step 1: Struct layout

`static_assert`s in `src/logging/grind_logging.h` pin the four struct sizes, so a size change fails the build until you update them.

For field offsets, build with `-DENABLE_GRIND_DEBUG=1` in `build_flags`. `print_struct_layout_debug()` then prints when a BLE debug stream starts (`python3 tools/grinder.py debug`). Without the flag it compiles to a no-op.

### Step 2: Python Parsing Update

Update `_parse_single_file_data` in `tools/ble/grinder-ble.py`. It reads each field by explicit offset. Keep these constants in step with the C++ structs:

- `LOG_SCHEMA_VERSION` = 2 (`GRIND_LOG_SCHEMA_VERSION` in firmware)
- `SESSION_STRUCT_SIZE` = 80
- `EVENT_STRUCT_SIZE` = 44
- `MEASUREMENT_STRUCT_SIZE` = 24

### Step 3: Verification

Expected sizes: TimeSeriesSessionHeader 24, GrindSession 80, GrindEvent 44, GrindMeasurement 24 bytes.

## Current Struct Definitions (Reference)

### TimeSeriesSessionHeader (24 bytes)
```cpp
struct TimeSeriesSessionHeader {
    uint32_t session_id;        // offset 0
    uint32_t session_timestamp; // offset 4
    uint32_t session_size;      // offset 8 (bytes of GrindSession + events + measurements)
    uint32_t checksum;          // offset 12
    uint16_t event_count;       // offset 16
    uint16_t measurement_count; // offset 18
    uint16_t schema_version;    // offset 20 (current LOG_SCHEMA_VERSION)
    uint16_t reserved;          // offset 22 (future flags)
};
```

### GrindSession (80 bytes)
```cpp
struct GrindSession {
    uint32_t session_id;              // 0
    uint32_t session_timestamp;       // 4 (Unix epoch when the clock has been synced over BLE,
                                      //    uptime seconds otherwise — parsers distinguish by
                                      //    magnitude: values >= 1577836800 (2020-01-01) are epochs)
    uint32_t target_time_ms;          // 8 (time-mode target)
    uint32_t total_time_ms;           // 12 (session runtime)
    uint32_t total_motor_on_time_ms;  // 16
    int32_t  time_error_ms;           // 20 (motor_on_time - target_time)

    float target_weight;              // 24
    float tolerance;                  // 28
    float final_weight;               // 32
    float error_grams;                // 36 (zeroed for time mode)
    float start_weight;               // 40 (pre-tare snapshot)

    float initial_motor_stop_offset;  // 44
    float latency_to_coast_ratio;     // 48
    float flow_rate_threshold;        // 52

    uint8_t profile_id;               // 56
    uint8_t grind_mode;               // 57 (enum GrindMode)
    uint8_t max_pulse_attempts;       // 58
    uint8_t pulse_count;              // 59
    uint8_t termination_reason;       // 60 (enum GrindTerminationReason)
    uint8_t reserved[3];              // 61-63

    char    result_status[16];        // 64-79 (null-terminated)
};
```

### GrindEvent (44 bytes)
```cpp
struct GrindEvent {
    uint32_t timestamp_ms;            // 0
    uint32_t duration_ms;             // 4
    uint32_t grind_latency_ms;        // 8
    uint32_t settling_duration_ms;    // 12
    float    start_weight;            // 16
    float    end_weight;              // 20
    float    motor_stop_target_weight;// 24
    float    pulse_duration_ms;       // 28
    float    pulse_flow_rate;         // 32
    uint16_t event_sequence_id;       // 36
    uint16_t loop_count;              // 38
    uint8_t  phase_id;                // 40
    uint8_t  pulse_attempt_number;    // 41
    uint8_t  event_flags;             // 42 (bitmask metadata)
    uint8_t  reserved;                // 43
};
```

### GrindMeasurement (24 bytes)
```cpp
struct GrindMeasurement {
    uint32_t timestamp_ms;            // 0
    float    weight_grams;            // 4
    float    weight_delta;            // 8
    float    flow_rate_g_per_s;       // 12
    float    motor_stop_target_weight;// 16
    uint16_t sequence_id;             // 20 (monotonic counter)
    uint8_t  motor_is_on;             // 22
    uint8_t  phase_id;                // 23
};
```

## Common Alignment Issues

### Issue: Python Parsing Failures
**Symptoms**: 
- `struct.error: unpack_from requires a buffer of X bytes`
- Incorrect field values in parsed data

**Solution**:
1. Check the `static_assert` sizes in `grind_logging.h`
2. Update the Python `*_STRUCT_SIZE` constants
3. Verify format strings match field order and types

### Issue: Field Offset Misalignment  
**Symptoms**:
- Fields contain garbage data
- String fields show binary data

**Solution**:
1. Use `print_struct_layout_debug()` (needs `ENABLE_GRIND_DEBUG`, see Step 1) to see field offsets
2. Manually verify each field offset in Python parsing
3. Account for compiler padding between fields

### Issue: Old Corrupted Data
**Symptoms**: 
- Parsing works sometimes but fails other times
- Debug output shows mixed clean/corrupted data

**Solution**:
1. **Always purge flash data after struct changes**
2. Test only with fresh grind sessions
3. Verify purge worked by checking session count

## Development Workflow

1. **Modify structs** in `grind_logging.h`
2. **Build and flash** firmware: `pio run --target upload`
3. **Purge Logs** via Menu → Logs & Data
4. **Perform test grind** to generate fresh data
5. **Trigger BLE export**
6. **Update Python parsing** in `tools/ble/grinder-ble.py` AND the web/server parser in `tools/web-server/lib/parser.ts`
7. **Test full export pipeline** to verify alignment

## Key Files

- **ESP32 Structs**: `src/logging/grind_logging.h`
- **ESP32 Debug Functions**: `src/logging/grind_logging.cpp`
- **Python Parser**: `tools/ble/grinder-ble.py` (`_parse_single_file_data`)
- **Web/Server Parser**: `tools/web-server/lib/parser.ts` (browser dashboard + cloud ingest)
- **SQL Schema**: `CREATE TABLE` statements in `_store_data` (`tools/ble/grinder-ble.py`); each export rebuilds the database, so add new columns there

## Debug Commands

```bash
# ESP32 serial monitor (shows struct debug during export)
pio device monitor --baud 115200

# Test BLE export and parsing  
python3 tools/grinder.py export
```

Remember: **Every struct change = Mandatory flash purge + updating BOTH parsers (Python and web)**
