// Exercise the exact embedded kernel and launch ABI without starting After Effects.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "RenderCore.h"
#include "gpu/ChronoKernelImage.h"
#include <cuda.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "render_presets.h"

static void check(CUresult result, const char *operation)
{
    if (result == CUDA_SUCCESS) return;
    const char *message = nullptr;
    cuGetErrorString(result, &message);
    fprintf(stderr, "%s: %s (%d)\n", operation, message ? message : "CUDA error", int(result));
    std::exit(1);
}
#define CUDA_CALL(expr) check((expr), #expr)

struct BGRA { float b, g, r, a; };

static bool exercise(CUfunction kernel, RenderParams p, const char *name, int w, int h, bool tiled)
{
    int dw = w, sw = w, sh = h, sp = w, dx = 0, dy = 0;
    p.layerW = float(w);
    p.layerH = float(h);
    p.centerX = p.centerY = .5f;
    p.pixelToLayer = 1;
    p.bpmNow = 128;
    p.beatPos = 1.374;
    if (tiled) {
        // Different pitches, origins and dimensions; source covers part of the output.
        dx = -13; dy = 17; sw -= 25; sh -= 43; sp += 1; dw += 3;
        p.reverse = 1;
        p.swing = .675f;
        p.beatPos = -.382;
        p.pixelToLayerY = 2;
        p.originX = 3;
        p.originY = -99;
    }
    auto frame = chrono::prepare(p);
    CUdeviceptr src, dst;
    std::vector<BGRA> input(sp * sh), output(dw * h);
    if (tiled) {
        for (int y = 0; y < sh; ++y)
            for (int x = 0; x < sw; ++x)
                input[y * sp + x] = {x * .001f, y * .001f, .08f, .7f};
    }
    CUDA_CALL(cuMemAlloc(&src, input.size() * sizeof(BGRA)));
    CUDA_CALL(cuMemAlloc(&dst, output.size() * sizeof(BGRA)));
    CUDA_CALL(cuMemcpyHtoD(src, input.data(), input.size() * sizeof(BGRA)));
    CUDA_CALL(cuMemsetD8(dst, 0, output.size() * sizeof(BGRA)));
    void *args[] = {&dst, &src, &w, &h, &dw, &sp, &sw, &sh, &dx, &dy, &frame};
    CUevent start, stop;
    CUDA_CALL(cuEventCreate(&start, 0));
    CUDA_CALL(cuEventCreate(&stop, 0));
    float times[5]{};
    for (int round = -1; round < 5; ++round) {
        CUDA_CALL(cuEventRecord(start, nullptr));
        for (int i = 0; i < 100; ++i)
            CUDA_CALL(cuLaunchKernel(kernel, (w+15)/16, (h+15)/16, 1, 16, 16, 1,
                                    0, nullptr, args, nullptr));
        CUDA_CALL(cuEventRecord(stop, nullptr));
        CUDA_CALL(cuEventSynchronize(stop));
        if (round >= 0) CUDA_CALL(cuEventElapsedTime(&times[round], start, stop));
    }
    std::sort(times, times + 5);
    CUDA_CALL(cuMemcpyDtoH(output.data(), dst, output.size() * sizeof(BGRA)));
    CUDA_CALL(cuEventDestroy(start));
    CUDA_CALL(cuEventDestroy(stop));
    CUDA_CALL(cuMemFree(src));
    CUDA_CALL(cuMemFree(dst));

    // Compare the whole cropped output and sample every seventh pixel on large frames.
    int step = tiled ? 1 : 7;
    float worst = 0;
    for (int y = 0; y < h; y += step) {
        for (int x = 0; x < w; x += step) {
            const int sx = x + dx, sy = y + dy;
            chrono::RGBA color{};
            if (sx >= 0 && sy >= 0 && sx < sw && sy < sh) {
                const auto &v = input[sy * sp + sx];
                color = {v.r, v.g, v.b, v.a};
            }
            const auto c = chrono::shadePixel(frame, float(x), float(y), color);
            const auto &o = output[y * dw + x];
            for (float diff : {c.r-o.r, c.g-o.g, c.b-o.b, c.a-o.a}) {
                if (!(std::abs(diff) <= .002f)) {
                    fprintf(stderr, "%s %dx%d mismatch at (%d,%d), diff=%g\n", name, w, h, x, y, diff);
                    return false;
                }
                worst = std::max(worst, std::abs(diff));
            }
        }
        for (int x = w; x < dw; ++x) {
            const auto &v = output[y * dw + x];
            if (v.r || v.g || v.b || v.a) {
                fprintf(stderr, "GPU modified row padding\n");
                return false;
            }
        }
    }
    printf("%-7s %4dx%-4d median %.5f ms, max channel error %.7f\n", name, w, h, times[2]/100, worst);
    return true;
}

int main()
{
    CUdevice device;
    CUcontext context;
    CUmodule module;
    CUfunction kernel;
    CUDA_CALL(cuInit(0));
    CUDA_CALL(cuDeviceGet(&device, 0));
    char name[128]{};
    CUDA_CALL(cuDeviceGetName(name, sizeof(name), device));
    printf("%s, kernel only, median of 5 batches of 100 launches after warmup\n", name);
    CUDA_CALL(cuDevicePrimaryCtxRetain(&context, device));
    CUDA_CALL(cuCtxSetCurrent(context));
    CUDA_CALL(cuModuleLoadData(&module, kChronoKernelImage));
    CUDA_CALL(cuModuleGetFunction(&kernel, module, "ChronoBeatRenderKernel"));
    bool ok = true;
    for (int w : {1920, 3840, 523}) {
        bool tiled = w == 523;
        int h = tiled ? 321 : w * 9 / 16;
        ok &= exercise(kernel, makeClock(), "Clock", w, h, tiled);
        ok &= exercise(kernel, makeMozuya(), "Mozuya", w, h, tiled);
        ok &= exercise(kernel, makeHybrid(), "Hybrid", w, h, tiled);
    }
    // Exercise the odd angular seam and the densest supported subdivision
    // grid on cropped output, including both clock and quadrant readouts.
    auto odd = makeClock();
    odd.denominator = 8;
    odd.beatsPerMeasure = 7;
    odd.subSteps = 3;
    odd.barOffset = 1;
    odd.totalOffset = 4;
    ok &= exercise(kernel, odd, "7/8", 523, 321, true);
    odd.showClockText = 0;
    odd.showQuadText = odd.showQuad = 1;
    odd.denominator = 16;
    odd.beatsPerMeasure = 11;
    ok &= exercise(kernel, odd, "11/16", 523, 321, true);
    odd.denominator = 64;
    odd.beatsPerMeasure = 32;
    odd.subSteps = 12;
    ok &= exercise(kernel, odd, "32/64", 523, 321, true);
    const char *const styles[] = {"Timeline", "Orbit", "Bounce", "Pendulum"};
    for (int i = 0; i < 4; ++i) {
        auto p = makeClock();
        p.style = i + 1;
        p.beatsPerMeasure = 7;
        p.denominator = 8;
        p.backdropMode = 0;
        ok &= exercise(kernel, p, styles[i], 1920, 1080, false);
        ok &= exercise(kernel, p, styles[i], 523, 321, true);
    }
    CUDA_CALL(cuModuleUnload(module));
    CUDA_CALL(cuCtxSetCurrent(nullptr));
    CUDA_CALL(cuDevicePrimaryCtxRelease(device));
    return ok ? 0 : 1;
}
