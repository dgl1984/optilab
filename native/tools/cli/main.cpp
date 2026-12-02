// Copyright 2026 Lanes Audio
// SPDX-License-Identifier: LicenseRef-Apache-2.0-with-Commons-Clause-1.0
// Licensed under the Apache License, Version 2.0 with the Commons Clause
// License Condition v1.0. See LICENSE and NOTICE in the repository root.



#include "OptiLabCore.h"
#include "WavFile.h"

#include <exception>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {

void printUsage() {
    std::cerr
        << "Usage:\n"
        << "  optilab-core-cli input.wav output.wav [--mode stream|podcast|limiter] [--input dB] [--adapt pct]\n";
}

OptiLabCore::Mode parseMode(const std::string& value) {
    if (value == "podcast" || value == "podcast-leveler") {
        return OptiLabCore::Mode::PodcastLeveler;
    }
    if (value == "stream" || value == "stream-polish") {
        return OptiLabCore::Mode::StreamPolish;
    }
    if (value == "limiter" || value == "smooth-limiter") {
        return OptiLabCore::Mode::SmoothLimiter;
    }
    throw std::runtime_error("Unknown mode: " + value);
}

}

static double parseBoundedNumber(const std::string& text, double lo, double hi) {
    std::size_t consumed = 0;
    const double value = std::stod(text, &consumed);
    if (consumed != text.size() || !std::isfinite(value) || value < lo || value > hi)
        throw std::runtime_error("Invalid or out-of-range number: " + text);
    return value;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        printUsage();
        return 2;
    }

    try {
        const std::string inputPath = argv[1];
        const std::string outputPath = argv[2];

        OptiLabCore::Parameters params;
        bool inputWasSet = false;

        for (int i = 3; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--mode" && i + 1 < argc) {
                params.mode = parseMode(argv[++i]);
            } else if (arg == "--input" && i + 1 < argc) {
                params.inputDriveDb = parseBoundedNumber(argv[++i], -18.0, 18.0);
                inputWasSet = true;
            } else if (arg == "--adapt" && i + 1 < argc) {
                params.autoAdaptPct = parseBoundedNumber(argv[++i], 0.0, 100.0);
            } else {
                throw std::runtime_error("Unknown or incomplete argument: " + arg);
            }
        }

        if (!inputWasSet) {
            params.inputDriveDb = OptiLabCore::defaultParameters(params.mode).inputDriveDb;
        }

        WavData wav = readWavFile(inputPath);
        if (wav.channels < 1 || wav.channels > 2) {
            throw std::runtime_error("Only mono and stereo WAV files are supported.");
        }
        if (wav.samples.size() % wav.channels != 0) {
            throw std::runtime_error("Input WAV sample count is not divisible by channel count.");
        }

        OptiLabCore core;
        core.setParameters(params);
        core.prepare(static_cast<double>(wav.sampleRate));
        const auto inputSamples = wav.samples.size();
        const auto delaySamples = core.latencySamples() * wav.channels;
        wav.samples.resize(inputSamples + delaySamples, 0.0f);
        core.processInterleaved(wav.samples.data(), wav.samples.size() / wav.channels, wav.channels);
        // Export one aligned output frame for each input frame, including the delayed end.
        wav.samples.erase(wav.samples.begin(), wav.samples.begin() + delaySamples);
        writeWavFile(outputPath, wav);

        std::cout << "Processed " << (wav.samples.size() / wav.channels) << " frames at "
                  << wav.sampleRate << " Hz. Latency: " << core.latencySamples() << " samples.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
