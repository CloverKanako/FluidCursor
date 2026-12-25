#include "../src/motion_engine.h"

#include <cmath>
#include <cstdio>

namespace {

bool TestPhysicsMotionBlurAtHz(double hz) {
    fc::AppConfig cfg{};
    cfg.physicsMotionBlur = true;
    cfg.trailDurationMs = 175.0f;
    cfg.morphStartSpeed = 240.0f;
    cfg.morphFullSpeed = 1050.0f;

    fc::MotionEngine engine;
    const float dpi = 1.5f;
    double t = 1.0;
    float x = 200.0f;
    const float y = 300.0f;
    engine.Reset(x, y, t, dpi);

    const double dt = 1.0 / hz;
    const float speedPxPerSec = 1400.0f * dpi; // Brisk swipe
    size_t nonEmptyFrames = 0;
    float maxStreakPx = 0.0f;

    // Simulate 0.25s swipe with occasional missed polling ticks (realistic high-Hz mouse)
    const int steps = static_cast<int>(0.25 * hz);
    for (int i = 0; i < steps; ++i) {
        t += dt;
        // Skip every 3rd tick on >120Hz to simulate realistic sub-refresh polling cadence
        if (hz < 120.0 || (i % 3) != 2) {
            x += speedPxPerSec * static_cast<float>(dt * (hz >= 120.0 ? 1.5 : 1.0));
            engine.PushSample(x, y, t);
        }
        auto snap = engine.Step(t, dpi, cfg, true);
        if (snap.trail.size() >= 2) {
            ++nonEmptyFrames;
            float len = std::hypot(
                snap.trail.front().x - snap.trail.back().x,
                snap.trail.front().y - snap.trail.back().y);
            if (len > maxStreakPx) maxStreakPx = len;
        }
    }

    if (nonEmptyFrames < static_cast<size_t>(steps / 2) || maxStreakPx < 30.0f * dpi) {
        std::printf("FAIL physicsMotionBlur @ %.0fHz: nonEmpty=%zu/%d maxStreak=%.1fpx\n",
                    hz, nonEmptyFrames, steps, maxStreakPx);
        return false;
    }

    // Now stop and verify trail contracts cleanly to empty within 0.35s
    fc::MotionSnapshot finalSnap{};
    for (int i = 0; i < static_cast<int>(0.40 * hz); ++i) {
        t += dt;
        finalSnap = engine.Step(t, dpi, cfg, true);
    }
    if (!finalSnap.trail.empty() || finalSnap.morph > 0.05f) {
        std::printf("FAIL physicsMotionBlur stop @ %.0fHz: trail=%zu morph=%.3f\n",
                    hz, finalSnap.trail.size(), finalSnap.morph);
        return false;
    }

    std::printf("PASS physicsMotionBlur @ %.0fHz: nonEmpty=%zu/%d maxStreak=%.1fpx\n",
                hz, nonEmptyFrames, steps, maxStreakPx);
    return true;
}

bool TestShakeToLocate() {
    fc::AppConfig cfg{};
    cfg.shakeToLocate = true;

    fc::MotionEngine engine;
    const float dpi = 1.0f;
    double t = 1.0;
    engine.Reset(500.0f, 500.0f, t, dpi);

    float peakScale = 1.0f;
    // Rapid left-right shake: 6 reversals over ~0.36s
    const double dt = 1.0 / 120.0;
    for (int i = 0; i < 48; ++i) {
        t += dt;
        float x = 500.0f + std::sin(static_cast<float>(i) * 0.65f) * 140.0f;
        engine.PushSample(x, 500.0f, t);
        auto snap = engine.Step(t, dpi, cfg, true);
        if (snap.clickScale > peakScale) peakScale = snap.clickScale;
    }
    if (peakScale < 1.8f) {
        std::printf("FAIL shakeToLocate: peakScale=%.2f (expected >= 1.8)\n", peakScale);
        return false;
    }

    // Hold still for 2.2s and confirm smooth return to 1.0 and idle
    fc::MotionSnapshot restSnap{};
    for (int i = 0; i < 280; ++i) {
        t += dt;
        restSnap = engine.Step(t, dpi, cfg, true);
    }
    if (std::abs(restSnap.clickScale - 1.0f) > 0.02f || !restSnap.isIdle) {
        std::printf("FAIL shakeToLocate recovery: scale=%.3f isIdle=%d\n",
                    restSnap.clickScale, restSnap.isIdle ? 1 : 0);
        return false;
    }

    std::printf("PASS shakeToLocate: peakScale=%.2fx -> recovered to %.2fx (idle)\n",
                peakScale, restSnap.clickScale);

    // Rapid small micro-jitters while clicking refresh repeatedly must NOT falsely trigger shakeToLocate
    fc::MotionEngine clickEngine;
    t = 5.0;
    clickEngine.Reset(300.0f, 300.0f, t, dpi);
    float clickPeak = 1.0f;
    for (int i = 0; i < 60; ++i) {
        t += dt;
        float x = 300.0f + ((i % 4 < 2) ? 18.0f : -18.0f);
        clickEngine.PushSample(x, 300.0f, t);
        if (i % 10 == 0) clickEngine.OnMouseButton(true, x, 300.0f, t);
        if (i % 10 == 3) clickEngine.OnMouseButton(false, x, 300.0f, t);
        auto snap = clickEngine.Step(t, dpi, cfg, true);
        if (snap.clickScale > clickPeak) clickPeak = snap.clickScale;
    }
    if (clickPeak > 1.25f) {
        std::printf("FAIL shakeToLocate rapid-click false positive: peakScale=%.2f\n", clickPeak);
        return false;
    }
    std::printf("PASS shakeToLocate ignores rapid-click micro-jitters (peakScale=%.2fx)\n", clickPeak);
    return true;
}

bool TestIndependentTrailAndMorphToggles() {
    const float dpi = 1.0f;
    const double dt = 1.0 / 120.0;

    // 1. enableTrail = false, enableMorph = true -> morphs cleanly, zero trail emitted
    {
        fc::AppConfig cfg{};
        cfg.enableTrail = false;
        cfg.enableMorph = true;
        fc::MotionEngine engine;
        double t = 1.0;
        engine.Reset(100.0f, 200.0f, t, dpi);
        float maxMorph = 0.0f;
        for (int i = 1; i <= 40; ++i) {
            t += dt;
            engine.PushSample(100.0f + i * 18.0f, 200.0f, t);
            auto snap = engine.Step(t, dpi, cfg, true);
            if (!snap.trail.empty()) {
                std::printf("FAIL enableTrail=false still emitted %zu trail nodes\n", snap.trail.size());
                return false;
            }
            if (snap.morph > maxMorph) maxMorph = snap.morph;
        }
        if (maxMorph < 0.5f) {
            std::printf("FAIL enableTrail=false did not morph (maxMorph=%.2f)\n", maxMorph);
            return false;
        }
    }

    // 2. enableTrail = true, enableMorph = false -> trail flows, morph stays 0 and angle stays fixed
    {
        fc::AppConfig cfg{};
        cfg.enableTrail = true;
        cfg.enableMorph = false;
        cfg.morphAnimation = fc::MorphAnimStyle::Spin;
        fc::MotionEngine engine;
        double t = 1.0;
        engine.Reset(100.0f, 200.0f, t, dpi);
        size_t maxTrail = 0;
        for (int i = 1; i <= 40; ++i) {
            t += dt;
            engine.PushSample(100.0f + i * 18.0f, 200.0f, t);
            auto snap = engine.Step(t, dpi, cfg, true);
            if (snap.morph != 0.0f || std::abs(snap.arrowAngle - fc::kRestAngleRad) > 1e-5f) {
                std::printf("FAIL enableMorph=false mutated morph=%.3f angle=%.3f\n", snap.morph, snap.arrowAngle);
                return false;
            }
            if (snap.trail.size() > maxTrail) maxTrail = snap.trail.size();
        }
        if (maxTrail < 4) {
            std::printf("FAIL enableMorph=false did not emit trail (maxTrail=%zu)\n", maxTrail);
            return false;
        }
    }

    std::printf("PASS independent enableTrail & enableMorph toggles\n");
    return true;
}

bool TestFixedArrowOrientation(bool physics, float direction) {
    fc::AppConfig cfg{};
    cfg.physicsMotionBlur = physics;
    cfg.morphAnimation = fc::MorphAnimStyle::Grow;

    fc::MotionEngine engine;
    engine.Reset(540.0f, 400.0f, 0.0, 1.0f);
    const float restAngle = engine.Step(0.0, 1.0f, cfg, true).arrowAngle;

    fc::MotionSnapshot snap{};
    bool recovering = false;
    for (int frame = 1; frame <= 204; ++frame) {
        const double t = frame / 120.0;
        if (frame <= 60) {
            const float phase = direction * frame * (6.2831853f / 60.0f);
            engine.PushSample(400.0f + 140.0f * std::cos(phase), 400.0f + 140.0f * std::sin(phase), t);
        }
        snap = engine.Step(t, 1.0f, cfg, true);
        if (std::abs(snap.arrowAngle - restAngle) > 1e-5f || std::abs(snap.curveSpin) > 1e-5f) {
            std::printf("FAIL fixedArrow: physics=%d dir=%.0f frame=%d angle=%.4f spin=%.4f\n",
                        physics ? 1 : 0, direction, frame, snap.arrowAngle, snap.curveSpin);
            return false;
        }
        if (frame == 60 && (snap.morph < 0.90f || snap.trail.size() < 2 ||
                            direction * (snap.headY - snap.trail[1].y) <= 0.0f)) {
            std::printf("FAIL fixedArrow trail: physics=%d dir=%.0f morph=%.2f nodes=%zu\n",
                        physics ? 1 : 0, direction, snap.morph, snap.trail.size());
            return false;
        }
        if (frame > 60 && snap.morph > 0.1f && snap.morph < 0.9f) recovering = true;
    }
    if (!recovering || snap.morph != 0.0f || !snap.isIdle) {
        std::printf("FAIL fixedArrow settle: physics=%d dir=%.0f morph=%.3f idle=%d\n",
                    physics ? 1 : 0, direction, snap.morph, snap.isIdle ? 1 : 0);
        return false;
    }
    std::printf("PASS keepArrowOrientation=true (physics=%d dir=%+.0f)\n", physics ? 1 : 0, direction);
    return true;
}

bool TestClassicRotatingArrow() {
    fc::AppConfig cfg{};
    cfg.morphAnimation = fc::MorphAnimStyle::Spin;
    fc::MotionEngine engine;
    engine.Reset(400.0f, 400.0f, 0.0, 1.0f);
    float maxDev = 0.0f;
    for (int frame = 1; frame <= 50; ++frame) {
        const double t = frame / 120.0;
        engine.PushSample(400.0f + frame * 16.0f, 400.0f, t);
        auto snap = engine.Step(t, 1.0f, cfg, true);
        maxDev = std::max(maxDev, std::abs(snap.arrowAngle - fc::kRestAngleRad));
    }
    if (maxDev < 0.5f) {
        std::printf("FAIL classic rotating arrow: maxDev=%.3f\n", maxDev);
        return false;
    }
    std::printf("PASS keepArrowOrientation=false rotates naturally (maxDev=%.2f rad)\n", maxDev);
    return true;
}

bool TestGameStylePresetsAndAutoCustom() {
    fc::AppConfig cfg{};
    for (fc::ThemePreset p : { fc::ThemePreset::Skydive, fc::ThemePreset::Mist, fc::ThemePreset::Pure,
                               fc::ThemePreset::Obsidian, fc::ThemePreset::Invert }) {
        cfg.ApplyPreset(p);
        if (cfg.preset != p || cfg.DetectMatchingPreset() != p) {
            std::printf("FAIL preset roundtrip %d\n", static_cast<int>(p));
            return false;
        }
        // Changing any visual parameter must immediately switch to Custom
        fc::AppConfig tweaked = cfg;
        tweaked.arrowSize += 4.0f;
        tweaked.SyncPresetFromValues();
        if (tweaked.preset != fc::ThemePreset::Custom) {
            std::printf("FAIL preset %d did not flip to Custom on arrowSize tweak\n", static_cast<int>(p));
            return false;
        }
        // Restoring the exact parameter must recognize the preset again
        tweaked.arrowSize = cfg.arrowSize;
        tweaked.SyncPresetFromValues();
        if (tweaked.preset != p) {
            std::printf("FAIL preset %d did not auto-match back after restoring arrowSize\n", static_cast<int>(p));
            return false;
        }
        // Changing engine/system preferences must NOT break the visual preset
        tweaked.gpuAcceleration = false;
        tweaked.hardwareCursorMode = true;
        tweaked.autoHideDelaySec = 5.0f;
        tweaked.SyncPresetFromValues();
        if (tweaked.preset != p) {
            std::printf("FAIL preset %d flipped to Custom on non-visual setting change\n", static_cast<int>(p));
            return false;
        }
    }
    std::printf("PASS game-style presets + auto-Custom detection\n");
    return true;
}

} // namespace

int main() {
    bool ok = true;
    ok &= TestPhysicsMotionBlurAtHz(60.0);
    ok &= TestPhysicsMotionBlurAtHz(144.0);
    ok &= TestPhysicsMotionBlurAtHz(160.0);
    ok &= TestPhysicsMotionBlurAtHz(240.0);
    ok &= TestShakeToLocate();
    for (bool physics : {false, true}) {
        ok &= TestFixedArrowOrientation(physics, 1.0f);
        ok &= TestFixedArrowOrientation(physics, -1.0f);
    }
    ok &= TestClassicRotatingArrow();
    ok &= TestGameStylePresetsAndAutoCustom();
    ok &= TestIndependentTrailAndMorphToggles();
    return ok ? 0 : 1;
}
