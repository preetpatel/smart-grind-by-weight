#pragma once

#include "circular_buffer_math/circular_buffer_math.h"
#include "load_cell_driver.h"
#include "load_cell_noise_monitor.h"
#include "hx711_driver.h"
#include "step_change_gate.h"
#include "../config/constants.h"
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <Arduino.h>
#include <memory>
#include <atomic>


/*
 * WeightSensor - Hardware-Abstracted Weight Processing System
 * 
 * Combines HX711 load cell ADC hardware with weight processing and filtering.
 * 
 * Architecture:
 * - Directly integrates HX711 driver (no HAL)
 * - Maintains same public API for backward compatibility
 * - Hardware-specific logic handled by ADC drivers
 * - Supports temperature compensation for capable ADCs
 * 
 * Enhanced for ESP32-S3 coffee scale with:
 * - Real-time Core 0 integration
 * - Advanced CircularBufferMath filtering
 * - Flow rate analysis and predictive grinding
 * - Multi-ADC hardware support
 */
/*
 * Noise floor snapshot, in calibrated units.
 *
 * Two series are reported because they answer different questions:
 * - "sample" describes a single raw ADC reading, i.e. the sensor's intrinsic noise.
 * - "display" describes the smoothed series the UI renders, i.e. how much a displayed weight
 *   would actually wander. This is the one that decides how many decimals are honest.
 */
struct LoadCellNoiseStats {
    float    sample_std_dev_g;     // Single-sample standard deviation over SYS_NOISE_STDDEV_WINDOW_MS
    int32_t  sample_std_dev_adc;   // Same, in raw ADC counts
    float    sample_range_g;       // Single-sample peak-to-peak over SYS_NOISE_MONITOR_WINDOW_MS
    float    display_std_dev_g;    // Standard deviation of the display-path series
    float    display_range_g;      // Peak-to-peak of the display-path series
    float    grams_per_count;      // Weight of one ADC count - the hard quantisation floor
    float    measured_sps;         // Observed ADC sample rate
    uint16_t sample_count;         // Samples behind the display-path figures
    bool     valid;                // False until enough samples have accumulated
};

class WeightSensor {
public:
    enum class HardwareFault {
        NONE = 0,
        NOT_CONNECTED,
        NO_DATA,
        INVALID_SAMPLE_RATE
    };

private:
    // HX711 hardware driver
    std::unique_ptr<LoadCellDriver> adc_driver;

    // CircularBufferMath for advanced filtering and analysis
    CircularBufferMath raw_filter;

    // Withholds wrong-gain HX711 frames from the filter (Core 0 only)
    StepChangeGate step_gate_;

    // Rolling noise statistics for the display path (Menu -> Diagnostics -> Noise Floor)
    LoadCellNoiseMonitor noise_monitor;

    // Calibration parameters
    float cal_factor;
    int32_t tare_offset;
    
    // Current readings (cached)
    float current_weight;
    float current_temperature;  // For ADCs with temperature sensors
    int32_t current_raw_adc;
    unsigned long last_update;
    Preferences* prefs;
    
    bool data_available;
    std::atomic<HardwareFault> hardware_fault_;
    float detected_sample_rate_sps_;

    // Saturation detection (written on Core 0 sampling task, read on Core 1 diagnostics)
    uint16_t saturated_sample_count_;
    std::atomic<bool> signal_saturated_;

    // millis() of the last conversion the filter accepted (written on Core 0, read on
    // Core 1 by the grind controller). Rejected and unconfirmed frames do not advance it, so a stalled
    // HX711 shows up as a growing sample age rather than a frozen weight.
    std::atomic<uint32_t> last_sample_ms_;
    
    // Tare implementation (hardware-independent)
    static const uint8_t DATA_SET = 16 + 1 + 1;  // SAMPLES + IGN_HIGH_SAMPLE + IGN_LOW_SAMPLE
    std::atomic<bool> doTare;
    uint8_t tareTimes;
    std::atomic<bool> tareStatus;
    bool tareTimeoutFlag;
    unsigned long tareTimeOut;
    
