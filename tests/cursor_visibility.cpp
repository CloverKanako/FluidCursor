// g++ -std=c++20 -Wall -Wextra -pedantic tests/cursor_visibility.cpp -o cursor_visibility
// or cl /std:c++20 /EHsc tests\cursor_visibility.cpp
#include "../src/cursor_visibility.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using fc::CursorVisibilityAction;
using fc::DecideCursorVisibility;

int main() {
    using enum CursorVisibilityAction;
    // A windowed player hides and re-shows its pointer. We must stop
    // rendering immediately, but retain the existing transparent slots so
    // a SHOWING transition between polls cannot expose the standard arrow.
    assert(DecideCursorVisibility(true, true, true, false, false, true) == HideAndDetect);
    assert(DecideCursorVisibility(true, false, false, false, false, true) == RetainAndSuspend);
    assert(DecideCursorVisibility(true, true, true, false, false, true) == HideAndDetect);

    // Chromium implements CSS cursor:none with a null HCURSOR. Suspend
    // without restoring the slots even if CURSOR_SHOWING is still set.
    assert(DecideCursorVisibility(true, true, false, false, false, true) == RetainAndSuspend);
    assert(DecideCursorVisibility(true, false, true, false, false, true) == RetainAndSuspend);

    // A failed CURSORINFO read, touch/pen suppression or an unsafe overlay
    // always restores the native slots immediately, regardless of visibility
    // or the user's hiding preference.
    for (bool showing : {false, true}) {
        for (bool wantHide : {false, true}) {
            for (bool hasHandle : {false, true}) {
                assert(DecideCursorVisibility(false, showing, hasHandle, false, false, wantHide) == RestoreAndSuspend);
                assert(DecideCursorVisibility(true, showing, hasHandle, true, false, wantHide) == RestoreAndSuspend);
                assert(DecideCursorVisibility(true, showing, hasHandle, false, true, wantHide) == RestoreAndSuspend);
            }
        }
    }

    // Turning off cursor replacement still restores the original cursor,
    // including while a player currently hides it.
    assert(DecideCursorVisibility(true, false, false, false, false, false) == RestoreAndSuspend);
    assert(DecideCursorVisibility(true, true, true, false, false, false) == RestoreAndTrail);

    // Repeated hidden observations are a no-op on the existing slots. This
    // includes startup / resumption, where no slots may be installed yet.
    for (bool initiallyHidden : {false, true}) {
        bool slotsHidden = initiallyHidden;
        for (int frame = 0; frame < 120; ++frame) {
            auto action = DecideCursorVisibility(true, false, false, false, false, true);
            if (action == HideAndDetect) slotsHidden = true;
            if (action == RestoreAndSuspend || action == RestoreAndTrail) slotsHidden = false;
            assert(action == RetainAndSuspend);
            assert(slotsHidden == initiallyHidden);
        }
    }
    std::puts("cursor visibility transitions and fail-open cases passed");
}
