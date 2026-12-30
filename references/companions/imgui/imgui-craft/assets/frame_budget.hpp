#pragma once
// ImGui Craft | optional frame pacing indicator. C++17, no graphics dependency.
#include <algorithm>
#include <array>
#include <cmath>

namespace craft {
class FrameBudget {
public:
    explicit FrameBudget(float targetHz = 60.f) {
        setTarget(targetHz);
    }

    // Public readings change only on a completed sampling window.
    float p95 = 0.f;            // milliseconds
    int fps = -1;               // -1 during warm-up or after a reset
    bool low = false;           // suggestion, not a graphics setting

    void setTarget(float hz) {
        budget_ = 1000.f / (std::isfinite(hz) && hz > 0.f ? hz : 60.f);
        reset();
    }

    void reset() {
        low = false;
        restartSampling();
    }

    // Feed one measured frame interval in seconds on the UI thread. Do not mix
    // scene intervals with GPU timer results or a synthetic fixed simulation dt.
    bool push(float dt) {
        if (!std::isfinite(dt) || dt <= 0.f || dt > .25f) {
            restartSampling(); // preserve current tier over a pause
            return false;
        }
        samples_[count_++] = dt * 1000.f;
        seconds_ += dt;
        if (count_ < int(samples_.size()) && (seconds_ < 1.f || count_ < 8)) return false;
        auto at = samples_.begin() + int(std::ceil(count_ * .95)) - 1;
        std::nth_element(samples_.begin(), at, samples_.begin()+count_);
        p95 = *at;
        fps = int((std::min)(99999.f, count_ / seconds_) + .5f);
        if (!low) {
            consecutive_ = p95 > 1.17f * budget_ ? consecutive_ + 1 : 0;
            if (consecutive_ >= 2) { low = true; consecutive_ = 0; }
        } else {
            consecutive_ = p95 < 1.07f * budget_ ? consecutive_ + 1 : 0;
            if (consecutive_ >= 4) { low = false; consecutive_ = 0; }
        }
        seconds_ = 0;
        count_ = 0;
        return true;
    }

private:
    void restartSampling() {
        count_ = consecutive_ = 0;
        seconds_ = p95 = 0.f;
        fps = -1;
    }
    std::array<float, 360> samples_{};
    int count_ = 0, consecutive_ = 0;
    float seconds_ = 0.f, budget_ = 0.f;
};
} // namespace craft