    // Stable reading diagnostic tracking (sustained settling check for UI)
    mutable unsigned long not_settled_start_time;
    mutable bool currently_not_settled;
    mutable bool display_noisy_state;  // True = show "Noisy", False = show "Yes"
    
    // WeightSamplingTask integration (RealtimeController removed)
    
    // Cached calibration flag state to avoid repeated NVS lookups
    mutable bool calibration_flag_cached_;
   mutable bool calibration_flag_value_;
   mutable bool calibration_namespace_initialized_;

    // Single calibration conversion point
    float raw_to_weight(int32_t raw_adc_value) const {
        return (float)(raw_adc_value - tare_offset) / cal_factor;
    }
    
    // Raw settling threshold calculation - use absolute value since StdDev is always positive
    int32_t weight_to_raw_threshold(float weight_threshold) const {
        return (int32_t)(abs(weight_threshold * cal_factor));
    }
    
    
    // Hardware abstraction helpers
    bool initialize_adc_hardware();
    void update_temperature_if_available();
    
#if SYS_ENABLE_REALTIME_HEARTBEAT
    // SPS tracking for performance monitoring
    static const int SPS_TRACKING_BUFFER_SIZE = 160;  // ~2 seconds at 80 SPS (ample headroom at lower SPS)
    uint32_t sps_timestamps[SPS_TRACKING_BUFFER_SIZE];
    int sps_buffer_index;
    int sps_sample_count;
#endif
    
public:
    WeightSensor(); 
    ~WeightSensor();
    
    // Initialization and configuration
    void init(Preferences* preferences);
    bool begin();
    bool begin(uint8_t gain_value);
    void set_gain(uint8_t gain_value = 128);
    
    // Power management
    void power_up();
    void power_down();
    
    // Tare operations
    bool tare();                          // Blocking tare
    void tareNoDelay();                   // Exact HX711_ADC method
    bool getTareStatus();                 // Exact HX711_ADC method
    
    // Legacy wrapper methods for compatibility
    bool start_nonblocking_tare() { tareNoDelay(); return true; }
    bool is_tare_in_progress() const { return doTare.load(); }
    
    // Calibration
    bool calibrate(float known_weight);
    void set_calibration_factor(float factor);
    void set_zero_offset(int32_t offset);
    
    // Core data acquisition and processing
    void update();
    bool is_settled(uint32_t window_ms = GRIND_SCALE_PRECISION_SETTLING_TIME_MS);
    
    // Non-blocking HX711 data acquisition (merged from HX711Core)
    bool data_waiting_async();
    bool update_async();
    
    // Unified settling methods with window_ms
    bool check_settling_complete(uint32_t window_ms, float* settled_weight_out = nullptr);
    void cancel_settling();
    
    // Load cell noise level diagnostic for UI display
    // Returns true if noise level is acceptable (shows "OK"), false if excessive (shows "Too High")
    // Uses sustained 3-second check to filter out brief motor/electrical interference
    // Same settling parameters as grind control (500ms window, 0.010g threshold)
    bool noise_level_diagnostic() const;
    
    // Raw ADC data access (for advanced filtering and diagnostics)
    int32_t get_raw_adc_instant() const;                    // Latest raw ADC reading
    int32_t get_raw_adc_smoothed(uint32_t window_ms) const; // Smoothed raw ADC over time window
    int32_t get_raw_adc_data() const;  // Direct hardware access
    
    // Primary weight readings using CircularBufferMath with single conversion point
    float get_instant_weight() const;                        // Latest single sample converted to weight
    float get_weight_low_latency() const;                    // 50ms window - for real-time control
    float get_display_weight();                              // 250ms + asymmetric filter - for UI
    float get_weight_high_latency() const;                   // 250ms window - for final measurements
    bool get_weight_delta(uint32_t window_ms, float* delta_out,
                          int* sample_count_out = nullptr,
                          uint32_t* span_ms_out = nullptr) const;
    float get_weight_range(uint32_t window_ms) const;
    bool weight_range_exceeds(uint32_t window_ms, float threshold_g) const;
    
