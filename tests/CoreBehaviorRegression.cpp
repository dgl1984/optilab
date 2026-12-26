#include <cstdlib>
#include <new>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <cstdint>
#include <initializer_list>
#include <utility>

#include "OptiLabCore.h"

static thread_local bool trackAllocations=false;
static thread_local std::size_t allocationCount=0;
void* operator new(std::size_t size) {
    if(trackAllocations) ++allocationCount;
    if(auto* p=std::malloc(size?size:1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
void operator delete[](void* p,std::size_t) noexcept { std::free(p); }

struct OptiLabCoreBehaviorTests {
static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void requireFinite(const std::pair<float, float>& y, const char* message) {
    require(std::isfinite(y.first) && std::isfinite(y.second), message);
}



static double expectedRecipeValue(std::string_view key,double value) {
    // Experimental Core now requests M/S; keep the authored transfer style.
    if(key=="p062") return std::fmod(value,4.)+4.;
    return value;
}
static double recipeSmoothstep(double x) { x=std::clamp(x,0.0,1.0);return x*x*(3.0-2.0*x); }
static double expectedSmoothValue(std::string_view key,double value,double adapt,double /*limiterMix*/) {
    if(key=="p050") return value*recipeSmoothstep(adapt/90.0);
    if(key=="p033" || key=="p035" || key=="p037" || key=="p039"
        || key=="p040" || key=="p041" || key=="p052" || key=="p053"
        || key=="p069") return 0.0;
    return expectedRecipeValue(key,value);
}
static double expectedPodcastValue(std::string_view key,double value,double adapt) {
    const double push=recipeSmoothstep(adapt/100.0);
    if(key=="p009") return 25.0+40.0*push;
    if(key=="p040") return 10.0+14.0*push;
    if(key=="p041") return 5.8+4.2*push;
    if(key=="p052") return 10.0*push;
    if(key=="p053") return value+0.8*recipeSmoothstep((adapt-50.0)/10.0)*(1.0-recipeSmoothstep((adapt-80.0)/20.0));
    return expectedRecipeValue(key,value);
}
// Sustained spectral balance must survive increased limiter drive and Adapt.
// Measure the same-pass Density boundaries so final limiting cannot hide a tilt.
static void testSmoothDensityTonalBalance() {
    constexpr double rate=48000.0, pi=3.14159265358979323846;
    const std::array<double,3> hz{170.0,997.0,5003.0};
    for (double adapt : {0.0,50.0,100.0}) {
        OptiLabCore core;
        auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::SmoothLimiter);
        p.autoAdaptPct=adapt; p.inputDriveDb=12.0;
        core.setParameters(p); core.prepare(rate);
        std::array<double,3> inCos{},inSin{},outCos{},outSin{};
        for(int n=0;n<144000;++n) {
            double x=0.0;
            for(double f:hz) x+=0.22*std::sin(2*pi*f*n/rate);
            OptiLabAnalysisFrame frame;
            core.processSampleAnalyzed(static_cast<float>(x),static_cast<float>(x),frame);
            if(n<96000) continue;
            for(std::size_t i=0;i<hz.size();++i) {
                const double phase=2*pi*hz[i]*n/rate;
                inCos[i]+=frame.sections[3].input.left*std::cos(phase);
                inSin[i]+=frame.sections[3].input.left*std::sin(phase);
                outCos[i]+=frame.sections[3].output.left*std::cos(phase);
                outSin[i]+=frame.sections[3].output.left*std::sin(phase);
            }
        }
        std::array<double,3> gain{};
        for(std::size_t i=0;i<hz.size();++i)
            gain[i]=20*std::log10(std::hypot(outCos[i],outSin[i])/std::hypot(inCos[i],inSin[i]));
        const auto bounds=std::minmax_element(gain.begin(),gain.end());
        require(*bounds.second-*bounds.first<0.5,"Smooth Density changes sustained tonal balance under drive");
    }
}

// Audible null regression: compare the delayed output, not adjacent input frames.
static void testSmoothBelowCeilingTransparency() {
    for(double rate : {44100.,48000.,96000.})
    for(double hz : {80.,1000.,8000.,15000.})
    for(double db : {-12.,-3.,-0.5}) {
        OptiLabCore core;
        auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::SmoothLimiter);
        p.inputDriveDb=0.;p.autoAdaptPct=0.;core.setParameters(p);core.prepare(rate);
        const auto delay=core.latencySamples();
        std::vector<float> input(static_cast<std::size_t>(rate));
        for(std::size_t i=0;i<input.size();++i)
            input[i]=static_cast<float>(std::pow(10.,db/20.)*std::sin(6.283185307179586*hz*i/rate));
        // Exclude abrupt test-tone edges: interpolation can legitimately reveal
        // intersample overshoot at those discontinuities, even below 0 dBFS.
        double error=0.;
        for(std::size_t i=0;i<input.size()+delay;++i) {
            const auto y=core.processSample(i<input.size()?input[i]:0.f,i<input.size()?input[i]:0.f);
            if(i>=delay+static_cast<std::size_t>(rate/4) && i<delay+static_cast<std::size_t>(rate*0.75))
                error=std::max(error,std::abs(double(y.first)-input[i-delay]));
        }
        if(error>=2e-6) std::cerr<<"Smooth null: rate="<<rate<<" hz="<<hz<<" dB="<<db<<" error="<<error<<"\n";
        require(error<2e-6,"Smooth alters a below-ceiling tone at zero drive/adapt");
    }
}

static void testSmoothExtendedTrajectory() {
    using Values=OptiLabCoreEngine::ParameterValues;
    const Values low{
#include "fixtures/SmoothLow.inc"
    }, ninety{
#include "fixtures/SmoothNinety.inc"
    }, maximum{
#include "fixtures/SmoothMaximum.inc"
    };
    require(low.size()==optilab_parameters::coreCount+optilab_internal::count-2 && ninety.size()==low.size() && maximum.size()==low.size(),"Incomplete Smooth endpoint fixture");
    OptiLabCore core;
    auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::SmoothLimiter);
    core.setParameters(p);core.prepare(48000);
    // Sample the entire previous traversal at its compressed slider positions.
    for(int original=0;original<=100;++original) {
        p.autoAdaptPct=original*0.9;core.setParameters(p);
        const auto actual=core.pipeline_.effectiveCoreValues();
        const double x=double(original)/100,weight=x*x*(3-2*x);
        for(const auto& [key,lv]:low) {
            bool discrete=OptiLabCoreEngine::isCoreInternalKey(key);
            bool integer=false;
            for(const auto& d:optilab_parameters::catalog) if(key==d.key) {
                discrete=d.integer || d.structural();integer=d.integer;
            }
            for(const auto& d:optilab_internal::catalog) if(key==d.key) integer=d.integer;
            double expected=discrete?(weight<0.72?lv:ninety.at(key)):lv+(ninety.at(key)-lv)*weight;
            if(integer) expected=std::round(expected);
            require(std::abs(actual.at(key)-expectedSmoothValue(key,expected,p.autoAdaptPct,low.at("p039")+(ninety.at("p039")-low.at("p039"))*weight))<1e-9,"Smooth traversal mismatch below 90%");
        }
    }
    // Both directions, including fractional positions around the new handoff.
    for(double adapt:{90.,90.001,90.01,91.,94.5,95.,99.9,100.,99.9,95.,90.01,90.001,90.}) {
        p.autoAdaptPct=adapt;core.setParameters(p);
        const auto actual=core.pipeline_.effectiveCoreValues();
        const double x=(adapt-90)/10,weight=x*x*(3-2*x);
        for(const auto& [key,lv]:ninety) {
            const double expected=lv+(maximum.at(key)-lv)*weight;
            require(std::abs(actual.at(key)-expectedSmoothValue(key,expected,adapt,ninety.at("p039")+(maximum.at("p039")-ninety.at("p039"))*weight))<1e-9,"Smooth extended endpoint or continuous handoff mismatch");
        }

    }
}

static void testStreamToneCapAndTiming() {
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p); core.prepare(48000);
    const auto smooth = [](double x) { x=std::clamp(x,0.0,1.0);return x*x*(3-2*x); };
    std::vector<double> positions;
    for (int i=0;i<=100;++i) positions.push_back(i);
    for (double a : {0.001, 24.0, 27.999, 28.001, 30.999, 31.001, 31.999, 32.001, 45.58, 45.60, 45.999, 46.001}) positions.push_back(a);
    for (double adapt : positions) {
        auto nominal = core.stream_.low;
        core.interpolateInto(nominal, core.stream_.low, core.stream_.high, adapt/100.0, adapt, p.mode);
        nominal.at("p062") = std::fmod(nominal.at("p062"), 4.0) + 4.0;
        core.pipeline_.setPreparedParameters(OptiLabCorePipeline::Preset::StreamPolish, nominal, 0.0);
        const auto v=core.pipeline_.effectiveParameterValues();
        const double foundation=smooth(double(adapt)/70);
        const double clean=smooth((double(adapt)-70)/14);
        const double push=smooth((double(adapt)-84)/16);
        const double lateToneWithdraw=smooth((double(adapt)-84)/6);
        double presence=adapt<=70 ? 2.3+(2.0-2.3)*foundation : 2+(0.96-2)*clean;
        double brilliance=adapt<=70 ? 3.2+(2.0-3.2)*foundation : 2+(3.12-2)*clean;
        if(adapt>84) { presence*=1-lateToneWithdraw; brilliance*=1-lateToneWithdraw; }
        const double threshold=-0.4*(1.0-smooth((adapt-50.0)/20.0));
        double output=-2.6*foundation;
        const double x=std::clamp((adapt-46.0)/38.0,0.0,1.0);
        const double edge=0.15;
        const double eased=x<edge?x*x/(2*edge*(1-edge)):x>1-edge?1-(1-x)*(1-x)/(2*edge*(1-edge)):(x-edge/2)/(1-edge);
        const double middle=0.4*smooth(x)+0.6*eased;
        const double entryF=smooth(46.0/70.0);
        const double entryDrive=-0.8+5.0*entryF;
        const double entryNet=-2.6*entryF+0.75*entryDrive;
        if(adapt>46 && adapt<=84) {
            const double protectionDrive=entryDrive+(-6.0-entryDrive)*middle;
            output=entryNet+(6.0-entryNet)*middle-0.75*std::max(protectionDrive,0.0);
            require(std::abs(v.at("p048")-protectionDrive)<1e-10,"Stream peak protection drive trajectory mismatch");
        }
        else if(adapt>84 && adapt<=90) output=6.0+3.0*smooth((adapt-84.0)/6.0);
        else if(adapt>90) output=9.0+1.5*smooth((adapt-90.0)/10.0)+0.6*smooth((adapt-90.0)/5.0);
        double drive=adapt<=70 ? 3.5+(3.2-3.5)*foundation : 3.2+(-7.2-3.2)*push;
        drive+=5.6*smooth((adapt-86.0)/14.0);
        const double densityRamp=smooth(adapt/28.0);
        drive*=densityRamp;
        const double earlyWeight=smooth(adapt/46.0);
        require(std::abs(v.at("p021")-0.25*(35.0+65.0*smooth(adapt/50.0)))<1e-10,
                "Stream PurestDrive intensity trajectory mismatch");
        if(adapt<=70) {
            require(std::abs(v.at("p037")-(25.0+59.0*smooth(adapt/32.0)))<1e-10,
                    "Stream gentle Density authority progression mismatch");
        }
        if(adapt<=46) {
            output=-4.5+4.5*smooth(adapt/31.0)+1.5*smooth(adapt/46.0)
                -0.75*std::max(-0.8+5.0*foundation,0.0);
        } else if(adapt<84) output+=(1.5-entryNet)*(1-smooth(x));
        constexpr double handoff=45.58981979630933;
        const double lowShaverKeep=adapt<84 ? 1.0-0.25*smooth(adapt/15.0)*(1-smooth(x)) : 1.0;
        const double shaverWeight=adapt<84?smooth(14.0/30.0)*smooth(x)*(2.0-smooth(x)):smooth((adapt-70.0)/30.0);
        // Approved 80% anchor weights: peak-control character completes at
        // 65%, timing and upstream makeup converge at the 80% anchor.
        const double anchorTiming=adapt<=46.0?0.0:adapt>=80.0?1.0:smooth((adapt-46.0)/34.0);
        const double anchorPeak=adapt<=46.0?0.0:adapt>=65.0?1.0:smooth((adapt-46.0)/19.0);
        const double releasedShaver=(100.0-75.0*shaverWeight)*lowShaverKeep;
        const double anchoredShaver=releasedShaver+(100.0-releasedShaver)*anchorPeak;
        require(std::abs(core.pipeline_.effectiveCoreValues().at("c11")-anchoredShaver)<1e-10,
                "Stream upper saturation participation choreography mismatch");
        require(std::abs(core.pipeline_.effectiveCoreValues().at("c41")-anchorTiming)<1e-10
            && std::abs(core.pipeline_.effectiveCoreValues().at("c42")-anchorPeak)<1e-10,
                "Stream approved anchor weights must follow the authored approach");
        require(std::abs(v.at("p042")-presence*earlyWeight)<1e-10,"Stream presence choreography mismatch");
        require(std::abs(v.at("p043")-brilliance*earlyWeight)<1e-10,"Stream brilliance choreography mismatch");
        const double agcStart=20.0+15.0*smooth(46.0/50.0);
        const double agcEnd=35.0+15.0*smooth(14.0/18.0);
        const double agc=adapt>46 && adapt<84?agcStart+(agcEnd-agcStart)*smooth(x):20.0+15.0*smooth(adapt/50.0)+15.0*smooth((adapt-70.0)/18.0);
        const auto cv=core.pipeline_.effectiveCoreValues();
        require(cv.at("p004")==0.0 && cv.at("c26")==0.0 && cv.at("c01")==200.0,"Stream must retain complementary 200 Hz AGC and no phase rotator");
        require(cv.at("p006")==1.0 && cv.at("c04")==30.0 && cv.at("c29")==1.0,"Stream subsonic protection must be constant");
        require(std::abs(cv.at("c08")-(-17.0+3.0*foundation+4.0*push))<1e-10,"Stream AGC target must be continuous");
        require(std::abs(v.at("p009")-agc)<1e-10,"Stream AGC choreography changed");
        const double top=smooth((adapt-90.0)/10.0);
        const double bandDrop=adapt<=84 ? 6.0*middle
            : adapt<=90 ? 6.0+smooth((adapt-84.0)/6.0) : 7.0+top;
        require(std::abs(cv.at("c37")-bandDrop)<1e-10,"Stream band threshold trajectory");
        require(std::abs(cv.at("c38")-4.0*top)<1e-10,"Stream low-band relief trajectory");
        require(std::abs(cv.at("c39")-1.0-0.2*top)<1e-10,"Stream limiter release trajectory");
        require(std::abs(cv.at("p033")-4.0-36.0*top)<1e-10,"Stream bass clipping trajectory");
        require(cv.at("p034")<=20.0+1e-10,"Stream bass clip density must not exceed 20%");
        if(adapt==100.0) require(std::abs(cv.at("p034")-20.0)<1e-10,"Stream endpoint bass clip density");
        require(cv.at("c01")==200.0,"Stream AGC crossover must remain at 200 Hz");
        if(adapt>=46) {
            const double releasedBlend=adapt<70 ? 60.0*foundation : 60.0;
            require(std::abs(cv.at("p039")-(releasedBlend+(100.0-releasedBlend)*anchorTiming))<1e-10,
                    "Stream limiter blend trajectory");
        }
        require(std::abs(v.at("p069")-threshold)<1e-10,"Stream Final threshold choreography mismatch");
        // p053 follows the released schedule, then the anchor approach blends
        // it to the approved 6.6 dB makeup by 80% and ramps it upstream of
        // Final above the anchor.
        double anchoredOutput=output;
        if(adapt>46.0) {
            const double anchorMakeup=adapt<=80.0?6.6:6.6+0.225*(adapt-80.0);
            anchoredOutput=output+(anchorMakeup-output)*anchorTiming;
        }
        if(adapt<46.0) anchoredOutput=0.5+earlyWeight-0.75*std::max(v.at("p048"),0.0);
        anchoredOutput+=0.30*smooth((adapt-29.0)/16.0)*(1.0-smooth((adapt-45.0)/7.0))
            +0.55*smooth((adapt-69.0)/11.0)*(1.0-smooth((adapt-80.0)/5.0));
        require(std::abs(v.at("p053")-anchoredOutput)<1e-10,"Stream Density output choreography mismatch");
        require(std::abs(cv.at("c40")-std::clamp(-(output+0.75*std::max(v.at("p048"),0.0)),0.0,4.5))<1e-10,"Stream early rounding headroom choreography mismatch");
        if(adapt<70) require(cv.at("c22")== (adapt<handoff?2.0:3.0),"Stream Classic/LR4 fractional handoff mismatch");
        require(std::abs(v.at("p035")-drive*earlyWeight)<1e-10,"Stream Density drive choreography mismatch");
        const double keep=1.0-smooth((adapt-38.0)/(45.58981979630933-38.0));
        const double recombExpected=4.0*keep;
        require(std::abs(v.at("p041")-recombExpected)<1e-10,
                "Stream recombination fade differs from crossover handoff candidate");
        require(std::abs(v.at("p052")-2.0*keep*earlyWeight)<1e-10,"Stream broadband rounding handoff mismatch");
        require(std::abs(v.at("p040")-(16.0+8.0*foundation))<1e-10,"Stream multiband clip hold mismatch");
        if(adapt>=70) {
            const double lateHandoff=adapt<=84?0.0:push;
            require(std::abs(v.at("p023")-(3.6+(3.0-3.6)*lateHandoff))<1e-10,
                    "Stream Bass EQ late-handoff choreography mismatch");
            require(std::abs(v.at("p029")-(50.0+(0.0-50.0)*lateHandoff))<1e-10,
                    "Stream low-linking late-handoff choreography mismatch");
            require(std::abs(v.at("p037")-(84.0+(100.0-84.0)*lateHandoff))<1e-10,
                    "Stream compressor-depth late-handoff choreography mismatch");
            require(std::abs(v.at("p038")-(50.0+(100.0-50.0)*lateHandoff))<1e-10,
                    "Stream limiter-depth late-handoff choreography mismatch");
        }
    }
    p.autoAdaptPct=100;core.setParameters(p);
    const auto v=core.pipeline_.effectiveParameterValues();
    constexpr double expectedExtremeDrive = -1.6;
    require(std::abs(v.at("p035")-expectedExtremeDrive)<1e-10 && v.at("p037")==100 && v.at("p038")==100,
            "Stream 100 controlled Density endpoint changed");
    require(std::abs(v.at("p041"))<1e-10 && std::abs(v.at("p048")+6)<1e-10 && std::abs(v.at("p052"))<1e-10,
            "Stream 100 broad Density nonlinear stages re-enabled");
    require(v.at("p053")==11.1 && v.at("p063")==0,
            "Stream 100 gain staging endpoint changed");
    require(v.at("p069")==0 && v.at("p079")==0,
            "Stream 100 threshold/ceiling endpoint changed");
    require(std::abs(v.at("p042"))<1e-10 && std::abs(v.at("p043"))<1e-10,
            "Stream 100 Presence/Brilliance must be neutral during late Final push");

    p.autoAdaptPct=89; core.setParameters(p);
    p.autoAdaptPct=90; core.setParameters(p);
    const auto atLateSwitch=core.pipeline_.effectiveParameterValues();
    require(std::abs(atLateSwitch.at("p042"))<1e-10 && std::abs(atLateSwitch.at("p043"))<1e-10,
            "Stream high-band sweetening must be neutral by the 90% Final handoff");

}


