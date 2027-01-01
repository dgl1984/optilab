#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <algorithm>
#include <stdexcept>

namespace {
struct RestoreListener final : juce::AudioProcessorListener {
    bool valuesChanged = false;
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override {
        valuesChanged = valuesChanged || details.programChanged;
    }
};

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void testAccessibleEditor() {
    OptiLabCoreAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    // JUCE creates accessibility handlers only when a native peer exists.
    editor->addToDesktop(juce::ComponentPeer::windowIsTemporary);
    require(editor->getWindowHandle() != nullptr, "Missing native editor peer");
    auto control = [&](const juce::String& name) -> juce::Component& {
        for (auto* child : editor->getChildren())
            if (child->getName() == name) return *child;
        throw std::runtime_error("Missing editor control: " + name.toStdString());
    };
    int order = 0;
    for (const auto* name : {"Mode", "Input Drive", "Auto-Adapt"}) {
        auto& c = control(name);
        require(c.isVisible() && c.getWantsKeyboardFocus() && c.getExplicitFocusOrder() == ++order,
                "Incorrect keyboard order");
        auto* handler = c.getAccessibilityHandler();
        if (!handler || handler->getTitle() != name)
            throw std::runtime_error(std::string("Missing accessible name for ") + name);
    }
    auto& mode = control("Mode");
    require(mode.keyPressed(juce::KeyPress(juce::KeyPress::endKey))
            && processor.state().getRawParameterValue("mode")->load() == 2.0f,
            "Mode End did not select the last mode");

    auto exercise = [&](const juce::String& name, const char* id, const char* spoken,
                        double initial, const char* exact, double expected) {
        auto& slider = control(name);
        auto& field = dynamic_cast<juce::TextEditor&>(control("Exact " + name + " value"));
        auto* handler = slider.getAccessibilityHandler();
        require(handler && handler->getRole() == juce::AccessibilityRole::slider, "Missing slider role");
        auto* value = handler->getValueInterface();
        require(value && !value->isReadOnly(), "Slider unavailable to assistive technology");
        const auto check = [&](double target) {
            auto* current = slider.getAccessibilityHandler();
            require(current && current->getValueInterface()
                    && std::abs(current->getValueInterface()->getCurrentValue() - target) < 0.001
                    && std::abs(processor.state().getRawParameterValue(id)->load() - target) < 0.001,
                    "Accessible value and host parameter disagree");
        };
        value->setValueAsString(spoken);
        check(initial);
        require(value->getCurrentValueAsString() == spoken, "Missing units or incorrect value");
        value->setValueAsString("4oops");
        check(initial);
        for (bool apply : {false, true}) {
            require(slider.keyPressed(juce::KeyPress(apply ? juce::KeyPress::returnKey : juce::KeyPress::F2Key))
                    && field.isVisible() && !slider.isVisible(), "Exact entry did not open");
            auto* entry = field.getAccessibilityHandler();
            require(entry && entry->getTitle() == field.getName(), "Missing accessible entry name");
            field.setText(exact, false);
            require(field.keyPressed(juce::KeyPress(apply ? juce::KeyPress::returnKey : juce::KeyPress::escapeKey))
                    && !field.isVisible() && slider.isVisible(), "Exact entry did not close");
            check(apply ? expected : initial);
        }
    };
    exercise("Input Drive", "inputDrive", "-3.5 dB", -3.5, "2.5", 2.5);
    exercise("Auto-Adapt", "autoAdapt", "42 percent", 42, "71", 71);
}

void testUnpreparedPassthrough() {
    OptiLabCoreAudioProcessor processor;
    juce::MidiBuffer midi;
    for (double rate : {4000.0, 48000.0}) {
        processor.prepareToPlay(rate, 64);
        if (rate == 48000.0) processor.releaseResources();
        juce::AudioBuffer<float> single(2, 64);
        juce::AudioBuffer<double> dual(2, 64);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 64; ++i) {
                single.setSample(ch, i, float(i - 32 + ch) / 64.0f);
                dual.setSample(ch, i, double(i - 32 + ch) / 64.0);
            }
        processor.processBlock(single, midi);
        processor.processBlock(dual, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 64; ++i) {
                require(single.getSample(ch, i) == float(i - 32 + ch) / 64.0f, "Inactive float path muted audio");
                require(dual.getSample(ch, i) == double(i - 32 + ch) / 64.0, "Inactive double path muted audio");
            }
    }
    processor.prepareToPlay(48000.0, 64);
    require(processor.getLatencySamples() > 0, "Supported-rate preparation did not recover");
}