    // Flow rate analysis using CircularBufferMath
    float get_flow_rate(uint32_t window_ms = 200) const;     // Flow rate calculation (default 200ms window)
    float get_flow_rate_95th_percentile(uint32_t window_ms = 200) const; // 95th percentile flow rate for dynamic pulse algorithm
    bool is_flow_rate_stable(uint32_t window_ms = 100) const; // Check if flow rate has stabilized
    
    // Settling methods - WARNING: These methods block execution!
    // settle_time_out receives the time taken; timed_out_out distinguishes a genuine settle
    // from the timeout fallback, which the settle time alone cannot do at the boundary.
    float get_motor_settled_weight(float* settle_time_out = nullptr,
                                   bool* timed_out_out = nullptr);        // Motor settling (300ms window) - for after motor vibrations
    float get_precision_settled_weight(float* settle_time_out = nullptr,
                                       bool* timed_out_out = nullptr);    // Precision settling (500ms window) - for tare/calibration/final measurements
    
    // Legacy method for custom settling
    float get_settled_weight(uint32_t window_ms, float* settle_time_out = nullptr,
                             bool* timed_out_out = nullptr);
    
    // Status and information methods
    int get_sample_count() const;                            // Returns filter sample count
    float get_calibration_factor();                          
    int32_t get_zero_offset() const { return tare_offset; }
    bool is_initialized();                                   
    bool data_ready();
    bool is_data_ready() const;
    
    // Calibration persistence
    void save_calibration();
    void save_calibration_weight(float weight);
    float get_saved_calibration_weight();
    void load_calibration();
    void clear_calibration_data();

    // Calibration flag (for diagnostics)
    bool is_calibrated() const;
    void set_calibrated(bool calibrated);
    
    // Saturation diagnostic: true if raw ADC is pegged at a rail (0x000000/0xFFFFFF)
    // for sustained consecutive samples - indicates load cell wiring/electrical fault
    bool is_signal_saturated() const { return signal_saturated_.load(); }

    // Age of the newest accepted conversion. UINT32_MAX until the first sample lands.
    uint32_t ms_since_last_sample() const;

    // Hardware fault reporting for diagnostics
    HardwareFault get_hardware_fault() const { return hardware_fault_.load(); }
    void set_hardware_fault(HardwareFault fault) { hardware_fault_.store(fault); }
    bool has_hardware_fault() const { return get_hardware_fault() != HardwareFault::NONE; }

    // Hardware validation and information
    bool validate_hardware();
    const char* get_adc_driver_name() const;
    bool supports_temperature_sensor() const;
    float get_temperature() const;  // Returns NaN if not supported
    uint32_t get_max_sample_rate() const;
    float get_detected_sample_rate_sps() const { return detected_sample_rate_sps_; }
    
    // WeightSamplingTask integration interface
    bool sample_and_feed_filter();                                   // Core 0 sampling method for WeightSamplingTask
    
    // Hardware access for WeightSamplingTask Core 0
    CircularBufferMath* get_raw_filter() { return &raw_filter; }     // Direct access to raw data math helper
    float get_saved_calibration_factor();                            // Get calibration factor from preferences
    void set_hardware_initialized() { data_available = true; }       // Mark hardware as ready
    
    // Diagnostic methods for noise analysis
    float get_standard_deviation_g(uint32_t window_ms = 500) const;     // Standard deviation in grams
    int32_t get_standard_deviation_adc(uint32_t window_ms = 500) const; // Standard deviation in raw ADC units

    // Full noise floor snapshot for the diagnostics UI. Combines raw statistics read straight off
    // the sample ring with display-path statistics from the noise monitor.
    LoadCellNoiseStats get_noise_stats() const;
    
#if SYS_ENABLE_REALTIME_HEARTBEAT
    // SPS performance monitoring
    void record_sample_timestamp();                                  // Record when a sample was taken (called by Core 0)
    float get_current_sps() const;                                   // Get samples per second over last 2 seconds
#endif

};
