// Standalone renderer used to iterate on the look without loading After Effects.
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// Build: cl /O2 /EHsc /I..\src render_test.cpp /Fe:render_test.exe
#include "../src/RenderCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "render_tests.h"
#include "render_bench.h"

static bool writeBMP(const char *path, int size, int stride, const unsigned char *pixels)
{
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    unsigned char hdr[54] = {'B', 'M'};
    int dataSize = stride * size;
    int fsize = 54 + dataSize;
    memcpy(hdr + 2, &fsize, 4);
    hdr[10] = 54;
    hdr[14] = 40;
    memcpy(hdr + 18, &size, 4);
    memcpy(hdr + 22, &size, 4);
    hdr[26] = 1;
    hdr[28] = 24;
    memcpy(hdr + 34, &dataSize, 4);
    const bool ok = fwrite(hdr, sizeof hdr, 1, f) == 1 &&
                    fwrite(pixels, dataSize, 1, f) == 1;
    return fclose(f) == 0 && ok;
}

static bool parseNumber(const char *str, double &value, double lo, double hi)
{
    char *end;
    value = strtod(str, &end);
    return end != str && *end == 0 && value >= lo && value <= hi;
}

static int styleIndex(const char *name)
{
    if (!strcmp(name, "clock") || !strcmp(name, "mozuya") || !strcmp(name, "hybrid")) return 0;
    static const char *const styles[] = {"timeline", "orbit", "bounce", "pendulum"};
    for (int i = 0; i < 4; ++i)
        if (!strcmp(name, styles[i])) return i + 1;
    return -1;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--test")) return tests::run() ? 0 : 1;
    if (argc == 2 && !strcmp(argv[1], "--bench")) {
        benchmark("clock", makeClock(), 1920, 1080);
        benchmark("mozuya", makeMozuya(), 1920, 1080);
        benchmark("hybrid", makeHybrid(), 1920, 1080);
        benchmark("clock", makeClock(), 3840, 2160);
        return 0;
    }
    const int style = argc > 1 ? styleIndex(argv[1]) : -1;
    if (argc < 4 || argc > 7 || style < 0) {
        fprintf(stderr, "usage: render_test --test | --bench | "
                        "clock|mozuya|hybrid|timeline|orbit|bounce|pendulum <size> <time> [bpm] [out.bmp] [bg]\n"
                        "CHRONO_BEATS=1..32, CHRONO_UNIT=1,2,4,8,16,32,64 (defaults to 4/4)\n");
        return 1;
    }
    bool dial = !strcmp(argv[1], "mozuya");
    RenderParams p = dial ? makeMozuya() : !strcmp(argv[1], "hybrid") ? makeHybrid() : makeClock();
    double pixels, time, bpm = dial ? 150 : 128, bg = 0, offset = 0, decimals = p.beatDecimals;
    const char *out = argc > 5 ? argv[5] : "test.bmp";
    const char *beatOffset = getenv("CHRONO_OFFSET");
    const char *precision = getenv("CHRONO_DECIMALS");
    const char *beats = getenv("CHRONO_BEATS");
    const char *unit = getenv("CHRONO_UNIT");
    double numerator = 4, denominator = 4;
    if ((beats && (!parseNumber(beats, numerator, 1, 32) || numerator != floor(numerator))) ||
        (unit && (!parseNumber(unit, denominator, 1, 64) || denominator != floor(denominator) ||
                  (int(denominator) & (int(denominator) - 1))))) {
        fprintf(stderr, "Expected CHRONO_BEATS integer 1..32 and CHRONO_UNIT power of two 1..64\n");
        return 1;
    }
    if (!parseNumber(argv[2], pixels, 1, 16384) || floor(pixels) != pixels ||
        !parseNumber(argv[3], time, -1e7, 1e7) ||
        (argc > 4 && !parseNumber(argv[4], bpm, 0, 10000)) ||
        (argc > 6 && !parseNumber(argv[6], bg, 0, 1)) ||
        (beatOffset && !parseNumber(beatOffset, offset, -1e8, 1e8)) ||
        (precision && (!parseNumber(precision, decimals, 0, 4) || floor(decimals) != decimals))) {
        fprintf(stderr, "Invalid size, time, BPM, background or environment override\n");
        return 1;
    }
    const int size = int(pixels), stride = (size * 3 + 3) & ~3;
    unsigned char *data = (unsigned char *)calloc(size, stride);
    if (!data) { perror("allocate image"); return 1; }
    p.layerW = p.layerH = float(size);
    p.pixelToLayer = 1;
    p.centerX = p.centerY = 0.5f;
    p.bpmNow = float(bpm);
    p.style = style;
    p.beatsPerMeasure = float(numerator);
    p.denominator = int(denominator);
    p.beatPos = bpm * time / 60 * denominator / 4 + offset;
    p.beatDecimals = int(decimals);
    const auto frame = chrono::prepare(p);
    const chrono::RGBA source{float(bg), float(bg), float(bg), 1.0f};
    for (int y = 0; y < size; ++y) {
        unsigned char *row = data + (size - 1 - y) * stride;
        for (int x = 0; x < size; ++x) {
            const auto c = chrono::shadePixel(frame, float(x), float(y), source);
            *row++ = (unsigned char)(chrono::clampf(c.b, 0, 1) * 255 + 0.5f);
            *row++ = (unsigned char)(chrono::clampf(c.g, 0, 1) * 255 + 0.5f);
            *row++ = (unsigned char)(chrono::clampf(c.r, 0, 1) * 255 + 0.5f);
        }
    }
    const bool ok = writeBMP(out, size, stride, data);
    free(data);
    if (!ok) { fprintf(stderr, "Cannot write %s\n", out); return 1; }
    printf("wrote %s (%dx%d) t=%.3f bpm=%.1f beat=%.4f\n", out, size, size, time, bpm, p.beatPos);
    return 0;
}
