#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#if defined(_M_X64) || defined(__x86_64__) || defined(__SSE2__)
#include <emmintrin.h>
#define OPTILAB_CROSSOVER_SSE2 1
#else
#define OPTILAB_CROSSOVER_SSE2 0
#endif

// Small, allocation-free crossover helpers. Keep the established
// floating-point operation order stable where exact regression parity matters.
namespace optilab_crossover {

template <typename OnePole>
inline void splitSerialResidual(double input,
                                std::array<OnePole, 5>& filters,
                                const std::array<double, 5>& coefficients,
                                bool twoPole,
                                std::array<double, 6>& bands) noexcept
{
    double remainder = input;
    for (std::size_t i = 0; i < 5; ++i) {
        const double low = twoPole
            ? filters[i].lp2(remainder, coefficients[i])
            : filters[i].lp(remainder, coefficients[i]);
        bands[i] = low;
        remainder -= low;
    }
    bands[5] = remainder;
}

// A serial six-band Linkwitz-Riley tree needs phase compensation on bands that
// have already been split off. Without it, later LR stages rotate only the
// upper remainder and unity-gain recombination is no longer coherent. For an
// LR4 split the common low+high phase is one second-order all-pass at the split
// frequency, so each earlier band crosses that all-pass before recombination.
template <typename Biquad>
struct CoherentLr4SixBand {
    std::array<std::array<Biquad, 2>, 5> low{};
    std::array<std::array<Biquad, 2>, 5> high{};
    // compensation[stage][earlierBand]; only earlierBand < stage is active.
    std::array<std::array<Biquad, 4>, 5> compensation{};

    void configure(const std::array<double, 5>& frequencies, double sampleRate) noexcept
    {
        constexpr double q = 0.70710678118654752440;
        for (std::size_t stage = 0; stage < frequencies.size(); ++stage) {
            for (auto& section : low[stage])
                section.setLowpass(frequencies[stage], q, sampleRate);
            for (auto& section : high[stage])
                section.setHighpass(frequencies[stage], q, sampleRate);
            for (std::size_t band = 0; band < stage; ++band)
                compensation[stage][band].setAllpass(frequencies[stage], q, sampleRate);
        }
    }

    void reset() noexcept
    {
        for (auto& stage : low) for (auto& section : stage) section.reset();
        for (auto& stage : high) for (auto& section : stage) section.reset();
        for (auto& stage : compensation) for (auto& section : stage) section.reset();
    }

    void split(double input, std::array<double, 6>& bands) noexcept
    {
        double remainder = input;
        for (std::size_t stage = 0; stage < 5; ++stage) {
            for (std::size_t band = 0; band < stage; ++band)
                bands[band] = compensation[stage][band].run(bands[band]);

            double lowOut = remainder;
            double highOut = remainder;
            for (auto& section : low[stage]) lowOut = section.run(lowOut);
            for (auto& section : high[stage]) highOut = section.run(highOut);
            bands[stage] = lowOut;
            remainder = highOut;
        }
        bands[5] = remainder;
    }
};

// LR8 is the square of a fourth-order Butterworth response. The fourth-order
// Butterworth factors use the Q pair below; duplicating that pair produces the
// 8th-order low/high branches. Their common phase reduces to two second-order
// all-pass sections, which are used to keep earlier bands coherent as the
// serial tree advances.
template <typename Biquad>
struct CoherentLr8SixBand {
    std::array<std::array<Biquad, 4>, 5> low{};
    std::array<std::array<Biquad, 4>, 5> high{};
    // compensation[stage][earlierBand][section].
    std::array<std::array<std::array<Biquad, 2>, 4>, 5> compensation{};

    void configure(const std::array<double, 5>& frequencies, double sampleRate) noexcept
    {
        constexpr double qLow = 0.54119610014619698440;
        constexpr double qHigh = 1.3065629648763765279;
        constexpr std::array<double, 4> qSections {qLow, qHigh, qLow, qHigh};
        constexpr std::array<double, 2> qAllpass {qLow, qHigh};

        for (std::size_t stage = 0; stage < frequencies.size(); ++stage) {
            for (std::size_t section = 0; section < qSections.size(); ++section) {
                low[stage][section].setLowpass(frequencies[stage], qSections[section], sampleRate);
                high[stage][section].setHighpass(frequencies[stage], qSections[section], sampleRate);
            }
            for (std::size_t band = 0; band < stage; ++band)
                for (std::size_t section = 0; section < qAllpass.size(); ++section)
                    compensation[stage][band][section].setAllpass(
                        frequencies[stage], qAllpass[section], sampleRate);
        }
    }

