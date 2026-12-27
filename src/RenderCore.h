// ChronoBeat - procedural renderer shared by the CPU fallback and the CUDA kernel.
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// All coordinates are "design units": the original 250x250 artwork maps to a
// 250-unit square centered on (0,0), x right, y down.
#pragma once
#include "ChronoParams.h"
#include <math.h>

#if defined(__CUDACC__)
#define CHRONO_HD __host__ __device__ __forceinline__
#else
#define CHRONO_HD inline
#endif

namespace chrono {
#define CHRONO_DEG 0.0174532925199433f

struct RGBA {
    float r, g, b, a;
};

CHRONO_HD float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Premultiplied "over" of a straight-colored, constant-alpha layer onto dst.
CHRONO_HD void over(RGBA &dst, float r, float g, float b, float a) {
    if (a <= 0.0f)
        return;
    if (a > 1.0f)
        a = 1.0f;
    float ia = 1.0f - a;
    dst.r = r * a + dst.r * ia;
    dst.g = g * a + dst.g * ia;
    dst.b = b * a + dst.b * ia;
    dst.a = a + dst.a * ia;
}

// Premultiplied-over-premultiplied (top over bottom).
CHRONO_HD RGBA overPremul(RGBA top, RGBA bottom) {
    float ia = 1.0f - top.a;
    RGBA o;
    o.r = top.r + bottom.r * ia;
    o.g = top.g + bottom.g * ia;
    o.b = top.b + bottom.b * ia;
    o.a = top.a + bottom.a * ia;
    return o;
}

// ---------------------------------------------------------------- shapes

CHRONO_HD float discCov(float d, float R, float edge, float px) {
    float e = edge > px ? edge : px;
    return clampf((R - d) / e + 0.5f, 0.0f, 1.0f);
}

// Annulus [r0, r1] with soft edges of width `feather` (never sharper than a pixel).
CHRONO_HD float bandCov(float d, float r0, float r1, float feather, float px) {
    float e = feather > px ? feather : px;
    float cIn = clampf((d - r0) / e + 0.5f, 0.0f, 1.0f);
    float cOut = clampf((r1 - d) / e + 0.5f, 0.0f, 1.0f);
    return cIn * cOut;
}

CHRONO_HD float capsuleCov(float px_, float py_, float ax, float ay, float bx, float by, float halfW,
                           float px) {
    float vx = bx - ax, vy = by - ay;
    float wx = px_ - ax, wy = py_ - ay;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 1e-12f ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
    float qx = px_ - (ax + t * vx);
    float qy = py_ - (ay + t * vy);
    float dist = sqrtf(qx * qx + qy * qy);
    return clampf((halfW - dist) / px + 0.5f, 0.0f, 1.0f);
}

// Immutable stroke outlines in 1/200 em units. Keep these off the stack
// and out of the kernel arguments. Only the host lays out text.
struct Stroke {
    unsigned char x, y, u, v;
};
struct Glyph {
    int count;
    Stroke strokes[18];
};
#ifdef __CUDA_ARCH__
static __device__ __constant__ const Glyph font[] = {
#else
static const Glyph font[] = {
#endif
    {12,
     {{52, 9, 72, 21},
      {72, 21, 86, 54},
      {86, 54, 91, 100},
      {91, 100, 86, 145},
      {86, 145, 72, 179},
      {72, 179, 52, 191},
      {52, 191, 33, 179},
      {33, 179, 18, 146},
      {18, 146, 13, 100},
      {13, 100, 18, 54},
      {18, 54, 32, 21},
      {32, 21, 52, 9}}},                                            // 0
    {3, {{28, 52, 62, 16}, {62, 16, 62, 192}, {26, 192, 94, 192}}}, // 1
    {8,
     {{16, 56, 22, 28},
      {22, 28, 44, 9},
      {44, 9, 66, 8},
      {66, 8, 86, 24},
      {86, 24, 90, 54},
      {90, 54, 76, 86},
      {76, 86, 16, 190},
      {16, 190, 94, 190}}}, // 2
    {12,
     {{16, 24, 40, 9},
      {40, 9, 68, 8},
      {68, 8, 86, 24},
      {86, 24, 88, 52},
      {88, 52, 72, 80},
      {72, 80, 44, 92},
      {44, 92, 72, 102},
      {72, 102, 90, 128},
      {90, 128, 88, 164},
      {88, 164, 68, 188},
      {68, 188, 40, 192},
      {40, 192, 16, 176}}},                                          // 3
    {3, {{76, 190, 76, 10}, {76, 10, 14, 132}, {14, 132, 96, 132}}}, // 4
    {9,
     {{88, 10, 26, 10},
      {26, 10, 22, 88},
      {22, 88, 52, 80},
      {52, 80, 76, 88},
      {76, 88, 90, 116},
      {90, 116, 88, 156},
      {88, 156, 68, 186},
      {68, 186, 42, 192},
      {42, 192, 16, 176}}}, // 5
    {13,
     {{84, 20, 60, 8},
      {60, 8, 36, 20},
      {36, 20, 20, 56},
      {20, 56, 16, 104},
      {16, 104, 18, 148},
      {18, 148, 32, 180},
      {32, 180, 54, 192},
      {54, 192, 78, 182},
      {78, 182, 90, 148},
      {90, 148, 84, 112},
      {84, 112, 62, 90},
      {62, 90, 36, 92},
      {36, 92, 18, 116}}},                      // 6
    {2, {{14, 10, 94, 10}, {94, 10, 50, 192}}}, // 7
    {16,
     {{52, 8, 28, 20},
      {28, 20, 20, 44},
      {20, 44, 28, 70},
      {28, 70, 52, 92},
      {52, 92, 76, 70},
      {76, 70, 84, 44},
      {84, 44, 76, 20},
      {76, 20, 52, 8},
      {52, 92, 24, 112},
      {24, 112, 16, 144},
      {16, 144, 24, 176},
      {24, 176, 52, 192},
      {52, 192, 80, 176},
      {80, 176, 88, 144},
      {88, 144, 80, 112},
      {80, 112, 52, 92}}}, // 8
    {13,
     {{20, 180, 44, 192},
      {44, 192, 68, 180},
      {68, 180, 84, 144},
      {84, 144, 88, 96},
      {88, 96, 86, 52},
      {86, 52, 72, 20},
      {72, 20, 50, 8},
      {50, 8, 26, 18},
      {26, 18, 14, 52},
      {14, 52, 20, 88},
      {20, 88, 42, 110},
      {42, 110, 68, 108},
      {68, 108, 86, 84}}},     // 9
    {1, {{26, 178, 27, 184}}}, // .
    {1, {{14, 196, 86, 4}}},   // /
    {9,
     {{22, 6, 22, 194},
      {22, 104, 36, 76},
      {36, 76, 60, 70},
      {60, 70, 80, 88},
      {80, 88, 86, 124},
      {86, 124, 84, 156},
      {84, 156, 68, 184},
      {68, 184, 44, 192},
      {44, 192, 22, 168}}}, // b
    {10,
     {{18, 128, 84, 128},
      {84, 128, 84, 96},
      {84, 96, 68, 72},
      {68, 72, 42, 70},
      {42, 70, 20, 90},
      {20, 90, 16, 128},
      {16, 128, 22, 168},
      {22, 168, 44, 190},
      {44, 190, 70, 190},
      {70, 190, 84, 176}}}, // e
    {10,
     {{82, 74, 82, 194},
      {82, 108, 74, 80},
      {74, 80, 52, 70},
      {52, 70, 28, 80},
      {28, 80, 16, 110},
      {16, 110, 16, 152},
      {16, 152, 28, 180},
      {28, 180, 52, 192},
      {52, 192, 74, 180},
      {74, 180, 82, 156}}},                                                             // a
    {4, {{36, 16, 36, 168}, {36, 168, 46, 188}, {46, 188, 66, 192}, {10, 70, 64, 70}}}, // t
    {9,
     {{22, 74, 22, 236},
      {22, 104, 36, 76},
      {36, 76, 60, 70},
      {60, 70, 80, 88},
      {80, 88, 86, 124},
      {86, 124, 84, 156},
      {84, 156, 68, 184},
      {68, 184, 44, 192},
      {44, 192, 22, 168}}}, // p
    {11,
     {{14, 74, 14, 194},
      {14, 112, 24, 80},
      {24, 80, 44, 72},
      {44, 72, 58, 88},
      {58, 88, 60, 120},
      {60, 120, 60, 194},
      {60, 112, 72, 80},
      {72, 80, 92, 72},
      {92, 72, 106, 88},
      {106, 88, 108, 120},
      {108, 120, 108, 194}}}, // m
    {1, {{20, 100, 84, 100}}}, // minus
    {4, {{88,16,14,16},{14,16,80,98},{80,98,14,186},{14,186,88,186}}}, // total
    {2, {{32,70,32,188},{32,106,82,70}}}, // r
    {9, {{12,34,28,10},{28,10,44,34},{44,34,28,58},{28,58,12,34},
         {64,166,80,142},{80,142,96,166},{96,166,80,190},{80,190,64,166},{10,186,96,14}}} // %

};

struct Vector {
    float x, y;
};
struct Run {
    float left, top, right, height, stroke;
    int count;
    unsigned char ids[16];
    float pen[16];
};
struct Frame {
    RenderParams p;
    float invScale, px, radius, phase, progress, pulse;
    Vector hand, small, dial, start;
    Vector moving;
    int current;
    int downbeat, sectorColor, steps, beats, lines, runCount;
    Run runs[12];
};
static_assert(sizeof(Frame) < 3900, "Keep CUDA arguments below 4 KB");

inline Vector direction(double turns) {
    double angle = (turns - floor(turns)) * 6.283185307179586;
    return {(float)sin(angle), (float)-cos(angle)};
}

// Fit long counters inside their own column without truncating digits.
inline void layout(Frame &f, const char *str, float right, float top, float height, float stroke,
                   float maxWidth, bool centered = false) {
    Run &run = f.runs[f.runCount++];
    float width = 0;
    const char symbols[] = "0123456789./beatpm-Sr%";
    while (*str && run.count < 16) {
        int id = 0;
        while (id < 21 && symbols[id] != *str)
            ++id;
        run.ids[run.count] = (unsigned char)id;
        run.pen[run.count++] = width;
        width += (*str == '.' ? .32f : *str == 'm' ? .74f : .64f);
        ++str;
    }
    width -= .09f;
    float h = fminf(height, maxWidth / width);
    run.height = h;
    run.stroke = stroke * h / height;
    run.top = top + (height - h) * .5f;
    run.right = right + (centered ? .5f * width * h : 0);
    run.left = run.right - width * h;
    for (int i = 0; i < run.count; ++i)
        run.pen[i] = run.left + run.pen[i] * h;
}

inline void number(Frame &f, double value, int decimals, float x, float y, float h, float stroke, float width,
                   bool centered = false) {
    char text[18] = {};
    int i = 17;
    double scale = 1;
    for (int j = 0; j < decimals; ++j)
        scale *= 10;
    long long n = (long long)floor(fmin(fabs(value) * scale, 9999999999999.0) + .5);
    bool negative = value < 0 && n;
    int digits = 0;
    do {
        if (decimals && digits == decimals)
            text[--i] = '.';
        text[--i] = (char)('0' + n % 10);
        ++digits;
        n /= 10;
    } while (n || digits <= decimals);
    if (negative)
        text[--i] = '-';
    layout(f, text + i, x, y, h, stroke, width, centered);
}

// Centre a label and value as a unit. Numbers shrink independently on long timelines.
inline void counter(Frame &f, const char *label, double value, float x, float top, float h, float width) {
    const float labelH = h * .76f;
    layout(f, label, 0, top + h * .12f, labelH, labelH * .12f, width * .41f);
    Run &a = f.runs[f.runCount - 1];
    const float gap = h * .24f;
    number(f, value, 0, 0, top, h, h * .13f, width + a.left - gap);
    Run &b = f.runs[f.runCount - 1];
    float right = x + (gap - a.left - b.left) * .5f;
    auto move = [](Run &run, float dx) {
        run.left += dx;
        run.right += dx;
        for (int j = 0; j < run.count; ++j) run.pen[j] += dx;
    };
    move(a, right + b.left - gap);
    move(b, right);
}

inline void barNumber(Frame &f, double bar, float x, float top, float h, float width) {
    counter(f, "bar", bar, x, top, h, width);
}

// The numerator and denominator each fit in two digits (32/64 maximum).
inline void signature(Frame &f, int numerator, int denominator, float x=42, float y=-27) {
    char text[6] = {};
    int i = 0;
    if (numerator >= 10)
        text[i++] = char('0' + numerator / 10);
    text[i++] = char('0' + numerator % 10);
    text[i++] = '/';
    if (denominator >= 10)
        text[i++] = char('0' + denominator / 10);
    text[i] = char('0' + denominator % 10);
    layout(f, text, x, y, 18, 2.4f, 39, true);
}

inline double snapBeat(double value) {
    double nearest = floor(value + .5);
    return fabs(value - nearest) <= 1.e-9 ? nearest : value;
}

inline Frame prepare(const RenderParams &input) {
    Frame f = {};
    f.p = input;
    RenderParams &p = f.p;
    if (p.pixelToLayer <= 0)
        p.pixelToLayer = 1;
    if (p.pixelToLayerY <= 0)
        p.pixelToLayerY = p.pixelToLayer;
    f.invScale = 250 / fmaxf(.001f, p.scale * fminf(p.layerW, p.layerH));
    f.px = fmaxf(p.pixelToLayer, p.pixelToLayerY) * f.invScale;
    const bool metered = p.denominator > 0;
    const double bar = floor(clampf(p.beatsPerMeasure, 1, 32) + .5);
    // Integrated tempo and interpolated positions can land a few ulps below
    // a whole beat. Snap before splitting bars and applying the swing warp.
    p.beatPos = snapBeat(p.beatPos);
    const double beat = floor(p.beatPos), t = p.beatPos - beat;
    const double swing = clampf(p.swing, .5f, .75f);
    // Piecewise linear warp keeps every downbeat locked to the host.
    double phase = t < swing ? .5 * t / swing : .5 + .5 * (t - swing) / (1 - swing);
    double bars = floor(beat / bar);
    double index = beat - bar * bars;
    double progress = (index + phase) / bar;
    // The host converted quarter notes to denominator units already. Applying
    // Beat Level again would double the short-hand speed in e.g. 6/8.
    double count = metered ? index + phase : (beat + phase) * p.beatLevel * .25;
    double total = metered ? floor(snapBeat(p.totalOffset) + beat) : beat;
    f.phase = (float)phase;
    f.progress = (float)progress;
    f.current = (int)index;
    f.sectorColor = f.current % 4;
    f.start = direction(index / bar);
    f.hand = direction(phase);
    f.dial = direction(progress);
    f.small = metered ? f.dial : direction(count / bar);
    f.pulse = fmaxf(p.ringBaseOpacity, powf(1 - f.phase, p.pulseFadePower));
    f.downbeat = index == 0;
    f.steps = (int)floorf(clampf(p.subSteps, 1, 12) + .5f);
    f.beats = (int)bar;
    f.lines = f.steps * f.beats;
    if (p.style) {
        f.radius = 121 + 2*f.px;
        // Keep a zero-initialized parameter block useful to standalone hosts.
        auto control = [](float value, float fallback, float lo, float hi) {
            return value > 0 ? clampf(value, lo, hi) : fallback;
        };
        if (p.style == 1) {
            p.styleA = control(p.styleA, 14, 4, 20);         // track height
            p.styleB = control(p.styleB, 2.7f, 1, 7);        // playhead width
        } else if (p.style == 2) {
            // Keep space between stations even at 32 beats per measure.
            p.styleA = fminf(control(p.styleA, 9, 2, 11), 184.f / f.beats);
            p.styleB = control(p.styleB, 5.4f, 1, 7);        // satellite radius
        } else if (p.style == 3) {
            p.styleA = control(p.styleA, 65, 10, 80);        // jump height
            p.styleB = control(p.styleB, 9, 3, 14);          // ball radius
            // Each impact coincides with a beat. The final jump returns to pad one.
            double next = index + 1 == bar ? 0 : index + 1;
            f.moving.x = float(-100 + (index + .5 + (next-index)*phase)*200/bar);
            double height = next == 0 ? fmin(88., p.styleA * 88. / 65.) : p.styleA;
            f.moving.y = float(29 - p.styleB - 4*phase*(1-phase)*height);
        } else if (p.style == 4) {
            p.styleA = control(p.styleA, 41.4f, 12, 44);     // swing angle in degrees
            p.styleB = control(p.styleB, 78, 30, 96);        // distance from pivot
            // An odd-length bar must not force the arm to reverse mid-swing.
            double cycle = total - 2*floor(total*.5);
            f.moving = direction(-p.styleA/360. * cos((cycle+phase)*3.14159265359));
            f.start = direction(p.styleA/360.);
        }
        if (p.showClockText || p.showQuadText) {
            int unit = metered ? p.denominator : 4;
            double measure = bars + p.barOffset + 1;
            if (p.style == 2) {
                barNumber(f, measure, 0, -40, 13, 58);
                number(f, index + 1, 0, 0, p.showLabels ? -21.f : -14.f, 35, 4.4f, 55, true);
                if (p.showLabels) signature(f, f.beats, unit, 0, 21);
            } else {
                // Four independent columns avoid overlapping long counts and 32/64.
                float top = p.style == 1 ? -35.f : p.style == 3 ? 56.f : 78.f;
                barNumber(f, measure, p.showLabels ? -64.f : -25.f, top+1, 15, 62);
                number(f, index + 1, 0, p.showLabels ? -10.f : 28.f, top-2, 21, 2.8f, 32, true);
                if (p.showLabels) {
                    signature(f, f.beats, unit, 30, top);
                    number(f, p.bpmNow, 0, 75, top, 17, 2.1f, 37, true);
                }
            }
        }
        return f;
    }
    float r = 0;
    if (p.backdropMode == 1)
        r = p.backdropRadius;
    if (p.showTicks || p.showPulse)
        r = fmaxf(r, p.ringOuter + 6 + p.ringFeather);
    if (p.showTrail || p.showHands)
        r = fmaxf(r, fmaxf(p.longOuter, p.longInner) + p.longWidth + 4);
    if (p.showHands)
        r = fmaxf(r, p.shortOuter + p.shortWidth);
    if (p.showQuad)
        r = fmaxf(r, p.quadRadius + p.quadHandWidth + 3);
    // In Hybrid keep a single, readable set of numbers.
    if (p.showClockText) {
        int decimals = (int)clampf((float)p.beatDecimals, 0, 4);
        double reading = metered ? count : count - bar * floor(count / bar);
        // A beat number is an elapsed count. Rounding to the nearest number
        // would announce the next beat early, including an impossible n in [0,n).
        double unit = 1;
        for (int j = 0; j < decimals; ++j)
            unit *= 10;
        reading = fmin(floor(snapBeat(reading * unit)), bar * unit - 1) / unit;
        number(f, reading, decimals, p.showLabels ? (metered ? 17.f : 30.f) : 0.f,
               -37, 32, 4.2f, p.showLabels ? (metered ? 80.f : 93.f) : 115.f, !p.showLabels);
        if (p.showLabels) {
            if (metered) {
                signature(f, f.beats, p.denominator);
            } else {
                layout(f, "/", 44, -27, 19, 2.5f, 11);
                number(f, bar, 0, 61, -27, 19, 2.5f, 19);
            }
            layout(f, "bar", -29, 4, 10, 1.35f, 26, true);
            layout(f, "beat", 0, 4, 10, 1.35f, 26, true);
            layout(f, "bpm", 29, 4, 10, 1.35f, 26, true);
        }
        number(f, bars + p.barOffset + 1, 0, -29, 22, 16, 2.1f, 26, true);
        number(f, total + 1, 0, 0, 22, 16, 2.1f, 26, true);
        number(f, p.bpmNow, 0, 29, 22, 16, 2.1f, 26, true);
    } else if (p.showQuadText) {
        // Sound_Sync: measure, beat within measure, every beat, bar progress.
        // Keep the two rows outside the dial even when its radius changes.
        float row = p.showQuad ? p.quadRadius + 6 : 52;
        float h = p.showQuad ? fminf(29, p.quadRadius * .58f) : 29;
        number(f, fmin(99., floor(snapBeat(progress * 100))), 0, 0, -row-14, 14, 1.9f, 22);
        number(f, index + 1, 0, 0, -h*.5f, h, h*.13f, h*1.2f, true);
        barNumber(f, bars + p.barOffset + 1, -24, row, 13, 45);
        number(f, total + 1, 0, 29, row, 13, 1.7f, 34, true);
        layout(f, "S", 9, row+1, 11, 1.45f, 8);
        layout(f, "%", 11, -row-13, 12, 1.4f, 9);
        if (p.showLabels) signature(f, f.beats, metered ? p.denominator : 4, 38, -row-17);
        r = fmaxf(r, row + 34);
    }
    if (f.runCount)
        r = fmaxf(r, 95);
    f.radius = r + 2 * f.px;
    return f;
}

CHRONO_HD void paint(RGBA &g, const float *color, float alpha) { over(g, color[0], color[1], color[2], alpha); }

CHRONO_HD float lettering(const Frame &f, float x, float y) {
    float best = 0;
    for (int i = 0; i < f.runCount; ++i) {
        const Run &run = f.runs[i];
        float pad = .5f * (run.stroke + f.px);
        float v = y - run.top;
        if (v < -pad || v > 1.2f * run.height + pad || x < run.left - pad || x > run.right + pad)
            continue;
        for (int j = 0; j < run.count; ++j) {
            float u = x - run.pen[j];
            if (u < -pad)
                break;
            if (u > .62f * run.height + pad)
                continue;
            const Glyph &glyph = font[run.ids[j]];
            float unit = run.height * .005f;
            for (int k = 0; k < glyph.count; ++k) {
                Stroke s = glyph.strokes[k];
                float a = s.y * unit, b = s.v * unit;
                if (v < fminf(a, b) - pad || v > fmaxf(a, b) + pad)
                    continue;
                best = fmaxf(best, capsuleCov(u, v, s.x * unit, a, s.u * unit, b, .5f * run.stroke, f.px));
            }
        }
    }
    return best;
}

CHRONO_HD float side(Vector v, float x, float y) { return v.x * y - v.y * x; }
CHRONO_HD float along(Vector v, float x, float y) { return v.x * x + v.y * y; }

// Signed distance to the nearest radial tick in units of tick spacing.
// The difference is periodic even across atan2's +/- pi seam on odd meters.
CHRONO_HD float tickDelta(float position) {
    return position - floorf(position + .5f);
}

CHRONO_HD float tickCoverage(float d, float delta, int lines, float start, float end, float halfWidth,
                             float px) {
    float da = delta * (6.28318530718f / lines);
    return capsuleCov(d * cosf(da), d * sinf(da), start, 0, end, 0, halfWidth, px);
}

#include "Styles.h"

CHRONO_HD RGBA shadePixel(const Frame &f, float bx, float by, RGBA src) {
    const RenderParams &p = f.p;
    RGBA g = {};
    if (!p.overSource)
        src = g;
    if (p.opacity <= 0 || p.scale <= 0)
        return src;
    float tx = (p.originX + (bx + .5f) * p.pixelToLayer - p.centerX * p.layerW) * f.invScale;
    float y = (p.originY + (by + .5f) * p.pixelToLayerY - p.centerY * p.layerH) * f.invScale;
    float x = p.reverse ? -tx : tx, px = f.px;
    float d2 = x * x + y * y;
    if (p.backdropMode == 2)
        paint(g, p.baseColor, p.backdropOpacity);
    if (p.style) {
        if (fabsf(x) < f.radius && fabsf(y) < f.radius) {
            drawStyle(f, g, x, y);
            if (f.runCount && fabsf(tx) < 100 + px)
                paint(g, p.textColor, lettering(f, tx, y));
        }
    } else if (d2 <= f.radius * f.radius) {
        float d = sqrtf(d2), ax = fabsf(x), ay = fabsf(y);
        float major = fmaxf(ax, ay), minor = fminf(ax, ay);
        if (p.backdropMode == 1)
            paint(g, p.baseColor, p.backdropOpacity * discCov(d, p.backdropRadius, px, px));
        if (p.showPulse && p.ringWidth > 0) {
            float a = bandCov(d, p.ringOuter - p.ringWidth, p.ringOuter, p.ringFeather, px);
            paint(g, f.downbeat ? p.accentColor : p.contrastColor, a * f.pulse);
        }
        float u = side(f.hand, x, y), v = along(f.hand, x, y);
        if (p.showTrail && p.trailLength > 0 && p.trailOpacity > 0 && (u <= 0 || p.trailLength > 180)) {
            float a = bandCov(d, p.longInner, p.longOuter, 3.5f, px);
            if (a > 0) {
                float delta = atan2f(-u, v) / CHRONO_DEG;
                if (delta < 0)
                    delta += 360;
                if (delta < p.trailLength)
                    paint(g, p.accentColor, a * p.trailOpacity * powf(1 - delta / p.trailLength, p.trailFade));
            }
        }
        if (p.showTicks) {
            if (f.beats == 4 && minor < 1.2f + px && (!f.runCount || d > (p.showClockText ? 52 : 80)))
                paint(g, p.contrastColor, .95f * capsuleCov(major, minor, 0, 0, p.ringOuter + 3, 0, 1.2f, px));
            // Evaluate primary ticks independently where subdivisions are dense.
            // A nearby short tick must never cut off a longer beat marker.
            if (d > p.ringOuter - 12.5f - px && d < p.ringOuter + 6 + px) {
                float pos = atan2f(x, -y) * (f.beats / 6.28318530718f);
                float offset = tickDelta(pos);
                float a = tickCoverage(d, offset, f.beats, p.ringOuter - 11, p.ringOuter + 4.5f, 1.45f, px);
                if (f.steps > 1 && fabsf(offset) * f.steps > .5f && d > p.ringOuter - 8 - px) {
                    float sub = tickDelta(offset * f.steps);
                    a = fmaxf(a, .85f * tickCoverage(d, sub, f.lines, p.ringOuter - 7, p.ringOuter + 4.5f,
                                                     .9f, px));
                }
                paint(g, p.contrastColor, a);
            }
        }
        if (p.showHands) {
            float hw = .5f * p.longWidth;
            if (fabsf(u) < hw + px && hw > 0 && p.longOuter > p.longInner) {
                hw = fminf(hw, (p.longOuter - p.longInner) * .5f);
                paint(g, p.accentColor, capsuleCov(v, u, p.longInner + hw, 0, p.longOuter - hw, 0, hw, px));
            }
            float r = along(f.small, x, y);
            float edge = fminf(r - p.shortInner, p.shortOuter - r);
            float span = p.shortOuter - p.shortInner;
            if (span > 0 && edge > -px && p.shortWidth > 0) {
                float slope = .5f * p.shortWidth * p.shortTaper / span;
                float w = .5f * p.shortWidth - slope * (r - p.shortInner);
                float dist = (w - fabsf(side(f.small, x, y))) / sqrtf(1 + slope * slope);
                paint(g, p.accentColor, fminf(edge, dist) / px + .5f);
            }
        }
        if (p.showQuad && d < p.quadRadius + px + 2 + p.quadHandWidth) {
            float radius = p.quadRadius;
            float a = side(f.dial, x, y), b = along(f.dial, x, y);
            if (f.phase > 0) {
                // A one-beat bar can sweep beyond 180 degrees.
                float u = side(f.start, x, y);
                float edge = f.beats == 1 && f.phase > .5f ? fmaxf(u, -a) : fminf(u, -a);
                paint(g, p.qColors[f.sectorColor],
                      p.quadWedgeOpacity * discCov(d, radius, px, px) * clampf(.5f + edge / px, 0, 1));
            }
            if (p.quadLineWidth > 0)
                paint(g, p.textColor, .92f * bandCov(d, radius - p.quadLineWidth, radius, px, px));
            if (d > radius - p.quadTickLen - 2 - px) {
                if (f.beats == 4) {
                    paint(g, p.textColor,
                          .95f * capsuleCov(major, minor, radius - p.quadTickLen, 0, radius, 0, 1.7f, px));
                    paint(g, p.textColor,
                          .6f * capsuleCov((ax + ay) * .70710678f, (ax - ay) * .70710678f,
                                           radius - .92f * p.quadTickLen, 0, radius, 0, 1.1f, px));
                } else {
                    float pos = atan2f(x, -y) * (f.beats / 6.28318530718f);
                    float tick = tickCoverage(d, tickDelta(pos), f.beats, radius - p.quadTickLen,
                                              radius, 1.7f, px);
                    paint(g, p.textColor, .95f * tick);
                }
            }
            if (p.quadHandWidth > 0)
                paint(g, p.textColor,
                      .97f * capsuleCov(b, a, 0, 0, radius - .5f, 0, .5f * p.quadHandWidth, px));
        }
        if (f.runCount && p.showQuadText && !p.showClockText && p.showQuad)
            paint(g, p.baseColor, discCov(d, fminf(24, p.quadRadius * .48f), px, px));
        if (f.runCount && ax < 85 + px && ay < f.radius) {
            // Keep the moving hands and outer ring behind the two readout rows.
            if (p.showQuadText && !p.showClockText && p.showQuad &&
                (p.showPulse || p.showHands || p.showTrail || p.showTicks)) {
                float offset = p.quadRadius + 6;
                float center = y < 0 ? -offset-8 : offset+6.5f;
                paint(g, p.baseColor, .93f * pill(x, y-center, 60, 11, 6, px));
            }
            paint(g, p.textColor, lettering(f, tx, y));
        }
    }
    float op = clampf(p.opacity, 0, 1);
    return overPremul({g.r * op, g.g * op, g.b * op, g.a * op}, src);
}
} // namespace chrono
