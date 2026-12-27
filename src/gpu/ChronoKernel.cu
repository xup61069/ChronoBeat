// ChronoBeat - CUDA kernel wrapper. Compiled offline to a fatbin and embedded
// into the plug-in; loaded through the CUDA driver API (nvcuda.dll).
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
#include "RenderCore.h"

// The host prepares all geometry once. Keep references to the argument in
// grid constant memory, avoiding a private copy per thread for text lookups.
extern "C" __global__ void ChronoBeatRenderKernel(
    float4 *__restrict__ dst,
    const float4 *__restrict__ src,
    int width, int height,
    int dstStride, int srcStride,
    int srcWidth, int srcHeight, int srcDX, int srcDY,
    const __grid_constant__ chrono::Frame frame)
{
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= width || y >= height) return;

    // AE GPU worlds are BGRA float; RenderCore works in RGBA.
    // Input and output can be different tiles. Strides are float4 counts.
    chrono::RGBA srcRgba{};
    const int sx = x + srcDX, sy = y + srcDY;
    if (src && frame.p.overSource && sx >= 0 && sx < srcWidth && sy >= 0 && sy < srcHeight) {
        const float4 s = src[static_cast<long long>(sy) * srcStride + sx];
        srcRgba = {s.z, s.y, s.x, s.w};
    }

    const chrono::RGBA o = chrono::shadePixel(frame, (float)x, (float)y, srcRgba);
    dst[static_cast<long long>(y) * dstStride + x] = make_float4(o.b, o.g, o.r, o.a);
}
