// Copyright 2026 Lanes Audio
// SPDX-License-Identifier: LicenseRef-Apache-2.0-with-Commons-Clause-1.0
#include "OptiLabCore.h"
#include "OptiLabDenormalGuard.h"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <stdexcept>

namespace {
static void applyStreamMatureState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 1;
    m["p004"] = 4;
    m["p006"] = 1;
    m["p009"] = 20;
    m["p010"] = 0.2;
    m["p016"] = 6.1;
    m["p017"] = 78;
    m["p018"] = -35;
    m["p019"] = 50;
    m["p020"] = 55;
    m["p021"] = 14;
    m["p022"] = 60;
    m["p023"] = 3.6;
    m["p027"] = 76;
    m["p028"] = 42;
    m["p029"] = 50;
    m["p030"] = 74;
    m["p031"] = 12;
    m["p032"] = 40;
    m["p033"] = 4;
    m["p034"] = 6;
    m["p035"] = 3.2;
    m["p036"] = 0;
    m["p037"] = 84;
    m["p038"] = 50;
    m["p039"] = 60;
    m["p040"] = 24;
    m["p041"] = 4;
    m["p042"] = 2;
    m["p043"] = 2;
    m["p044"] = 51;
    m["p048"] = 4.2;
    m["p049"] = 18;
    m["p050"] = 68;
    m["p052"] = 2;
    m["p053"] = -2.6;
    m["p054"] = 150;
    m["p055"] = 3;
    m["p061"] = 0;
    m["p062"] = 0;
    m["p063"] = 46;
    m["p064"] = 26;
    m["p065"] = 100;
    m["p069"] = -1.4;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c17"] = 100;
    m["c04"] = 50;
    m["c29"] = 0;
    m["c08"] = -14;
    m["c33"] = 18;
    m["c12"] = 18;
    m["c01"] = 200;
    m["c26"] = 0;
    m["c15"] = 65;
    m["c35"] = 1.4;
    m["c06"] = 1;
    m["c22"] = 3;
    m["c10"] = 100;
    m["c03"] = 0.73;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.97;
    m["c20"] = 0;
    m["c23"] = 2;
    m["c31"] = 0;
}

