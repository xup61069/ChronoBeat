// ChronoBeat - shared render parameter block (host + CUDA device).
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

struct RenderParams
{
    // Canvas mapping
    float layerW, layerH;       // full-resolution layer size, pixels
    float originX, originY;     // buffer origin in layer coordinates
    float pixelToLayer;         // buffer pixel step in layer pixels (downsample)
    float pixelToLayerY;        // zero uses X
    float centerX, centerY;     // normalized 0..1 center in layer
    float scale;                // user scale (1 = 100%), clock radius 100 on a 250px min-dimension
    float opacity;              // master opacity 0..1
    int   overSource;           // 1 = composite over input, 0 = replace

    // Time
    float bpmNow;               // BPM at current time
    double beatPos;             // notated beats from the current meter's bar origin
    float beatsPerMeasure;      // numerator
    float beatLevel;            // legacy short-hand multiplier, relative to 4
    int denominator;            // 0 = legacy, otherwise 1, 2, 4, 8, 16, 32 or 64
    double barOffset;           // bars before the current meter's origin
    double totalOffset;         // notated beats before that origin
    float subSteps;             // substep lines per beat

    int style;                  // 0 clock/dial, 1 timeline, 2 orbit, 3 bounce, 4 pendulum
    float styleA, styleB;       // per-style geometry, zero selects default
    int reverse;
    float swing;                // time of the offbeat within one notated beat

    // Backdrop
    int   backdropMode;         // 0 off, 1 disc, 2 full frame
    float backdropRadius;       // design units
    float backdropOpacity;      // 0..1
    float baseColor[3];         // straight RGB
    float contrastColor[3];
    float accentColor[3];
    float textColor[3];

    // Clock elements
    int   showTicks;
    int   showPulse;
    int   showHands;
    int   showTrail;
    float ringOuter;
    float ringWidth;
    float ringFeather;
    float pulseFadePower;
    float ringBaseOpacity;
    float longInner;
    float longOuter;
    float longWidth;
    float shortInner;
    float shortOuter;
    float shortWidth;
    float shortTaper;
    float trailLength;          // degrees
    float trailOpacity;         // 0..1
    float trailFade;            // angular falloff exponent

    // Quadrant dial
    int   showQuad;
    float quadRadius;
    float quadLineWidth;
    float quadWedgeOpacity;
    float quadHandWidth;
    float quadTickLen;
    float qColors[4][3];        // straight RGB for 4 quadrants

    // Text
    int   showClockText;
    int   showQuadText;
    int   showLabels;
    int   beatDecimals;
};