// Exercise the real AGC audio path, not a duplicate crossover implementation.
// Disable only input HPF, AGC authority and post-AGC rounding for the null.
static void testStreamAgcUnityReconstruction() {
    for (double rate : {44100.0, 48000.0, 96000.0, 192000.0}) {
        OptiLabCore core;
        auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
        core.prepare(rate);
        for (double adapt : {0.0, 15.0, 28.0, 45.0, 65.0, 80.0, 100.0}) {
            p.autoAdaptPct = adapt;
            core.setParameters(p);
            const auto recipe = core.experimentalEffectiveValues();
            require(recipe.at("c26")==0.0 && recipe.at("c01")==200.0,
                    "Stream must retain complementary 200 Hz AGC");
            auto eng = std::make_unique<OptiLabCoreEngine>();
            auto ep = OptiLabCoreEngine::defaultParameters(OptiLabCoreEngine::Mode::StreamPolish);
            ep.autoAdaptPct = adapt;
            for (const auto& [key,value] : recipe) {
                if (OptiLabCoreEngine::isCoreInternalKey(key)) ep.internalOverrides[key]=value;
                else if (OptiLabCoreEngine::isParameterSupported(key)) ep.overrides[key]=value;
            }
            ep.overrides["p006"]=0.0;
            ep.overrides["p009"]=0.0;
            ep.overrides["p021"]=0.0;
            eng->setParameters(ep);
            eng->prepare(rate);
            eng->setOutputTap(OptiLabCoreEngine::OutputTap::AgcTestpoint);
            for (int i=0;i<4096;++i) {
                const float l=static_cast<float>(0.31*std::sin(i*0.043)+0.18*std::cos(i*0.71)+(i==0?0.2:0.0));
                const float r=static_cast<float>(0.2*std::cos(i*0.023)+0.1*std::sin(i*0.47));
                const auto y=eng->processSample(l,r);
                require(y.first==l && y.second==r,"Stream AGC failed unity reconstruction");
            }
        }
    }
}