static void applyStreamLowState(OptiLabCoreEngine::ParameterValues& m) {
    // Released Core v1.4.0 Stream polish at Auto-Adapt 0.  Keep this endpoint
    // independently authored: the bottom of Auto-Adapt should retain the
    // familiar open/released Core character rather than inherit the newer
    // mature Stream architecture and merely back a few controls down.
    m["p003"] = 1;
    m["p004"] = 5;
    m["c17"] = 100;
    m["p006"] = 0;
    m["c04"] = 50;
    m["c29"] = 0;
    m["p009"] = 56;
    m["p010"] = 0;
    m["c08"] = -17;
    m["c33"] = 14;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["p016"] = 5;
    m["p017"] = 78;
    m["p018"] = -30;
    m["p019"] = 50;
    m["p020"] = 55;
    m["p021"] = 12;
    m["p022"] = 50;
    m["p023"] = 3.6;
    m["c15"] = 65;
    m["c35"] = 1.4;
    m["c06"] = 0;
    m["p027"] = 76;
    m["p028"] = 42;
    m["p029"] = 66;
    m["p030"] = 74;
    m["p031"] = 12;
    m["p032"] = 65;
    m["p033"] = 4;
    m["p034"] = 6;
    m["p035"] = 3.5;
    m["p036"] = 0;
    m["p037"] = 84;
    m["p038"] = 50;
    m["p039"] = 0;
    m["p040"] = 16;
    m["p041"] = 4;
    m["p042"] = 2.3;
    m["p043"] = 3.2;
    m["p044"] = 50;
    m["c22"] = 2;
    m["c10"] = 100;
    m["c31"] = 0;
    m["p048"] = -0.8;
    m["p049"] = 46;
    m["p050"] = 20;
    m["c03"] = 0.73;
    m["p052"] = 2;
    m["p053"] = 0;
    m["p054"] = 100;
    m["p055"] = 3;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["p061"] = 0;
    m["p062"] = 2;
    m["p063"] = 44;
    m["p064"] = 38;
    m["p065"] = 100;
    m["p069"] = -0.8;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.97;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applyStreamExtremeState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 2;
    m["p004"] = 1;
    m["c17"] = 150;
    m["p006"] = 1;
    m["c04"] = 50;
    m["c29"] = 1;
    m["p009"] = 50;
    m["p010"] = 0.2;
    m["c08"] = -10;
    m["c33"] = 18;
    m["c12"] = 24;
    m["c01"] = 200;
    m["c26"] = 1;
    m["p016"] = 6.1;
    m["p017"] = 78;
    m["p018"] = -30.02;
    m["p019"] = 120;
    m["p020"] = 0;
    m["p021"] = 5;
    m["p022"] = 50;
    m["p023"] = 3;
    m["c15"] = 65;
    m["c35"] = 1.4;
    m["c06"] = 1;
    m["p027"] = 50;
    m["p028"] = 42;
    m["p029"] = 0;
    m["p030"] = 74;
    m["p031"] = 32;
    m["p032"] = 39;
    m["p033"] = 4;
    m["p034"] = 0.4;
    m["p035"] = -7.2;
    m["p036"] = 20;
    m["p037"] = 100;
    m["p038"] = 100;
    m["p039"] = 60;
    m["p040"] = 0;
    m["p041"] = 0;
    m["p042"] = 0.96;
    m["p043"] = 3.12;
    m["p044"] = 100;
    m["c22"] = 3;
    m["c10"] = 150;
    m["c31"] = 1;
    m["p048"] = -6;
    m["p049"] = 0;
    m["p050"] = 80;
    m["c03"] = 1.5;
    m["p052"] = 0;
    m["p053"] = 12;
    m["p054"] = 150;
    m["p055"] = 3;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["p061"] = 0;
    m["p062"] = 0;
    m["p063"] = 0;
    m["p064"] = 14;
    m["p065"] = 100;
    m["p069"] = -3.62;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 4;
    m["c21"] = 5;
    m["c16"] = 64;
    m["c28"] = 2;
    m["c09"] = -30;
    m["c32"] = -16.2;
    m["c13"] = 0.8;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applyPodcastLowerState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 0;
    m["p004"] = 0;
    m["c17"] = 100;
    m["p006"] = 1;
    m["c04"] = 50;
    m["c29"] = 0;
    m["p009"] = 10;
    m["p010"] = 0.20000000000000001;
    m["c08"] = -14;
    m["c33"] = 14;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["p016"] = 1.3599999999999999;
    m["p017"] = 78;
    m["p018"] = -30;
    m["p019"] = 15;
    m["p020"] = 100;
    m["p021"] = 0;
    m["p022"] = 10;
    m["p023"] = 0;
    m["c15"] = 65;
    m["c35"] = 1.3999999999999999;
    m["c06"] = 1;
    m["p027"] = 76;
    m["p028"] = 42;
    m["p029"] = 0;
    m["p030"] = 74;
    m["p031"] = 12;
    m["p032"] = 39.5;
    m["p033"] = 10;
    m["p034"] = 6;
    m["p035"] = 3.2000000000000002;
    m["p036"] = 0;
    m["p037"] = 84;
    m["p038"] = 50;
    m["p039"] = 60;
    m["p040"] = 10;
    m["p041"] = 5.8000000000000052;
    m["p042"] = 1.3399999999999996;
    m["p043"] = 1.5;
    m["p044"] = 25;
    m["c22"] = 2;
    m["c10"] = 100;
    m["c31"] = 0;
    m["p048"] = 0.96000000000000119;
    m["p049"] = 0;
    m["p050"] = 20;
    m["c03"] = 0.17999999999999999;
    m["p052"] = 0;
    m["p053"] = -1.6400000000000001;
    m["p054"] = 100;
    m["p055"] = 3;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["p061"] = 0;
    m["p062"] = 2;
    m["p063"] = 46;
    m["p064"] = 100;
    m["p065"] = 100;
    m["p069"] = -0.049999999999999961;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.96999999999999997;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applyPodcastMiddleState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 1;
    m["p004"] = 0;
    m["c17"] = 100;
    m["p006"] = 1;
    m["c04"] = 50;
    m["c29"] = 0;
    m["p009"] = 50;
    m["p010"] = 0.20000000000000001;
    m["c08"] = -14;
    m["c33"] = 14;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["p016"] = 6.0999999999999996;
    m["p017"] = 78;
    m["p018"] = -30;
    m["p019"] = 50;
    m["p020"] = 55;
    m["p021"] = 14;
    m["p022"] = 30;
    m["p023"] = 3.6000000000000001;
    m["c15"] = 65;
    m["c35"] = 1.3999999999999999;
    m["c06"] = 1;
    m["p027"] = 76;
    m["p028"] = 42;
    m["p029"] = 0;
    m["p030"] = 74;
    m["p031"] = 12;
    m["p032"] = 39.5;
    m["p033"] = 10;
    m["p034"] = 6;
    m["p035"] = 3.2000000000000002;
    m["p036"] = 0;
    m["p037"] = 84;
    m["p038"] = 50;
    m["p039"] = 60;
    m["p040"] = 10;
    m["p041"] = 5.8000000000000052;
    m["p042"] = 1.3399999999999996;
    m["p043"] = 1.5;
    m["p044"] = 25;
    m["c22"] = 2;
    m["c10"] = 100;
    m["c31"] = 0;
    m["p048"] = 0.96000000000000119;
    m["p049"] = 0;
    m["p050"] = 20;
    m["c03"] = 0.72999999999999998;
    m["p052"] = 0;
    m["p053"] = -1.6400000000000001;
    m["p054"] = 100;
    m["p055"] = 3;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["p061"] = 0;
    m["p062"] = 2;
    m["p063"] = 46;
    m["p064"] = 100;
    m["p065"] = 100;
    m["p069"] = -0.049999999999999961;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.96999999999999997;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applyPodcastUpperState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 1;
    m["p004"] = 0;
    m["c17"] = 100;
    m["p006"] = 1;
    m["c04"] = 50;
    m["c29"] = 0;
    m["p009"] = 50;
    m["p010"] = 0.20000000000000001;
    m["c08"] = -14;
    m["c33"] = 14;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["p016"] = 6.0999999999999996;
    m["p017"] = 100;
    m["p018"] = -30;
    m["p019"] = 10;
    m["p020"] = 55;
    m["p021"] = 0;
    m["p022"] = 30;
    m["p023"] = 3.6000000000000001;
    m["c15"] = 65;
    m["c35"] = 1.3999999999999999;
    m["c06"] = 1;
    m["p027"] = 76;
    m["p028"] = 42;
    m["p029"] = 0;
    m["p030"] = 74;
    m["p031"] = 12;
    m["p032"] = 39.5;
    m["p033"] = 10;
    m["p034"] = 6;
    m["p035"] = 3.2000000000000002;
    m["p036"] = 0;
    m["p037"] = 100;
    m["p038"] = 50;
    m["p039"] = 60;
    m["p040"] = 10;
    m["p041"] = 5.8000000000000052;
    m["p042"] = 2.54;
    m["p043"] = 3.0480000000000005;
    m["p044"] = 25;
    m["c22"] = 4;
    m["c10"] = 150;
    m["c31"] = 0;
    m["p048"] = 0.96000000000000119;
    m["p049"] = 0;
    m["p050"] = 20;
    m["c03"] = 0.72999999999999998;
    m["p052"] = 0;
    m["p053"] = 2.6319999999999997;
    m["p054"] = 100;
    m["p055"] = 3;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["p061"] = 0;
    m["p062"] = 2;
    m["p063"] = 46;
    m["p064"] = 100;
    m["p065"] = 100;
    m["p069"] = -0.07999999999999996;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.96999999999999997;
    m["p079"] = 0;
    m["p080"] = 1;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applySmoothLowerState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 2;
    m["p004"] = 0;
    m["p006"] = 0;
    m["p009"] = 0;
    m["p010"] = 0;
    m["p016"] = 6.5;
    m["p017"] = 0;
    m["p018"] = -70;
    m["p019"] = 50;
    m["p020"] = 0;
    m["p021"] = 0;
    m["p022"] = 0;
    m["p023"] = 0;
    m["p027"] = 0;
    m["p028"] = 0;
    m["p029"] = 0;
    m["p030"] = 0;
    m["p031"] = 0;
    m["p032"] = 0;
    m["p033"] = 25;
    m["p034"] = 0;
    m["p035"] = -0.40000000000000002;
    m["p036"] = 0;
    m["p037"] = 10;
    m["p038"] = 50;
    m["p039"] = 0;
    m["p040"] = 20;
    m["p041"] = 6;
    m["p042"] = 0;
    m["p043"] = 0;
    m["p044"] = 0;
    m["p048"] = 0;
    m["p049"] = 0;
    m["p050"] = 32;
    m["p052"] = 12;
    m["p053"] = -1.6000000000000001;
    m["p054"] = 100;
    m["p055"] = 3;
    m["p061"] = 0;
    m["p062"] = 0;
    m["p063"] = 100;
    m["p064"] = 60;
    m["p065"] = 100;
    m["p069"] = -0.55999999999999983;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c17"] = 100;
    m["c04"] = 50;
    m["c29"] = 0;
    m["c08"] = -17;
    m["c33"] = 9;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["c15"] = 65;
    m["c35"] = 1.3999999999999999;
    m["c06"] = 0;
    m["c22"] = 2;
    m["c10"] = 100;
    m["c31"] = 0;
    m["c03"] = 1.5;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.96999999999999997;
    m["c20"] = 0;
    m["c23"] = 2;
}