void testLiveModeLatency() {
    struct LatencyListener final : juce::AudioProcessorListener {
        int changes = 0;
        void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override {
            if (details.latencyChanged) ++changes;
        }
    } listener;
    OptiLabCoreAudioProcessor processor;
    processor.addListener(&listener);
    processor.setRateAndBufferSizeDetails(48000.0, 64);
    processor.prepareToPlay(48000.0, 64);
    auto& state = processor.state();
    auto* mode = state.getParameter("mode");
    auto* adapt = state.getParameter("autoAdapt");
    juce::AudioBuffer<float> block(2, 64);
    juce::MidiBuffer midi;
    // Deliberately do not pump the message loop: offline and busy-host audio
    // processing must report its active delay without an asynchronous probe.
    auto reference = std::make_unique<OptiLabCore>();
    reference->prepare(48000.0);
    for (int selected : {1, 2, 0, 2, 1, 0}) {
        mode->setValueNotifyingHost(mode->convertTo0to1(float(selected)));
        for (float amount : {0.0f, 50.0f, 100.0f}) {
            const int changesBefore = listener.changes;
            const int latencyBefore = processor.getLatencySamples();
            adapt->setValueNotifyingHost(adapt->convertTo0to1(amount));
            block.clear();
            processor.processBlock(block, midi);
            auto parameters = OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(selected));
            parameters.autoAdaptPct = amount;
            reference->setParameters(parameters);
            const int expected = static_cast<int>(reference->latencySamples());
            require(processor.getLatencySamples() == expected,
                    "Host latency does not match active mode before message dispatch");
            require((listener.changes != changesBefore) == (latencyBefore != expected),
                    "Host latency notification did not match the actual delay change");
        }
    }
    processor.removeListener(&listener);
}

void testStateRestoreQuantization() {
    constexpr double rate = 48000.0;
    OptiLabCoreAudioProcessor processor;
    processor.prepareToPlay(rate, 64);
    OptiLabCore reference;
    auto params = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    reference.setParameters(params);
    reference.prepare(rate);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer(2, 64);
    auto compare = [&] {
        float expectedL[64], expectedR[64];
        for (int i = 0; i < 64; ++i) {
            const float left = float(.2 * std::sin(i * .13));
            const float right = float(.15 * std::cos(i * .07));
            buffer.setSample(0, i, left); buffer.setSample(1, i, right);
            const auto expected = reference.processSample(left, right);
            expectedL[i] = expected.first; expectedR[i] = expected.second;
        }
        processor.processBlock(buffer, midi);
        for (int i = 0; i < 64; ++i)
            require(buffer.getSample(0, i) == expectedL[i] && buffer.getSample(1, i) == expectedR[i],
                    "Saved-state quantization did not match the active host parameter");
    };
    for (int i = 0; i < 32; ++i) compare();
    auto state = processor.state().copyState();
    const float fineDrive = 0.000005f;
    state.getChildWithProperty("id", "inputDrive").setProperty("value", fineDrive, nullptr);
    auto xml = state.createXml();
    juce::MemoryBlock saved;
    juce::AudioProcessor::copyXmlToBinary(*xml, saved);
    processor.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    params.inputDriveDb = processor.state().getRawParameterValue("inputDrive")->load();
    std::cout << "Fine restored drive requested=" << fineDrive << " actual=" << params.inputDriveDb << "\n";
    require(params.inputDriveDb == 0.0, "Saved input drive was not quantized to its published step");
    reference.setParameters(params);
    for (int i = 0; i < 64; ++i) compare();
}

