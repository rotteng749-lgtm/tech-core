#pragma once
// ImGui Craft. One controller per menu, stored across frames. No graphics API dependency.
#include <algorithm>
#include <cmath>

namespace craft {
class Reveal {
    float phase_ = 0.f;
    bool wanted_ = false;
public:
    explicit Reveal(bool initiallyOpen = false)
        : phase_(initiallyOpen ? 1.f : 0.f), wanted_(initiallyOpen) {}

    void request(bool visible) { wanted_ = visible; }
    void toggle() { wanted_ = !wanted_; }
    bool requested() const { return wanted_; }
    bool visible() const { return phase_ > 0.f; }
    bool interactive() const { return wanted_ && phase_ >= 1.f; }
    bool moving() const { return wanted_ ? phase_ < 1.f : phase_ > 0.f; }
    bool needsFrame() const { return wanted_ || visible(); }
    float opacity() const { return phase_ * phase_ * (3.f - 2.f * phase_); }

    // Reverse by changing the target, never resetting the current phase.
    void advance(float dt, bool reduceMotion = false, float enter = .21f, float exit = .16f) {
        const float duration = wanted_ ? enter : exit;
        if (reduceMotion || !(duration > 0.f) || !std::isfinite(duration)) {
            phase_ = wanted_ ? 1.f : 0.f;
            return;
        }
        if (!(dt > 0.f) || !std::isfinite(dt)) return;
        const float next = phase_ + (wanted_ ? dt : -dt) / duration;
        phase_ = std::clamp(next, 0.f, 1.f);
        if (phase_ < .00001f) phase_ = 0.f;
        if (phase_ > .99999f) phase_ = 1.f;
    }
};
} // namespace craft