    void reset() noexcept
    {
        for (auto& stage : low) for (auto& section : stage) section.reset();
        for (auto& stage : high) for (auto& section : stage) section.reset();
        for (auto& stage : compensation)
            for (auto& band : stage)
                for (auto& section : band)
                    section.reset();
    }

    void split(double input, std::array<double, 6>& bands) noexcept
    {
        double remainder = input;
        for (std::size_t stage = 0; stage < 5; ++stage) {
            for (std::size_t band = 0; band < stage; ++band)
                for (auto& section : compensation[stage][band])
                    bands[band] = section.run(bands[band]);

            double lowOut = remainder;
            double highOut = remainder;
            for (auto& section : low[stage]) lowOut = section.run(lowOut);
            for (auto& section : high[stage]) highOut = section.run(highOut);
            bands[stage] = lowOut;
            remainder = highOut;
        }
        bands[5] = remainder;
    }
};

// Shared-coefficient stereo biquad helpers for coherent LR4/LR8 crossovers.
// Exact Direct Form I arithmetic order is preserved for both channels in SSE2
// double precision, giving bit-exact parity with dual mono Biquad processing.
struct StereoBiquadCoeffs {
    double a0 = 1.0, a1 = 0.0, a2 = 0.0, b1 = 0.0, b2 = 0.0;

    static constexpr double kPi = 3.14159265358979323846264338327950288;

    void setLowpass(double freq, double q, double sampleRate) noexcept {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * freq / sampleRate;
        const double cw = std::cos(w0);
        const double sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        const double norm = 1.0 / (1.0 + alpha);
        a0 = ((1.0 - cw) * 0.5) * norm;
        a1 = (1.0 - cw) * norm;
        a2 = a0;
        b1 = (-2.0 * cw) * norm;
        b2 = (1.0 - alpha) * norm;
    }

    void setHighpass(double freq, double q, double sampleRate) noexcept {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * freq / sampleRate;
        const double cw = std::cos(w0);
        const double sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        const double norm = 1.0 / (1.0 + alpha);
        a0 = ((1.0 + cw) * 0.5) * norm;
        a1 = -(1.0 + cw) * norm;
        a2 = a0;
        b1 = (-2.0 * cw) * norm;
        b2 = (1.0 - alpha) * norm;
    }

    void setAllpass(double freq, double q, double sampleRate) noexcept {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * freq / sampleRate;
        const double cw = std::cos(w0);
        const double sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        const double norm = 1.0 / (1.0 + alpha);
        a0 = (1.0 - alpha) * norm;
        a1 = (-2.0 * cw) * norm;
        a2 = 1.0;
        b1 = a1;
        b2 = a0;
    }
};

struct StereoBiquadState {
#if OPTILAB_CROSSOVER_SSE2
    __m128d x1 = _mm_setzero_pd();
    __m128d x2 = _mm_setzero_pd();
    __m128d y1 = _mm_setzero_pd();
    __m128d y2 = _mm_setzero_pd();

    void reset() noexcept {
        x1 = x2 = y1 = y2 = _mm_setzero_pd();
    }

    __m128d run(__m128d x, const StereoBiquadCoeffs& c) noexcept {
        const __m128d y = _mm_sub_pd(
            _mm_sub_pd(
                _mm_add_pd(
                    _mm_add_pd(_mm_mul_pd(_mm_set1_pd(c.a0), x),
                               _mm_mul_pd(_mm_set1_pd(c.a1), x1)),
                    _mm_mul_pd(_mm_set1_pd(c.a2), x2)),
                _mm_mul_pd(_mm_set1_pd(c.b1), y1)),
            _mm_mul_pd(_mm_set1_pd(c.b2), y2));
        x2 = x1;
        x1 = x;
        y2 = y1;
        y1 = y;
        return y;
    }

    // Second-order allpass has a2 == 1, b1 == a1, b2 == a0.
    // Factors from 5 multiplies to 2 multiplies per channel.
    __m128d runAllpass(__m128d x, const StereoBiquadCoeffs& c) noexcept {
        const __m128d y = _mm_add_pd(
            _mm_add_pd(_mm_mul_pd(_mm_set1_pd(c.a0), _mm_sub_pd(x, y2)),
                       _mm_mul_pd(_mm_set1_pd(c.a1), _mm_sub_pd(x1, y1))),
            x2);
        x2 = x1;
        x1 = x;
        y2 = y1;
        y1 = y;
        return y;
    }
#else
    double x1L = 0.0, x1R = 0.0, x2L = 0.0, x2R = 0.0;
    double y1L = 0.0, y1R = 0.0, y2L = 0.0, y2R = 0.0;

