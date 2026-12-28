#pragma once

#include <stdint.h>

/**
 * Holds back a sudden large jump in the raw ADC reading until the next conversion agrees.
 *
 * The motor relay can couple extra clock pulses into the HX711's SCK line. The chip counts
 * pulses to pick its gain and channel, so it goes quiet for its 400 ms settling time and then
 * delivers a well-formed frame converted at the wrong gain: half the true code, or channel B's
 * near-zero one. With a cup tared, either lands far below zero.
 *
 * Reading such a frame restores the normal gain, which costs another settling period. So a
 * wrong-gain frame is never followed by a conversion on the normal cadence, while a real step
 * (a cup placed or lifted) always is. That is what a confirmation requires.
 *
 * Not thread-safe: owned by the Core 0 sampling task.
 */
class StepChangeGate {
public:
    void reset() {
        has_accepted_ = false;
        is_holding_ = false;
    }

    // Call once per conversion read from the ADC. Returns true if the sample may be published.
    bool accept(int32_t raw, uint32_t now_ms, int32_t max_step_raw, uint32_t max_gap_ms) {
        const bool on_cadence = is_holding_ && (now_ms - held_at_ms_) <= max_gap_ms;
        const bool plausible = !has_accepted_ || within(raw, accepted_raw_, max_step_raw);
        const bool confirmed = on_cadence && within(raw, held_raw_, max_step_raw);

        if (plausible || confirmed) {
            accepted_raw_ = raw;
            has_accepted_ = true;
            is_holding_ = false;
            return true;
        }

        held_raw_ = raw;
        held_at_ms_ = now_ms;
        is_holding_ = true;
        return false;
    }

private:
    static bool within(int32_t a, int32_t b, int32_t max_step_raw) {
        const int32_t delta = a - b;  // 24-bit codes, cannot overflow
        return (delta < 0 ? -delta : delta) <= max_step_raw;
    }

    int32_t accepted_raw_ = 0;
    int32_t held_raw_ = 0;
    uint32_t held_at_ms_ = 0;
    bool has_accepted_ = false;
    bool is_holding_ = false;
};
