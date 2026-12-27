// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "render_presets.h"

#include <algorithm>
#include <chrono>
#include <vector>

// Render a changing frame into float RGBA, excluding allocation, disk I/O,
// and checksum from the timing. Each sample includes per-frame preparation.
static void benchmark(const char* name, RenderParams p, int width, int height)
{
    using Clock = std::chrono::steady_clock;
    p.layerW = float(width);
    p.layerH = float(height);
    p.pixelToLayer = 1;
    p.centerX = p.centerY = 0.5f;
    p.bpmNow = 128;
    const chrono::RGBA source{0.1f, 0.2f, 0.3f, 0.8f};
    std::vector<chrono::RGBA> pixels(size_t(width) * height);
    double samples[5], checksum = 0;
    for (int i = -1; i < 5; ++i) {
        p.beatPos = 1.23f + (i + 1) * 0.047f;
        const auto start = Clock::now();
        const auto frame = chrono::prepare(p);
        auto out = pixels.data();
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                *out++ = chrono::shadePixel(frame, float(x), float(y), source);
        const auto end = Clock::now();
        if (i >= 0)
            samples[i] = std::chrono::duration<double, std::milli>(end - start).count();
        for (const auto& c : pixels)
            checksum += c.r + c.g + c.b + c.a;
    }
    std::sort(samples, samples + 5);
    printf("%-7s %dx%d  median %.2f ms  range %.2f..%.2f  checksum %.4f\n",
           name, width, height, samples[2], samples[0], samples[4], checksum);
}