static void applySmoothUpperState(OptiLabCoreEngine::ParameterValues& m) {
    m["p003"] = 2;
    m["p004"] = 2;
    m["p006"] = 0;
    m["p009"] = 0;
    m["p010"] = 0;
    m["p016"] = 6.2000000000000002;
    m["p017"] = 35;
    m["p018"] = -70;
    m["p019"] = 50;
    m["p020"] = 0;
    m["p021"] = 0;
    m["p022"] = 0;
    m["p023"] = 0;
    m["p027"] = 0;
    m["p028"] = 8;
    m["p029"] = 35;
    m["p030"] = 55;
    m["p031"] = 0;
    m["p032"] = 0;
    m["p033"] = 8;
    m["p034"] = 0;
    m["p035"] = 2;
    m["p036"] = 0;
    m["p037"] = 48;
    m["p038"] = 14;
    m["p039"] = 100;
    m["p040"] = 14;
    m["p041"] = 10;
    m["p042"] = 0;
    m["p043"] = 0;
    m["p044"] = 0;
    m["p048"] = 0;
    m["p049"] = 60;
    m["p050"] = 92;
    m["p052"] = 34;
    m["p053"] = -0.40000000000000002;
    m["p054"] = 100;
    m["p055"] = 3;
    m["p061"] = 0;
    m["p062"] = 0;
    m["p063"] = 42;
    m["p064"] = 42;
    m["p065"] = 100;
    m["p069"] = -0.039999999999999869;
    m["p079"] = 0;
    m["p080"] = 0;
    m["c17"] = 100;
    m["c04"] = 50;
    m["c29"] = 0;
    m["c08"] = -17;
    m["c33"] = 9;
    m["c12"] = 14;
    m["c01"] = 200;
    m["c26"] = 0;
    m["c15"] = 65;
    m["c35"] = 1.3999999999999999;
    m["c06"] = 0;
    m["c22"] = 2;
    m["c10"] = 100;
    m["c31"] = 0;
    m["c03"] = 1.5;
    m["c27"] = 0;
    m["c14"] = 1;
    m["c36"] = 92;
    m["c05"] = 200;
    m["c19"] = 50;
    m["c11"] = 100;
    m["c34"] = 6;
    m["c07"] = 2;
    m["c21"] = 2;
    m["c16"] = 30;
    m["c28"] = 8;
    m["c09"] = -20;
    m["c32"] = -16;
    m["c13"] = 0.96999999999999997;
    m["c20"] = 0;
    m["c23"] = 2;
}


static void applySmoothMaximumState(OptiLabCoreEngine::ParameterValues& m) {
    applySmoothUpperState(m);
    m["p079"] = -0.10000000000000001;
    m["c07"] = 2.02;
    m["c21"] = 5;
    m["c28"] = 2.3999999999999999;
    m["c09"] = -6;
    m["c32"] = -12;
    m["c13"] = 0.999;
}

bool isNonInterpolatedKey(std::string_view k) {
    if (k == "p001" || k == "p002") return true;
    // Private tuning retains its structural switching policy after leaving the public catalog.
    if (OptiLabCoreEngine::isCoreInternalKey(k)) return true;
    for (const auto& info : OptiLabCoreEngine::parameterInfo())
        if (k == info.key) return info.integer || info.structural();
    return false;
}

}

