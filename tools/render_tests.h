// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "render_presets.h"

#include <cmath>
#include <cstdio>

namespace tests {
using chrono::RGBA;

static bool near(RGBA a, RGBA b)
{
    const float limit = 0.0001f;
    return std::fabs(a.r - b.r) <= limit && std::fabs(a.g - b.g) <= limit &&
           std::fabs(a.b - b.b) <= limit && std::fabs(a.a - b.a) <= limit;
}

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s(%d): failed: %s\n", __FILE__, __LINE__, #expr); \
    return false; } } while (false)

// Exercise cropped buffers, including uneven downsampling and non-central
// artwork. Compare the same source coordinates to a single full-frame pass.
static bool tiles(RenderParams p, int sx, int sy)
{
    p.layerW = 416;
    p.layerH = 252;
    p.centerX = 0.424f;
    p.centerY = 0.561f;
    p.pixelToLayer = float(sx);
    p.pixelToLayerY = float(sy);
    p.beatPos = -1.237;
    p.bpmNow = 143;
    p.reverse = 1;
    p.swing = 0.64f;
    p.overSource = 0;
    const auto full = chrono::prepare(p);
    const int w = 416 / sx, h = 252 / sy;
    int covered = 0;
    for (int top = 0; top < h; top += 27) {
        for (int left = 0; left < w; left += 43) {
            p.originX = float(left * sx);
            p.originY = float(top * sy);
            const auto tile = chrono::prepare(p);
            for (int y = top; y < top + 27 && y < h; ++y) {
                for (int x = left; x < left + 43 && x < w; ++x) {
                    RGBA a = chrono::shadePixel(full, float(x), float(y), {});
                    RGBA b = chrono::shadePixel(tile, float(x-left), float(y-top), {});
                    CHECK(near(a,b));
                    CHECK(a.a >= 0 && a.a <= 1.00001f);
                    covered += a.a > 0;
                }
            }
        }
    }
    CHECK(covered > 0 && covered < w*h);
    return true;
}

static bool composition()
{
    RenderParams p = makeClock();
    p.layerW = p.layerH = 250;
    p.pixelToLayer = 1;
    p.centerX = p.centerY = 0.5f;
    const RGBA hdr{2.5f, -0.2f, 1.1f, 0.6f};
    CHECK(near(chrono::shadePixel(chrono::prepare(p), 0, 0, hdr), hdr));
    p.opacity = 0;
    CHECK(near(chrono::shadePixel(chrono::prepare(p), 125, 125, hdr), hdr));
    p.overSource = 0;
    CHECK(near(chrono::shadePixel(chrono::prepare(p), 125, 125, hdr), {}));
    p.backdropMode = 2;
    p.opacity = p.backdropOpacity = 0.5f;
    p.baseColor[0] = 1;
    p.baseColor[1] = p.baseColor[2] = 0;
    CHECK(near(chrono::shadePixel(chrono::prepare(p), 0, 0, hdr), {0.25f, 0, 0, 0.25f}));
    p.overSource = 1;
    CHECK(near(chrono::shadePixel(chrono::prepare(p), 0, 0, hdr), {2.125f, -0.15f, 0.825f, 0.7f}));
    return true;
}

static bool timing()
{
    RenderParams p = makeClock();
    p.layerW = p.layerH = 250;
    p.centerX = p.centerY = 0.5f;
    p.pixelToLayer = 1;
    p.backdropMode = p.showClockText = p.showTrail = p.showTicks = p.showPulse = 0;
    // Radius 92 lies beyond the short hand and inside the long hand.
    const auto hand = [&](double beats, float x, float y) {
        p.beatPos = beats;
        return chrono::shadePixel(chrono::prepare(p), x + 125, y + 125, {}).a;
    };
    CHECK(hand(0, 0, -92) > 0.99f);
    CHECK(hand(0.25, 92, 0) > 0.99f);
    CHECK(hand(-0.25, -92, 0) > 0.99f);
    CHECK(hand(16777216.25, 92, 0) > 0.99f);
    p.reverse = 1;
    CHECK(hand(0.25, -92, 0) > 0.99f);
    CHECK(hand(0.25, 92, 0) == 0);
    p.reverse = 0;
    p.swing = 0.75f;
    CHECK(hand(0.75, 0, 92) > 0.99f);
    CHECK(hand(-0.25, 0, 92) > 0.99f);
    CHECK(hand(1, 0, -92) > 0.99f);
    return true;
}

static bool artwork()
{
    RenderParams p = makeClock();
    p.layerW = p.layerH = 250;
    p.centerX = p.centerY = 0.5f;
    p.pixelToLayer = 1;
    p.backdropMode = p.showClockText = p.showTrail = p.showPulse = p.showHands = 0;
    // At 8 beats, the first diagonal is a primary tick. Its inner end
    // reaches radius 89, beyond the shorter subdivision ticks.
    p.beatsPerMeasure = 8;
    const auto ticks = chrono::prepare(p);
    CHECK(chrono::shadePixel(ticks, 188, 61, {}).a > 0.99f);
    CHECK(chrono::shadePixel(ticks, 184, 65, {}).a == 0);
    // Only motion reverses. All digits and labels must remain readable.
    p.showTicks = 0;
    p.showClockText = 1;
    p.bpmNow = 128;
    p.beatPos = -173.125;
    const auto normal = chrono::prepare(p);
    p.reverse = 1;
    const auto reversed = chrono::prepare(p);
    int ink = 0;
    for (int y = 0; y < 250; ++y) {
        for (int x = 0; x < 250; ++x) {
            const auto a = chrono::shadePixel(normal, float(x), float(y), {});
            CHECK(near(a, chrono::shadePixel(reversed, float(x), float(y), {})));
            ink += a.a > 0;
        }
    }
    CHECK(ink > 0);
    return true;
}

static bool run()
{
    CHECK(composition());
    CHECK(timing());
    CHECK(artwork());
    CHECK(tiles(makeClock(), 1, 1));
    CHECK(tiles(makeMozuya(), 2, 2));
    CHECK(tiles(makeHybrid(), 2, 3));
    std::puts("PASS: HDR, alpha, timing, swing, reverse, tiles and downsampling");
    return true;
}
#undef CHECK
} // namespace tests
