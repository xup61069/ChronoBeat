// Standalone example scenes shared by CPU and GPU checks.
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/RenderCore.h"
#include <string.h>

inline void setColor(float *dst, float r, float g, float b) { dst[0] = r; dst[1] = g; dst[2] = b; }

inline RenderParams makeClock()
{
    RenderParams P; memset(&P, 0, sizeof(P));
    P.scale = 1.0f; P.opacity = 1.0f; P.overSource = 1;
    P.beatsPerMeasure = 4.0f; P.beatLevel = 4.0f; P.subSteps = 4.0f;
    P.backdropMode = 1; P.backdropRadius = 70.0f; P.backdropOpacity = 0.7f;
    setColor(P.baseColor, 0.0542f, 0.0500f, 0.1098f);
    setColor(P.contrastColor, 0.8392f, 0.9392f, 0.9765f);
    setColor(P.accentColor, 0.8392f, 0.0954f, 0.2354f);
    setColor(P.textColor, 1.0f, 1.0f, 1.0f);
    P.showTicks = 1; P.showPulse = 1; P.showHands = 1; P.showTrail = 1;
    P.ringOuter = 100.0f; P.ringWidth = 30.0f; P.ringFeather = 2.0f; P.pulseFadePower = 1.0f; P.ringBaseOpacity = 0.0f;
    P.longInner = 60.0f; P.longOuter = 100.0f; P.longWidth = 4.0f;
    P.shortInner = 54.0f; P.shortOuter = 85.0f; P.shortWidth = 8.0f; P.shortTaper = 0.95f;
    P.trailLength = 62.0f; P.trailOpacity = 0.9f; P.trailFade = 1.7f;
    P.showQuad = 0;
    P.quadRadius = 50.0f; P.quadLineWidth = 2.5f; P.quadWedgeOpacity = 1.0f; P.quadHandWidth = 2.6f; P.quadTickLen = 12.0f;
    setColor(P.qColors[0], 0.83f, 0.83f, 0.83f);
    setColor(P.qColors[1], 0.678f, 0.518f, 0.518f);
    setColor(P.qColors[2], 0.518f, 0.678f, 0.518f);
    setColor(P.qColors[3], 0.518f, 0.518f, 0.678f);
    P.showClockText = 1; P.showQuadText = 0; P.showLabels = 1; P.beatDecimals = 3;
    return P;
}

inline RenderParams makeMozuya()
{
    RenderParams P = makeClock();
    P.backdropMode = 0;
    P.showTicks = 0; P.showPulse = 0; P.showHands = 0; P.showTrail = 0;
    P.showQuad = 1;
    P.showClockText = 0; P.showQuadText = 1;
    setColor(P.textColor, 0.90f, 0.90f, 0.90f);
    return P;
}

inline RenderParams makeHybrid()
{
    RenderParams P = makeClock();
    P.showQuad = 1; P.showTicks = 0; P.showPulse = 1;
    P.showClockText = 0; P.showQuadText = 1;
    P.quadRadius = 50.0f;
    setColor(P.textColor, 1.0f, 1.0f, 1.0f);
    return P;
}