// Check the actual gain states and effective gains through strong bass,
// treble, silence and rapid onsets, not only the target-gain calculation.
static void testStreamAgcAsymmetricCoupling() {
    for (double rate : {44100.0, 48000.0, 96000.0}) {
        OptiLabCore core;
        auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
        core.prepare(rate);
        for (double adapt : {0.0, 50.0, 80.0, 100.0}) {
            p.autoAdaptPct = adapt;
            core.setParameters(p);
            auto eng = std::make_unique<OptiLabCoreEngine>();
            auto ep = OptiLabCoreEngine::defaultParameters(OptiLabCoreEngine::Mode::StreamPolish);
            ep.autoAdaptPct = adapt;
            for (const auto& [key,value] : core.experimentalEffectiveValues()) {
                if (OptiLabCoreEngine::isCoreInternalKey(key)) ep.internalOverrides[key]=value;
                else if (OptiLabCoreEngine::isParameterSupported(key)) ep.overrides[key]=value;
            }
            eng->setParameters(ep);
            eng->prepare(rate);
            eng->setActivityTracking(true);
            eng->setOutputTap(OptiLabCoreEngine::OutputTap::AgcTestpoint);
            bool independentAttenuation = false;
            const int n = static_cast<int>(rate);
            for (int i=0; i<4*n; ++i) {
                const int section = i/n;
                const double t = i/rate;
                const double bass = section==0 || section==3 ? 0.8 : section==1 ? 0.02 : 0.0;
                const double high = section==1 || section==3 ? 0.35 : section==0 ? 0.015 : 0.0;
                const float l = static_cast<float>(bass*std::sin(6.283185307179586*55*t)+high*std::sin(6.283185307179586*1500*t));
                const auto y = eng->processSample(l, l*0.7f);
                requireFinite(y,"Stream asymmetric AGC produced nonfinite output");
                require(eng->agcLGain<=eng->agcHGain+1e-12,"Stream bass gain exceeded upper gain");
                require(eng->currentAgcLowEffGain<=eng->currentAgcHighEffGain+1e-12,"Stream effective bass gain exceeded upper gain");
                independentAttenuation |= eng->currentAgcLowEffGain+0.001<eng->currentAgcHighEffGain;
            }
            require(independentAttenuation,"Stream AGC lost independent bass attenuation");
        }
    }
}

static void testStreamBoundedBassTrajectory() {
    OptiLabCore core;
    auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p);core.prepare(48000);
    double previous=20;
    // Fractional sweeps cover the broad 0-70% ramp and its plateau in both directions.
    for(int direction : {1,-1}) {
        previous=direction==1?20:50;
        for(int step=0;step<=10000;++step) {
            p.autoAdaptPct=(direction==1?step:10000-step)/100.0;
            core.setParameters(p);
            const auto v=core.pipeline_.effectiveCoreValues();
            const double amount=v.at("p032");
            require(amount>=20 && amount<=50,"Stream bass authority escaped 20..50 bounds");
            require(direction*(amount-previous)>=-1e-10,"Stream bass authority reversed direction");
            // 30 authority points across the 0-70 smoothstep ramp peak at
            // 30*1.5/70=0.642857 per Auto-Adapt point, or 0.00642857 per 0.01 step.
            require(std::abs(amount-previous)<0.0065,"Stream bass trajectory has an automation discontinuity");
            require(p.autoAdaptPct>=70 ? std::abs(amount-50)<1e-10 : amount<50,
                    "Stream bass maximum must begin at the end of the foundation range");

            previous=amount;
        }
    }
    // Pin representative points so a ceiling or ramp regression cannot pass on bounds alone.
    const double points[][2]={{0,20},{25,28.746355685131196},{46,41.83860058309038},
                              {60,48.33819241982508},{70,50},{100,50}};
    for(const auto& point : points) {
        p.autoAdaptPct=point[0];
        core.setParameters(p);
        const double amount=core.pipeline_.effectiveCoreValues().at("p032");
        require(std::abs(amount-point[1])<1e-10,"Stream bass 50% curve representative point mismatch");
    }
}


static void testStreamStereoWidthTrajectory() {
    OptiLabCore core;
    auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p);core.prepare(48000);
    double previous=100;
    for(int direction : {1,-1}) {
        previous=direction==1?100:150;
        for(int step=0;step<=10000;++step) {
            p.autoAdaptPct=(direction==1?step:10000-step)/100.0;
            core.setParameters(p);
            const auto v=core.pipeline_.effectiveCoreValues();
            const double width=v.at("p054");
            require(width>=100 && width<=150,"Stream stereo width escaped 100..150 bounds");
            require(direction*(width-previous)>=-1e-10,"Stream stereo width reversed direction");
            // 50 width points across the 0-50% smoothstep ramp peak at
            // 50*1.5/50=1.5 per Auto-Adapt point, or 0.015 per 0.01 step.
            require(std::abs(width-previous)<0.016,"Stream stereo width has an automation discontinuity");
            require(p.autoAdaptPct>=50 ? std::abs(width-150)<1e-10 : width<150,
                    "Stream stereo width must hold its maximum from the halfway point");

            previous=width;
        }
    }
    const double points[][2]={{0,100},{25,125},{50,150},{70,150},{100,150}};
    for(const auto& point : points) {
        p.autoAdaptPct=point[0];
        core.setParameters(p);
        const double width=core.pipeline_.effectiveCoreValues().at("p054");
        require(std::abs(width-point[1])<1e-10,"Stream stereo width representative point mismatch");
    }
}