double OptiLabCore::clamp(double x,double lo,double hi) noexcept { return std::max(lo,std::min(hi,x)); }
double OptiLabCore::smoothstep(double x) noexcept { x=clamp(x,0.0,1.0); return x*x*(3.0-2.0*x); }


OptiLabCore::Mode OptiLabCore::sanitizeMode(int value) noexcept {
    return value >= 0 && value <= 2 ? static_cast<Mode>(value) : Mode::StreamPolish;
}

OptiLabCore::Parameters OptiLabCore::defaultParameters(Mode mode) noexcept {
    mode = sanitizeMode(static_cast<int>(mode));
    Parameters p; p.mode=mode; p.autoAdaptPct=0.0;
    p.inputDriveDb = (mode==Mode::PodcastLeveler) ? 3.5 : 0.0;
    return p;
}

void OptiLabCore::prepare(double sampleRate) {
    if (!OptiLabCoreEngine::isSampleRateSupported(sampleRate))
        throw std::invalid_argument("Unsupported OptiLab Core sample rate");
    prepared_=false;
    sampleRate_=sampleRate;
    producer_.prepare(sampleRate_);
    rebuildEndpoints();
    const auto sameKeys = [](const Values& a, const Values& b) {
        if (a.size() != b.size()) return false;
        for (const auto& [key, value] : a) {
            (void)value;
            if (!b.contains(key)) return false;
        }
        return true;
    };
    if (!sameKeys(stream_.low, streamMature_) || !sameKeys(stream_.low, stream_.high)
        || !sameKeys(stream_.low, podcast_.low) || !sameKeys(stream_.low, podcastMiddle_) || !sameKeys(stream_.low, podcast_.high)
        || !sameKeys(stream_.low, smooth_.low) || !sameKeys(stream_.low, smoothMiddle_) || !sameKeys(stream_.low, smooth_.high)) {
        throw std::logic_error("OptiLab Core endpoint parameter sets do not match");
    }
    workingValues_ = stream_.low;
    // Enroll every key before activation; live updates only replace stored numbers.
    OptiLabCorePipeline::Parameters initial;
    initial.preset = OptiLabCorePipeline::Preset::StreamPolish;
    initial.overrideInputTrim = true;
    initial.parameterOverrides = workingValues_;
    producer_.setParameters(initial);
    prepared_=true;
    applyCurrentParameters();
    reset();
}

OptiLabCore::Values OptiLabCore::makePresetValues(OptiLabCorePipeline& scratch, OptiLabCorePipeline::Preset preset,const Values& overrides) {
    Values clean;
    for (const auto& [k,v] : overrides)
        if (OptiLabCoreEngine::isCoreValueSupported(k)) clean[k]=v;
    OptiLabCorePipeline::Parameters p; p.preset=preset; p.overrideInputTrim=true; p.p002=0.0; p.parameterOverrides=std::move(clean);
    scratch.setParameters(p);
    return scratch.effectiveCoreValues();
}

void OptiLabCore::rebuildEndpoints() {
    // Preset preparation needs an engine only during initialization. Do not
    // retain a second full set of DSP histories in each live Core instance.
    OptiLabCorePipeline scratch;
    scratch.prepare(sampleRate_);
    Values o;
    applyStreamLowState(o);
    stream_.low=makePresetValues(scratch, OptiLabCorePipeline::Preset::StreamPolish,o);

    o.clear();
    applyStreamMatureState(o);
    streamMature_=makePresetValues(scratch, OptiLabCorePipeline::Preset::StreamUpper,o);

    o.clear();
    applyStreamExtremeState(o);
    stream_.high=makePresetValues(scratch, OptiLabCorePipeline::Preset::StreamUpper,o);

    o.clear(); applyPodcastLowerState(o);
    podcast_.low=makePresetValues(scratch, OptiLabCorePipeline::Preset::PodcastLeveler,o);
    o.clear(); applyPodcastMiddleState(o);
    podcastMiddle_=makePresetValues(scratch, OptiLabCorePipeline::Preset::PodcastLeveler,o);

    o.clear(); applyPodcastUpperState(o);
    podcast_.high=makePresetValues(scratch, OptiLabCorePipeline::Preset::PodcastLeveler,o);

    o.clear(); applySmoothLowerState(o);
    smooth_.low=makePresetValues(scratch, OptiLabCorePipeline::Preset::SmoothBase,o);
    o.clear(); applySmoothUpperState(o);
    smoothMiddle_=makePresetValues(scratch, OptiLabCorePipeline::Preset::SmoothUpper,o);
    o.clear(); applySmoothMaximumState(o);
    smooth_.high=makePresetValues(scratch, OptiLabCorePipeline::Preset::SmoothUpper,o);

}

