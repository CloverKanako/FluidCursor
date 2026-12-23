#pragma once

namespace fc {

// Keep the app's cursor-visibility decision separate from the state of our
// installed standard cursor slots. An app can temporarily hide the pointer
// and show it again before our next poll.
enum class CursorVisibilityAction {
    RestoreAndSuspend,
    RetainAndSuspend,
    RestoreAndTrail,
    HideAndDetect,
};

constexpr CursorVisibilityAction DecideCursorVisibility(
    bool cursorInfoOk, bool showing, bool hasCursorHandle, bool systemSuppressed,
    bool overlayOccluded, bool wantHideSystemCursors) {
    if (!cursorInfoOk || systemSuppressed || overlayOccluded) {
        return CursorVisibilityAction::RestoreAndSuspend;
    }
    // SetCursor(nullptr) removes the pointer even if a visibility counter
    // remains nonnegative. It has no glyph to replace.
    if (!showing || !hasCursorHandle) {
        return wantHideSystemCursors ? CursorVisibilityAction::RetainAndSuspend
                                     : CursorVisibilityAction::RestoreAndSuspend;
    }
    return wantHideSystemCursors ? CursorVisibilityAction::HideAndDetect
                                 : CursorVisibilityAction::RestoreAndTrail;
}

} // namespace fc