static void testStreamTransientControlTrajectory() {
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p);core.prepare(48000);
    double previous=0.0;
    for(int direction : {1,-1}) {
        previous=direction==1?-0.4:0.0;
        for(int step=0;step<=10000;++step) {
            const double adapt=(direction==1?step:10000-step)/100.0;
            p.autoAdaptPct=adapt;
            core.setParameters(p);
            const auto v=core.pipeline_.effectiveCoreValues();
            const double sine=adapt<80.0?std::sin(std::numbers::pi_v<double>*adapt/80.0):0.0;
            const double expected=-0.4*(1.0-recipeSmoothstep((adapt-50.0)/20.0))+0.4*sine*sine;
            require(std::abs(v.at("p069")-expected)<1e-10,"Stream Final drive relief mismatch");
            require(std::abs(v.at("p069")-previous)<0.00046,
                    "Stream Final threshold automation discontinuity");
            previous=v.at("p069");
        }
    }
    const double points[][2]={{0,-0.4},{20,-0.2},{40,0.0},{60,0.0},{80,0.0},{100,0.0}};
    for(const auto& point : points) {
        p.autoAdaptPct=point[0];core.setParameters(p);
        require(std::abs(core.pipeline_.effectiveCoreValues().at("p069")-point[1])<1e-10,
                "Stream Final threshold representative point mismatch");
    }
}

static void testDelayedDensityRecipe() {
    OptiLabCore core;
    core.prepare(48000.0);
    auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    constexpr std::array<std::string_view,25> densityKeys{
        "p035","p036","p037","p038","p039","p040","p041","p042","p043","p044",
        "p048","p049","p050","p052","p053","c03","c10","c22","c31","c37","c38",
        "c39","c41","c42","c43"};
    double previousDensityAdapt=0.0;
    for(int i=0;i<=1000;++i) {
        const double adapt=i/10.0;
        const double sine=adapt<80.0?std::sin(std::numbers::pi_v<double>*adapt/80.0):0.0;
        const double densityAdapt=adapt-20.0*sine*sine;
        require(densityAdapt>=previousDensityAdapt && densityAdapt<=adapt,
                "Density progression must be monotonic and never lead Adapt");
        previousDensityAdapt=densityAdapt;
        auto nominal=core.stream_.low, delayed=core.stream_.low;
        core.interpolateInto(nominal,core.stream_.low,core.stream_.high,adapt/100.0,adapt,p.mode);
        core.interpolateInto(delayed,core.stream_.low,core.stream_.high,densityAdapt/100.0,densityAdapt,p.mode);
        nominal.at("p062")=std::fmod(nominal.at("p062"),4.0)+4.0;
        p.autoAdaptPct=adapt;core.setParameters(p);
        const auto& actual=core.workingValues_;
        for(const auto& [key,value]:nominal) {
            const bool selected=std::find(densityKeys.begin(),densityKeys.end(),key)!=densityKeys.end();
            const double expected=selected?delayed.at(key):key=="p069"?value+0.4*sine*sine:value;
            require(std::abs(actual.at(key)-expected)<1e-10,"Stream remap scope or preserved anchor mismatch");
        }
    }
    p.autoAdaptPct=40.0;core.setParameters(p);
    const auto v=core.pipeline_.effectiveCoreValues();
    require(std::abs(v.at("p037")-65.33203125)<1e-10 && std::abs(v.at("p069"))<1e-10,
            "Stream 40% listening reference mismatch");
}

static void testPodcastUpperTarget() {
    using Target=std::pair<const char*,double>;
    const Target lower[]{
#include "fixtures/PodcastLowerNumbered.inc"
    };
    const Target middle[]{
#include "fixtures/PodcastMiddleNumbered.inc"
    };
    const Target upper[]{
#include "fixtures/PodcastUpperNumbered.inc"
    };
    require(std::size(lower)==46 && std::size(middle)==46 && std::size(upper)==46,
            "Incomplete Podcast public processing endpoint");
    OptiLabCore core;
    auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::PodcastLeveler);
    p.inputDriveDb=4;core.setParameters(p);core.prepare(48000);
    for(int point=0;point<3;++point) {
        p.autoAdaptPct=point*50;core.setParameters(p);
        const auto values=core.pipeline_.effectiveParameterValues();
        const auto* expected=point==0?lower:point==1?middle:upper;
        for(std::size_t i=0;i<46;++i)
            require(std::abs(values.at(expected[i].first)-expectedPodcastValue(expected[i].first,expected[i].second,p.autoAdaptPct))<1e-10,
                    "Podcast endpoint differs from authored public processing value");
        require(values.at("p002")==4,"Podcast endpoint changed independent Input Drive");
    }
    for (int adapt = 0; adapt <= 100; ++adapt) {
        p.autoAdaptPct = adapt;
        core.setParameters(p);
        require(core.pipeline_.effectiveParameterValues().at("p054") == 100.0,
                "Podcast Stereo Width must remain at 100% across Auto-Adapt");
    }
}

static void testPodcastSwitchBoundaries() {
    OptiLabCore core;auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::PodcastLeveler);
    core.setParameters(p);core.prepare(48000);
    for(double adapt:{0.,20.,32.,33.,49.999,50.,50.001,59.999,60.,60.001,69.999,70.,70.001,89.999,90.,90.001,100.,90.001,90.,89.999,70.001,70.,69.999,60.001,60.,59.999,50.,33.,32.,20.,0.}) {
        p.autoAdaptPct=adapt;core.setParameters(p);
        const auto v=core.pipeline_.effectiveParameterValues();
        require(v.at("p080")==double(adapt<90?0:1),"Podcast top-filter switch is stale");
        require(core.pipeline_.effectiveCoreValues().at("c22")==4.0,"Podcast Density must remain LR8");
        require(core.pipeline_.effectiveCoreValues().at("c26")==2.0,"Podcast AGC must remain LR4");
        require(std::abs(v.at("p009")-expectedPodcastValue("p009",0,adapt))<1e-10,"Podcast AGC trajectory incorrect");

        for(int i=0;i<1024;++i)requireFinite(core.processSample(float(.2*std::sin(i*.13)),-.1f),"Podcast switch emitted nonfinite audio");
    }
}

// Native delivery history must retain the exact original newest-to-oldest
// tap order through wrap, reset, and both quiet and reconstruction paths.
static void testMirroredDeliveryHistory() {
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::SmoothLimiter);
    p.inputDriveDb = 18.0;
    core.setParameters(p);
    core.prepare(48000.0);
    auto& e = *core.pipeline_.translatedFoundation_;
    std::array<double, 129> left{}, right{};
    bool sawQuiet = false, sawReconstruction = false;
    for (int phase = 0; phase < 2; ++phase) {
        core.reset(); left.fill(0.0); right.fill(0.0);
        for (int i = 0; i < 8192; ++i) {
            const float l = float((i < 2048 || i >= 6144 ? 0.0 : 1.4) * std::sin(i * 0.17));
            const float r = float((i < 2048 || i >= 6144 ? 0.0 : 1.2) * std::cos(i * 0.23));
            // Exercise the actual production entry point.
            const int write = e.deliveryWrite;
            requireFinite(core.processSample(l, r), "Delivery history render nonfinite");
            require(e.deliveryWrite == (write + 1) % e.deliveryBufferLength,
                    "Delivery history must advance once per frame");
            std::move_backward(left.begin(), left.end()-1, left.end());
            std::move_backward(right.begin(), right.end()-1, right.end());
            // Independent delay buffer holds the exact pre-delivery input.
            left[0] = e.deliveryBufL[write]; right[0] = e.deliveryBufR[write];
            sawQuiet |= e.deliveryQuietCountdown == 0;
            sawReconstruction |= e.deliveryQuietCountdown != 0 && i >= 2048;
            for (int tap = 0; tap < 129; ++tap) {
                require(e.deliveryHistL[e.deliveryHistoryHead+tap] == left[tap], "Delivery L history order changed");
                require(e.deliveryHistR[e.deliveryHistoryHead+tap] == right[tap], "Delivery R history order changed");
            }
        }
    }
    require(sawQuiet && sawReconstruction, "Delivery history test missed a detector path");
}

static void testPodcastTopFilterTransition() {
    for (double rate : {8000.0,48000.0,192000.0}) {
        OptiLabCore core;
        auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::PodcastLeveler);
        p.autoAdaptPct=89.99; core.setParameters(p); core.prepare(rate);
        auto& e=*core.pipeline_.translatedFoundation_;
        const int frames=int(std::floor(rate*0.010+0.5));
        auto run=[&](int n) {
            for(int i=0;i<n;++i) requireFinite(core.processSample(float(.2*std::sin(i*.91)),.1f),"Podcast filter fade nonfinite");
        };
        run(frames); require(e.podcastTopMix==0.0,"Podcast bypass is not exact");
        p.autoAdaptPct=90.0;core.setParameters(p); run(1);
        require(e.podcastTopMix>0.0 && e.podcastTopMix<1.0,"Podcast top filter enabled abruptly");
        run(frames-1); require(e.podcastTopMix==1.0,"Podcast filter fade did not complete");
        p.autoAdaptPct=89.99;core.setParameters(p);run(1);
        require(e.podcastTopMix>0.0 && e.podcastTopMix<1.0,"Podcast top filter disabled abruptly");
        run(frames-1); require(e.podcastTopMix==0.0,"Podcast bypass fade did not complete");
        p.autoAdaptPct=100;core.setParameters(p);core.reset();
        require(e.podcastTopMix==1.0,"Cold high Podcast setting must retain authored filter");
    }
}

