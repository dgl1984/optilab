#include "OptiLabCoreEngine.h"
#include "OptiLabCore.h"
#include <memory>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
using E=OptiLabCoreEngine;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
struct Result { E::ExperimentalFinalMetrics m; std::vector<float> y; };
Result run(double fs,double depth,double participation,int style,bool tone=false){
 E e; auto p=E::defaultParameters(E::Mode::StreamPolish);
 for(int i=0;i<5;++i)p.sectionBypass[i]=true;
 p.internalOverrides["c34"]=depth;p.internalOverrides["c11"]=participation;
 p.internalOverrides["c09"]=-6;p.internalOverrides["c32"]=-3;
 p.overrides["p062"]=style;
 e.setParameters(p);e.prepare(fs);e.setExperimentalMetricsEnabled(true);Result out;
 const int n=int(fs*.15);out.y.reserve(2*n);
 for(int i=0;i<n;++i){
  // An isolated 0.9 ms crest is classifiable; a held DC overload is not.
  const double x=tone?(i>int(fs*.01)&&i<int(fs*.09)?4.:0.):(i>=int(fs*.01)&&i<int(fs*.0109)?4.:0.);
  auto y=e.processSample(float(x),float(x*.7));check(std::isfinite(y.first)&&std::isfinite(y.second),"nonfinite output");out.y.push_back(y.first);out.y.push_back(y.second);
 }
 out.m=e.experimentalFinalMetrics();e.reset();check(e.experimentalFinalMetrics().frames==0,"metrics reset");return out;
}
void checkMsIsolation(){
 auto make=[](){auto e=std::make_unique<E>();auto p=E::defaultParameters(E::Mode::StreamPolish);for(int i=0;i<5;++i)p.sectionBypass[i]=true;p.overrides["p062"]=4;e->setParameters(p);e->prepare(48000);e->setExperimentalMetricsEnabled(true);return e;};
 auto center=make(),side=make(),both=make();double error=0.;
 for(int i=0;i<4800;++i){float m=float(2.5*std::sin(2*3.141592653589793*997*i/48000)),s=float(2.0*std::sin(2*3.141592653589793*3101*i/48000));
 center->processSample(m,m);side->processSample(s,-s);both->processSample(m+s,m-s);
 auto a=center->experimentalFinalMetrics(),b=side->experimentalFinalMetrics(),c=both->experimentalFinalMetrics();
 error=std::max(error,std::max(std::abs(a.lastCandidateMid-c.lastCandidateMid),std::abs(b.lastCandidateSide-c.lastCandidateSide)));
 check(a.lastCandidateSide==0.&&b.lastCandidateMid==0.,"M/S leakage");
 }check(error<1e-6,"center and side nonlinear cross-coupling");std::cout<<"M/S independent-transfer maximum error "<<error<<"\n";
 for(int mode=0;mode<3;++mode)for(double adapt:{0.,38.,45.59,50.,68.,84.,90.,100.}){OptiLabCore core;auto p=OptiLabCore::defaultParameters(OptiLabCore::sanitizeMode(mode));p.autoAdaptPct=adapt;core.setParameters(p);core.prepare(48000);check(core.experimentalEffectiveValues().at("p062")>=4.,"Core recipe not M/S");}
}
void checkMetricsOptIn(){
 OptiLabCore off,on; auto p=OptiLabCore::defaultParameters(OptiLabCore::Mode::StreamPolish);p.autoAdaptPct=100.;
 off.setParameters(p);on.setParameters(p);off.prepare(48000);on.prepare(48000);on.setExperimentalMetricsEnabled(true);
 for(int i=0;i<24000;++i){float x=float(1.5*std::sin(i*.07)+.6*std::sin(i*.53));auto a=off.processSample(x,x*.6f),b=on.processSample(x,x*.6f);check(a==b,"diagnostics altered output");}
 check(off.experimentalFinalMetrics().frames==0,"disabled metrics accumulated");check(on.experimentalFinalMetrics().frames>0,"enabled metrics missing");
 on.reset();check(on.experimentalFinalMetrics().frames==0,"enabled metrics reset failed");
}
int main(){try{checkMetricsOptIn();checkMsIsolation();for(double fs:{44100.,48000.,96000.,192000.})for(int style:{0,4}){
 auto shallow=run(fs,.1,100,style),deep=run(fs,6,100,style),off=run(fs,6,0,style),held=run(fs,6,100,style,true);
 std::cout<<fs<<","<<style<<","<<shallow.m.candidateDeltaEnergy<<","<<deep.m.candidateDeltaEnergy<<","<<deep.m.acceptedDeltaEnergy<<","<<deep.m.acceptedEvents<<","<<held.m.acceptedEvents<<"\n";
 check(deep.m.candidateDeltaEnergy>shallow.m.candidateDeltaEnergy*2,"depth control disconnected");
 check(shallow.m.candidateDeltaEnergy<=shallow.m.inputEnergy*std::pow(1-std::pow(10.,-.1/20.),2)*1.00001,"depth cap exceeded");
 check(deep.m.acceptedEvents>0&&deep.m.acceptedDeltaEnergy>0,"transient not accepted");
 check(off.m.acceptedDeltaEnergy==0&&off.m.maximumAcceptance==0,"participation zero leaks");
 check(held.m.acceptedEvents==0&&held.m.acceptedDeltaEnergy==0,"sustained overload accepted");
 check(shallow.y!=deep.y,"depth control inaudible at output");
 }std::cout<<"PASS depth, transient acceptance, sustained rejection, participation, finite output and metric reset\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
