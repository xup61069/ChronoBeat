// ChronoBeat - CUDA kernel wrapper. Compiled offline to a fatbin and embedded
// into the plug-in; loaded through the CUDA driver API (nvcuda.dll).
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
#include "RenderCore.h"

extern "C" __global__ void ChronoBeatRenderKernel(
    float4 *__restrict__ dst,
    const float4 *__restrict__ src,
    int width, int height,
    int dstStride, int srcStride,
    RenderParams P)
{
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= width || y >= height) return;

    // AE GPU worlds are BGRA float; RenderCore works in RGBA.
    chrono::RGBA srcRgba;
    srcRgba.r = 0.0f; srcRgba.g = 0.0f; srcRgba.b = 0.0f; srcRgba.a = 0.0f;
    if (src != 0 && P.overSource) {
        float4 s = src[y * srcStride + x];
        srcRgba.r = s.z; srcRgba.g = s.y; srcRgba.b = s.x; srcRgba.a = s.w;
    }

    chrono::RGBA o = chrono::shadePixel(P, (float)x, (float)y, srcRgba);

    float4 d;
    d.x = o.b; d.y = o.g; d.z = o.r; d.w = o.a;
    dst[y * dstStride + x] = d;
}