static void testBidirectionalParameterUpdates() {
    // Fresh instances define each target independently of automation history.
    std::array<std::array<OptiLabCoreEngine::ParameterValues, 101>, 3> targets;
    for (int mode = 0; mode < 3; ++mode)
        for (int adapt = 0; adapt <= 100; ++adapt) {
            OptiLabCore fresh;
            auto p = OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(mode));
            p.autoAdaptPct = adapt; fresh.setParameters(p); fresh.prepare(48000);
            targets[mode][adapt] = fresh.pipeline_.effectiveParameterValues();
        }
    for (double rate : {8000., 48000., 192000., 768000.}) {
        OptiLabCore live;
        live.prepare(rate);
        for (int mode : {0, 1, 2, 0}) {
            auto p = OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(mode));
            for (int direction : {1, -1})
                for (int n = 0; n <= 100; ++n) {
                    const int adapt = direction > 0 ? n : 100 - n;
                    p.autoAdaptPct = adapt; live.setParameters(p);
                    for (int i = 0; i < 128; ++i)
                        requireFinite(live.processSample(float(.2 * std::sin(i * .17)), -.13f),
                                      "Bidirectional automation emitted nonfinite audio");
                    const auto actual = live.pipeline_.effectiveParameterValues();
                    for (const auto& [key, expected] : targets[mode][adapt]) {
                        if (std::abs(actual.at(key) - expected) > 1.0e-10) {
                            std::cerr << "Stale live parameter mode=" << mode << " adapt=" << adapt
                                      << " direction=" << direction << " key=" << key << '\n';
                            require(false, "Live parameter depends on slider direction/history");
                        }
                    }
                    if (mode == 0) {
                        require(actual.at("p080") == 0.0 && actual.at("p061") == 0.0,
                                "Stream must not enable public high-frequency filtering controls at any Adapt setting");
                    }
                }
        }
    }
    std::cout << "Bidirectional parameter audit: public runtime values; all modes; 4 rates; PASS\n";
}

static void testLiveUpdatesAllocateNothing() {
    for(int mode=0;mode<3;++mode) {
        OptiLabCore core;auto p=OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(mode));
        core.setParameters(p);core.prepare(48000);(void)core.processSample(.2f,-.1f);
        for(int adapt=0;adapt<=100;++adapt) {
            p.autoAdaptPct=adapt;p.inputDriveDb=double(adapt%31)-12;
            allocationCount=0;trackAllocations=true;
            core.setParameters(p);(void)core.processSample(.2f,-.1f);
            auto other=p;other.mode=static_cast<OptiLabCore::Mode>((mode+1)%3);
            core.setParameters(other);(void)core.processSample(.2f,-.1f);
            core.setParameters(p);(void)core.processSample(.2f,-.1f);
            trackAllocations=false;
            require(allocationCount==0,"C++ allocation during prepared parameter update or processing");
        }
    }
}

// Test the detector state directly so audio voicing cannot hide a stale sum
// or a stalled cadence. Also cover capacity shrink on rate re-preparation.
static void testLiveDetectorHistory() {
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p); core.prepare(48000.0);
    auto& e = *core.pipeline_.translatedFoundation_;
    auto run = [&](int n) {
        for (int i = 0; i < n; ++i)
            core.processSample(float(.45 * std::sin(i * .13)), float(.4 * std::sin(i * .15)));
    };
    auto checkWindow = [&] {
        const int count = std::min(e.hybridEnergyCount, e.hybridBurdenWindowSamples);
        const int capacity = static_cast<int>(e.hybridRefEnergy.size());
        double ref = 0.0, delta = 0.0;
        for (int i = 0; i < count; ++i) {
            const int index = (e.hybridEnergyWrite - count + i + capacity) % capacity;
            ref += e.hybridRefEnergy[index];
            delta += e.hybridDeltaEnergy[index];
        }
        require(std::abs(ref - e.hybridRefEnergySum) < 1e-8, "Stale reference energy after window edit");
        require(std::abs(delta - e.hybridDeltaEnergySum) < 1e-8, "Stale delta energy after window edit");
    };
    run(16000); checkWindow();
    const int wide = e.hybridBurdenWindowSamples;
    p.autoAdaptPct = 80; core.setParameters(p);
    require(e.hybridBurdenWindowSamples < wide, "Expected narrower Stream burden window");
    checkWindow(); run(16000); checkWindow();
    p.autoAdaptPct = 0; core.setParameters(p); checkWindow();
    run(100); checkWindow();
    p.autoAdaptPct = 10; core.setParameters(p); core.reset();
    run(32);
    for (int b = 0; b < 100; ++b) {
        const int oldCounter = e.deliverySustainedChunkCounter;
        p.autoAdaptPct = 10 + (b % 2); core.setParameters(p);
        require(e.deliverySustainedChunkCounter == oldCounter, "Parameter edit restarted sustained detector");
        run(32); checkWindow();
    }
    require(e.deliverySustainedHistoryWrite == 50 % e.deliverySustainedHistoryLength,
            "Sustained detector failed to advance on cadence");
    core.prepare(768000.0); run(32000); checkWindow();
    core.prepare(48000.0); run(1000); checkWindow();
    core.reset(); checkWindow();
}

static OptiLabCoreEngine::Mode engineModeFor(OptiLabCore::Mode mode) {
    switch (mode) {
        case OptiLabCore::Mode::StreamPolish: return OptiLabCoreEngine::Mode::StreamPolish;
        case OptiLabCore::Mode::PodcastLeveler: return OptiLabCoreEngine::Mode::PodcastLeveler;
        case OptiLabCore::Mode::SmoothLimiter: return OptiLabCoreEngine::Mode::SmoothLimiter;
    }
    return OptiLabCoreEngine::Mode::StreamPolish;
}

static OptiLabCoreEngine::Parameters rawParametersFor(
    const OptiLabCore& core, OptiLabCore::Mode mode, double adapt, double drive) {
    auto p = OptiLabCoreEngine::defaultParameters(engineModeFor(mode));
    p.autoAdaptPct = adapt;
    p.inputDriveDb = drive;
    for (const auto& [key, value] : core.experimentalEffectiveValues()) {
        if (OptiLabCoreEngine::isCoreInternalKey(key))
            p.internalOverrides[key] = value;
        else if (OptiLabCoreEngine::isParameterSupported(key))
            p.overrides[key] = value;
    }
    return p;
}

static std::unique_ptr<OptiLabCoreEngine> makeRawEngine(
    const OptiLabCore& core, OptiLabCore::Mode mode, double adapt, double drive, double rate) {
    auto engine = std::make_unique<OptiLabCoreEngine>();
    engine->setParameters(rawParametersFor(core, mode, adapt, drive));
    engine->prepare(rate);
    return engine;
}

static void requireSameAudio(OptiLabCore& core, OptiLabCoreEngine& raw,
                             int frames, const char* label) {
    for (int i = 0; i < frames; ++i) {
        const float l = static_cast<float>(0.31 * std::sin(i * 0.043) + 0.18 * std::cos(i * 0.71) + (i == 0 ? 0.2 : 0.0));
        const float r = static_cast<float>(0.2 * std::cos(i * 0.023) + 0.1 * std::sin(i * 0.47));
        const auto a = core.processSample(l, r);
        const auto b = raw.processSample(l, r);
        require(a == b, label);
    }
}

static void testPreparedAutoAdaptContract() {
    constexpr double rate = 48000.0;
    const std::array<OptiLabCore::Mode, 3> modes{
        OptiLabCore::Mode::StreamPolish,
        OptiLabCore::Mode::PodcastLeveler,
        OptiLabCore::Mode::SmoothLimiter
    };
    for (auto mode : modes) {
        for (int adapt = 0; adapt <= 100; ++adapt) {
            for (double drive : {0.0, 12.0}) {
                OptiLabCore core;
                auto p = OptiLabCore::defaultParameters(mode);
                p.autoAdaptPct = adapt;
                p.inputDriveDb = drive;
                core.setParameters(p);
                core.prepare(rate);
                auto raw = makeRawEngine(core, mode, adapt, drive, rate);
                require(raw->parameters().autoAdaptPct == static_cast<double>(adapt),
                        "Prepared Auto-Adapt was not propagated to the engine");
                requireSameAudio(core, *raw, 256, "Prepared Auto-Adapt audio differs from raw recipe");
            }
        }
        for (double adapt : {13.37, 25.5, 32.5, 41.25, 70.01, 75.0, 84.1, 89.99, 90.01, 99.9}) {
            OptiLabCore core;
            auto p = OptiLabCore::defaultParameters(mode);
            p.autoAdaptPct = adapt;
            p.inputDriveDb = 18.0;
            core.setParameters(p);
            core.prepare(rate);
            auto raw = makeRawEngine(core, mode, adapt, 18.0, rate);
            requireSameAudio(core, *raw, 512, "Prepared fractional Auto-Adapt audio mismatch");
        }
    }

    // Live updates, initialization and reset.
    for (auto mode : modes) {
        OptiLabCore core;
        auto p = OptiLabCore::defaultParameters(mode);
        p.autoAdaptPct = 0.0;
        p.inputDriveDb = 0.0;
        core.setParameters(p);
        core.prepare(rate);
        auto raw = makeRawEngine(core, mode, 0.0, 0.0, rate);
        const double adapts[]{0.0, 13.37, 25.0, 50.0, 75.0, 80.0, 100.0, 0.0};
        const double drives[]{0.0, 12.0, 18.0, 0.0, 6.0, 12.0, 18.0, 0.0};
        for (std::size_t i = 0; i < std::size(adapts); ++i) {
            p.autoAdaptPct = adapts[i];
            p.inputDriveDb = drives[i];
            core.setParameters(p);
            raw->setParameters(rawParametersFor(core, mode, adapts[i], drives[i]));
            requireSameAudio(core, *raw, 512, "Live Auto-Adapt update mismatch");
        }
    }

    // Mode changes and re-initialization with a non-zero Auto-Adapt.
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    p.autoAdaptPct = 100.0;
    p.inputDriveDb = 12.0;
    core.setParameters(p);
    core.prepare(rate);
    auto raw = makeRawEngine(core, p.mode, p.autoAdaptPct, p.inputDriveDb, rate);
    requireSameAudio(core, *raw, 512, "Stream initialization at 100% mismatch");

    // State restoration: a fresh instance initialized from the saved public
    // parameters must use the restored Auto-Adapt value.
    const auto saved = core.parameters();
    OptiLabCore restored;
    restored.setParameters(saved);
    restored.prepare(rate);
    auto restoredRaw = makeRawEngine(restored, saved.mode, saved.autoAdaptPct,
                                     saved.inputDriveDb, rate);
    requireSameAudio(restored, *restoredRaw, 512, "Restored Auto-Adapt state mismatch");
    for (auto mode : {OptiLabCore::Mode::PodcastLeveler, OptiLabCore::Mode::SmoothLimiter,
                      OptiLabCore::Mode::StreamPolish}) {
        p.mode = mode;
        core.setParameters(p);
        raw = makeRawEngine(core, mode, p.autoAdaptPct, p.inputDriveDb, rate);
        requireSameAudio(core, *raw, 512, "Mode change with Auto-Adapt mismatch");
        core.reset();
        raw->reset();
        requireSameAudio(core, *raw, 512, "Reset with Auto-Adapt mismatch");
    }
}

