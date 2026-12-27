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

static bool reads(const chrono::Run &run, const char *expected)
{
    if (size_t(run.count) != strlen(expected)) return false;
    for (int i = 0; i < run.count; ++i)
        if ("0123456789./beatpm-Sr%"[run.ids[i]] != expected[i]) return false;
    return true;
}

static bool meters()
{
    auto p = makeClock();
    p.layerW = p.layerH = 251;
    p.scale = 250.f / 251;
    p.centerX = p.centerY = .5f;
    p.pixelToLayer = 1;
    p.beatLevel = 8; // must not multiply an already converted notated position
    p.swing = .75f;
    p.subSteps = 3;
    p.beatDecimals = 0;
    for (int d = 1; d <= 64; d *= 2) {
        p.denominator = d;
        for (int n = 1; n <= 32; ++n) {
            p.beatsPerMeasure = float(n);
            char meter[16], last[16];
            std::snprintf(meter, sizeof meter, "%d/%d", n, d);
            std::snprintf(last, sizeof last, "%d", n - 1);
            p.beatPos = n - .000001;
            const auto before = chrono::prepare(p);
            CHECK(reads(before.runs[0], last));
            CHECK(reads(before.runs[1], meter));
            CHECK(before.runs[0].right < before.runs[1].left);
            CHECK(before.lines == 3 * n);
            for (int i = -n; i <= n; ++i) {
                p.beatPos = i;
                const auto on = chrono::prepare(p);
                CHECK(on.downbeat == (i % n == 0));
                CHECK(on.pulse == 1 && on.phase == 0);
                CHECK(on.hand.x == 0 && on.hand.y == -1);
                p.beatPos = i + .75;
                const auto off = chrono::prepare(p);
                CHECK(off.phase == .5f && off.hand.y == 1);
                double expected = (((i + n) % n) + .5) / n;
                CHECK(std::fabs(off.progress - expected) < 1.e-6);
                CHECK(std::fabs(off.small.x - std::sin(expected * 6.28318530718)) < 1.e-6);
                CHECK(std::fabs(off.small.y + std::cos(expected * 6.28318530718)) < 1.e-6);
                CHECK(off.small.x == off.dial.x && off.small.y == off.dial.y);
            }
        }
    }
    p.denominator = 8;
    p.beatsPerMeasure = 7;
    p.beatDecimals = 1;
    p.swing = .5f;
    p.beatPos = 25.4;
    CHECK(reads(chrono::prepare(p).runs[0], "4.4"));
    p.beatsPerMeasure = 6;
    p.beatPos = 5.999999999999999;
    CHECK(chrono::prepare(p).progress == 0);
    p.beatPos = -6.0000000005;
    CHECK(chrono::prepare(p).progress == 0);
    p.beatPos = 6.0000000005;
    CHECK(chrono::prepare(p).phase == 0);
    p.beatPos = 5.999999998;
    CHECK(!chrono::prepare(p).downbeat);

    // Two previous 3/4 bars, then one complete 7/8 bar. The new bar's
    // first beat is beat 14 and bar 4 in the one-based dial display.
    p.beatsPerMeasure = 7;
    p.denominator = 8;
    p.totalOffset = 5.999999999999999;
    p.barOffset = 2;
    p.beatPos = 7;
    p.showQuadText = 1;
    p.showClockText = 0;
    const auto change = chrono::prepare(p);
    CHECK(change.downbeat && change.progress == 0);
    CHECK(reads(change.runs[1], "1") && reads(change.runs[3], "4") && reads(change.runs[4], "14"));
    p.beatPos = -.000001;
    p.showQuadText = 0;
    p.showClockText = 1;
    p.beatDecimals = 4;
    CHECK(reads(chrono::prepare(p).runs[0], "6.9999"));

    // No phantom cardinal rays or ticks, including both sides of the
    // south-facing angle seam, when 7 beats share 21 subdivisions.
    p.backdropMode = p.showClockText = p.showTrail = p.showPulse = p.showHands = 0;
    const auto ticks = chrono::prepare(p);
    CHECK(chrono::shadePixel(ticks, 125, 45, {}).a == 0);
    CHECK(chrono::shadePixel(ticks, 125, 25, {}).a > .99f);
    CHECK(chrono::shadePixel(ticks, 225, 125, {}).a == 0);
    CHECK(chrono::shadePixel(ticks, 125, 225, {}).a == 0);
    for (int x = 0; x <= 25; ++x) {
        const auto a = chrono::shadePixel(ticks, 125.f + x, 223, {});
        const auto b = chrono::shadePixel(ticks, 125.f - x, 223, {});
        CHECK(near(a,b));
    }
    p.showTicks = 0;
    p.showQuad = 1;
    p.quadWedgeOpacity = p.quadHandWidth = p.quadLineWidth = 0;
    const auto dial = chrono::prepare(p);
    CHECK(chrono::shadePixel(dial, 125, 82, {}).a > .9f);
    CHECK(chrono::shadePixel(dial, 168, 125, {}).a == 0);
    return tiles(p, 2, 2);
}

