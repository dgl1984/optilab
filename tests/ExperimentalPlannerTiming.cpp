#include "OptiLabUnifiedGainPlanner.h"
#include "OptiLabCorePipeline.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <stdexcept>
static void check(bool ok,const char* msg){if(!ok) throw std::runtime_error(msg);}
using Planner=optilab_research::UnifiedGainPlanner;
int main(){try{
 for(double fs:{44100.,48000.,96000.,192000.}) {
  auto engineStorage=std::make_unique<OptiLabCoreEngine>(),deltaStorage=std::make_unique<OptiLabCoreEngine>();auto& engine=*engineStorage;auto& delta=*deltaStorage;auto params=OptiLabCoreEngine::defaultParameters(OptiLabCoreEngine::Mode::StreamPolish);
  for(int i=0;i<5;++i)params.sectionBypass[i]=true;
  params.overrides["p069"]=0.;params.overrides["p080"]=0.;
  engine.setParameters(params);engine.prepare(fs);delta.setParameters(params);delta.prepare(fs);delta.setOutputTap(OptiLabCoreEngine::OutputTap::FinalDelta);
  const int latency=int(engine.latencySamples()),change=int(fs*.03);const double coeff=std::exp(-1./(fs*.01));
  for(int i=0;i<int(fs*.08)+latency;++i){
   if(i==change){check(engine.setParameterValueRealtime("p069",-6.),"drive automation");check(delta.setParameterValueRealtime("p069",-6.),"delta drive automation");}
   auto y=engine.processSample(.001f,-.0005f),d=delta.processSample(.001f,-.0005f);
   const int source=i-latency;const double drive=source<change?1.:std::pow(10.,6./20.)+(1.-std::pow(10.,6./20.))*std::pow(coeff,source-change+1);
   const double expected=source<0?0.:double(.001f)*drive;
   check(std::abs(y.first-expected)<2e-9,"engine post drive not aligned to delayed audio");
   check(std::abs(d.first)<2e-9&&std::abs(d.second)<2e-9,"automated Delta reference misaligned");
  }
 }
 for(double fs:{8000.,48000.,192000.,768000.}){
  Planner::Settings s; s.sampleRate=fs;s.useReconstruction=false;s.sustainedOnly=true;
  Planner p(s);
  for(double ms:{0.,2.,5.,0.}){
   int delay=int(std::floor(fs*ms*.001+.5));p.configureMusicalTiming(delay,30);p.reset();
   check(p.latencySamples()==delay,"planner latency");
   for(int i=0;i<=delay+4;++i){double l=i==0?.125:0,r=-l,refL=i==0?.25:0,refR=-refL,prior=.8,drive=1.+i*.01;p.process(l,r,refL,refR,prior,drive);check(std::abs(drive-(i<delay?1.:1.+(i-delay)*.01))<1e-12,"post drive timing");check(l==(i==delay?.125:0)&&r==-l,"audio timing");check(refL==(i==delay?.25:0)&&refR==-refL,"reference timing");}
  }
 }
 // Exercise live timing changes without explicitly resetting the planner.
 for(double fs:{8000.,48000.,192000.,768000.}) {
  Planner::Settings s; s.sampleRate=fs; s.useReconstruction=false; s.sustainedOnly=true;
  Planner p(s); int pos=0;
  const int maxDelay=int(std::round(fs*.005));
  for(double ms:{2.,5.,2.,0.,5.}) {
   const int delay=int(std::round(fs*ms*.001)); p.configureMusicalTiming(delay,30);
   for(int j=0;j<maxDelay+20;++j,++pos) {
    double l=.01+pos*1.e-7,r=-l,rl=2*l,rr=-rl,prior=.8,drive=1.+pos*1.e-6;
    p.process(l,r,rl,rr,prior,drive);
    if(pos>=delay) {
     const double expected=.01+(pos-delay)*1.e-7;
     check(std::abs(l-expected)<1.e-12 && std::abs(r+expected)<1.e-12,"live delay lost audio history");
     check(std::abs(rl-2*expected)<1.e-12 && std::abs(rr+2*expected)<1.e-12,"live delay lost reference history");
     check(std::abs(drive-(1.+(pos-delay)*1.e-6))<1.e-12,"live delay lost drive history");
    }
   }
  }
 }
 auto recovery=[](double release){Planner::Settings s;s.useReconstruction=false;s.sustainedOnly=true;Planner p(s);p.configureMusicalTiming(96,release);for(int i=0;i<48000;++i){double l=2,r=2;p.process(l,r);} for(int i=0;i<2400;++i){double l=0,r=0;p.process(l,r);}return p.appliedGain();};
 double fast=recovery(5),slow=recovery(300);check(fast>slow+.1,"release control did not change recovery");std::cout<<"Planner recovery after 50 ms: 5 ms="<<fast<<" 300 ms="<<slow<<'\n';
 // A brief HF crest should recover quickly; a sustained bass event must
 // retain the existing early hold. No extra latency or steady-state gain.
 for(double fs:{44100.,48000.,96000.,192000.}) {
  auto gainAfter=[&](double amount,double freq,double duration,double after){
   Planner::Settings s;s.sampleRate=fs;s.useReconstruction=false;s.collectMetrics=false;
   Planner p(s);p.setProgramRelease(amount);
   const int start=int(.1*fs),length=int(duration*fs),stop=start+length+int(after*fs);
   const int delay=p.latencySamples();
   for(int i=0;i<=stop;++i){double l=i>=start&&i<start+length?2.*std::sin(2.*3.14159265358979323846*freq*(i-start)/fs):0.,r=l;p.process(l,r);check(std::isfinite(l)&&std::isfinite(r)&&p.appliedGain()>=0.&&p.appliedGain()<=1.,"invalid program release output");}
   check(p.latencySamples()==delay,"program release changed latency");return p.appliedGain();
  };
  const double fastFixed=gainAfter(0.,5000.,.005,.030),fastPD=gainAfter(1.,5000.,.005,.030);
  check(fastPD>fastFixed+.15,"program release did not accelerate brief HF crest recovery");
  const double bassFixed=gainAfter(0.,40.,.2,.010),bassPD=gainAfter(1.,40.,.2,.010);
  check(std::abs(bassPD-bassFixed)<.01,"program release lost sustained bass hold");
 }
 for(double fs:{8000.,48000.,192000.}){OptiLabCorePipeline p;auto params=p.parameters();params.parameterOverrides["c21"]=0;p.setParameters(params);p.prepare(fs);auto base=p.latencySamples();for(double ms:{2.,5.,0.}){params.parameterOverrides["c21"]=ms;p.setParameters(params);auto expected=base+size_t(std::floor(fs*ms*.001+.5));check(p.latencySamples()==expected,"engine control latency mapping");p.reset();size_t first=expected+100;for(size_t i=0;i<expected+100;++i){auto y=p.processSample(.2f,-.1f);if(first==expected+100&&(std::abs(y.first)>1e-8||std::abs(y.second)>1e-8))first=i;}check(first==expected,"engine actual onset");}}
 std::cout<<"PASS: planner delay/reference alignment, release response, and engine timing mapping\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

