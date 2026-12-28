// TEST_INCLUDE_DIRS: tools/tests/support/hx711
// Exercise the production bit-banged driver with a simulated DOUT/SCK bus.
#include "hardware/hx711_driver.cpp"
#include "hardware/WeightSensor.cpp"
#include "hardware/circular_buffer_math/circular_buffer_math.cpp"
#include "hardware/load_cell_noise_monitor.cpp"

#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <utility>

namespace {
unsigned long now_us = 1000;
uint32_t wire_data = 0;
unsigned int pulses = 0;
bool ready = true;
bool stuck_low = false;
bool interrupts_enabled = true;
int clock_level = LOW;

void frame(uint32_t data, bool broken = false, unsigned long interval_ms = 100) {
    wire_data = data;
    pulses = 0;
    ready = true;
    stuck_low = broken;
    now_us += interval_ms * 1000;
}

void test_relay_interference();
} // namespace

unsigned long millis() { return now_us / 1000; }
unsigned long micros() { return now_us; }
void delay(unsigned long ms) { now_us += ms * 1000; }
void delayMicroseconds(unsigned int us) { now_us += us; }
void pinMode(uint8_t, int) {}
void noInterrupts() { interrupts_enabled = false; }
void interrupts() { interrupts_enabled = true; }
void digitalWrite(uint8_t pin, int level) {
    assert(pin == HW_LOADCELL_SCK_PIN);
    if (clock_level == LOW && level == HIGH) ++pulses;
    clock_level = level;
}
int digitalRead(uint8_t pin) {
    assert(pin == HW_LOADCELL_DOUT_PIN);
    if (stuck_low) return LOW;
    if (!ready) return HIGH;
    if (pulses == 0) return LOW;
    if (pulses > 24) return HIGH;
    return (wire_data >> (24 - pulses)) & 1;
}

int main() {
    HX711Driver driver;
    constexpr int32_t tare_raw = 9524556;
    constexpr float calibration = 6757.51f;
    frame((tare_raw + 6758) ^ 0x800000);
    assert(driver.update_async());
    const int32_t last_good = driver.get_raw_data();
    assert(last_good == tare_raw + 6758);
    assert(pulses == 25);

    // An interrupted/disconnected bus can stay LOW throughout a read. The
    // old driver accepted that as 0x800000, producing about -168.1g after
    // tare. A real HX711 must raise DOUT after the 25th clock pulse.
    frame(0, true);
    const bool accepted = driver.update_async();
    const float weight = (driver.get_raw_data() - tare_raw) / calibration;
    std::printf("Stuck-low read: accepted=%d, weight=%.1fg\n", accepted, weight);
    std::fflush(stdout);
    assert(!accepted);
    assert(driver.get_raw_data() == last_good);
    assert(interrupts_enabled && clock_level == LOW);

    // Recover on the next valid frame without re-taring or changing gain.
    frame((tare_raw + 13515) ^ 0x800000);
    assert(driver.update_async());
    assert(driver.get_raw_data() == tare_raw + 13515);

    // Zero, -1 and saturation are real ADC codes. Do not reject them based
    // on their value; it is the bus handshake that distinguishes a fault.
    for (uint32_t data : {0U, 0xFFFFFFU, 0x800000U, 0x7FFFFFU}) {
        frame(data);
        assert(driver.update_async());
        assert(driver.get_raw_data() == static_cast<int32_t>(data ^ 0x800000));
    }

    for (uint8_t gain : {32, 64, 128}) {
        driver.set_gain(gain);
        frame(0x123456);
        assert(driver.update_async());
        assert(pulses == (gain == 32 ? 26U : gain == 64 ? 27U : 25U));
        assert(driver.get_current_gain() == gain);
    }

    const int32_t before_not_ready = driver.get_raw_data();
    frame(0);
    ready = false;
    assert(!driver.update_async());
    assert(pulses == 0);
    assert(driver.get_raw_data() == before_not_ready);

    // Exercise the actual sampling path across tare -> purge -> motor
    // restart. Rejecting a frame at the driver is insufficient if the
    // sampling task feeds the previous ADC value back as a fresh sample.
    WeightSensor sensor;
    sensor.init(nullptr);
    assert(sensor.ms_since_last_sample() == UINT32_MAX);
    sensor.set_calibration_factor(calibration);
    sensor.start_nonblocking_tare();
    for (int i = 0; i < 25; ++i) {
        frame(tare_raw ^ 0x800000);
        assert(sensor.sample_and_feed_filter());
    }
    assert(!sensor.is_tare_in_progress());
    assert(sensor.get_zero_offset() == tare_raw);
    assert(sensor.get_weight_low_latency() == 0.0f);
    for (int i = 0; i < 10; ++i) {
        frame((tare_raw + 8623) ^ 0x800000); // ~1.28g of purge grounds
        assert(sensor.sample_and_feed_filter());
    }
    const int samples_before_fault = sensor.get_sample_count();
    assert(sensor.ms_since_last_sample() == 0);
    for (int i = 0; i < 5; ++i) {
        frame(0, true);
        const bool fed = sensor.sample_and_feed_filter();
        std::printf("Broken frame fed to filter: %d\n", fed);
        std::fflush(stdout);
        assert(!fed);
        assert(sensor.get_sample_count() == samples_before_fault);
        assert(sensor.get_zero_offset() == tare_raw);
        assert(sensor.get_weight_low_latency() > 1.0f);
    }
    // Rejected frames age the last accepted sample; that age is what the grind
    // controller's stale-sample failsafe watches (GRIND_SCALE_STALE_SAMPLE_TIMEOUT_MS).
    assert(sensor.ms_since_last_sample() == 5 * 100);
    for (int i = 0; i < 10; ++i) {
        frame((tare_raw + 13515) ^ 0x800000); // valid grinding resumes at ~2g
        assert(sensor.sample_and_feed_filter());
    }
    assert(sensor.ms_since_last_sample() == 0);
    assert(std::fabs(sensor.get_weight_low_latency() - 2.0f) < 0.01f);
    // Real cup removal still reaches the controller's negative-weight cutoff.
    for (int i = 0; i < 10; ++i) {
        frame((tare_raw - 675751) ^ 0x800000);
        const bool fed = sensor.sample_and_feed_filter();
        assert(fed == (i > 0)); // the step itself waits one conversion to be confirmed
    }
    assert(sensor.get_weight_low_latency() < -99.0f);

    test_relay_interference();
}