static bool styles()
{
    auto p = makeClock();
    p.layerW = p.layerH = 250;
    p.pixelToLayer = 1;
    p.centerX = p.centerY = .5f;
    p.denominator = 8;
    p.beatsPerMeasure = 7;
    p.backdropMode = 0;
    p.beatPos = 2.375;
    chrono::Frame looks[5]{};
    looks[0] = chrono::prepare(p);
    for (int style = 1; style <= 4; ++style) {
        p.style = style;
        CHECK(tiles(p, 1, 1));
        CHECK(tiles(p, 2, 3));
        // A missing style branch would otherwise pass the tile checks by
        // silently falling back to a perfectly valid Clock frame.
        looks[style] = chrono::prepare(p);
        for (int other = 0; other < style; ++other) {
            int differences = 0;
            for (int y = 0; y < 250 && differences < 10; y += 3)
                for (int x = 0; x < 250; x += 3) {
                    auto a = chrono::shadePixel(looks[style], float(x), float(y), {});
                    auto b = chrono::shadePixel(looks[other], float(x), float(y), {});
                    if (!near(a, b)) ++differences;
                }
            CHECK(differences >= 10);
        }
    }
    // The last jump lands on the first pad. A pendulum keeps its direction
    // through the bar line even when an odd meter shifts the beat parity.
    p.style = 3;
    p.beatPos = 6;
    auto start = chrono::prepare(p).moving;
    p.beatPos = 6.5;
    auto apex = chrono::prepare(p).moving;
    p.beatPos = 7;
    auto end = chrono::prepare(p).moving;
    CHECK(start.x > apex.x && apex.x > end.x);
    CHECK(apex.y < end.y && start.y == end.y);
    p.style = 4;
    p.beatPos = 7 - 1.e-5;
    auto before = chrono::prepare(p).moving;
    p.beatPos = 7;
    auto after = chrono::prepare(p).moving;
    CHECK(std::fabs(before.x - after.x) < .0001f);
    p.beatPos = 8;
    CHECK(after.x * chrono::prepare(p).moving.x < 0);
    return true;
}

static bool soundSync()
{
    auto p = makeMozuya();
    p.layerW = p.layerH = 251;
    p.scale = 250.f / 251;
    p.centerX = p.centerY = .5f;
    p.pixelToLayer = 1;
    p.quadHandWidth = p.quadLineWidth = 0;
    p.quadTickLen = 0;
    for (int d = 1; d <= 64; d *= 2) {
        p.denominator = d;
        for (int n = 1; n <= 32; ++n) {
            p.beatsPerMeasure = float(n);
            for (int k = 0; k < n; ++k) {
                p.beatPos = 2*n+k+.75;
                auto f = chrono::prepare(p);
                char beat[12], total[12];
                std::snprintf(beat, sizeof beat, "%d", k+1);
                std::snprintf(total, sizeof total, "%d", 2*n+k+1);
                CHECK(f.current == k && f.sectorColor == k%4);
                CHECK(reads(f.runs[1], beat) && reads(f.runs[3], "3") && reads(f.runs[4], total));
                // Test inside each sweep and just ahead of the playhead, including 1/1.
                p.showQuadText = 0;
                f = chrono::prepare(p);
                auto coverage = [&](double fraction) {
                    auto v = chrono::direction((k + fraction) / n);
                    return chrono::shadePixel(f, 125 + 36*v.x, 125 + 36*v.y, {}).a;
                };
                CHECK(coverage(.62) > .99f && coverage(.90) < .01f);
                p.showQuadText = 1;
            }
        }
    }
    return true;
}

static bool run()
{
    CHECK(composition());
    CHECK(timing());
    CHECK(artwork());
    CHECK(meters());
    CHECK(soundSync());
    CHECK(tiles(makeClock(), 1, 1));
    CHECK(tiles(makeMozuya(), 2, 2));
    CHECK(tiles(makeHybrid(), 2, 3));
    CHECK(styles());
    std::puts("PASS: HDR, alpha, timing, swing, reverse, 224 meters, bar changes, 7 looks, tiles and downsampling");
    return true;
}
#undef CHECK
} // namespace tests
