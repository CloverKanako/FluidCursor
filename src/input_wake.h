#pragma once

#include <Windows.h>

namespace fc {

// Chromium applications change to an application-owned pan cursor while the
// middle button is held. Raw Input can arrive before that change is installed,
// so keep the renderer responsive briefly after each middle-button edge.
inline constexpr ULONGLONG kMiddleCursorPollWindowMs = 60;
inline constexpr ULONGLONG kMiddleCursorPollIntervalMs = 8;

constexpr bool IsMiddleButtonEvent(USHORT buttonFlags) noexcept {
    return (buttonFlags & (RI_MOUSE_MIDDLE_BUTTON_DOWN | RI_MOUSE_MIDDLE_BUTTON_UP)) != 0;
}

constexpr ULONGLONG ExtendMiddleCursorPollDeadline(ULONGLONG currentUntilMs, ULONGLONG nowMs) noexcept {
    const ULONGLONG nextUntilMs = nowMs + kMiddleCursorPollWindowMs;
    return nextUntilMs > currentUntilMs ? nextUntilMs : currentUntilMs;
}

// Zero means the initial wake / render path can sleep normally again.
constexpr ULONGLONG MiddleCursorFollowUpDelayMs(ULONGLONG nowMs, ULONGLONG untilMs) noexcept {
    if (untilMs <= nowMs) return 0;
    const ULONGLONG remainingMs = untilMs - nowMs;
    return remainingMs < kMiddleCursorPollIntervalMs ? remainingMs : kMiddleCursorPollIntervalMs;
}

} // namespace fc