    void reset() noexcept {
        x1L = x1R = x2L = x2R = y1L = y1R = y2L = y2R = 0.0;
    }
#endif
};

struct CoherentLr4SixBandStereo {
    std::array<StereoBiquadCoeffs, 5> lowCoeff{};
    std::array<StereoBiquadCoeffs, 5> highCoeff{};
    std::array<StereoBiquadCoeffs, 5> apCoeff{};
    std::array<std::array<StereoBiquadState, 2>, 5> low{};
    std::array<std::array<StereoBiquadState, 2>, 5> high{};
    std::array<std::array<StereoBiquadState, 4>, 5> compensation{};

    void configure(const std::array<double, 5>& frequencies, double sampleRate) noexcept {
        constexpr double q = 0.70710678118654752440;
        for (std::size_t stage = 0; stage < 5; ++stage) {
            lowCoeff[stage].setLowpass(frequencies[stage], q, sampleRate);
            highCoeff[stage].setHighpass(frequencies[stage], q, sampleRate);
            apCoeff[stage].setAllpass(frequencies[stage], q, sampleRate);
        }
    }

    void reset() noexcept {
        for (auto& stage : low) for (auto& s : stage) s.reset();
        for (auto& stage : high) for (auto& s : stage) s.reset();
        for (auto& stage : compensation) for (auto& s : stage) s.reset();
    }

    void split(double inL, double inR,
               std::array<double, 6>& bandsL,
               std::array<double, 6>& bandsR) noexcept {
#if OPTILAB_CROSSOVER_SSE2
        std::array<__m128d, 6> bands;
        __m128d remainder = _mm_set_pd(inR, inL);
        for (std::size_t stage = 0; stage < 5; ++stage) {
            const auto& ap = apCoeff[stage];
            for (std::size_t band = 0; band < stage; ++band)
                bands[band] = compensation[stage][band].runAllpass(bands[band], ap);

            const auto& lp = lowCoeff[stage];
            const auto& hp = highCoeff[stage];
            __m128d lowOut = low[stage][0].run(remainder, lp);
            lowOut = low[stage][1].run(lowOut, lp);
            __m128d highOut = high[stage][0].run(remainder, hp);
            highOut = high[stage][1].run(highOut, hp);
            bands[stage] = lowOut;
            remainder = highOut;
        }
        bands[5] = remainder;
        for (std::size_t i = 0; i < 6; ++i) {
            alignas(16) double pair[2];
            _mm_storeu_pd(pair, bands[i]);
            bandsL[i] = pair[0];
            bandsR[i] = pair[1];
        }
#else
        auto runMono = [](double x, double& x1, double& x2, double& y1, double& y2, const StereoBiquadCoeffs& c) noexcept {
            const double y = c.a0 * x + c.a1 * x1 + c.a2 * x2 - c.b1 * y1 - c.b2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        };
        double remL = inL, remR = inR;
        for (std::size_t stage = 0; stage < 5; ++stage) {
            const auto& ap = apCoeff[stage];
            for (std::size_t band = 0; band < stage; ++band) {
                auto& s = compensation[stage][band];
                bandsL[band] = runMono(bandsL[band], s.x1L, s.x2L, s.y1L, s.y2L, ap);
                bandsR[band] = runMono(bandsR[band], s.x1R, s.x2R, s.y1R, s.y2R, ap);
            }
            const auto& lp = lowCoeff[stage];
            const auto& hp = highCoeff[stage];
            double lowL = remL, lowR = remR, highL = remL, highR = remR;
            for (auto& s : low[stage]) {
                lowL = runMono(lowL, s.x1L, s.x2L, s.y1L, s.y2L, lp);
                lowR = runMono(lowR, s.x1R, s.x2R, s.y1R, s.y2R, lp);
            }
            for (auto& s : high[stage]) {
                highL = runMono(highL, s.x1L, s.x2L, s.y1L, s.y2L, hp);
                highR = runMono(highR, s.x1R, s.x2R, s.y1R, s.y2R, hp);
            }
            bandsL[stage] = lowL; bandsR[stage] = lowR;
            remL = highL; remR = highR;
        }
        bandsL[5] = remL; bandsR[5] = remR;
#endif
    }
};

struct CoherentLr8SixBandStereo {
    std::array<std::array<StereoBiquadCoeffs, 2>, 5> lowCoeff{};
    std::array<std::array<StereoBiquadCoeffs, 2>, 5> highCoeff{};
    std::array<std::array<StereoBiquadCoeffs, 2>, 5> apCoeff{};
    std::array<std::array<StereoBiquadState, 4>, 5> low{};
    std::array<std::array<StereoBiquadState, 4>, 5> high{};
    std::array<std::array<std::array<StereoBiquadState, 2>, 4>, 5> compensation{};

