// Copyright 2026 Lanes Audio
// SPDX-License-Identifier: LicenseRef-Apache-2.0-with-Commons-Clause-1.0
#pragma once

#include "OptiLabCorePipeline.h"
#include <cstddef>
#include <utility>

class OptiLabCore {
public:
    enum class Mode {
        StreamPolish = 0,
        PodcastLeveler = 1,
        SmoothLimiter = 2,
    };
    struct Parameters {
        Mode mode = Mode::StreamPolish;
        double inputDriveDb = 0.0;
        double autoAdaptPct = 0.0;
    };
    struct Activity {
        double agcGain = 1.0;
        double densityGain = 1.0;
        double finalGain = 1.0;
    };

    static Mode sanitizeMode(int value) noexcept;
    static Parameters defaultParameters(Mode mode) noexcept;
    // Caller serializes preparation, reset, parameter updates and processing.
    void prepare(double sampleRate);
    void setParameters(const Parameters& p);
    Parameters parameters() const noexcept { return params_; }
    Activity activity() const noexcept;
    void setExperimentalMetricsEnabled(bool enabled) noexcept { pipeline_.setExperimentalMetricsEnabled(enabled); }
    OptiLabCoreEngine::ExperimentalFinalMetrics experimentalFinalMetrics() const noexcept { return pipeline_.experimentalFinalMetrics(); }
    OptiLabCoreEngine::ParameterValues experimentalEffectiveValues() const { return pipeline_.effectiveCoreValues(); }
    void setActivityTracking(bool enabled) noexcept;
    std::size_t latencySamples() const noexcept;
    void reset();
    std::pair<float,float> processSample(float left,float right);
    // Same-pass section observability; final output uses actual engine latency.
    std::pair<float,float> processSampleAnalyzed(float left, float right, OptiLabAnalysisFrame& analysis);
    std::size_t sectionBoundaryLatency(int boundary) const noexcept;

    void processPlanar(float* left,float* right,std::size_t frames);
    void processInterleaved(float* samples,std::size_t frames,std::size_t channels);

private:
    friend struct OptiLabCoreBehaviorTests;
    using Values = OptiLabCoreEngine::ParameterValues;
    struct Endpoints { Values low, high; };
    void rebuildEndpoints();
    void applyCurrentParameters();
    Values makePresetValues(OptiLabCorePipeline& scratch, OptiLabCorePipeline::Preset preset, const Values& overrides);
    static double clamp(double x,double lo,double hi) noexcept;
    static double smoothstep(double x) noexcept;
    void interpolateInto(Values& dst,const Values& lo,const Values& hi,double t,double adapt,Mode mode);

    OptiLabCorePipeline pipeline_;
    Parameters params_{};
    double sampleRate_ = 48000.0;
    bool prepared_ = false;
    bool hasProcessed_ = false;
    Values workingValues_, densityValues_;
    Endpoints stream_, podcast_, smooth_;
    Values streamMature_;
    Values podcastMiddle_;
    Values smoothMiddle_;
};