// Exercise the editor attachment, host parameter, processor cache, and live DSP
// together. Direct Core parameter tests cannot detect a disconnected UI slider.
void testLiveAdaptSlider() {
    constexpr double rate = 48000.0;
    constexpr int blockSize = 512;
    for (int modeIndex : {0, 1, 2}) {
        OptiLabCoreAudioProcessor processor;
        auto& state = processor.state();
        auto* mode = state.getParameter("mode");
        auto* input = state.getParameter("inputDrive");
        mode->setValueNotifyingHost(mode->convertTo0to1(float(modeIndex)));
        // Smooth is drive-dependent: probe it above threshold, not at quiet unity.
        const float drive = modeIndex == 2 ? 12.0f : OptiLabCoreAudioProcessor::modeStartInputDb(modeIndex);
        input->setValueNotifyingHost(input->convertTo0to1(drive));
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        juce::Slider* slider = nullptr;
        for (auto* child : editor->getChildren())
            if (auto* candidate = dynamic_cast<juce::Slider*>(child))
                if (candidate->getName() == "Auto-Adapt") slider = candidate;
        require(slider != nullptr, "Auto-Adapt editor slider was not found");
        processor.prepareToPlay(rate, blockSize);
        OptiLabCore expected, fixedZero;
        auto parameters = OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(modeIndex));
        parameters.inputDriveDb = drive;
        expected.setParameters(parameters); expected.prepare(rate);
        fixedZero.setParameters(parameters); fixedZero.prepare(rate);
        juce::AudioBuffer<float> block(2, blockSize);
        juce::MidiBuffer midi;
        int position = 0;
        double maximumError = 0, difference = 0, baselineEnergy = 0;
        for (double adapt : {0.0, 50.0, 100.0, 0.0}) {
            slider->setValue(adapt, juce::sendNotificationSync);
            require(std::abs(state.getRawParameterValue("autoAdapt")->load() - adapt) < 1.0e-6,
                    "Editor Auto-Adapt did not reach the host parameter");
            parameters.autoAdaptPct = adapt;
            expected.setParameters(parameters);
            for (int b = 0; b < 750; ++b) {
                float reference[2][blockSize], baseline[2][blockSize];
                for (int i = 0; i < blockSize; ++i, ++position) {
                    const double t = position / rate;
                    const double envelope = .12 + .10 * (1 + std::sin(t * 2.3));
                    const float l = float(envelope * (std::sin(t * 2 * 3.141592653589793 * 173)
                        + .3 * std::sin(t * 2 * 3.141592653589793 * 3700)));
                    const float r = float(.9 * l + .03 * std::sin(t * 2 * 3.141592653589793 * 83));
                    block.setSample(0, i, l); block.setSample(1, i, r);
                    const auto a = expected.processSample(l, r), z = fixedZero.processSample(l, r);
                    reference[0][i] = a.first; reference[1][i] = a.second;
                    baseline[0][i] = z.first; baseline[1][i] = z.second;
                }
                processor.processBlock(block, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < blockSize; ++i) {
                        const double actual = block.getSample(ch, i);
                        require(std::isfinite(actual), "Live Auto-Adapt emitted nonfinite output");
                        maximumError = std::max(maximumError, std::abs(actual - reference[ch][i]));
                        if (adapt == 100 && b >= 375) {
                            const double d = actual - baseline[ch][i];
                            difference += d * d;
                            baselineEnergy += double(baseline[ch][i]) * baseline[ch][i];
                        }
                    }
            }
        }
        const double relativeDifference = std::sqrt(difference / std::max(baselineEnergy, 1.0e-30));
        std::cout << "Live editor Auto-Adapt mode=" << modeIndex << " max Core error=" << maximumError
                  << " difference from fixed 0%=" << relativeDifference << '\n';
        require(maximumError < 1.0e-6, "Live editor Auto-Adapt audio disagreed with shared Core");
        require(relativeDifference > .01, "Auto-Adapt 100% audio did not differ from fixed 0%");
    }
}
}

