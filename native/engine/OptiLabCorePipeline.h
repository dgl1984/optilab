#pragma once

#include <memory>

#include "OptiLabCoreEngine.h"

#include <cstddef>
#include <array>
#include <string>
#include <string_view>
#include <utility>

class OptiLabCorePipeline {
public:
    using Preset = optilab_parameters::PipelinePreset;

    struct Parameters {
        Preset preset = Preset::StreamPolish;
        double p002 = 0.0;
        bool overrideInputTrim = false;
        OptiLabCoreEngine::ParameterValues parameterOverrides;
    };

    static int presetIndex(Preset preset) noexcept;
    static Preset presetFromIndex(int index) noexcept;

    void prepare(double sampleRate);
    void reset();
    void setParameters(const Parameters& parameters);
    void setPreparedParameters(Preset preset, const OptiLabCoreEngine::ParameterValues& values, double p002) noexcept;
    const Parameters& parameters() const noexcept { return parameters_; }
    OptiLabCoreEngine::ParameterValues effectiveParameterValues() const;
    OptiLabCoreEngine::ParameterValues effectiveCoreValues() const;
    OptiLabCoreEngine::Activity activity() const noexcept;
    void setExperimentalMetricsEnabled(bool enabled) noexcept { translatedFoundation_->setExperimentalMetricsEnabled(enabled); }
    OptiLabCoreEngine::ExperimentalFinalMetrics experimentalFinalMetrics() const noexcept { return translatedFoundation_->experimentalFinalMetrics(); }
    void setActivityTracking(bool enabled) noexcept;
    std::size_t latencySamples() const noexcept;
    std::size_t boundaryLatency(int boundary) const noexcept;

    std::pair<float, float> processSample(float left, float right);
    std::pair<float, float> processSampleAnalyzed(
        float left, float right, OptiLabAnalysisFrame& analysis);
private:
    void applyParameters();

    // Allocate history storage at construction, never on the audio path.
    // High-rate histories exceed the default Windows thread stack budget.
    std::unique_ptr<OptiLabCoreEngine> translatedFoundation_ =
        std::make_unique<OptiLabCoreEngine>();
    Parameters parameters_;
    double sampleRate_ = 48000.0;
};
