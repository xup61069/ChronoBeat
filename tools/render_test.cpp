// Standalone renderer used to iterate on the look without loading After Effects.
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// Build: cl /O2 /EHsc /I..\src render_test.cpp /Fe:render_test.exe
#include "../src/RenderCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void setColor(float *dst, float r, float g, float b) { dst[0] = r; dst[1] = g; dst[2] = b; }

static RenderParams makeClock()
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

static RenderParams makeMozuya()
{
    RenderParams P = makeClock();
    P.backdropMode = 0;
    P.showTicks = 0; P.showPulse = 0; P.showHands = 0; P.showTrail = 0;
    P.showQuad = 1;
    P.showClockText = 0; P.showQuadText = 1;
    setColor(P.textColor, 0.90f, 0.90f, 0.90f);
    return P;
}

static RenderParams makeHybrid()
{
    RenderParams P = makeClock();
    P.showQuad = 1; P.showTicks = 0; P.showPulse = 1;
    P.showClockText = 0; P.showQuadText = 1;
    P.quadRadius = 50.0f;
    setColor(P.textColor, 1.0f, 1.0f, 1.0f);
    return P;
}

static void writeBMP(const char *path, int w, int h, const unsigned char *rgb)
{
    FILE *f = fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); return; }
    int dataSize = w * h * 3;
    unsigned char hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    int fsize = 54 + dataSize;
    memcpy(hdr + 2, &fsize, 4);
    int off = 54; memcpy(hdr + 10, &off, 4);
    int hs = 40; memcpy(hdr + 14, &hs, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    short planes = 1; memcpy(hdr + 26, &planes, 2);
    short bpp = 24; memcpy(hdr + 28, &bpp, 2);
    int imgsize = w * h * 3; memcpy(hdr + 34, &imgsize, 4);
    fwrite(hdr, 1, 54, f);
    int rowPad = (4 - (w * 3) % 4) % 4;
    unsigned char zero[4] = {0};
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            const unsigned char *p = rgb + (y * w + x) * 3;
            unsigned char bgr[3] = { p[2], p[1], p[0] };
            fwrite(bgr, 1, 3, f);
        }
        fwrite(zero, 1, rowPad, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 4) { printf("usage: render_test clock|mozuya|hybrid <size> <time> [bpm] [out.bmp] [bg]\n"); return 1; }
    RenderParams P;
    if (strcmp(argv[1], "mozuya") == 0) P = makeMozuya();
    else if (strcmp(argv[1], "hybrid") == 0) P = makeHybrid();
    else P = makeClock();
    int size = atoi(argv[2]);
    float t = (float)atof(argv[3]);
    float bpm = argc > 4 ? (float)atof(argv[4]) : (strcmp(argv[1], "mozuya") == 0 ? 150.0f : 128.0f);
    const char *out = argc > 5 ? argv[5] : "test.bmp";
    float bg = argc > 6 ? (float)atof(argv[6]) : 0.0f;

    P.layerW = (float)size; P.layerH = (float)size;
    P.originX = 0; P.originY = 0; P.pixelToLayer = 1.0f;
    P.centerX = 0.5f; P.centerY = 0.5f;
    P.bpmNow = bpm;
    P.beatPos = bpm * t / 60.0f;
    // Optional overrides for layout experiments
    if (getenv("CHRONO_OFFSET")) P.beatPos += (float)atof(getenv("CHRONO_OFFSET"));
    if (getenv("CHRONO_DECIMALS")) P.beatDecimals = atoi(getenv("CHRONO_DECIMALS"));

    unsigned char *rgb = (unsigned char *)malloc(size * size * 3);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            chrono::RGBA src; src.r = bg; src.g = bg; src.b = bg; src.a = 1.0f;
            if (!P.overSource) { src.r = src.g = src.b = src.a = 0; }
            chrono::RGBA o = chrono::shadePixel(P, (float)x, (float)y, src);
            // output over black for viewing: rgb premultiplied already (src has alpha 1 though)
            unsigned char *p = rgb + (y * size + x) * 3;
            float r = o.r, g = o.g, b = o.b;
            // composite premultiplied result over chosen background gray for viewing if source had alpha
            p[0] = (unsigned char)(chrono::clampf(r, 0, 1) * 255.0f + 0.5f);
            p[1] = (unsigned char)(chrono::clampf(g, 0, 1) * 255.0f + 0.5f);
            p[2] = (unsigned char)(chrono::clampf(b, 0, 1) * 255.0f + 0.5f);
        }
    }
    writeBMP(out, size, size, rgb);
    free(rgb);
    printf("wrote %s (%dx%d) t=%.3f bpm=%.1f beat=%.4f\n", out, size, size, t, bpm, P.beatPos);
    return 0;
}