int main() {
    try {
        juce::ScopedJuceInitialiser_GUI gui;
        testAccessibleEditor();
        testUnpreparedPassthrough();
        testStateRestoreQuantization();
        testLiveAdaptSlider();
        testLiveModeLatency();
        OptiLabCoreAudioProcessor processor;
        auto& state = processor.state();
        auto* mode = state.getParameter("mode");
        auto* input = state.getParameter("inputDrive");
        auto* adapt = state.getParameter("autoAdapt");
        require(mode && input && adapt, "Expected three host parameters were not enrolled");
        require(processor.getParameters().size() == 3, "Unexpected JUCE host parameter count");
        require(std::abs(OptiLabCoreAudioProcessor::modeStartInputDb(0) - 0.0f) < 1.0e-6f,
                "Stream start input changed");
        require(std::abs(OptiLabCoreAudioProcessor::modeStartInputDb(1) - 3.5f) < 1.0e-6f,
                "Podcast start input changed");
        require(std::abs(OptiLabCoreAudioProcessor::modeStartInputDb(2) - 0.0f) < 1.0e-6f,
                "Smooth start input changed");

        require(std::abs(state.getRawParameterValue("mode")->load() - 0.0f) < 1.0e-6f,
                "Fresh JUCE instance is not Stream");
        require(std::abs(state.getRawParameterValue("inputDrive")->load() - 0.0f) < 1.0e-6f,
                "Fresh JUCE instance input is not 0 dB");
        require(std::abs(state.getRawParameterValue("autoAdapt")->load() - 0.0f) < 1.0e-6f,
                "Fresh JUCE instance Auto-Adapt is not 0%");

        processor.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buffer(2, 2048);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float x = static_cast<float>(0.3 * std::sin(2.0 * 3.141592653589793 * 440.0 * i / 48000.0));
            buffer.setSample(0, i, x);
            buffer.setSample(1, i, -0.7f*x);
        }
        juce::MidiBuffer midi;
        processor.processBlock(buffer, midi);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                require(std::isfinite(buffer.getSample(ch, i)), "JUCE processBlock emitted non-finite sample");

        processor.reset();
        buffer.clear();
        processor.processBlock(buffer, midi);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                require(buffer.getSample(ch, i) == 0.0f, "Host reset retained stale audio");

        juce::MemoryBlock saved;
        input->setValueNotifyingHost(input->convertTo0to1(6.0f));
        adapt->setValueNotifyingHost(adapt->convertTo0to1(55.0f));
        processor.getStateInformation(saved);

        OptiLabCoreAudioProcessor restored;
        RestoreListener restoreListener;
        restored.addListener(&restoreListener);
        restored.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        require(restoreListener.valuesChanged, "State restore did not request host parameter refresh");
        restored.removeListener(&restoreListener);
        require(std::abs(restored.state().getRawParameterValue("inputDrive")->load() - 6.0f) < 0.11f,
                "JUCE state round-trip lost Input Drive");
        require(std::abs(restored.state().getRawParameterValue("autoAdapt")->load() - 55.0f) < 0.51f,
                "JUCE state round-trip lost Auto-Adapt");

        juce::MemoryBlock resaved;
        restored.getStateInformation(resaved);
        require(saved == resaved, "State resave changed serialized bytes");

        OptiLabCoreAudioProcessor rateProbe;
        for (double rate : {1000.0, 7999.0, 768001.0,
                            std::numeric_limits<double>::infinity(),
                            std::numeric_limits<double>::quiet_NaN()}) {
            rateProbe.prepareToPlay(rate, 64);
            require(rateProbe.getLatencySamples() == 0, "Unsupported rate retained latency");
            juce::AudioBuffer<float> f(2, 64);
            juce::AudioBuffer<double> d(2, 64);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 64; ++i) { f.setSample(ch, i, 0.5f); d.setSample(ch, i, 0.5); }
            rateProbe.processBlock(f, midi);
            rateProbe.processBlock(d, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 64; ++i)
                    require(f.getSample(ch, i) == 0.5f && d.getSample(ch, i) == 0.5,
                            "Unsupported rate did not pass through unchanged");
        }
        rateProbe.prepareToPlay(48000, 2048);
        require(rateProbe.getLatencySamples() > 0, "Supported rate did not recover latency");
        juce::AudioBuffer<float> recovered(2, 2048);
        for (int i = 0; i < 2048; ++i) {
            const auto x = float(0.2 * std::sin(i * 0.13));
            recovered.setSample(0, i, x); recovered.setSample(1, i, -x);
        }
        rateProbe.processBlock(recovered, midi);
        bool nonzero = false;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 2048; ++i) {
                require(std::isfinite(recovered.getSample(ch, i)), "Rate recovery emitted non-finite audio");
                nonzero = nonzero || recovered.getSample(ch, i) != 0;
            }
        require(nonzero, "Supported rate stayed silent after recovery");

        std::cout << "OptiLab JUCE wrapper regression: PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "OptiLab JUCE wrapper regression: FAIL: " << e.what() << '\n';
        return 1;
    }
}