static void checkActualLatency(double rate,int mode,int adapt) {
    OptiLabCore core;auto p=OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(mode));
    p.autoAdaptPct=adapt;core.setParameters(p);core.prepare(rate);

    auto raw=makeRawEngine(core,p.mode,p.autoAdaptPct,p.inputDriveDb,rate);raw->reset();
    require(raw->latencySamples()==core.latencySamples(),"Engine latency differs from reported latency");
    std::vector<std::pair<float,float>> reference(core.latencySamples()+2048);
    bool nonzero=false;
    std::size_t first=reference.size();
    for(std::size_t i=0;i<reference.size();++i) {
        const float x=float(.2*std::cos(i*2*3.141592653589793*997/rate));
        reference[i]=raw->processSample(x,-.7f*x);
        const auto actual=core.processSample(x,-.7f*x);
        const auto expected=reference[i];
        require(actual==expected,"Core differs from raw processor");
        requireFinite(actual,"Non-finite output");nonzero|=actual.first!=0 || actual.second!=0;
        if(first==reference.size() && (std::abs(actual.first)>1e-8f || std::abs(actual.second)>1e-8f)) first=i;
    }
    require(nonzero,"Latency test never emerged from latency");
    if(first!=core.latencySamples()) {
        std::cerr << "onset rate=" << rate << " mode=" << mode << " adapt=" << adapt << " expected=" << core.latencySamples() << " actual=" << first << '\n';
        require(false,"Actual signal onset differs from reported latency");
    }
    if(mode==1 && adapt==0) {
        const auto values=core.pipeline_.effectiveParameterValues();
        for(const auto& [key,value]:core.podcast_.low)
            if(key!="p001" && key!="p002" && values.contains(key))
                require(std::abs(values.at(key)-expectedPodcastValue(key,value,0))<1e-10,"Podcast low authored public state changed");
    }
}

static void testActualLatency() {
    for(int mode=0;mode<3;++mode) for(int adapt=0;adapt<=100;++adapt)
        checkActualLatency(48000,mode,adapt);
    for(double rate:{8000.,11025.,44100.,96000.,192000.,384000.,768000.})
        for(int mode=0;mode<3;++mode) for(int adapt:{0,50,70,88,100})
            checkActualLatency(rate,mode,adapt);
}

static void testSupportedRateEdges() {
    require(OptiLabCoreEngine::isSampleRateSupported(8000.0), "8 kHz should be supported");
    require(OptiLabCoreEngine::isSampleRateSupported(768000.0), "768 kHz should be supported");
    require(!OptiLabCoreEngine::isSampleRateSupported(7999.0), "Sub-minimum rate accepted");
    require(!OptiLabCoreEngine::isSampleRateSupported(768001.0), "Above-maximum rate accepted");

    for (double rate : {8000.0, 44100.0, 48000.0, 96000.0, 192000.0, 768000.0}) {
        OptiLabCore core;
        core.prepare(rate);
        for (int i = 0; i < 256; ++i) {
            const float x = static_cast<float>(0.25 * std::sin(2.0 * 3.141592653589793 * 431.0 * i / rate));
            requireFinite(core.processSample(x, -0.7f * x), "Non-finite output at supported rate");
        }
    }
}

static void testInputRecipeReuse() {
    OptiLabCore core;
    for (double rate : {48000.0, 96000.0}) {
        core.prepare(rate);
        for (int mode : {2, 0, 1}) {
            auto params = OptiLabCore::defaultParameters(OptiLabCore::sanitizeMode(mode));
            params.autoAdaptPct = 49.95;
            core.setParameters(params);
            core.processSample(0.2f, -0.1f);
            const auto recipe = core.workingValues_;
            params.inputDriveDb = 22.0;
            core.setParameters(params);
            require(core.workingValues_ == recipe, "Input changed the prepared recipe");
            require(core.pipeline_.parameters().p002 == 18.0, "Input update missed sanitized drive");
            require(core.pipeline_.translatedFoundation_->publicSmoothRecipe_ == (mode == 2),
                    "Input update changed Smooth eligibility");
            params.autoAdaptPct = 97.25;
            core.setParameters(params);
            require(core.workingValues_ != recipe, "Adapt reused stale recipe");
        }
    }
}

static void testSmoothRecipeScope() {
    OptiLabCore core;
    core.prepare(48000);
    core.setParameters({OptiLabCore::Mode::SmoothLimiter, 0.0, 49.95});
    auto& pipeline = core.pipeline_;
    const auto& engine = *pipeline.translatedFoundation_;
    require(engine.publicSmoothRecipe_, "Public Smooth shortcut unavailable");
    auto custom = core.workingValues_;
    custom.at("p037") = 1.0;
    pipeline.setPreparedParameters(OptiLabCorePipeline::Preset::SmoothBase, custom, 0.0, 49.95);
    require(!engine.publicSmoothRecipe_, "Custom Smooth batch inherited shortcut");
}

static void testPreparedValidation() {
    OptiLabCorePipeline p;
    auto initial=p.parameters(); initial.overrideInputTrim=true;
    p.setParameters(initial); p.prepare(48000);
    const auto values=p.effectiveCoreValues();
    const auto preset=initial.preset;
    p.setPreparedParameters(preset,values,0.0);
    p.setPreparedParameters(preset,values,1.0e6);
    require(p.parameters().p002==18.0 && p.effectiveParameterValues().at("p002")==18.0,
            "Prepared fast drive path failed to clamp");
    auto invalid=values;
    invalid["c22"]=std::numeric_limits<double>::quiet_NaN();
    auto previous=p.effectiveCoreValues();
    p.setPreparedParameters(preset,invalid,-6.0);
    require(p.parameters().p002==18.0 && p.effectiveCoreValues()==previous,
            "Invalid prepared batch partially changed state");
    invalid["c22"]=1.e100;
    p.setPreparedParameters(preset,invalid,-6.0);
    require(p.parameters().p002==18.0 && p.effectiveCoreValues()==previous,
            "Extreme private integer was accepted");
    p.setPreparedParameters(preset,values,std::numeric_limits<double>::infinity());
    require(p.effectiveCoreValues()==previous,"Nonfinite drive changed state");
    p.setPreparedParameters(preset,values,-1.0e6);
    require(p.parameters().p002==-18.0 && p.effectiveParameterValues().at("p002")==-18.0,
            "Negative prepared drive failed to clamp");
}

static void testEveryModeAndEndpoint() {
    constexpr double rate = 48000.0;
    const std::array<OptiLabCore::Mode, 3> modes{
        OptiLabCore::Mode::StreamPolish,
        OptiLabCore::Mode::PodcastLeveler,
        OptiLabCore::Mode::SmoothLimiter};

    for (auto mode : modes) {
        OptiLabCore core;
        auto p = OptiLabCore::defaultParameters(mode);
        core.setParameters(p);
        core.prepare(rate);
        const auto initialLatency = core.latencySamples();
        require(initialLatency > 0, "Mode latency unexpectedly zero");

        for (double adapt : {0.0, 1.0, 25.0, 50.0, 70.0, 95.0, 100.0}) {
            p.autoAdaptPct = adapt;
            core.setParameters(p);

            for (int i = 0; i < 4096; ++i) {
                const float a = static_cast<float>(0.32 * std::sin(2.0 * 3.141592653589793 * 997.0 * i / rate));
                const float b = static_cast<float>(0.21 * std::sin(2.0 * 3.141592653589793 * 173.0 * i / rate));
                requireFinite(core.processSample(a + b, -0.63f * a + 0.41f * b), "Non-finite endpoint render");
            }
        }
    }
}