void OptiLabCore::interpolateInto(Values& dst,const Values& lo,const Values& hi,double t,double adapt,Mode mode) {
    if(mode==Mode::SmoothLimiter) {
        const auto& lower=adapt<=90.0?lo:smoothMiddle_;
        const auto& upper=adapt<=90.0?smoothMiddle_:hi;
        const double weight=smoothstep(adapt<=90.0?adapt/90.0:(adapt-90.0)/10.0);
        for(const auto& [key,lv]:lower) {
            if(key=="p001" || key=="p002") continue;
            const double hv=upper.at(key);
            // Preserve the old trajectory below 90; the new segment only changes
            // continuous tuning, with zero slope at both ends of the handoff.
            dst[key]=adapt<=90.0 && isNonInterpolatedKey(key)
                ? (weight<0.72?lv:hv) : lv+(hv-lv)*weight;
        }
        // Smooth: no automatic loudness drive. Preserve the authored transient tools.
        dst["p033"] = 8.0 * smoothstep((adapt-50.0)/50.0);
        dst["p035"] = 0.0;
        dst["p037"] = 0.0;
        dst["p052"] = 0.0;
        dst["p069"] = 0.0;
        // Compensate only the fixed linear attenuation of the parallel limiter fork.
        const double blend = dst.at("p039")*0.01;
        const double mix = blend*(0.85+0.15*blend);
        dst["p053"] = -20.0*std::log10(1.0-mix+mix*std::pow(10.0,-1.5/20.0));
        return;
    }
    const double normal = smoothstep(t);

    if(mode==Mode::PodcastLeveler) {
        const auto& lower=adapt<=50.0?lo:podcastMiddle_;
        const auto& upper=adapt<=50.0?podcastMiddle_:hi;
        const double weight=smoothstep(adapt<=50.0?adapt/50.0:(adapt-50.0)/50.0);
        for(const auto& [key,lv]:lower) {
            if(key=="p001" || key=="p002") continue;
            const double hv=upper.at(key);
            const bool continuousTiming=key=="c03";
            dst[key]=isNonInterpolatedKey(key) && !continuousTiming
                ? (weight<0.72?lv:hv) : lv+(hv-lv)*weight;
        }
        dst["p080"]=adapt<90.0?0.0:1.0;
        if(adapt>50.0) {
            dst["c10"]=std::floor(100.0+50.0*smoothstep((adapt-50.0)/20.0)+0.5);
            dst["p053"]=podcastMiddle_.at("p053")+(hi.at("p053")-podcastMiddle_.at("p053"))
                *smoothstep((adapt-70.0)/30.0);
        }
        // Speech: LR4 two-band AGC and LR8 six-band Density at every setting.
        const double speechPush = smoothstep(adapt / 100.0);
        dst["c26"] = 2.0;
        dst["c22"] = 4.0;
        dst["p009"] = 25.0 + 40.0 * speechPush;
        // Borrow mature 1.6 Stream Density characteristics gradually.
        dst["p040"] = 10.0 + 14.0 * speechPush;
        dst["p041"] = 5.8 + 4.2 * speechPush;
        dst["p052"] = 10.0 * speechPush;
        // Preserve the tested 0/50/60/100 makeup anchors, but avoid the old
        // 0.8 dB step at 60 now that Density stays LR8 throughout.
        dst["p053"] += 0.8 * smoothstep((adapt - 50.0) / 10.0)
            * (1.0 - smoothstep((adapt - 80.0) / 20.0));
        return;
    }

    if(mode==Mode::StreamPolish) {
        const double foundation=smoothstep(clamp(adapt/70.0,0.0,1.0));
        const double prep=smoothstep(clamp((adapt-70.0)/18.0,0.0,1.0));
        const double clean=smoothstep(clamp((adapt-70.0)/14.0,0.0,1.0));
        const double push=smoothstep(clamp((adapt-84.0)/16.0,0.0,1.0));
        // As the late Final-threshold push begins, withdraw the earlier high-band
        // sweetening so added loudness does not stack on top of Presence/Air.
        // Reach neutral tone before the aggressive end of the threshold ramp.
        const double lateToneWithdraw=smoothstep(clamp((adapt-84.0)/6.0,0.0,1.0));

        auto cleanBy84 = [](std::string_view k) noexcept {
            if((k >= "p022" && k <= "p034") || k=="c15" || k=="c35" || k=="c06") return true;
            if(k=="p036" || k=="p037" || k=="p038" || k=="p041"
                || k=="p042" || k=="p043" || k=="p044" || k=="c22"
                || k=="c10" || k=="c31" || k=="p048" || k=="p049"
                || k=="p050" || k=="p052" || k=="p054") return true;
            return false;
        };
        auto pushAbove84 = [](std::string_view k) noexcept {
            if(k=="p035" || k=="p053") return true;
            // Renamed private values keep their original late-Final grouping.
            return (k >= "p062" && k <= "p079")
                || k=="c02" || k=="c30" || k=="c11"
                || k=="c34" || k=="c07" || k=="c21" || k=="c16"
                || k=="c28" || k=="c09" || k=="c32" || k=="c13";
        };

        for(const auto& [k,lv]:lo) {
            auto mi=streamMature_.find(k);
            const double mv=(mi==streamMature_.end()?lv:mi->second);
            if(k=="p001" || k=="p002" || !OptiLabCoreEngine::isCoreValueSupported(k)) continue;
            double v;
            if(isNonInterpolatedKey(k)) v=(foundation<0.72?lv:mv);
            else v=lv+(mv-lv)*foundation;
            dst[k]=v;
        }
        for(const auto& [k,mv]:streamMature_)
            if(!lo.contains(k) && k!="p001" && k!="p002" && OptiLabCoreEngine::isCoreValueSupported(k))
                dst[k]=mv;

        if(adapt>70.0) {
            for(const auto& [k,hv]:hi) {
                if(k=="p001" || k=="p002" || !OptiLabCoreEngine::isCoreValueSupported(k)) continue;
                const double mv=streamMature_.contains(k)?streamMature_.at(k):(dst.contains(k)?dst[k]:hv);
                const double weight=cleanBy84(k)?clean:(pushAbove84(k)?push:prep);
                if(isNonInterpolatedKey(k)) {
                    // The late Final architecture changes as one controlled regime.
                    // Switch it when the HF sweetening has fully withdrawn rather
                    // than letting the old timing ride into the loudest late points.
                    const bool lateFinalStructural = pushAbove84(k);
                    dst[k]=(lateFinalStructural ? (adapt<90.0?mv:hv) : (weight<0.72?mv:hv));
                } else dst[k]=mv+(hv-mv)*weight;
            }
        }

        if(adapt>84.0) {
            dst["p042"] *= (1.0-lateToneWithdraw);
            dst["p043"] *= (1.0-lateToneWithdraw);
        }


        if(adapt>70.0) {
            const double lateHandoff=adapt<=84.0?0.0:push;
            for(const char* key : {"p023","p029","p037","p038","c10"})
                dst[key]=streamMature_.at(key)+(hi.at(key)-streamMature_.at(key))*lateHandoff;
        }

        // Once Stream Density switches from Classic Parallel to coherent LR4,
        // use the clean 84%-Adapt *broadband* clipping policy.  Fade only
        // recombination clipping and post-Density rounding before the structural
        // switch.  Keep adjustable multiband clipping (p040), fixed band
        // soft clipping, and every compression setting exactly as authored.
        // The LR4 switch occurs when foundation >= 0.72 (~45.59% Adapt).
        constexpr double streamLr4HandoffPct = 45.58981979630933;
        constexpr double clipFadeStartPct = 38.0;
        const double clipKeep = 1.0 - smoothstep(clamp(
            (adapt - clipFadeStartPct) /
                (streamLr4HandoffPct - clipFadeStartPct), 0.0, 1.0));
        for (const char* clipKey : {"p041", "p052"})
            dst[clipKey] *= clipKeep;

        // Stream research: preserve the mature multiband clipping strength
        // after its 70% anchor; do not reintroduce broadband clipping or
        // modify Density drive/makeup, crossovers, compression, or Final.
        // Continuity: 70% is authored p040=24; the previous 0..70 curve is kept.
        if (adapt > 70.0)
            dst["p040"] = streamMature_.at("p040");

        // Spread bounded cut authority across the foundation range; Stream boost
        // authority is derived independently by the engine (20..65%).
        // Ease into the maximum in its quiet tail, then hold it through the
        // late gain-staging trajectory. Ease both ends for live automation.
        dst["p032"] = 20.0 + 30.0*foundation;

        // Start the second AGC increase after the LR4 handoff, preserving the
        // existing 46% and 84% recipes and the upper endpoint.
        if (adapt > 46.0 && adapt < 84.0) {
            const double agcWeight = smoothstep((adapt - 46.0) / 38.0);
            const double agcStart = 20.0 + 15.0 * smoothstep(46.0 / 50.0);
            const double agcEnd = 35.0 + 15.0 * smoothstep(14.0 / 18.0);
            dst["p009"] = agcStart + (agcEnd - agcStart) * agcWeight;
        } else {
            dst["p009"] = 20.0 + 15.0 * smoothstep(adapt / 50.0)
                + 15.0 * smoothstep((adapt - 70.0) / 18.0);
        }
        // Avoid simultaneous AGC gain-stage jumps at the crossover transition.
        dst["c08"] = -17.0 + 3.0 * foundation + 4.0 * push;
        dst["c33"] = 14.0 + 4.0 * foundation;
        dst["c12"] = 14.0 + 4.0 * foundation + 6.0 * push;
        // Permanent two-pole subsonic protection, not a 50 Hz bass cut.
        dst["p006"] = 1.0;
        dst["c04"] = 14.0;
        dst["c29"] = 1.0;

        // Stereo width completes its authored 100->150 climb by the halfway
        // point instead of the 70% mark, then holds it: mature and high agree
        // at 150, so the late trajectory is unchanged. Smooth for automation.
        dst["p054"] = adapt <= 50.0
            ? 100.0 + 50.0*smoothstep(clamp(adapt/50.0, 0.0, 1.0))
            : 150.0;

        // Preserve the gentle range, then remove extra broadband threshold drive.
        dst["p069"] = -0.4 * (1.0 - smoothstep((adapt - 50.0) / 20.0));

        // Per-band transient shape recovery separates transients from notes.
        // That is a quality mechanism rather than a character dial, so engage
        // the authored maximum setting value across the whole ramp instead of
        // only above 84%; the 100% endpoint is unchanged by this.
        // Use the complete Shape range without changing crossover policy.
        dst["p036"] = 100.0 * smoothstep(clamp(adapt / 100.0, 0.0, 1.0));
        // Coordinate band thresholds, limiter blend and output makeup.
        // Preserve the auditioned 84% and 90% recipes. Above 90%, add low-band
        // relief, longer event release and bass clipping.
        const double upper = smoothstep((adapt - 90.0) / 10.0);
        if (adapt <= 46.0) {
            // Nominal net early gain, before the topology-specific trim.
            const double net = -4.5 + 4.5 * smoothstep(adapt / 31.0) + 1.5 * smoothstep(adapt / 46.0);
            dst["p053"] = net - 0.75 * std::max(dst.at("p048"), 0.0);
        } else if (adapt <= 84.0) {
            const double x = (adapt - 46.0) / 38.0;
            // A modest eased-linear component distributes more useful movement
            // at both ends without a step at either fixed anchor.
            const double edge = 0.15;
            const double easedLinear = x < edge ? x*x/(2*edge*(1-edge))
                : x > 1-edge ? 1-(1-x)*(1-x)/(2*edge*(1-edge))
                : (x-edge/2)/(1-edge);
            const double thresholdWeight = 0.4*smoothstep(x) + 0.6*easedLinear;
            dst["c37"] = 6.0 * thresholdWeight;
            // Re-time the Density peak-protection feed, not merely its output.
            const double entryFoundation = smoothstep(46.0 / 70.0);
            for (const char* key : {"p048", "p049", "p050", "p044"}) {
                const double entry = lo.at(key) + (streamMature_.at(key) - lo.at(key)) * entryFoundation;
                dst[key] = entry + (hi.at(key) - entry) * thresholdWeight;
            }
            // Transfer the old positive protection gain into post-Density makeup
            // as clipping drive recedes, while ramping their combined nominal gain.
            const double entryDrive = lo.at("p048") + (streamMature_.at("p048") - lo.at("p048")) * entryFoundation;
            const double entryMakeup = lo.at("p053") + (streamMature_.at("p053") - lo.at("p053")) * entryFoundation;
            const double entryNet = entryMakeup + 0.75 * std::max(entryDrive, 0.0);
            dst["p053"] = entryNet + (6.0 - entryNet) * thresholdWeight - 0.75 * std::max(dst.at("p048"), 0.0);
            // Match the early 1.5 dB net anchor at 46%, then withdraw the
            // correction by 84%. Keep the established arithmetic order.
            if (adapt < 84.0)
                dst["p053"] += (1.5 - entryNet) * (1.0 - smoothstep(x));
        } else if (adapt > 84.0 && adapt <= 90.0) {
            const double thresholdWeight = smoothstep((adapt - 84.0) / 6.0);
            dst["c37"] = 6.0 + thresholdWeight;
            dst["p053"] = 6.0 + 3.0 * thresholdWeight;
            dst["p039"] = 60.0 + 25.0 * thresholdWeight;
        } else if (adapt > 90.0) {
            dst["c37"] = 7.0 + upper;
            dst["p053"] = 9.0 + 1.5 * upper + 0.6 * smoothstep((adapt - 90.0) / 5.0);
            dst["p039"] = 85.0 + 15.0 * upper;
            dst["c38"] = 4.0 * upper;
            dst["c39"] = 1.0 + 0.2 * upper;
            dst["p033"] = 4.0 + 20.0 * upper;
        }
        dst["p035"] += 5.6 * smoothstep(clamp((adapt - 86.0) / 14.0, 0.0, 1.0));
        // The hotter Density feed makes the existing M/S shaver work harder.
        // Keep its existing maximum-participation semantics, but progressively
        // reserve broadband nonlinear work for genuinely difficult peaks.
        // The 25% endpoint was audition-rendered against the unrestricted recipe.
        const double middle = smoothstep((adapt - 46.0) / 38.0);
        const double shaverWithdrawal = adapt < 84.0
            ? smoothstep(14.0 / 30.0) * middle * (2.0 - middle)
            : smoothstep((adapt - 70.0) / 30.0);
        dst["c11"] *= 1.0 - 0.75 * shaverWithdrawal;
        // Introduce Density drive before full compression authority so the
        // transition out of the gentle AGC/rounding sound remains gradual.
        if (adapt < 28.0) {
            const double densityRamp = smoothstep(adapt / 28.0);
            dst["p035"] *= densityRamp;
        }
        if (adapt < 32.0) {
            const double compressionRamp = smoothstep(adapt / 32.0);
            dst["p037"] = 25.0 + (dst["p037"] - 25.0) * compressionRamp;
        }
        // Bound nonlinear participation while the low/middle gain rises.
        if (adapt < 84.0) {
            dst["c11"] *= 1.0 - 0.25 * smoothstep(adapt / 15.0)
                * (1.0 - smoothstep((adapt - 46.0) / 38.0));
        }
        // The Classic Parallel and LR4 recipes have different nominal
        // recombination levels. Allow a small Classic-only trim before the
        // existing structural switch; do not raise the LR4/midrange anchor.
        if (adapt < streamLr4HandoffPct) {
            dst["p053"] -= 0.35 * smoothstep((adapt - 24.0) / (streamLr4HandoffPct - 24.0));
        }
        // Recover only the net early headroom deficit, not the protection
        // drive that already contributes ordinary gain. c40 is private.
        dst["c40"] = clamp(-(dst.at("p053") + 0.75 * std::max(dst.at("p048"), 0.0)), 0.0, 4.5);

        // Approved 80% anchor (private December 1 research). Below 46% the
        // released behavior is untouched; from there the anchor authority
        // rises to the approved 80% state and holds it. One crossover bank,
        // existing Density cells only: the slower compressor cell timing,
        // serial event branch, deeper event shaver, and the musical release
        // decoupled from the Density threshold drive. Two staged weights
        // carry the approach: the anchor's peak-control character (event
        // shaver depth, serial event source, shaver acceptance and guard
        // thresholds, limiter-fork mix) establishes first so the anchor's
        // density reduction develops while upstream gain is still rising;
        // the cell timing, lookahead timing and upstream makeup converge at
        // the 80% anchor. Upstream makeup ramps above the anchor instead of
        // re-introducing the earlier final-threshold push.
        const double anchorWeight = adapt <= 46.0 ? 0.0
            : adapt >= 80.0 ? 1.0
            : smoothstep((adapt - 46.0) / 34.0);
        const double anchorPeakControlWeight = adapt <= 46.0 ? 0.0
            : adapt >= 65.0 ? 1.0
            : smoothstep((adapt - 46.0) / 19.0);
        dst["c41"] = anchorWeight;
        dst["c42"] = anchorPeakControlWeight;
        if (anchorWeight > 0.0 || anchorPeakControlWeight > 0.0) {
            const double anchorMakeup = adapt <= 80.0
                ? 6.6 : 6.6 + 0.225 * (adapt - 80.0);
            const auto blendKey = [&](const char* key, double target, double weight) {
                dst[key] = dst.at(key) + (target - dst.at(key)) * weight;
            };
            // Peak-control character completes first. The limiter-fork mix
            // is deliberately late: removing the compressor-parallel fork
            // lowers sustained level, so it converges with the timing and
            // upstream makeup instead of deepening the early reduction.
            if (anchorPeakControlWeight > 0.0) {
                blendKey("c11", 100.0, anchorPeakControlWeight);
                blendKey("c09", -6.0, anchorPeakControlWeight);
                blendKey("c32", -12.0, anchorPeakControlWeight);
                blendKey("c13", 0.999, anchorPeakControlWeight);
            }
            // Timing and upstream makeup converge at the anchor.
            blendKey("c21", 5.0, anchorWeight);
            blendKey("c28", 2.4, anchorWeight);
            blendKey("c03", 1.5, anchorWeight);
            blendKey("c07", 2.02, anchorWeight);
            blendKey("p039", 100.0, anchorWeight);
            blendKey("p053", anchorMakeup, anchorWeight);
            // The anchor keeps the approved 1.5 ms classifier window; the
            // later structural window change belongs to the retired
            // late-Final regime, not to the anchor.
            if (adapt > 80.0) dst["p003"] = 1.0;
        }

        // Stream does not require the dedicated input phase rotator. The
        // crossover choice controls the remaining intentional phase response.
        dst["p004"] = 0.0;
        // Keep low-frequency peaks out of the upper AGC detector.
        dst["c26"] = 2.0;
        return;
    }

    for(const auto& [k,lv]:lo) {
        auto it=hi.find(k); const double hv=(it==hi.end()?lv:it->second);
        if(k=="p001" || k=="p002" || !OptiLabCoreEngine::isCoreValueSupported(k)) continue;
        double v;
        if(isNonInterpolatedKey(k)) v=(normal<0.72?lv:hv);
        else v=lv+(hv-lv)*normal;
        dst[k]=v;
    }
    for(const auto& [k,hv]:hi)
        if(!lo.contains(k) && k!="p001" && k!="p002" && OptiLabCoreEngine::isCoreValueSupported(k))
            dst[k]=hv;


}
void OptiLabCore::setParameters(const Parameters& p) {
    const auto previousMode = params_.mode;
    params_=p;
    params_.mode=sanitizeMode(static_cast<int>(p.mode));
    params_.inputDriveDb=std::isfinite(p.inputDriveDb)?clamp(p.inputDriveDb,-18.0,18.0):0.0;
    params_.autoAdaptPct=std::isfinite(p.autoAdaptPct)?clamp(p.autoAdaptPct,0.0,100.0):0.0;
    if(prepared_) {
        applyCurrentParameters();
        if(previousMode != params_.mode || !hasProcessed_) reset();
    }
}

