// cl /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /O2 /MT tests\cursor_visibility.cpp
#include "../src/cursor_visibility.h"
#include <cstdio>

// Do not use assert here: Release builds define NDEBUG, which would compile
// every check out and still print "passed".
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

using fc::CursorVisibilityAction;
using fc::DecideCursorVisibility;
using fc::GrabCursorOverride;
using fc::ShouldAttemptGrabRestore;
using fc::ShouldRestoreGrabCursor;

int main() {
    using enum CursorVisibilityAction;
    // A windowed player hides and re-shows its pointer. We must stop
    // rendering immediately, but retain the existing transparent slots so
    // a SHOWING transition between polls cannot expose the standard arrow.
    CHECK(DecideCursorVisibility(true, true, true, false, false, true) == HideAndDetect);
    CHECK(DecideCursorVisibility(true, false, false, false, false, true) == RetainAndSuspend);
    CHECK(DecideCursorVisibility(true, true, true, false, false, true) == HideAndDetect);

    // Chromium implements CSS cursor:none with a null HCURSOR. Suspend
    // without restoring the slots even if CURSOR_SHOWING is still set.
    CHECK(DecideCursorVisibility(true, true, false, false, false, true) == RetainAndSuspend);
    CHECK(DecideCursorVisibility(true, false, true, false, false, true) == RetainAndSuspend);

    // A failed CURSORINFO read, touch/pen suppression or an unsafe overlay
    // always restores the native slots immediately, regardless of visibility
    // or the user's hiding preference.
    constexpr bool boolValues[] = {false, true};
    for (bool showing : boolValues) {
        for (bool wantHide : boolValues) {
            for (bool hasHandle : boolValues) {
                CHECK(DecideCursorVisibility(false, showing, hasHandle, false, false, wantHide) == RestoreAndSuspend);
                CHECK(DecideCursorVisibility(true, showing, hasHandle, true, false, wantHide) == RestoreAndSuspend);
                CHECK(DecideCursorVisibility(true, showing, hasHandle, false, true, wantHide) == RestoreAndSuspend);
            }
        }
    }

    // Turning off cursor replacement still restores the original cursor,
    // including while a player currently hides it.
    CHECK(DecideCursorVisibility(true, false, false, false, false, false) == RestoreAndSuspend);
    CHECK(DecideCursorVisibility(true, true, true, false, false, false) == RestoreAndTrail);

    // Repeated hidden observations are a no-op on the existing slots. This
    // includes startup / resumption, where no slots may be installed yet.
    constexpr bool visibilityValues[] = {false, true};
    for (bool initiallyHidden : visibilityValues) {
        bool slotsHidden = initiallyHidden;
        for (int frame = 0; frame < 120; ++frame) {
            auto action = DecideCursorVisibility(true, false, false, false, false, true);
            if (action == HideAndDetect) slotsHidden = true;
            if (action == RestoreAndSuspend || action == RestoreAndTrail) slotsHidden = false;
            CHECK(action == RetainAndSuspend);
            CHECK(slotsHidden == initiallyHidden);
        }
    }

    // Chromium can report the standard arrow for a frame between two
    // app-owned pan cursors. The overlay still draws that arrow, so it must
    // not release the Magnification override until no shape can be rendered.
    constexpr bool values[] = {false, true};
    for (bool standard : values) {
        for (bool clone : values) {
            for (bool appOwned : values) {
                const bool expectedRestore = !(standard || clone || appOwned);
                CHECK(ShouldRestoreGrabCursor(standard, clone, appOwned) == expectedRestore);
                for (bool pending : values) {
                    const bool expectedAttempt = expectedRestore ||
                                                 ((standard || clone) && pending);
                    CHECK(ShouldAttemptGrabRestore(standard, clone, appOwned, pending) ==
                          expectedAttempt);
                }
            }
        }
    }

    // Real override state: a normal transient arrow must not release the
    // override. Only a failed native restore arms the retry path.
    GrabCursorOverride grab;
    CHECK(!grab.IsHidden() && !grab.HasRestorePending());
    grab.OnHideSucceeded();
    CHECK(grab.IsHidden() && !grab.HasRestorePending());
    CHECK(!ShouldAttemptGrabRestore(true, false, false, grab.HasRestorePending()));
    CHECK(!ShouldAttemptGrabRestore(false, true, false, grab.HasRestorePending()));
    CHECK(grab.IsHidden());

    // Simulate MagShowSystemCursor(TRUE) failing after a pan frame.
    CHECK(grab.BeginRestore());
    CHECK(!grab.IsHidden());
    grab.FinishRestore(false);
    CHECK(grab.IsHidden() && grab.HasRestorePending());
    // The next standard-arrow frame retries restoring the native cursor.
    CHECK(ShouldAttemptGrabRestore(true, false, false, grab.HasRestorePending()));
    CHECK(grab.BeginRestore());
    grab.FinishRestore(true);
    CHECK(!grab.IsHidden() && !grab.HasRestorePending());
    // Once restored, an ordinary arrow is a no-op again.
    CHECK(!ShouldAttemptGrabRestore(true, false, false, grab.HasRestorePending()));

    // Unknown application cursors always release the override, even with no
    // pending retry. Re-entering pan then goes back through the same path.
    CHECK(ShouldAttemptGrabRestore(false, false, false, false));
    grab.OnHideSucceeded();
    CHECK(!ShouldAttemptGrabRestore(true, false, false, grab.HasRestorePending()));
    CHECK(grab.IsHidden());
    grab.BeginRestore();
    grab.FinishRestore(false);
    grab.Reset();
    CHECK(!grab.IsHidden() && !grab.HasRestorePending());

    // Shutdown must not erase a failed restore. If MagUninitialize drops the
    // override on the real system, that would hide a still-pending native
    // cursor; keeping the pending flag lets EmergencyRestore retry.
    GrabCursorOverride shutdownAfterFailure;
    shutdownAfterFailure.OnHideSucceeded();
    shutdownAfterFailure.BeginRestore();
    shutdownAfterFailure.FinishRestore(false);
    CHECK(shutdownAfterFailure.IsHidden() && shutdownAfterFailure.HasRestorePending());
    CHECK(!shutdownAfterFailure.CanReleaseForShutdown());
    // A successful restore can be safely released.
    shutdownAfterFailure.BeginRestore();
    shutdownAfterFailure.FinishRestore(true);
    CHECK(shutdownAfterFailure.CanReleaseForShutdown());

    std::puts("cursor visibility transitions, override retry state and fail-open cases passed");
    return 0;
}
