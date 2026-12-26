#include "OptiLabCorePipeline.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

int OptiLabCorePipeline::presetIndex(Preset preset) noexcept {
    return optilab_parameters::profileIndex(preset);
}

OptiLabCorePipeline::Preset OptiLabCorePipeline::presetFromIndex(int index) noexcept {
    return optilab_parameters::profileAt(index).preset;
}

void OptiLabCorePipeline::prepare(double sampleRate) {
    if (!OptiLabCoreEngine::isSampleRateSupported(sampleRate)) {
        throw std::invalid_argument("Unsupported OptiLab sample rate");
    }
    sampleRate_ = sampleRate;
    translatedFoundation_->prepare(sampleRate_);
    applyParameters();
    reset();
}

void OptiLabCorePipeline::reset() {
    translatedFoundation_->reset();
}

void OptiLabCorePipeline::setParameters(const Parameters& parameters) {
    parameters_ = parameters;
    applyParameters();
}

void OptiLabCorePipeline::setPreparedParameters(Preset preset, const OptiLabCoreEngine::ParameterValues& values, double p002) noexcept {
    const auto* factory = optilab_parameters::findProfile(preset);
    if (!factory || !std::isfinite(p002)) return;
    p002 = std::clamp(p002, -18.0, 18.0);
    if (!translatedFoundation_->setPreparedParameters(factory->mode, values, p002, presetIndex(preset))) return;
    storePreparedParameters(preset, values, p002);
}

void OptiLabCorePipeline::setPreparedParameters(Preset preset, const OptiLabCoreEngine::ParameterValues& values, double p002, double autoAdaptPct) noexcept {
    applyPreparedRecipe(preset, values, p002, autoAdaptPct, false);
}

void OptiLabCorePipeline::applyPreparedRecipe(Preset preset, const OptiLabCoreEngine::ParameterValues& values, double p002, double autoAdaptPct, bool fromCore) noexcept {
    const auto* factory = optilab_parameters::findProfile(preset);
    if (!factory || !std::isfinite(p002)) return;
    p002 = std::clamp(p002, -18.0, 18.0);
    if (!translatedFoundation_->setPreparedParameters(factory->mode, values, p002, presetIndex(preset), autoAdaptPct)) return;
    // Arbitrary prepared batches may need detector history on the next update.
    translatedFoundation_->publicSmoothRecipe_ = fromCore && preset == Preset::SmoothBase;
    storePreparedParameters(preset, values, p002);
}

void OptiLabCorePipeline::storePreparedParameters(Preset preset, const OptiLabCoreEngine::ParameterValues& values, double p002) {
    parameters_.preset = preset;
    parameters_.p002 = p002;
    for (auto& [key, value] : parameters_.parameterOverrides) {
        const auto it = values.find(key);
        if (it != values.end()) value = it->second;
    }
    if (auto it = parameters_.parameterOverrides.find("p002"); it != parameters_.parameterOverrides.end())
        it->second = p002;
    if (auto it = parameters_.parameterOverrides.find("p001"); it != parameters_.parameterOverrides.end())
        it->second = presetIndex(preset);
}

std::size_t OptiLabCorePipeline::latencySamples() const noexcept {
    return translatedFoundation_->latencySamples();
}

OptiLabCoreEngine::ParameterValues OptiLabCorePipeline::effectiveParameterValues() const {
    return translatedFoundation_->effectiveParameterValues();
}

OptiLabCoreEngine::ParameterValues OptiLabCorePipeline::effectiveCoreValues() const {
    return translatedFoundation_->effectiveCoreValues();
}

OptiLabCoreEngine::Activity OptiLabCorePipeline::activity() const noexcept {
    return translatedFoundation_->activity();
}

void OptiLabCorePipeline::setActivityTracking(bool enabled) noexcept {
    translatedFoundation_->setActivityTracking(enabled);
}

std::pair<float, float> OptiLabCorePipeline::processSample(float left, float right) {
    return translatedFoundation_->processSample(left, right);
}

std::size_t OptiLabCorePipeline::boundaryLatency(int boundary) const noexcept {
    return translatedFoundation_->boundaryLatency(boundary);
}

std::pair<float, float> OptiLabCorePipeline::processSampleAnalyzed(
    float left, float right, OptiLabAnalysisFrame& analysis) {
    return translatedFoundation_->processSampleAnalyzed(left, right, analysis);
}

void OptiLabCorePipeline::applyParameters() {
    OptiLabCoreEngine::Parameters foundation;
    auto presetSelIt = parameters_.parameterOverrides.find("p001");
    if (presetSelIt != parameters_.parameterOverrides.end()) {
        const int sel = static_cast<int>(std::floor(presetSelIt->second + 0.5));
        if (sel >= 0 && sel < static_cast<int>(optilab_parameters::profileCount))
            parameters_.preset = presetFromIndex(sel);
    }
    const auto* factory = optilab_parameters::findProfile(parameters_.preset);
    if (!factory) factory = optilab_parameters::findProfile(Preset::StreamUpper);
    foundation.mode = factory->mode;
    const double presetInputTrimDb = optilab_parameters::get(
        optilab_parameters::Index::p002).defaults.forMode(static_cast<int>(factory->mode));
    const int presetLookaheadMode = factory->lookaheadProfile;
    foundation.inputDriveDb = parameters_.overrideInputTrim
        ? parameters_.p002 : presetInputTrimDb;
    foundation.autoAdaptPct = 0.0;
    foundation.overrides.clear();
    foundation.internalOverrides.clear();
    for (const auto& [key, value] : parameters_.parameterOverrides) {
        if (OptiLabCoreEngine::isCoreInternalKey(key)) foundation.internalOverrides[key] = value;
        else foundation.overrides[key] = value;
    }
    foundation.overrides["p001"] = optilab_parameters::findProfile(parameters_.preset)
        ? static_cast<double>(presetIndex(parameters_.preset))
        : static_cast<double>(presetIndex(Preset::StreamPolish));
    if (foundation.overrides.find("p003") == foundation.overrides.end()) {
        foundation.overrides["p003"] = static_cast<double>(presetLookaheadMode);
    }
    if (parameters_.overrideInputTrim) {
        foundation.overrides["p002"] = parameters_.p002;
    }
    // Core always processes the full chain. The analysis renderer observes
    // stage boundaries without changing the routing or exposing extra controls.
    translatedFoundation_->setParameters(foundation);
    for (std::size_t index = 0; index < foundation.sectionBypass.size(); ++index)
        translatedFoundation_->setSectionBypass(index, false);
    translatedFoundation_->setOutputTap(OptiLabCoreEngine::OutputTap::FullChain);
}