void OptiLabCore::applyCurrentParameters() {
    const double t=params_.autoAdaptPct/100.0; Values& values=workingValues_; OptiLabCorePipeline::Preset base=OptiLabCorePipeline::Preset::StreamPolish;
    if(params_.mode==Mode::StreamPolish) { interpolateInto(values,stream_.low,stream_.high,t,params_.autoAdaptPct,params_.mode); base=OptiLabCorePipeline::Preset::StreamPolish; }
    else if(params_.mode==Mode::PodcastLeveler) { interpolateInto(values,podcast_.low,podcast_.high,t,params_.autoAdaptPct,params_.mode); base=OptiLabCorePipeline::Preset::PodcastLeveler; }
    else { interpolateInto(values,smooth_.low,smooth_.high,t,params_.autoAdaptPct,params_.mode); base=OptiLabCorePipeline::Preset::SmoothBase; }
    // User-requested M/S saturation: retain each recipe's transfer style,
    // but separate center and side before the nonlinear stages.
    const auto style = values.find("p062");
    if (style != values.end()) style->second = std::fmod(style->second, 4.0) + 4.0;
    producer_.setPreparedParameters(base, values, params_.inputDriveDb);
}

OptiLabCore::Activity OptiLabCore::activity() const noexcept {
    auto a=producer_.activity(); Activity out; out.agcGain=a.agcGain; out.densityGain=a.densityGain; out.finalGain=a.finalGain; return out;
}
void OptiLabCore::setActivityTracking(bool enabled) noexcept { producer_.setActivityTracking(enabled); }
std::size_t OptiLabCore::latencySamples() const noexcept {
    if (!prepared_) return 0;
    return producer_.latencySamples();
}
void OptiLabCore::reset(){
    hasProcessed_=false;
    if (!prepared_) return;
    producer_.reset();

}
std::pair<float,float> OptiLabCore::processSample(float l,float r){
    if (!prepared_) return {0.0f,0.0f};
    hasProcessed_=true;
    return producer_.processSample(l,r);
}
std::pair<float,float> OptiLabCore::processSampleAnalyzed(float l, float r, OptiLabAnalysisFrame& analysis) {
    if (!prepared_) { analysis = {}; return {0.0f,0.0f}; }
    hasProcessed_ = true;
    return producer_.processSampleAnalyzed(l, r, analysis);
}
std::size_t OptiLabCore::sectionBoundaryLatency(int boundary) const noexcept {
    return prepared_ ? producer_.boundaryLatency(boundary) : 0;
}
void OptiLabCore::processPlanar(float* l,float* r,std::size_t n){
    if (!l) return;
    const OptiLabDenormalGuard denormalGuard;
    for(std::size_t i=0;i<n;++i){auto o=processSample(l[i],r ? r[i] : l[i]);l[i]=o.first;if(r) r[i]=o.second;}
}
void OptiLabCore::processInterleaved(float* s,std::size_t n,std::size_t c){
    if(!s || c==0 || c>2) return;
    const OptiLabDenormalGuard denormalGuard;
    for(std::size_t i=0;i<n;++i){
        const float l=s[i*c];
        const float r=c>1?s[i*c+1]:l;
        auto o=processSample(l,r);
        s[i*c]=o.first;
        if(c>1) s[i*c+1]=o.second;
    }
}
