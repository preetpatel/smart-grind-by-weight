#include "circular_buffer_math.h"
#include "percentile_index.h"
#include "timestamp_window.h"
#include "../../config/constants.h"
#include <math.h>
#include <algorithm>

CircularBufferMath::CircularBufferMath() {
    write_index = 0;
    samples_count = 0;
    display_filtered_raw = 0;
    display_filter_initialized = false;
    flow_stable_since_ms = 0;
    flow_stability_initialized = false;
    
    // Initialize buffer
    for (uint16_t i = 0; i < MAX_BUFFER_SIZE; i++) {
        circular_buffer[i].raw_value = 0;
        circular_buffer[i].timestamp_ms = 0;
    }
}

void CircularBufferMath::add_sample(int32_t raw_adc_value, uint32_t timestamp_ms) {
    // Raw ADC values should be valid 24-bit signed integers
    // We don't validate range here as different ADCs have different ranges
    
    // Add raw value directly to circular buffer (no IIR filtering)
    circular_buffer[write_index].raw_value = raw_adc_value;
    circular_buffer[write_index].timestamp_ms = timestamp_ms;
    
    // Advance write index (circular)
    write_index = (write_index + 1) % MAX_BUFFER_SIZE;
    
    // Track sample count (up to buffer size)
    if (samples_count < MAX_BUFFER_SIZE) {
        samples_count++;
    }
}

int32_t CircularBufferMath::get_instant_raw() const {
    if (samples_count == 0) return 0;
    
    // Return most recent sample
    return get_latest_sample();
}

