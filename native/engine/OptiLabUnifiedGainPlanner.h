#pragma once
// Internal native gain planner; each instance applies one stereo-linked gain.
// The native Final uses two musical-only instances, followed by the separate
// reconstruction-aware delivery limiter. The optional reconstruction path
// below is available to standalone tests, not used in Core playback.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace optilab_research {
class UnifiedGainPlanner final {
public:
 struct Settings {
  double sampleRate=48000., ceilingDb=-0.36, driveDb=0., lookaheadMs=7.5;
  double releaseMs=20., sustainedHz=500.;
  bool useReconstruction=true, useMusical=true, sustainedOnly=false;
  bool collectMetrics=true;
 };
 explicit UnifiedGainPlanner(Settings settings): s_(settings) {
  fs_=std::clamp(s_.sampleRate,8000.,768000.);
  delay_=std::max(40, int(std::ceil(s_.lookaheadMs*fs_/1000.)));
  const std::size_t n=std::size_t(std::max(delay_, int(std::ceil(7.5*fs_/1000.)))+160);
  audio_.assign(n,{});
  if(s_.useReconstruction) demands_.assign(n,1.);
  ceiling_=std::pow(10.,s_.ceilingDb/20.);
  // Default musical headroom; Smooth overrides this target.
  musicalTarget_=ceiling_*std::pow(10.,-0.65/20.);
  // Delivery detector headroom does not certify true-peak compliance.
  safetyTarget_=ceiling_*std::pow(10.,-0.25/20.);
  drive_=std::pow(10.,s_.driveDb/20.);
  release_=1./std::max(1.,s_.releaseMs*fs_/1000.);
  attack_=std::min(1.,10./delay_); smoothSlow_=attack_/8.;
  sustCoef_=std::min(1.,2.*pi* s_.sustainedHz/fs_);
  div1_=fs_>130000.?32:fs_>65000.?16:8;
  fastHistory_.assign(std::size_t(std::ceil(1.2e-3*fs_/div1_))+1,1.);
  slowHistory_.assign(18,1.);
  // Standalone reconstruction detector: 64-tap eight-phase Hann-windowed sinc.
  if(s_.useReconstruction) for(int p=0;p<8;++p){ double sum=0.;for(int k=0;k<64;++k){
    double t=k-31.-p/8.;
    double sinc=std::abs(t)<1.e-12?1.:std::sin(pi*t)/(pi*t);
    double w=.5-.5*std::cos(2*pi*k/63.);
    coeff_[p][k]=sinc*w;sum+=coeff_[p][k];
   }for(double &c:coeff_[p]) c/=sum;
  }
  reset();
 }
 // Smooth uses the configured ceiling; other modes retain their musical headroom.
 void setTransparentCeiling(bool enabled, double ceiling) noexcept {
  musicalTarget_=enabled ? ceiling : ceiling_*std::pow(10.,-0.65/20.);
 }
 // Only musical-only planners may change delay after preparation. Storage
 // is reserved for the full 7.5 ms reference range in the constructor.
 void configureMusicalTiming(int samples, double releaseMs) noexcept {
  if (s_.useReconstruction) return;
  const int next=std::clamp(samples,0,int(audio_.size())-160);
  // Keep reserved history, including reference and post-drive fields. A
  // variable delay may repeat/skip frames, but must not zero buffered audio.
  delay_=next;
  release_=1./std::max(1.,std::clamp(releaseMs,5.,300.)*fs_/1000.);
  attack_=std::min(1.,10./std::max(1,delay_)); smoothSlow_=attack_/8.;
 }
 void setProgramRelease(double amount) noexcept { programRelease_=std::clamp(amount,0.,1.); }
 int latencySamples() const noexcept {return delay_;}
 double appliedGain() const noexcept { return gain_; }
 void reset() noexcept {
  std::fill(audio_.begin(),audio_.end(),Frame{});
  std::fill(demands_.begin(),demands_.end(),1.);
  std::fill(fastHistory_.begin(),fastHistory_.end(),1.);
  std::fill(slowHistory_.begin(),slowHistory_.end(),1.);
  hist_={};sustained_={}; write_=0;
  count1_=div1_;count2_=8;fastPos_=slowPos_=0;
  fastPeak_=sustainedPeak_=0.;fastTarget_=slowTarget_=fastSmooth_=slowSmooth_=musicalGain_=gain_=1.;
  metrics_={};
 }
 struct Metrics {std::uint64_t reduced=0, safetyCalls=0, safetyFrames=0, musicalFrames=0, frames=0; double minimumGain=1., maximumSafetyDb=0.;};
 Metrics metrics() const noexcept {return metrics_;}
 void process(double &l,double &r) noexcept {
  double refL=0.,refR=0.,prior=1.; process(l,r,refL,refR,prior);
 }
 void process(double &l,double &r,double &refL,double &refR,double &prior) noexcept {
  double postDrive=1.; process(l,r,refL,refR,prior,postDrive);
 }
 void process(double &l,double &r,double &refL,double &refR,double &prior,double &postDrive) noexcept {
  if(!std::isfinite(l)) l=0.;
  if(!std::isfinite(r)) r=0.;
  l=std::clamp(l,-1.e12,1.e12)*drive_;
  r=std::clamp(r,-1.e12,1.e12)*drive_;
  audio_[write_]={l,r,refL,refR,prior,postDrive};
  if(s_.useReconstruction){
   demands_[write_]=1.;
   for(int j=63;j>0;--j) hist_[j]=hist_[j-1];
   hist_[0]={l,r};
  }
  double releaseNow=release_;
  const double samplePeak=(s_.useReconstruction || (s_.useMusical && !s_.sustainedOnly))
      ? std::max(std::abs(l),std::abs(r)) : 0.;
  if(s_.useMusical){
   sustained_[0]+=sustCoef_*(l-sustained_[0]);
   sustained_[1]+=sustCoef_*(r-sustained_[1]);
   sustainedPeak_=std::max(sustainedPeak_,std::max(std::abs(sustained_[0]),std::abs(sustained_[1])));
   if(!s_.sustainedOnly) fastPeak_=std::max(fastPeak_,samplePeak);
   if(--count1_==0){
    if(!s_.sustainedOnly){
     fastHistory_[fastPos_]=fastPeak_>musicalTarget_?musicalTarget_/fastPeak_:1.;
     if(++fastPos_==fastHistory_.size()) fastPos_=0;
     fastTarget_=*std::min_element(fastHistory_.begin(),fastHistory_.end());
     fastPeak_=0.;
    }
    count1_=div1_;
    if(--count2_==0){
     slowHistory_[slowPos_]=sustainedPeak_>musicalTarget_?musicalTarget_/sustainedPeak_:1.;
     if(++slowPos_==slowHistory_.size()) slowPos_=0;
     slowTarget_=*std::min_element(slowHistory_.begin(),slowHistory_.end());
     sustainedPeak_=0.;count2_=8;
    }
   }
   if(!s_.sustainedOnly) fastSmooth_+=attack_*(fastTarget_-fastSmooth_);
   slowSmooth_+=smoothSlow_*(slowTarget_-slowSmooth_);
   double musicalDemand=s_.sustainedOnly?slowSmooth_:std::min(fastSmooth_,slowSmooth_);
   // The sustained detector already holds low-frequency demand across cycles.
   // Release isolated peaks promptly; release a tonal burden more slowly.
   // Keep the original coefficient when programRelease_ is zero.
   if(programRelease_>0.) {
    const double persistence=std::clamp((1.-slowSmooth_)/.22,0.,1.);
    const double blend=persistence*persistence*(3.-2.*persistence);
    releaseNow=release_/(1.+programRelease_*(s_.sustainedOnly ? 1.6*blend-.35 : 2.8*blend-.80));
   }
   musicalGain_+=(musicalDemand<musicalGain_?attack_:releaseNow)*(musicalDemand-musicalGain_);
  }
  if(s_.useReconstruction){
   // Safety detection uses the input before musical gain reduction.
   double peak=samplePeak;
   for(int p=0;p<8;++p){double a=0.,b=0.;for(int k=0;k<64;++k){
      a+=hist_[k].l*coeff_[p][k];b+=hist_[k].r*coeff_[p][k];
    }peak=std::max(peak,std::max(std::abs(a),std::abs(b)));
   }
   if(peak>safetyTarget_){
    const double requested=safetyTarget_/peak;
    if(s_.collectMetrics){
     ++metrics_.safetyCalls;
     metrics_.maximumSafetyDb=std::max(metrics_.maximumSafetyDb,-20.*std::log10(requested));
    }
    // Reconstruction spans surrounding samples. Apply conservative common
    // demand to all 64 contributors still waiting in the lookahead buffer.
    for(int j=0;j<64;++j){auto ix=(write_+audio_.size()-std::size_t(j))%audio_.size();
     demands_[ix]=std::min(demands_[ix],requested);
    }
   }
  }
  const auto delay=std::size_t(delay_);
  const auto read=write_>=delay?write_-delay:audio_.size()-(delay-write_);
  // One gain is applied once. A smoothed envelope may undershoot the planned
  // demand; it must never rise ABOVE it on an output frame.
  const double safety=s_.useReconstruction?demands_[read]:1.;
  const double musical=s_.useMusical?musicalGain_:1.;
  const double requested=std::min(safety,musical);
  gain_=requested<gain_?requested:gain_+releaseNow*(requested-gain_);
  gain_=std::min(gain_,safety);
  const Frame out=audio_[read];l=out.l*gain_;r=out.r*gain_;
  refL=out.refL;refR=out.refR;prior=out.prior*gain_;postDrive=out.postDrive;
  if(s_.collectMetrics){
   ++metrics_.frames;
   if(gain_<.999999)++metrics_.reduced;
   if(safety<.999999)++metrics_.safetyFrames;
   if(musical<.999999)++metrics_.musicalFrames;
   metrics_.minimumGain=std::min(metrics_.minimumGain,gain_);
  }
  if(s_.useReconstruction) demands_[read]=1.;
  if(++write_==audio_.size()) write_=0;
 }
private:
 static constexpr double pi=3.14159265358979323846;
 struct Frame{double l=0.,r=0.,refL=0.,refR=0.,prior=1.,postDrive=1.;};
 Settings s_;double fs_=48000.,ceiling_=1.,musicalTarget_=1.,safetyTarget_=1.,drive_=1.;
 double programRelease_=0.;
 double release_=0.,attack_=0.,smoothSlow_=0.,sustCoef_=0.;
 int delay_=0,div1_=8,count1_=8,count2_=8;
 std::vector<Frame>audio_;std::vector<double>demands_;std::array<Frame,64>hist_{};
 std::array<std::array<double,64>,8>coeff_{};std::array<double,2>sustained_{};
 std::vector<double>fastHistory_,slowHistory_;std::size_t fastPos_=0,slowPos_=0,write_=0;
 double fastPeak_=0.,sustainedPeak_=0.,fastTarget_=1.,slowTarget_=1.,fastSmooth_=1.,slowSmooth_=1.,musicalGain_=1.,gain_=1.;
 Metrics metrics_{};
};
}