static void testModeSwitchFlushesOldAudio() {
    for(int from=0;from<3;++from) for(int to=0;to<3;++to) for(int adapt:{0,100}) if(from!=to) {
        OptiLabCore core,fresh;
        auto before=OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(from));
        before.autoAdaptPct=100;core.setParameters(before);core.prepare(48000);
        for(int i=0;i<6000;++i) {
            const float x=float(0.6*std::sin(i*0.13)+0.1);
            (void)core.processSample(x,-0.7f*x);
        }
        auto after=OptiLabCore::defaultParameters(static_cast<OptiLabCore::Mode>(to));
        after.autoAdaptPct=adapt;core.setParameters(after);fresh.setParameters(after);fresh.prepare(48000);
        for(int i=0;i<6000;++i) {
            const float x=i<2000?0.f:float(0.25*std::sin(i*0.09));
            require(core.processSample(x,-0.7f*x)==fresh.processSample(x,-0.7f*x),
                    "Mode switch retained history or differs from fresh configured state");
        }
    }
}

static void testResetAndInterleavedDeterminism() {
    OptiLabCore a;
    OptiLabCore b;
    OptiLabCore::Parameters p;
    p.mode = OptiLabCore::Mode::StreamPolish;
    p.inputDriveDb = 4.0;
    p.autoAdaptPct = 70.0;
    a.setParameters(p);
    b.setParameters(p);
    a.prepare(48000.0);
    b.prepare(48000.0);

    constexpr std::size_t frames = 2048;
    std::vector<float> interleaved(frames * 2);
    std::vector<float> left(frames), right(frames);
    for (std::size_t i = 0; i < frames; ++i) {
        left[i] = static_cast<float>(0.2 * std::sin(2.0 * 3.141592653589793 * 331.0 * i / 48000.0));
        right[i] = static_cast<float>(0.17 * std::sin(2.0 * 3.141592653589793 * 719.0 * i / 48000.0));
        interleaved[2*i] = left[i];
        interleaved[2*i+1] = right[i];
    }

    a.processInterleaved(interleaved.data(), frames, 2);
    b.processPlanar(left.data(), right.data(), frames);
    for (std::size_t i = 0; i < frames; ++i) {
        require(std::abs(interleaved[2*i] - left[i]) < 1.0e-7f, "Interleaved/planar left mismatch");
        require(std::abs(interleaved[2*i+1] - right[i]) < 1.0e-7f, "Interleaved/planar right mismatch");
    }

    a.reset();
    b.reset();
    for (int i = 0; i < 256; ++i) {
        const auto ya = a.processSample(0.1f, -0.1f);
        const auto yb = b.processSample(0.1f, -0.1f);
        require(std::abs(ya.first-yb.first) < 1.0e-7f && std::abs(ya.second-yb.second) < 1.0e-7f,
                "Reset did not restore deterministic state");
    }
}

// Stream uses the original, unclamped PurestDrive transfer, including
// floating-point overshoots and a previous-sample state per channel.
static void testPurestDriveReference() {
    for (double amount : {0.0, 0.35, 0.77, 1.0}) {
        OptiLabCoreEngine::SmoothRounder drive;
        double previous = 0.0;
        for (double sample : {0.0, 0.2, 0.9, 1.4, 2.1, -2.3, -1.9, 0.0, 6.0, -7.0, 0.3}) {
            const double sine = std::sin(sample);
            const double blend = std::abs(previous + sine) * 0.5 * amount;
            const double expected = sample * (1.0 - blend) + sine * blend;
            require(std::abs(drive.runPurestDrive(sample, amount) - expected) < 1e-13,
                    "PurestDrive reference transfer mismatch");
            previous = sine;
        }
        drive.reset();
        const double first = 1.2, sine = std::sin(first);
        const double blend = std::abs(sine) * 0.5 * amount;
        require(std::abs(drive.runPurestDrive(first, amount) - (first*(1-blend)+sine*blend)) < 1e-13,
                "PurestDrive reset did not clear sample history");
    }
}

// Lowering the knee must not turn a sustained two-note signal into a
// succession of false transients. Also require useful isolated-peak activity.
static void testEarlyShaverSustainedGuard() {
    constexpr double sr=48000.0, pi=3.14159265358979323846;
    for (double adapt : {0.0,5.0,10.0,15.0,20.0}) {
        for (bool pulse : {false,true}) {
            OptiLabCore core;
            auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
            p.autoAdaptPct=adapt; p.inputDriveDb=6.0;
            core.setParameters(p); core.prepare(sr);
            double densityResidual=0.0, densityPower=0.0;
            const auto& feedback=core.pipeline_.translatedFoundation_->densityFeedbackClipper_;
            for (int i=0; i<static_cast<int>(sr*6); ++i) {
                if (i==static_cast<int>(sr*2)) core.setExperimentalMetricsEnabled(true);
                const double t=i/sr;
                const double pos=(std::fmod(t,0.43)-0.12)/0.0006;
                const float x=static_cast<float>(pulse ? 0.35*std::sin(2*pi*330*t)+0.6*std::exp(-pos*pos)
                    : 0.48*std::sin(2*pi*440*t)+0.43*std::sin(2*pi*697*t));
                requireFinite(core.processSample(x,x), "Nonfinite early Stream output");
                if (i>=sr*2) {
                    densityResidual += feedback.residual_;
                    densityPower += feedback.power_;
                }
            }
            const auto m=core.experimentalFinalMetrics();
            require(m.inputEnergy>0.0,"Missing shaver test signal");
            const double ratio=m.acceptedDeltaEnergy/m.inputEnergy;
            const double densityRatio=densityResidual/std::max(densityPower,1e-12);
            // An upstream shaver may remove a peak before Final sees it. Test
            // actual activity, not a required minimum distortion from Final alone.
            if (pulse) require(ratio>1e-7 || densityRatio>1e-7, "Neither peak-control stage handled the pulse signal");
            else {
                require(ratio<1e-6, "Early Final shaver distorted sustained two-tone waveform");
                require(densityRatio<0.00045, "Density feedback exceeded sustained two-tone regression limit");
            }
        }
    }
}

// Literal listening-approved feedback law, independent of optimized helper.
static void testDensityFeedbackReference() {
    for (double rate : {8000.0,44100.0,48000.0,96000.0,192000.0,768000.0}) {
        optilab::FeedbackClipper actual;
        actual.prepare(rate);
        const double fast=1.0-std::exp(-1.0/(rate*0.008));
        const double slow=1.0-std::exp(-1.0/(rate*0.090));
        double authority=0.0,power=0.0,residual=0.0;
        std::uint32_t state=42;
        auto noise=[&] {state=state*1664525u+1013904223u;return double(state)/2147483648.0-1.0;};
        auto clip=[](double x,double knee,double curve) {
            const double ax=std::abs(x);
            if(ax<=knee)return x;
            const double span=std::max(0.000001,knee*curve);
            return (x<0.0?-1.0:1.0)*(knee+span*(1.0-std::exp(-(ax-knee)/span)));
        };
        for(int n=0;n<100000;++n) {
            if(n==50000) {actual.reset();authority=power=residual=0.0;}
            const int section=(n/10000)%5;
            const double amplitude=section==0?0.0:section==1?0.1:section==2?1.0:section==3?4.0:0.75;
            double l=amplitude*noise(),r=amplitude*noise(),al=l,ar=r;
            const double ratio=residual/std::max(power,1e-12);
            const double desired=1.0-recipeSmoothstep((ratio-0.00045*0.35)/0.00045);
            authority+=(desired<authority?fast:slow)*(desired-authority);
            const double a=std::clamp(authority,0.0,1.0);
            const double mix=0.65+0.35*a,knee=1.0-(1.0-std::exp(-3.0*0.11512925464970229))*a;
            const double dl=mix*(clip(l,knee,0.68-0.18*mix)-l),dr=mix*(clip(r,knee,0.68-0.18*mix)-r);
            l+=dl;r+=dr;
            residual+=fast*((dl*dl+dr*dr)*0.5-residual);
            power+=fast*((l*l+r*r)*0.5-power);
            actual.process(al,ar);
            require(l==al && r==ar,"Optimized feedback audio differs from literal approved law");
            require(actual.authority_==authority && actual.power_==power && actual.residual_==residual,"Optimized feedback state differs from literal approved law");
        }
    }
}

