#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * Why a grind stopped before it finished, and the words for it.
 *
 * Header-only and free of LVGL/Arduino so the wording is host-tested
 * (tools/tests/test_grind_fault.cpp). Every string has to fit the 248px text
 * column of FaultScreen and use only glyphs in the built-in montserrat fonts.
 */
enum class GrindFault : uint8_t {
    NONE,
    WEIGHT_LOST,        // Reading fell below zero: cup lifted, or relay noise
    SCALE_SILENT,       // Load cell stopped delivering samples
    NO_COFFEE,          // Grind ran to the end and nothing landed
    TOOK_TOO_LONG,      // GRIND_TIMEOUT_SEC elapsed
    PULSE_FAILED,       // Motor pulse could not be started
    UNKNOWN
};

inline const char* grind_fault_name(GrindFault fault) {
    switch (fault) {
        case GrindFault::NONE:          return "none";
        case GrindFault::WEIGHT_LOST:   return "weight lost";
        case GrindFault::SCALE_SILENT:  return "scale silent";
        case GrindFault::NO_COFFEE:     return "no coffee";
        case GrindFault::TOOK_TOO_LONG: return "took too long";
        case GrindFault::PULSE_FAILED:  return "pulse failed";
        default:                        return "unknown";
    }
}

inline const char* grind_fault_title(GrindFault fault) {
    switch (fault) {
        // Deliberately not "cup lifted": relay noise produces the same reading.
        case GrindFault::WEIGHT_LOST:   return "Lost the cup's weight";
        case GrindFault::SCALE_SILENT:  return "Scale stopped responding";
        case GrindFault::NO_COFFEE:     return "No coffee came out";
        case GrindFault::TOOK_TOO_LONG: return "Grind took too long";
        case GrindFault::PULSE_FAILED:  return "Motor pulse failed";
        default:                        return "Grind stopped";
    }
}

/**
 * What to do next, led by how much is already in the cup. The next grind tares
 * the cup with whatever is in it, so anything left there ends up on top of a
 * full dose - hence "empty the cup".
 */
inline void format_grind_fault_detail(char* out, size_t len, GrindFault fault, float landed_g) {
    if (!out || len == 0) return;

    if (fault == GrindFault::NO_COFFEE) {
        snprintf(out, len, "Check the hopper and the chute.");
        return;
    }

    const char* action = "Empty the cup before you start again.";
    if (fault == GrindFault::SCALE_SILENT) {
        action = "Empty the cup and try again. If it repeats, check the scale wiring.";
    } else if (fault == GrindFault::TOOK_TOO_LONG) {
        action = "Check the hopper, and empty the cup before you start again.";
    }

    // Below a tenth there is no amount worth quoting. The amount gets its own
    // line, short enough not to wrap: LVGL breaks after a full stop, so a
    // wrapped "17.4" splits at the decimal point.
    if (landed_g >= 0.1f) {
        snprintf(out, len, "Stopped at %.1f g.\n%s", landed_g, action);
    } else {
        snprintf(out, len, "%s", action);
    }
}

/**
 * The finished grind against its target, compared at the tenth the display
 * shows so the words never contradict the number beside them.
 */
inline void format_grind_result(char* out, size_t len, float final_g, float target_g) {
    if (!out || len == 0) return;
    const long diff_dg = lroundf(final_g * 10.0f) - lroundf(target_g * 10.0f);
    if (diff_dg == 0) {
        snprintf(out, len, "On target");
    } else {
        snprintf(out, len, "%.1f g %s", labs(diff_dg) / 10.0, diff_dg < 0 ? "short" : "over");
    }
}