    void configure(const std::array<double, 5>& frequencies, double sampleRate) noexcept {
        constexpr double qLow = 0.54119610014619698440;
        constexpr double qHigh = 1.3065629648763765279;
        constexpr std::array<double, 2> qPair{qLow, qHigh};
        for (std::size_t stage = 0; stage < 5; ++stage) {
            for (std::size_t sec = 0; sec < 2; ++sec) {
                lowCoeff[stage][sec].setLowpass(frequencies[stage], qPair[sec], sampleRate);
                highCoeff[stage][sec].setHighpass(frequencies[stage], qPair[sec], sampleRate);
                apCoeff[stage][sec].setAllpass(frequencies[stage], qPair[sec], sampleRate);
            }
        }
    }

    void reset() noexcept {
        for (auto& stage : low) for (auto& s : stage) s.reset();
        for (auto& stage : high) for (auto& s : stage) s.reset();
        for (auto& stage : compensation)
            for (auto& band : stage)
                for (auto& s : band)
                    s.reset();
    }

    void split(double inL, double inR,
               std::array<double, 6>& bandsL,
               std::array<double, 6>& bandsR) noexcept {
#if OPTILAB_CROSSOVER_SSE2
        std::array<__m128d, 6> bands;
        __m128d remainder = _mm_set_pd(inR, inL);
        for (std::size_t stage = 0; stage < 5; ++stage) {
            const auto& ap = apCoeff[stage];
            for (std::size_t band = 0; band < stage; ++band) {
                __m128d b = bands[band];
                b = compensation[stage][band][0].runAllpass(b, ap[0]);
                b = compensation[stage][band][1].runAllpass(b, ap[1]);
                bands[band] = b;
            }
            const auto& lp = lowCoeff[stage];
            const auto& hp = highCoeff[stage];
            __m128d lowOut = low[stage][0].run(remainder, lp[0]);
            lowOut = low[stage][1].run(lowOut, lp[1]);
            lowOut = low[stage][2].run(lowOut, lp[0]);
            lowOut = low[stage][3].run(lowOut, lp[1]);
            __m128d highOut = high[stage][0].run(remainder, hp[0]);
            highOut = high[stage][1].run(highOut, hp[1]);
            highOut = high[stage][2].run(highOut, hp[0]);
            highOut = high[stage][3].run(highOut, hp[1]);
            bands[stage] = lowOut;
            remainder = highOut;
        }
        bands[5] = remainder;
        for (std::size_t i = 0; i < 6; ++i) {
            alignas(16) double pair[2];
            _mm_storeu_pd(pair, bands[i]);
            bandsL[i] = pair[0];
            bandsR[i] = pair[1];
        }
#else
        auto runMono = [](double x, double& x1, double& x2, double& y1, double& y2, const StereoBiquadCoeffs& c) noexcept {
            const double y = c.a0 * x + c.a1 * x1 + c.a2 * x2 - c.b1 * y1 - c.b2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        };
        double remL = inL, remR = inR;
        for (std::size_t stage = 0; stage < 5; ++stage) {
            const auto& ap = apCoeff[stage];
            for (std::size_t band = 0; band < stage; ++band) {
                for (std::size_t sec = 0; sec < 2; ++sec) {
                    auto& s = compensation[stage][band][sec];
                    bandsL[band] = runMono(bandsL[band], s.x1L, s.x2L, s.y1L, s.y2L, ap[sec]);
                    bandsR[band] = runMono(bandsR[band], s.x1R, s.x2R, s.y1R, s.y2R, ap[sec]);
                }
            }
            const auto& lp = lowCoeff[stage];
            const auto& hp = highCoeff[stage];
            double lowL = remL, lowR = remR, highL = remL, highR = remR;
            for (std::size_t sec = 0; sec < 4; ++sec) {
                auto& ls = low[stage][sec];
                lowL = runMono(lowL, ls.x1L, ls.x2L, ls.y1L, ls.y2L, lp[sec & 1u]);
                lowR = runMono(lowR, ls.x1R, ls.x2R, ls.y1R, ls.y2R, lp[sec & 1u]);
                auto& hs = high[stage][sec];
                highL = runMono(highL, hs.x1L, hs.x2L, hs.y1L, hs.y2L, hp[sec & 1u]);
                highR = runMono(highR, hs.x1R, hs.x2R, hs.y1R, hs.y2R, hp[sec & 1u]);
            }
            bandsL[stage] = lowL; bandsR[stage] = lowR;
            remL = highL; remR = highR;
        }
        bandsL[5] = remL; bandsR[5] = remR;
#endif
    }
};

#undef OPTILAB_CROSSOVER_SSE2

} // namespace optilab_crossover
