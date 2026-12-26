// Same-pass taps at four processing boundaries for stage analysis.
#include "OptiLabCore.h"
#include "WavFile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
int main(int argc, char** argv) {
    if (argc != 4) { std::cerr << "Usage: stage-taps input.wav prefix adaptPct\n"; return 2; }
    try {
        WavData input = readWavFile(argv[1]);
        if (input.channels != 2) throw std::runtime_error("Stereo WAV required");
        std::size_t consumed = 0;
        const std::string adaptText = argv[3];
        const double adapt = std::stod(adaptText, &consumed);
        if (consumed != adaptText.size() || !std::isfinite(adapt) || adapt < 0 || adapt > 100)
            throw std::runtime_error("Auto-Adapt must be a finite number from 0 to 100");
        OptiLabCore core;
        auto settings = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
        settings.autoAdaptPct=adapt;
        core.setParameters(settings);
        core.prepare(input.sampleRate);
        const std::size_t n = input.samples.size()/2;
        const std::size_t total = core.latencySamples();
        const std::array<int,3> boundaries {3,4,5};
        std::array<std::size_t,4> extra{};
        for (int i=0;i<3;++i) {
            const std::size_t stage=core.sectionBoundaryLatency(boundaries[i]);
            if(stage>total) throw std::runtime_error("Stage delay exceeds reported Core delay");
            extra[i] = total - stage;
        }
        extra[3] = 0;
        std::array<WavData,4> stages;
        for (auto& w:stages) {w.sampleRate=input.sampleRate; w.channels=2; w.samples.assign((n+total)*2,0.0f);}
        OptiLabAnalysisFrame frame;
        for(std::size_t t=0;t<n+total;++t) {
            float l=t<n ? input.samples[t*2] : 0.f;
            float r=t<n ? input.samples[t*2+1] : 0.f;
            const auto final = core.processSampleAnalyzed(l,r,frame);
            const std::array<OptiLabStereoSample,4> v {{frame.sections[2].output, frame.sections[3].output, frame.sections[4].output, {final.first,final.second}}};
            for(int i=0;i<4;++i) {
                const std::size_t dest=t+extra[i];
                if(dest>=n+total)continue;
                stages[i].samples[2*dest]=v[i].left;
                stages[i].samples[2*dest+1]=v[i].right;
            }
        }
        const std::array<const char*,4> names {"01_PreDensity_PostBass", "02_PostDensity", "03_PostStereo_PreFinal", "04_UnifiedFull"};
        for(int i=0;i<4;++i) {
            stages[i].samples.erase(stages[i].samples.begin(),stages[i].samples.begin()+2*total);
            const auto name=std::string(argv[2])+"_"+names[i]+".wav";
            writeWavFile(name,stages[i]);
            double sum=0,peak=0;
            for(float x:stages[i].samples){sum+=double(x)*x;peak=std::max(peak,std::abs(double(x)));}
            const auto rms=10*std::log10(std::max(sum/static_cast<double>(stages[i].samples.size()),1e-20));
            const auto peakDb=20*std::log10(std::max(peak,1e-20));
            std::cout<<name<<" rms="<<rms<<" dBFS peak="<<peakDb<<" dBFS extra-align="<<extra[i]<<" samples\n";
        }
        std::cout<<"Core full latency="<<total<<" samples\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}
}