// Check the authored knots and neutrality outside Stream.
static void testStreamRefinementTrajectory() {
    OptiLabCore core;
    core.prepare(48000.0);
    constexpr double points[][2] = {
        {0, 0}, {5, 0}, {15, 0}, {25, 0}, {37.5, 0.5}, {50, 1}, {55, 1},
        {60, 1}, {65, 1}, {70, 1}, {80, 1}, {90, 1}, {95, 1}, {100, 1}
    };
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    for (const auto& point : points) {
        p.autoAdaptPct = point[0];
        core.setParameters(p);
        const auto v = core.pipeline_.effectiveCoreValues();
        const double sine=point[0]<80.0?std::sin(std::numbers::pi_v<double>*point[0]/80.0):0.0;
        const double d=point[0]-20.0*sine*sine;
        const double relief=3.0*recipeSmoothstep((d-5.0)/20.0)
            -1.5*recipeSmoothstep((d-50.0)/10.0)+1.5*recipeSmoothstep((d-60.0)/10.0)
            +1.5*recipeSmoothstep((d-90.0)/10.0);
        require(std::abs(v.at("c43") - relief) < 1e-10 &&
                std::abs(v.at("c44") - point[1]) < 1e-10,
                "Stream refinement anchor mismatch");
    }
    for (auto mode : {OptiLabCore::Mode::StreamPolish, OptiLabCore::Mode::PodcastLeveler,
                     OptiLabCore::Mode::SmoothLimiter}) {
        p = OptiLabCore::defaultParameters(mode);
        for (int adapt = 0; adapt <= 100; ++adapt) {
            p.autoAdaptPct = adapt;
            core.setParameters(p);
            const auto v = core.pipeline_.effectiveCoreValues();
            const double relief = v.at("c43"), weight = v.at("c44");
            const double downWeight = mode == OptiLabCore::Mode::StreamPolish
                ? recipeSmoothstep((adapt - 30.0) / 50.0) : 0.0;
            const double upward = v.at("p009") * 0.01;
            const double originalDown = upward <= 0.50 ? upward : 0.50 + (upward - 0.50) * 0.40;
            const auto& e = *core.pipeline_.translatedFoundation_;
            require(std::abs(v.at("c45") - downWeight) < 1e-12 &&
                std::abs(e.agcMix - upward) < 1e-12 &&
                std::abs(e.agcDownMix - (originalDown + (1.0 - originalDown) * downWeight)) < 1e-12,
                "Downward AGC authority trajectory or upward isolation mismatch");
            require(relief >= 0 && relief <= 4.5 && weight >= 0 && weight <= 1,
                    "Stream refinement exceeds its bounds");
            if (mode != OptiLabCore::Mode::StreamPolish)
                require(relief == 0 && weight == 0, "Stream refinement leaked into another mode");
        }
    }
}

static void testStreamSplitSubsonicProtection() {
    constexpr double pi = 3.14159265358979323846;
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    p.autoAdaptPct = 80;
    core.setParameters(p);
    auto& e = *core.pipeline_.translatedFoundation_;
    for (double rate : {8000.0, 44100.0, 48000.0, 192000.0}) {
        core.prepare(rate);
        core.reset();
        require(std::abs(e.hpf30A - (1.0 - std::exp(-2.0*pi*30.0/rate))) < 1e-14,
                "Stream high-pass coefficient mismatch");
        e.setOutputTap(OptiLabCoreEngine::OutputTap::InputTestpoint);
        core.processSample(0.25f, -0.5f);
        require(e.hp30L.z != 0 && e.hp30R.z != 0 &&
                e.subsonicExtraL[0].z == 0 && e.subsonicExtraR[0].z == 0,
                "Stream second pole must not run before AGC");
        e.setOutputTap(OptiLabCoreEngine::OutputTap::BassTestpoint);
        for (int n=0; n<512; ++n)
            core.processSample(0.25f, -0.5f);
        require(e.subsonicExtraL[0].z != 0 && e.subsonicExtraR[0].z != 0,
                "Stream second pole must run at Bass output");
        const double first = e.hp30L.z, second = e.subsonicExtraL[0].z;
        p.autoAdaptPct = p.autoAdaptPct == 80 ? 100 : 80;
        core.setParameters(p);
        require(e.hp30L.z == first && e.subsonicExtraL[0].z == second,
                "Live Adapt change reset subsonic filter history");
        core.reset();
        require(e.hp30L.z == 0 && e.subsonicExtraL[0].z == 0,
                "Subsonic filter reset incomplete");
        e.setOutputTap(OptiLabCoreEngine::OutputTap::FullChain);
    }
}

static void testStreamGateSidechain() {
    constexpr double pi = 3.14159265358979323846;
    OptiLabCore core;
    auto p = OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);
    core.setParameters(p);
    auto& e = *core.pipeline_.translatedFoundation_;
    for (double rate : {8000.0, 48000.0, 192000.0, 768000.0}) {
        core.prepare(rate);
        auto response = [&](double freq) {
            auto filter = e.streamGateL;
            filter.reset();
            double inputEnergy = 0, outputEnergy = 0;
            const int n = static_cast<int>(rate / 10);
            for (int i = 0; i < 2 * n; ++i) {
                const double x = std::sin(2 * pi * freq * i / rate);
                const double y = filter.run(x);
                if (i >= n) { inputEnergy += x*x; outputEnergy += y*y; }
            }
            return std::sqrt(outputEnergy / inputEnergy);
        };
        require(std::abs(response(1000) - 1) < 1e-6, "Gate bandpass center gain mismatch");
        require(response(50) < 0.2 && response(3500) < 0.8, "Gate sidechain lacks out-of-band rejection");
    }
    core.prepare(48000);
    for (int i = 0; i < 2048; ++i)
        core.processSample(float(0.1 * std::sin(i * 0.13)), float(0.2 * std::cos(i * 0.09)));
    const auto left = e.streamGateL;
    require(left.x1 != 0 && left.y1 != 0, "Inactive gate sidechain did not retain history");
    p.autoAdaptPct = 80;
    core.setParameters(p);
    require(e.streamGateL.x1 == left.x1 && e.streamGateL.y1 == left.y1 &&
            e.streamGateL.a0 == left.a0, "Live Adapt edit changed gate filter history or coefficients");
    core.reset();
    require(e.streamGateL.x1 == 0 && e.streamGateL.y1 == 0 &&
            e.streamGateR.x1 == 0 && e.streamGateR.y1 == 0, "Gate sidechain reset incomplete");
}

static void testSanitization() {
    OptiLabCore core;
    core.prepare(48000.0);
    OptiLabCore::Parameters p;
    p.mode = static_cast<OptiLabCore::Mode>(999);
    p.inputDriveDb = std::numeric_limits<double>::infinity();
    p.autoAdaptPct = -100.0;
    core.setParameters(p);
    const auto q = core.parameters();
    require(q.mode == OptiLabCore::Mode::StreamPolish, "Malformed mode not sanitized to Stream");
    require(q.inputDriveDb == 0.0, "Non-finite input not sanitized");
    require(q.autoAdaptPct == 0.0, "Auto-Adapt low clamp failed");
}

static int run(int argc, char** argv) {
    try {
        if(argc==2 && std::string(argv[1])=="--stream-refinement-only") {
            testStreamRefinementTrajectory();
            testStreamGateSidechain();
            testStreamSplitSubsonicProtection();
            std::cout << "Stream refinement trajectory, gate sidechain and split subsonic protection passed\n";
            return 0;
        }
        if(argc==2 && std::string(argv[1])=="--detector-history-only") {
            testLiveDetectorHistory();
            std::cout << "Live detector history passed\n";
            return 0;
        }
        if(argc==2 && std::string(argv[1])=="--latency-only") {
            testActualLatency();
            std::cout << "408 latency configurations passed\n";
            return 0;
        }
        const auto& catalogue = optilab_parameters::catalog;
        require(catalogue.size() == 48, "Numbered parameter catalogue changed");
        for (const auto& item : catalogue) {
            require(item.key != nullptr && item.key[0] == 'p', "Public parameter catalogue contains internal tuning state");
            require(!OptiLabCoreEngine::isCoreInternalKey(item.key), "Internal tuning leaked into public parameter catalogue");
        }
        testStreamRefinementTrajectory();
        testStreamGateSidechain();
        testStreamSplitSubsonicProtection();
        testSmoothDensityTonalBalance();
        testSmoothBelowCeilingTransparency();
        testSmoothExtendedTrajectory();
        testStreamToneCapAndTiming();
        testStreamAgcUnityReconstruction();
        testStreamAgcAsymmetricCoupling();
        testStreamBoundedBassTrajectory();
        testStreamStereoWidthTrajectory();
        testStreamTransientControlTrajectory();
        testDelayedDensityRecipe();
        testPodcastUpperTarget();
        testPodcastSwitchBoundaries();
        testPodcastTopFilterTransition();
        testMirroredDeliveryHistory();
        testBidirectionalParameterUpdates();
        testLiveUpdatesAllocateNothing();
        testLiveDetectorHistory();
        testActualLatency();
        testSupportedRateEdges();
        testSmoothRecipeScope();
        testInputRecipeReuse();
        testPreparedValidation();
        testPreparedAutoAdaptContract();
        testEveryModeAndEndpoint();
        testModeSwitchFlushesOldAudio();
        testResetAndInterleavedDeterminism();
        testPurestDriveReference();
        testDensityFeedbackReference();
        testEarlyShaverSustainedGuard();
        testSanitization();
        std::cout << "OptiLab Core behavior regression: PASS\n";
        return 0;
    } catch (const std::exception& e) {
        trackAllocations=false;
        std::cerr << "OptiLab Core behavior regression: FAIL: " << e.what() << '\n';
        return 1;
    }
}


};

int main(int argc, char** argv) {
    return OptiLabCoreBehaviorTests::run(argc, argv);
}
