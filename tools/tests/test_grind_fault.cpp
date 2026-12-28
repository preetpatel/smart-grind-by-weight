// Host regression tests for the fault and result wording
// (src/controllers/grind_fault.h). These strings replaced codes like
// "Err: neg wt", so they have to stay readable, fit the FaultScreen buffer and
// never contradict the number shown next to them.

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "controllers/grind_fault.h"

static int failures = 0;

#define CHECK(cond, msg)                                            \
    do {                                                            \
        if (!(cond)) {                                              \
            std::printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); \
            failures++;                                             \
        }                                                           \
    } while (0)

static const GrindFault kAll[] = {GrindFault::WEIGHT_LOST, GrindFault::SCALE_SILENT,
                                  GrindFault::NO_COFFEE, GrindFault::TOOK_TOO_LONG,
                                  GrindFault::PULSE_FAILED, GrindFault::UNKNOWN};

static void test_every_fault_has_printable_words() {
    for (GrindFault fault : kAll) {
        char detail[128];
        format_grind_fault_detail(detail, sizeof(detail), fault, 1000.0f);
        CHECK(std::strlen(detail) < sizeof(detail) - 1, "detail is not truncated");
        CHECK(std::strlen(grind_fault_title(fault)) > 0, "title is present");
        CHECK(std::strstr(grind_fault_title(fault), "Err") == nullptr, "title is not a code");
        for (const char* text : {grind_fault_title(fault), (const char*)detail}) {
            for (const char* c = text; *c; c++) {
                CHECK(*c == '\n' || (*c >= 0x20 && *c < 0x7F), "only glyphs the montserrat fonts carry");
            }
        }
    }
}

static void test_detail_quotes_what_landed() {
    char detail[128];
    format_grind_fault_detail(detail, sizeof(detail), GrindFault::WEIGHT_LOST, 7.42f);
    CHECK(std::strcmp(detail, "Stopped at 7.4 g.\nEmpty the cup before you start again.") == 0,
          "the landed weight leads the detail");
    format_grind_fault_detail(detail, sizeof(detail), GrindFault::WEIGHT_LOST, 0.0f);
    CHECK(std::strcmp(detail, "Empty the cup before you start again.") == 0,
          "nothing landed quotes no amount");
}

static void test_result_agrees_with_the_display() {
    char text[24];
    format_grind_result(text, sizeof(text), 18.03f, 18.0f);
    CHECK(std::strcmp(text, "On target") == 0, "18.03 shows as 18.0, so it is on target");
    format_grind_result(text, sizeof(text), 17.8f, 18.0f);
    CHECK(std::strcmp(text, "0.2 g short") == 0, "undershoot");
    format_grind_result(text, sizeof(text), 18.2f, 18.0f);
    CHECK(std::strcmp(text, "0.2 g over") == 0, "overshoot");
    // 17.94 displays as 17.9 against 18.0.
    format_grind_result(text, sizeof(text), 17.94f, 18.0f);
    CHECK(std::strcmp(text, "0.1 g short") == 0, "judged at the displayed tenth");
}

int main() {
    test_every_fault_has_printable_words();
    test_detail_quotes_what_landed();
    test_result_agrees_with_the_display();

    if (failures) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("All grind fault tests passed\n");
    return 0;
}
