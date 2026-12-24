// cl /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE tests\middle_button_wake.cpp
#include "../src/input_wake.h"
#include <cstdio>
#include <cstdlib>

// These checks must remain active in the repository's Release configuration
// (/DNDEBUG). assert(...) would silently remove every test below.
namespace {
bool CheckImpl(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expression);
    }
    return condition;
}
}
#define CHECK(condition) \
    (CheckImpl(static_cast<bool>(condition), #condition, __FILE__, __LINE__) || (std::exit(1), false))

using fc::ExtendMiddleCursorPollDeadline;
using fc::IsMiddleButtonEvent;
using fc::MiddleCursorFollowUpDelayMs;

int main() {
    CHECK(IsMiddleButtonEvent(RI_MOUSE_MIDDLE_BUTTON_DOWN));
    CHECK(IsMiddleButtonEvent(RI_MOUSE_MIDDLE_BUTTON_UP));
    CHECK(IsMiddleButtonEvent(RI_MOUSE_MIDDLE_BUTTON_DOWN | RI_MOUSE_MIDDLE_BUTTON_UP));
    constexpr USHORT nonMiddleFlags[] = {
        RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP,
        RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP,
        RI_MOUSE_WHEEL, RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_5_UP,
    };
    CHECK(!IsMiddleButtonEvent(0));
    for (USHORT flags : nonMiddleFlags) {
        CHECK(!IsMiddleButtonEvent(flags));
    }

    constexpr ULONGLONG now = 1000;
    const ULONGLONG first = ExtendMiddleCursorPollDeadline(0, now);
    CHECK(first == now + fc::kMiddleCursorPollWindowMs);
    // A repeated edge extends a live window, and cannot shorten a newer one.
    CHECK(ExtendMiddleCursorPollDeadline(first, now + 40) == first + 40);
    CHECK(ExtendMiddleCursorPollDeadline(first, now + 10) == first + 10);
    CHECK(ExtendMiddleCursorPollDeadline(first, now - 10) == first);
    CHECK(ExtendMiddleCursorPollDeadline(first, now + 1000) == now + 1000 + fc::kMiddleCursorPollWindowMs);

    CHECK(MiddleCursorFollowUpDelayMs(now, 0) == 0);
    CHECK(MiddleCursorFollowUpDelayMs(first, first) == 0);
    CHECK(MiddleCursorFollowUpDelayMs(first + 1, first) == 0);
    CHECK(MiddleCursorFollowUpDelayMs(now, first) == fc::kMiddleCursorPollIntervalMs);
    CHECK(MiddleCursorFollowUpDelayMs(first - 3, first) == 3);
    CHECK(MiddleCursorFollowUpDelayMs(first - 100, first) == fc::kMiddleCursorPollIntervalMs);

    // A short, dense burst of middle-button edges extends the poll window
    // but it always drains to zero; an unrelated button cannot keep it alive.
    ULONGLONG until = 0;
    for (int edge = 0; edge < 32; ++edge) {
        until = ExtendMiddleCursorPollDeadline(until, now + static_cast<ULONGLONG>(edge) * 7);
    }
    CHECK(until == now + 31 * 7 + fc::kMiddleCursorPollWindowMs);
    CHECK(MiddleCursorFollowUpDelayMs(until, until) == 0);
    CHECK(ExtendMiddleCursorPollDeadline(until, until + 1) == until + 1 + fc::kMiddleCursorPollWindowMs);

    std::puts("middle-button input edges and bounded follow-up polling passed");
    return 0;
}
