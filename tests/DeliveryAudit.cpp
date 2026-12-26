// Copyright 2026 Lanes Audio
// SPDX-License-Identifier: LicenseRef-Apache-2.0-with-Commons-Clause-1.0
#include "OptiLabCore.h"
#include "WavFile.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void audit(const std::string& input, const std::string& output, int mode, double adapt,
           const std::string& report) {
    if (mode < 0 || mode > 2 || !std::isfinite(adapt) || adapt < 0 || adapt > 100)
        throw std::runtime_error("Invalid mode or Auto-Adapt");
    auto wav = readWavFile(input);
    if (wav.channels != 2 || wav.samples.empty() || wav.samples.size() % 2 != 0)
        throw std::runtime_error("Nonempty stereo WAV required");
    OptiLabCore core;
    auto params = OptiLabCore::defaultParameters(OptiLabCore::sanitizeMode(mode));
    params.autoAdaptPct = adapt;
    core.setParameters(params);
    core.prepare(wav.sampleRate);
    core.setExperimentalMetricsEnabled(true);
    const auto values = core.experimentalEffectiveValues();
    const auto latency = core.latencySamples();
    const auto count = wav.samples.size();
    wav.samples.resize(count + 2 * latency);
    double peak = 0.0, power = 0.0;
    for (std::size_t i = 0; i < wav.samples.size(); i += 2) {
        const auto y = core.processSample(wav.samples[i], wav.samples[i + 1]);
        if (!std::isfinite(y.first) || !std::isfinite(y.second))
            throw std::runtime_error("Nonfinite output");
        wav.samples[i] = y.first;
        wav.samples[i + 1] = y.second;
    }
    wav.samples.erase(wav.samples.begin(), wav.samples.begin() + 2 * latency);
    for (float x : wav.samples) {
        peak = std::max(peak, std::abs(double(x)));
        power += double(x) * x;
    }
    writeWavFile(output, wav);
    const auto m = core.experimentalFinalMetrics();
    std::ofstream f(report);
    if (!f) throw std::runtime_error("Cannot open delivery report");
    f << std::setprecision(12);
    f << "rate,mode,adapt,latency,peak,rms,frames,accepted_frames,completed_events,accepted_events,"
         "candidate_delta_energy,accepted_delta_energy,input_energy,max_acceptance,min_burden,"
         "first_min_gain,second_min_gain,delivery_min_gain,style,depth,horizon,hybrid_lookahead,hybrid_release\n";
    auto val = [&](const char* key) {
        auto it = values.find(key);
        if (it == values.end() || !std::isfinite(it->second))
            throw std::runtime_error(std::string("Missing or invalid delivery metric: ") + key);
        return it->second;
    };
    f << wav.sampleRate << ',' << mode << ',' << adapt << ',' << latency << ',' << peak << ','
      << std::sqrt(power / wav.samples.size()) << ',' << m.frames << ',' << m.acceptedFrames << ','
      << m.completedEvents << ',' << m.acceptedEvents << ',' << m.candidateDeltaEnergy << ','
      << m.acceptedDeltaEnergy << ',' << m.inputEnergy << ',' << m.maximumAcceptance << ','
      << m.minimumBurden << ',' << m.firstMinimumGain << ',' << m.secondMinimumGain << ','
      << m.deliveryMinimumGain << ',' << val("p062") << ',' << val("c34") << ',' << val("c07")
      << ',' << val("c21") << ',' << val("c16") << '\n';
    f.close();
    if (!f) throw std::runtime_error("Cannot write delivery report");
}

void selfTest(const std::filesystem::path& directory) {
    const auto input = (directory / "delivery-audit-input.wav").string();
    const auto output = (directory / "delivery-audit-output.wav").string();
    const auto report = (directory / "delivery-audit-report.csv").string();
    WavData wav;
    wav.sampleRate = 48000;
    wav.channels = 2;
    wav.samples.resize(9600);
    for (std::size_t i = 0; i < wav.samples.size(); i += 2) {
        wav.samples[i] = float(0.7 * std::sin(i * 0.013));
        wav.samples[i + 1] = float(0.6 * std::sin(i * 0.017));
    }
    writeWavFile(input, wav);
    for (int mode = 0; mode < 3; ++mode) {
        audit(input, output, mode, 100.0, report);
        const auto processed = readWavFile(output);
        if (processed.channels != wav.channels || processed.sampleRate != wav.sampleRate ||
            processed.samples.size() != wav.samples.size())
            throw std::runtime_error("Delivery audit changed WAV shape");
        bool audible = false;
        for (float x : processed.samples) {
            if (!std::isfinite(x) || std::abs(x) > 1.0f)
                throw std::runtime_error("Delivery audit produced invalid output");
            audible = audible || std::abs(x) > 0.001f;
        }
        if (!audible) throw std::runtime_error("Delivery audit produced silence");
        std::ifstream f(report);
        std::string header, row;
        if (!std::getline(f, header) || !std::getline(f, row) ||
            header.rfind("rate,mode,adapt,latency,peak,rms,", 0) != 0 ||
            row.rfind("48000," + std::to_string(mode) + ",100,", 0) != 0 ||
            std::count(header.begin(), header.end(), ',') != std::count(row.begin(), row.end(), ','))
            throw std::runtime_error("Delivery audit CSV contract failed");
    }
    for (const auto& path : {input, output, report}) std::filesystem::remove(path);
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string(argv[1]) == "--self-test") {
            selfTest(argv[2]);
        } else {
            if (argc != 6) throw std::runtime_error("input.wav output.wav mode(0..2) adapt report.csv");
            std::size_t modeEnd = 0, adaptEnd = 0;
            const int mode = std::stoi(argv[3], &modeEnd);
            const double adapt = std::stod(argv[4], &adaptEnd);
            if (modeEnd != std::string(argv[3]).size() || adaptEnd != std::string(argv[4]).size())
                throw std::runtime_error("Invalid audit argument");
            audit(argv[1], argv[2], mode, adapt, argv[5]);
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