int32_t CircularBufferMath::get_latest_sample() const {
    if (samples_count == 0) return 0;
    
    // Most recent sample is at (write_index - 1) % MAX_BUFFER_SIZE
    uint16_t latest_index = (write_index - 1 + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
    return circular_buffer[latest_index].raw_value;
}

// Unified smoothing method with outlier rejection on raw data
int32_t CircularBufferMath::get_smoothed_raw(uint32_t window_ms) const {
    if (samples_count == 0) return 0;
    
    // Calculate max samples needed for this window
    int max_samples = calculate_max_samples_for_window(window_ms);

    // Get samples within time window
    int32_t samples[WINDOW_SAMPLE_CAPACITY];
    int actual_samples = get_samples_in_window(window_ms, samples, max_samples);

    if (actual_samples == 0) {
        return get_latest_sample(); // Fallback to latest sample
    }
    
    // Apply outlier rejection and return smoothed result
    return apply_outlier_rejection(samples, actual_samples);
}

int CircularBufferMath::get_samples_in_window(uint32_t window_ms, int32_t* samples_out, int capacity) const {
    if (samples_count == 0 || capacity <= 0) return 0;

    uint32_t current_time = millis();
    int collected_samples = 0;

    // Walk backwards from most recent sample. Bounded by the caller's capacity as well as the
    // sample count: capacity is derived from an assumed sample rate, and the ADC can feed the
    // buffer faster than that (miswired cell, wrong RATE strap), which would otherwise write
    // past the end of the caller's array.
    for (int i = 0; i < samples_count && collected_samples < capacity; i++) {
        uint16_t index = (write_index - 1 - i + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;

        // Check if sample is within time window
        if (TimestampWindow::contains(
                current_time, circular_buffer[index].timestamp_ms, window_ms)) {
            samples_out[collected_samples] = circular_buffer[index].raw_value;
            collected_samples++;
        } else {
            break; // Samples are time-ordered, so we can stop here
        }
    }
    
    return collected_samples;
}

int32_t CircularBufferMath::apply_outlier_rejection(const int32_t* samples, int count) const {
    if (count == 0) return 0;
    if (count == 1) return samples[0];
    if (count == 2) return (samples[0] + samples[1]) / 2;
    if (count > WINDOW_SAMPLE_CAPACITY) count = WINDOW_SAMPLE_CAPACITY;

    // Decide how many to reject from each side
    int reject_each_side = 1; // (HW_LOADCELL_SAMPLE_RATE_SPS == 80) ? 8 : 1;

    // Copy and sort
    int32_t sorted_samples[WINDOW_SAMPLE_CAPACITY];
    memcpy(sorted_samples, samples, count * sizeof(int32_t));
    std::sort(sorted_samples, sorted_samples + count);

    // Not enough samples left -> fallback to median
    if (count <= 2 * reject_each_side) {
        return sorted_samples[count / 2];
    }

    // Average trimmed values
    int samples_to_average = count - 2 * reject_each_side;
    int64_t sum = 0;
    for (int i = reject_each_side; i < count - reject_each_side; i++) {
        sum += sorted_samples[i];
    }

    return static_cast<int32_t>(sum / samples_to_average);
}

int CircularBufferMath::calculate_max_samples_for_window(uint32_t window_ms) const {
    // Estimate max samples
    int estimated_samples = (window_ms * HW_LOADCELL_SAMPLE_RATE_SPS) / 1000 + 10; // +10 for safety margin
    
    // Cap at reasonable limits
    if (estimated_samples > (int)samples_count) {
        estimated_samples = samples_count;
    }
    // Never ask for more than the fixed scratch arrays the windowed helpers declare
    if (estimated_samples > WINDOW_SAMPLE_CAPACITY) {
        estimated_samples = WINDOW_SAMPLE_CAPACITY;
    }

    return estimated_samples;
}

int32_t CircularBufferMath::get_raw_low_latency() const {
    return get_smoothed_raw(100); // 100ms window for real-time control
}

int32_t CircularBufferMath::get_display_raw() {
    // Asymmetric display filter on raw values (fast up, slow down)
    // The window is shared with LoadCellNoiseMonitor so the reported noise figures describe the
    // series the display is actually built from.
    int32_t current_raw = get_smoothed_raw(SYS_DISPLAY_FILTER_WINDOW_MS);
    
    if (!display_filter_initialized) {
        display_filtered_raw = current_raw;
        display_filter_initialized = true;
        return display_filtered_raw;
    }
    
    // Apply asymmetric filter (fast up, slow down) - adapted for raw values
    // Use deadband equivalent to ~0.01g in raw units (approximate)
    int32_t raw_deadband = 100; // This should be configurable based on calibration
    
    if (abs(current_raw - display_filtered_raw) < raw_deadband) {
        return display_filtered_raw; // No change within deadband
    }
    
    if (current_raw > display_filtered_raw) {
        // Fast response for increases
        display_filtered_raw = current_raw;
    } else {
        // Slow response for decreases
        float alpha = SYS_DISPLAY_FILTER_ALPHA_DOWN; // From constants.h
        display_filtered_raw = (int32_t)(alpha * current_raw + (1.0f - alpha) * display_filtered_raw);
    }
    
    return display_filtered_raw;
}

int32_t CircularBufferMath::get_raw_high_latency() const {
    return get_smoothed_raw(300); // 300ms window for final measurements
}

uint32_t CircularBufferMath::get_buffer_time_span_ms() const {
    if (samples_count < 2) return 0;
    
    // Time span from oldest to newest sample
    uint16_t oldest_index = (samples_count < MAX_BUFFER_SIZE) ? 0 : write_index;
    uint16_t newest_index = (write_index - 1 + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
    
    return circular_buffer[newest_index].timestamp_ms - circular_buffer[oldest_index].timestamp_ms;
}

bool CircularBufferMath::get_window_delta(uint32_t window_ms, int32_t* delta_out,
                                          uint32_t* span_ms_out, int* samples_out) const {
    if (!delta_out || samples_count < 2) {
        if (delta_out) {
            *delta_out = 0;
        }
        if (span_ms_out) {
            *span_ms_out = 0;
        }
        if (samples_out) {
            *samples_out = 0;
        }
        return false;
    }

    uint32_t current_time = millis();
    int collected = 0;
    int32_t newest_raw = 0;
    int32_t oldest_raw = 0;
    uint32_t newest_ts = 0;
    uint32_t oldest_ts = 0;

    for (int i = 0; i < samples_count; ++i) {
        uint16_t index = (write_index - 1 - i + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
        const AdcSample& sample = circular_buffer[index];

        if (!TimestampWindow::contains(current_time, sample.timestamp_ms, window_ms)) {
            break;
        }

        if (collected == 0) {
            newest_raw = sample.raw_value;
            newest_ts = sample.timestamp_ms;
        }

        oldest_raw = sample.raw_value;
        oldest_ts = sample.timestamp_ms;
        ++collected;
    }

    if (samples_out) {
        *samples_out = collected;
    }

    if (collected < 2) {
        *delta_out = 0;
        if (span_ms_out) {
            *span_ms_out = 0;
        }
        return false;
    }

    *delta_out = newest_raw - oldest_raw;

    if (span_ms_out) {
        if (newest_ts >= oldest_ts) {
            *span_ms_out = newest_ts - oldest_ts;
        } else {
            *span_ms_out = (UINT32_MAX - oldest_ts) + newest_ts + 1;
        }
    }

    return true;
}

int CircularBufferMath::min_samples_to_settle(uint32_t window_ms) {
    const int expected_samples = (window_ms * HW_LOADCELL_SAMPLE_RATE_SPS) / 1000;
    return std::max(2, (expected_samples + 1) / 2);
}

bool CircularBufferMath::is_settled(uint32_t window_ms, int32_t threshold_raw_units) const {
    int32_t window_samples[WINDOW_SAMPLE_CAPACITY];
    const int window_count = get_samples_in_window(window_ms, window_samples,
                                                   calculate_max_samples_for_window(window_ms));

    // An empty or single-sample window has zero deviation, which would read as perfectly
    // settled while the HX711 is silent and let a pulse be sized from a stale weight.
    const bool enough_samples = window_count >= min_samples_to_settle(window_ms);
    const float std_dev = calculate_standard_deviation(window_samples, window_count);
    const bool settled = enough_samples && std_dev <= threshold_raw_units;
    
    // Debug output every 1s during settling checks
    static uint32_t last_debug_time = 0;
    if (millis() - last_debug_time > 1000) {
        if (window_count > 0) {
            // Format raw samples on one line (limit to first 10 samples to avoid spam)
            char sample_str[256] = {0};
            int offset = 0;
            int samples_to_show = std::min(window_count, 10);
            for (int i = 0; i < samples_to_show; i++) {
                offset += snprintf(sample_str + offset, sizeof(sample_str) - offset, 
                                 "%ld%s", (long)window_samples[i], (i < samples_to_show - 1) ? "," : "");
            }
            if (window_count > 10) {
                offset += snprintf(sample_str + offset, sizeof(sample_str) - offset, "...");
            }
            
            LOG_LOADCELL_DEBUG("[SETTLING] Window:%lums Samples:%d Raw:[%s] StdDev:%.2f Threshold:%ld Settled:%s\n",
                             window_ms, window_count, sample_str, std_dev, (long)threshold_raw_units,
                             settled ? "YES" : "NO");
        }
        last_debug_time = millis();
    }
    
    return settled;
}

float CircularBufferMath::get_settling_confidence(uint32_t window_ms) const {
    // Calculate confidence based on standard deviation
    float std_dev = get_standard_deviation_raw(window_ms);
    
    // Confidence inversely related to standard deviation
    // This is a heuristic - may need tuning based on ADC characteristics
    float max_expected_std = 1000.0f; // Raw units
    float confidence = 1.0f - (std_dev / max_expected_std);
    
    return std::max(0.0f, std::min(1.0f, confidence));
}

float CircularBufferMath::get_standard_deviation_raw(uint32_t window_ms) const {
    // Calculate max samples needed
    int max_samples = calculate_max_samples_for_window(window_ms);
    if (max_samples == 0) return 0.0f;

    // Get samples within time window
    int32_t samples[WINDOW_SAMPLE_CAPACITY];
    int actual_samples = get_samples_in_window(window_ms, samples, max_samples);

    return calculate_standard_deviation(samples, actual_samples);
}

float CircularBufferMath::calculate_standard_deviation(const int32_t* samples, int count) const {
    if (count <= 1) return 0.0f;
    
    // Calculate mean
    int64_t sum = 0;
    for (int i = 0; i < count; i++) {
        sum += samples[i];
    }
    float mean = (float)sum / count;
    
    // Calculate variance
    float variance_sum = 0.0f;
    for (int i = 0; i < count; i++) {
        float diff = samples[i] - mean;
        variance_sum += diff * diff;
    }
    
    float variance = variance_sum / (count - 1);
    return sqrt(variance);
}

float CircularBufferMath::get_raw_flow_rate(uint32_t window_ms) const {
    // Calculate max samples needed
    int max_samples = calculate_max_samples_for_window(window_ms);
    if (max_samples < 2) return 0.0f;
    
    // Temporary arrays
    int32_t samples[WINDOW_SAMPLE_CAPACITY];
    uint32_t timestamps[WINDOW_SAMPLE_CAPACITY];

    // Get samples and timestamps within window
    int collected = 0;
    uint32_t current_time = millis();
    
    for (int i = 0; i < (int)samples_count && collected < max_samples; i++) {
        uint16_t index = (write_index - 1 - i + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
        
        if (TimestampWindow::contains(
                current_time, circular_buffer[index].timestamp_ms, window_ms)) {
            samples[collected] = circular_buffer[index].raw_value;
            timestamps[collected] = circular_buffer[index].timestamp_ms;
            collected++;
        } else {
            break;
        }
    }
    
    if (collected < 2) return 0.0f;
    
    // Simple linear regression for flow rate
    int32_t raw_change = samples[0] - samples[collected - 1]; // Most recent - oldest
    uint32_t time_change = timestamps[0] - timestamps[collected - 1];
    
    if (time_change == 0) return 0.0f;
    
    // Return raw units per second
    return (float)raw_change * 1000.0f / time_change;
}

float CircularBufferMath::get_raw_flow_rate_percentile(
    uint32_t window_ms,
    float percentile,
    bool reverse_order) const {
    // Define parameters for the sub-window analysis
    const uint32_t MIN_SAMPLES_FOR_PERCENTILE = 10;
    const uint32_t SUB_WINDOW_MS = 300;
    const uint32_t STEP_MS = 100;
    const int MIN_SUB_WINDOWS = 4;
    const int MAX_SUB_WINDOWS = 32;
    const int MIN_SAMPLES_PER_SUB_WINDOW = 3;

    if (samples_count < MIN_SAMPLES_FOR_PERCENTILE) {
        return get_raw_flow_rate(window_ms); // Fallback for insufficient data
    }

    // Ensure the window is large enough to contain a minimum number of samples
    uint32_t min_window_for_samples = (MIN_SAMPLES_FOR_PERCENTILE * 1000) / HW_LOADCELL_SAMPLE_RATE_SPS;
    uint32_t effective_window_ms = std::max(window_ms, min_window_for_samples);

    // 1. Collect all relevant samples and timestamps in one go.
    int max_samples = calculate_max_samples_for_window(effective_window_ms);
    if (max_samples < MIN_SAMPLES_FOR_PERCENTILE) {
        return get_raw_flow_rate(effective_window_ms);
    }

    int32_t sample_values[WINDOW_SAMPLE_CAPACITY];
    uint32_t sample_times[WINDOW_SAMPLE_CAPACITY];
    int collected_samples = 0;
    uint32_t current_time = millis();

    for (int i = 0; i < (int)samples_count && collected_samples < max_samples; ++i) {
        uint16_t index = (write_index - 1 - i + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;
        if (TimestampWindow::contains(
                current_time,
                circular_buffer[index].timestamp_ms,
                effective_window_ms)) {
            // Samples are collected from newest to oldest
            sample_values[collected_samples] = circular_buffer[index].raw_value;
            sample_times[collected_samples] = circular_buffer[index].timestamp_ms;
            collected_samples++;
        } else {
            break; // Samples are time-ordered
        }
    }

    if (collected_samples < MIN_SAMPLES_FOR_PERCENTILE) {
        return get_raw_flow_rate(effective_window_ms);
    }

    // 2. Calculate the number of sub-windows to score (bounded by MAX_SUB_WINDOWS).
    int num_sub_windows = (effective_window_ms > SUB_WINDOW_MS) ? 1 + (effective_window_ms - SUB_WINDOW_MS) / STEP_MS : 1;
    num_sub_windows = std::max(MIN_SUB_WINDOWS, std::min(MAX_SUB_WINDOWS, num_sub_windows));
    float flow_rates[MAX_SUB_WINDOWS];
    int valid_flow_rates_count = 0;

    // 3. Iterate through sub-windows and calculate flow rate for each.
    for (int i = 0; i < num_sub_windows; ++i) {
        uint32_t sub_window_end_age_ms = i * STEP_MS;
        uint32_t sub_window_start_age_ms = sub_window_end_age_ms + SUB_WINDOW_MS;

        // Find the newest and oldest samples within this sub-window from our collected arrays
        int newest_idx = -1, oldest_idx = -1;
        for (int j = 0; j < collected_samples; ++j) {
            const uint32_t sample_age_ms =
                TimestampWindow::age(current_time, sample_times[j]);
            if (sample_age_ms >= sub_window_end_age_ms) {
                if (newest_idx == -1) newest_idx = j;
                if (sample_age_ms <= sub_window_start_age_ms) {
                    oldest_idx = j;
                } else {
                    break; // Past the start of the sub-window
                }
            }
        }

        if (newest_idx != -1 && oldest_idx != -1 && (oldest_idx - newest_idx + 1) >= MIN_SAMPLES_PER_SUB_WINDOW) {
            uint32_t time_delta = sample_times[newest_idx] - sample_times[oldest_idx];
            if (time_delta > 0) {
                int32_t raw_delta = sample_values[newest_idx] - sample_values[oldest_idx];
                flow_rates[valid_flow_rates_count++] = (float)raw_delta * 1000.0f / time_delta;
            }
        }
    }

    // 4. Select the requested percentile from the collected flow rates. When
    // calibration is negative, raw and calibrated rates have opposite order.
    if (valid_flow_rates_count >= MIN_SAMPLES_PER_SUB_WINDOW) {
        std::sort(flow_rates, flow_rates + valid_flow_rates_count);
        const size_t percentile_index = PercentileIndex::select(
            static_cast<size_t>(valid_flow_rates_count),
            percentile,
            reverse_order);
        return flow_rates[percentile_index];
    }

    // Fallback if we couldn't get enough valid sub-window rates
    return get_raw_flow_rate(effective_window_ms);
}

float CircularBufferMath::get_raw_flow_rate_95th_percentile(uint32_t window_ms) const {
    return get_raw_flow_rate_percentile(window_ms, 0.95f);
}

bool CircularBufferMath::raw_flowrate_is_stable(uint32_t window_ms) const {
    // Simple stability check - compare recent flow rates
    float current_flow = get_raw_flow_rate(window_ms);
    float recent_flow = get_raw_flow_rate(window_ms / 2); // Half window
    
    // Consider stable if flow rates are within 10% of each other
    float threshold = abs(current_flow) * 0.1f;
    return abs(current_flow - recent_flow) <= threshold;
}

// Walks the ring buffer directly rather than copying the window into a scratch array. These are
// the only queries used with a multi-minute window (the screen auto-dim activity check runs one
// of each every UI frame with USER_SCREEN_AUTO_DIM_TIMEOUT_MS), so a scratch array here would
// scale with the whole 1024-sample buffer and put 4KB on the caller's stack every frame.
bool CircularBufferMath::get_window_min_max(uint32_t window_ms, int32_t* min_out, int32_t* max_out) const {
    if (samples_count == 0) return false;

    const uint32_t current_time = millis();
    bool found = false;
    int32_t min_val = 0;
    int32_t max_val = 0;

    for (int i = 0; i < samples_count; i++) {
        uint16_t index = (write_index - 1 - i + MAX_BUFFER_SIZE) % MAX_BUFFER_SIZE;

        if (!TimestampWindow::contains(
                current_time, circular_buffer[index].timestamp_ms, window_ms)) {
            break; // Samples are time-ordered, so we can stop here
        }

        int32_t value = circular_buffer[index].raw_value;
        if (!found) {
            min_val = value;
            max_val = value;
            found = true;
        } else if (value < min_val) {
            min_val = value;
        } else if (value > max_val) {
            max_val = value;
        }
    }

    if (!found) return false;

    if (min_out) *min_out = min_val;
    if (max_out) *max_out = max_val;
    return true;
}

int32_t CircularBufferMath::get_min_raw(uint32_t window_ms) const {
    int32_t min_val = 0;
    get_window_min_max(window_ms, &min_val, nullptr);
    return min_val;
}

int32_t CircularBufferMath::get_max_raw(uint32_t window_ms) const {
    int32_t max_val = 0;
    get_window_min_max(window_ms, nullptr, &max_val);
    return max_val;
}

void CircularBufferMath::reset_display_filter() {
    display_filter_initialized = false;
    display_filtered_raw = 0;
}

void CircularBufferMath::clear_all_samples() {
    write_index = 0;
    samples_count = 0;
    display_filter_initialized = false;
    flow_stability_initialized = false;
    
    // Clear buffer
    for (uint16_t i = 0; i < MAX_BUFFER_SIZE; i++) {
        circular_buffer[i].raw_value = 0;
        circular_buffer[i].timestamp_ms = 0;
    }
}
