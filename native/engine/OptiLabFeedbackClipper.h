#pragma once
#include <algorithm>
#include <cmath>

struct OptiLabCoreBehaviorTests;

namespace optilab {
// Stereo-linked clipping authority controlled by the preceding applied residual.
// All powers are mean-square values; the budget is a power ratio, not THD.
// No delay, audio gain envelope, allocation, or post-clip recovery.
class FeedbackClipper {
public:
    void prepare(double sampleRate) noexcept {
        fast_ = 1.0 - std::exp(-1.0 / (sampleRate * 0.008));
        slow_ = 1.0 - std::exp(-1.0 / (sampleRate * 0.090));
        kneeRange_ = 1.0 - std::exp(-3.0 * 0.11512925464970229);
        reset();
    }
    void reset() noexcept { authority_ = power_ = residual_ = 0.0; }
    void process(double& l, double& r) noexcept {
        constexpr double budget = 0.00045;
        const double denominator = std::max(power_, 1e-12);
        // Well inside the unity-authority region, the ratio and cubic are unused.
        double desired = 1.0;
        if (residual_ > (budget * 0.25) * denominator) {
            const double ratio = residual_ / denominator;
            const double t = std::clamp((ratio - budget * 0.35) / budget, 0.0, 1.0);
            desired = 1.0 - t * t * (3.0 - 2.0 * t);
        }
        authority_ += (desired < authority_ ? fast_ : slow_) * (desired - authority_);
        const double authority = std::clamp(authority_, 0.0, 1.0);
        const double knee = 1.0 - kneeRange_ * authority;
        double dl = 0.0, dr = 0.0;
        // Skip the transfer below its knee, but ALWAYS maintain the feedback state.
        if (std::abs(l) > knee || std::abs(r) > knee) {
            const double mix = 0.65 + 0.35 * authority;
            const double span = std::max(0.000001, knee * (0.68 - 0.18 * mix));
            const auto delta = [knee, span, mix](double x) noexcept {
                const double ax = std::abs(x);
                if (ax <= knee) return 0.0;
                const double y = knee + span * (1.0 - std::exp(-(ax - knee) / span));
                return mix * ((x < 0.0 ? -1.0 : 1.0) * y - x);
            };
            dl = delta(l); dr = delta(r);
        }
        l += dl; r += dr;
        residual_ += fast_ * ((dl * dl + dr * dr) * 0.5 - residual_);
        power_ += fast_ * ((l * l + r * r) * 0.5 - power_);
    }
private:
    friend struct ::OptiLabCoreBehaviorTests;
    double authority_ = 0.0, power_ = 0.0, residual_ = 0.0;
    double fast_ = 1.0 - std::exp(-1.0 / (48000.0 * 0.008));
    double slow_ = 1.0 - std::exp(-1.0 / (48000.0 * 0.090));
    double kneeRange_ = 1.0 - std::exp(-3.0 * 0.11512925464970229);
};
} // namespace optilab