namespace {
// Replays of grinds the relay corrupted, using the zero point and calibration they ran with.
// Values are signed ADC codes, as the HX711 puts them on the wire.
constexpr float kCalibration = 6757.51f;
constexpr int32_t kTareCode = 1343055; // cup and holder, ~198.75 g above ADC zero
constexpr unsigned long kResettleMs = 440;

int32_t code_at(float grams) { return kTareCode + static_cast<int32_t>(grams * kCalibration); }

bool feed(WeightSensor& sensor, int32_t code, unsigned long interval_ms = 100) {
    frame(static_cast<uint32_t>(code) & 0xFFFFFF, false, interval_ms);
    return sensor.sample_and_feed_filter();
}

void settle_at(WeightSensor& sensor, float grams) {
    for (int i = 0; i < 10; ++i) feed(sensor, code_at(grams));
    assert(std::fabs(sensor.get_weight_low_latency() - grams) < 0.01f);
    assert(sensor.is_settled(200) && sensor.is_settled(500));
}

void prepare(WeightSensor& sensor, float calibration = kCalibration) {
    sensor.init(nullptr);
    sensor.set_calibration_factor(calibration);
    sensor.set_zero_offset(kTareCode + 0x800000);
}

// Feeds corrupted frames, then the true weight, and checks nothing false was published.
void expect_ridden_out(std::initializer_list<std::pair<int32_t, unsigned long>> bad_frames) {
    WeightSensor sensor;
    prepare(sensor);
    settle_at(sensor, 17.64f);

    for (const auto& bad : bad_frames) {
        assert(!feed(sensor, bad.first, bad.second));
        assert(std::fabs(sensor.get_weight_low_latency() - 17.64f) < 0.01f);
    }
    now_us += (kResettleMs - 20) * 1000; // just before the chip speaks again
    assert(sensor.ms_since_last_sample() < GRIND_SCALE_STALE_SAMPLE_TIMEOUT_MS);
    assert(!sensor.is_settled(200) && !sensor.is_settled(500));

    // The pulse's grounds landed meanwhile. One fresh sample is not yet a settled scale.
    assert(feed(sensor, code_at(17.94f), 20));
    assert(std::fabs(sensor.get_weight_low_latency() - 17.94f) < 0.01f);
    assert(!sensor.is_settled(200) && !sensor.is_settled(500));
    settle_at(sensor, 17.94f);
}

void test_relay_interference() {
    const int32_t half_gain = code_at(17.94f) / 2;     // 27 pulses: channel A, gain 64
    const int32_t double_code = code_at(17.94f) * 2;   // a stray pulse shifted the frame
    const int32_t channel_b = 17000;                   // 26 pulses: unconnected channel
    const int32_t all_ones = -1;                       // clocked while still converting

    // The half-gain replay has to reproduce the -90 g seen on the device.
    assert(std::fabs((half_gain - kTareCode) / kCalibration + 90.4f) < 0.2f);

    expect_ridden_out({{half_gain, kResettleMs}});
    expect_ridden_out({{double_code, 100}, {channel_b, kResettleMs}});
    // Within 20 g of each other: only the settling gap stops them confirming one another.
    expect_ridden_out({{all_ones, 100}, {channel_b, kResettleMs}});

    // A cup lifted mid-grind still reaches the negative-weight failsafe, one sample later.
    for (float calibration : {kCalibration, -kCalibration}) {
        WeightSensor sensor;
        prepare(sensor, calibration);
        for (int i = 0; i < 10; ++i) feed(sensor, code_at(17.64f));
        const int32_t lifted = kTareCode - static_cast<int32_t>(180 * kCalibration);
        assert(!feed(sensor, lifted));
        assert(feed(sensor, lifted));
        assert(std::fabs(sensor.get_instant_weight()) > 179.0f);
    }

    // A cup lifted while the chip was re-settling is confirmed by the conversion after it.
    WeightSensor sensor;
    prepare(sensor);
    settle_at(sensor, 17.64f);
    assert(!feed(sensor, half_gain, kResettleMs));
    assert(!feed(sensor, kTareCode - 1200000, kResettleMs));
    assert(feed(sensor, kTareCode - 1200000));

    // A silent ADC never counts as settled, however long it stays quiet.
    settle_at(sensor, 0.0f - 1200000 / kCalibration);
    now_us += 60000000;
    assert(!sensor.is_settled(200) && !sensor.is_settled(500));
}
} // namespace
