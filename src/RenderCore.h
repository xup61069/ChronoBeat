// ChronoBeat - procedural renderer shared by the CPU fallback and the CUDA kernel.
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// All coordinates are "design units": the original 250x250 artwork maps to a
// 250-unit square centered on (0,0), x right, y down.
#pragma once
#include "ChronoParams.h"
#if !defined(__CUDACC__)
#include <math.h>
#endif

#if defined(__CUDACC__)
#define CHRONO_HD __host__ __device__ __forceinline__
#else
#define CHRONO_HD inline
#endif

namespace chrono
{
#define CHRONO_DEG 0.0174532925199433f

    struct RGBA { float r, g, b, a; };

    CHRONO_HD float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
    CHRONO_HD float fracf(float v) { return v - floorf(v); }
    CHRONO_HD float modPos(float v, float m) { float r = v - m * floorf(v / m); if (r < 0.0f) r += m; if (r >= m) r -= m; return r; }
    CHRONO_HD float sqr(float v) { return v * v; }

    // Premultiplied "over" of a straight-colored, constant-alpha layer onto dst.
    CHRONO_HD void over(RGBA &dst, float r, float g, float b, float a)
    {
        if (a <= 0.0f) return;
        if (a > 1.0f) a = 1.0f;
        float ia = 1.0f - a;
        dst.r = r * a + dst.r * ia;
        dst.g = g * a + dst.g * ia;
        dst.b = b * a + dst.b * ia;
        dst.a = a + dst.a * ia;
    }

    // Premultiplied-over-premultiplied (top over bottom).
    CHRONO_HD RGBA overPremul(RGBA top, RGBA bottom)
    {
        float ia = 1.0f - top.a;
        RGBA o;
        o.r = top.r + bottom.r * ia;
        o.g = top.g + bottom.g * ia;
        o.b = top.b + bottom.b * ia;
        o.a = top.a + bottom.a * ia;
        return o;
    }

    // ---------------------------------------------------------------- shapes

    CHRONO_HD float discCov(float d, float R, float edge, float px)
    {
        float e = edge > px ? edge : px;
        return clampf((R - d) / e + 0.5f, 0.0f, 1.0f);
    }

    // Annulus [r0, r1] with soft edges of width `feather` (never sharper than a pixel).
    CHRONO_HD float bandCov(float d, float r0, float r1, float feather, float px)
    {
        float e = feather > px ? feather : px;
        float cIn = clampf((d - r0) / e + 0.5f, 0.0f, 1.0f);
        float cOut = clampf((r1 - d) / e + 0.5f, 0.0f, 1.0f);
        return cIn * cOut;
    }

    CHRONO_HD float capsuleCov(float px_, float py_, float ax, float ay, float bx, float by, float halfW, float px)
    {
        float vx = bx - ax, vy = by - ay;
        float wx = px_ - ax, wy = py_ - ay;
        float len2 = vx * vx + vy * vy;
        float t = len2 > 1e-12f ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
        float qx = px_ - (ax + t * vx);
        float qy = py_ - (ay + t * vy);
        float dist = sqrtf(qx * qx + qy * qy);
        return clampf((halfW - dist) / px + 0.5f, 0.0f, 1.0f);
    }

    CHRONO_HD void rot(float x, float y, float deg, float &ox, float &oy)
    {
        float s = sinf(deg * CHRONO_DEG), c = cosf(deg * CHRONO_DEG);
        ox = x * c - y * s;
        oy = x * s + y * c;
    }

    // Direction vector for an angle measured clockwise from "up" (12 o'clock).
    CHRONO_HD void dirCW(float deg, float &dx, float &dy)
    {
        dx = sinf(deg * CHRONO_DEG);
        dy = -cosf(deg * CHRONO_DEG);
    }

    // Pie sector centered on the origin, clockwise from a0 to a1 degrees, radius R.
    CHRONO_HD float sectorCov(float x, float y, float a0, float a1, float R, float edge, float px)
    {
        float d = sqrtf(x * x + y * y);
        float cR = discCov(d, R, edge, px);
        if (a1 - a0 >= 359.9f) return cR;
        float s0 = sinf(a0 * CHRONO_DEG), c0 = cosf(a0 * CHRONO_DEG);
        float s1 = sinf(a1 * CHRONO_DEG), c1 = cosf(a1 * CHRONO_DEG);
        // Signed distance inside each boundary ray (positive inside the sweep).
        float e0 = s0 * y + c0 * x;
        float e1 = -(s1 * y + c1 * x);
        float m = e0 < e1 ? e0 : e1;
        return cR * clampf(m / px + 0.5f, 0.0f, 1.0f);
    }

    // ---------------------------------------------------------------- stroke font

    struct Seg { float x1, y1, x2, y2; };
    static const int kMaxSegs = 18;

    CHRONO_HD int addPath(Seg *s, int n, const float *p, int points)
    {
        for (int i = 0; i + 1 < points && n < kMaxSegs; i++) {
            s[n].x1 = p[i * 2]; s[n].y1 = p[i * 2 + 1];
            s[n].x2 = p[i * 2 + 2]; s[n].y2 = p[i * 2 + 3];
            n++;
        }
        return n;
    }

    CHRONO_HD int makeGlyph(int ch, Seg *s)
    {
        int n = 0;
        switch (ch) {
        case '0':
            for (int i = 0; i < 12; i++) {
                float a0 = (float)i * 0.52359878f;
                float a1 = (float)(i + 1) * 0.52359878f;
                s[n].x1 = 0.26f + 0.195f * sinf(a0); s[n].y1 = 0.50f - 0.455f * cosf(a0);
                s[n].x2 = 0.26f + 0.195f * sinf(a1); s[n].y2 = 0.50f - 0.455f * cosf(a1);
                n++;
            }
            return n;
        case '1': {
            static const float p[] = { 0.14f, 0.26f, 0.31f, 0.08f, 0.31f, 0.96f };
            static const float b[] = { 0.13f, 0.96f, 0.47f, 0.96f };
            n = addPath(s, n, p, 3);
            n = addPath(s, n, b, 2);
            return n; }
        case '2': {
            static const float p[] = { 0.08f, 0.28f, 0.11f, 0.14f, 0.22f, 0.045f, 0.33f, 0.04f, 0.43f, 0.12f, 0.45f, 0.27f, 0.38f, 0.43f, 0.08f, 0.95f, 0.47f, 0.95f };
            return addPath(s, n, p, 9); }
        case '3': {
            static const float p[] = { 0.08f, 0.12f, 0.20f, 0.045f, 0.34f, 0.04f, 0.43f, 0.12f, 0.44f, 0.26f, 0.36f, 0.40f, 0.22f, 0.46f, 0.36f, 0.51f, 0.45f, 0.64f, 0.44f, 0.82f, 0.34f, 0.94f, 0.20f, 0.96f, 0.08f, 0.88f };
            return addPath(s, n, p, 13); }
        case '4': {
            static const float p[] = { 0.38f, 0.95f, 0.38f, 0.05f, 0.07f, 0.66f, 0.48f, 0.66f };
            return addPath(s, n, p, 4); }
        case '5': {
            static const float p[] = { 0.44f, 0.05f, 0.13f, 0.05f, 0.11f, 0.44f, 0.26f, 0.40f, 0.38f, 0.44f, 0.45f, 0.58f, 0.44f, 0.78f, 0.34f, 0.93f, 0.21f, 0.96f, 0.08f, 0.88f };
            return addPath(s, n, p, 10); }
        case '6': {
            static const float p[] = { 0.42f, 0.10f, 0.30f, 0.04f, 0.18f, 0.10f, 0.10f, 0.28f, 0.08f, 0.52f, 0.09f, 0.74f, 0.16f, 0.90f, 0.27f, 0.96f, 0.39f, 0.91f, 0.45f, 0.74f, 0.42f, 0.56f, 0.31f, 0.45f, 0.18f, 0.46f, 0.09f, 0.58f };
            return addPath(s, n, p, 14); }
        case '7': {
            static const float p[] = { 0.07f, 0.05f, 0.47f, 0.05f, 0.25f, 0.96f };
            return addPath(s, n, p, 3); }
        case '8': {
            static const float p[] = {
                0.26f, 0.04f, 0.14f, 0.10f, 0.10f, 0.22f, 0.14f, 0.35f, 0.26f, 0.46f, 0.38f, 0.35f, 0.42f, 0.22f, 0.38f, 0.10f, 0.26f, 0.04f,
                0.26f, 0.46f, 0.12f, 0.56f, 0.08f, 0.72f, 0.12f, 0.88f, 0.26f, 0.96f, 0.40f, 0.88f, 0.44f, 0.72f, 0.40f, 0.56f, 0.26f, 0.46f
            };
            return addPath(s, n, p, 18); }
        case '9': {
            static const float p[] = { 0.10f, 0.90f, 0.22f, 0.96f, 0.34f, 0.90f, 0.42f, 0.72f, 0.44f, 0.48f, 0.43f, 0.26f, 0.36f, 0.10f, 0.25f, 0.04f, 0.13f, 0.09f, 0.07f, 0.26f, 0.10f, 0.44f, 0.21f, 0.55f, 0.34f, 0.54f, 0.43f, 0.42f };
            return addPath(s, n, p, 14); }
        case '.': {
            static const float p[] = { 0.13f, 0.89f, 0.135f, 0.92f };
            return addPath(s, n, p, 2); }
        case '/': {
            static const float p[] = { 0.07f, 0.98f, 0.43f, 0.02f };
            return addPath(s, n, p, 2); }
        case 'b': {
            static const float p[] = { 0.11f, 0.03f, 0.11f, 0.97f };
            static const float q[] = { 0.11f, 0.52f, 0.18f, 0.38f, 0.30f, 0.35f, 0.40f, 0.44f, 0.43f, 0.62f, 0.42f, 0.78f, 0.34f, 0.92f, 0.22f, 0.96f, 0.11f, 0.84f };
            n = addPath(s, n, p, 2);
            n = addPath(s, n, q, 9);
            return n; }
        case 'e': {
            static const float p[] = { 0.09f, 0.64f, 0.42f, 0.64f, 0.42f, 0.48f, 0.34f, 0.36f, 0.21f, 0.35f, 0.10f, 0.45f, 0.08f, 0.64f, 0.11f, 0.84f, 0.22f, 0.95f, 0.35f, 0.95f, 0.42f, 0.88f };
            return addPath(s, n, p, 11); }
        case 'a': {
            static const float p[] = { 0.41f, 0.37f, 0.41f, 0.97f };
            static const float q[] = { 0.41f, 0.54f, 0.37f, 0.40f, 0.26f, 0.35f, 0.14f, 0.40f, 0.08f, 0.55f, 0.08f, 0.76f, 0.14f, 0.90f, 0.26f, 0.96f, 0.37f, 0.90f, 0.41f, 0.78f };
            n = addPath(s, n, p, 2);
            n = addPath(s, n, q, 10);
            return n; }
        case 't': {
            static const float p[] = { 0.18f, 0.08f, 0.18f, 0.84f, 0.23f, 0.94f, 0.33f, 0.96f };
            static const float b[] = { 0.05f, 0.35f, 0.32f, 0.35f };
            n = addPath(s, n, p, 4);
            n = addPath(s, n, b, 2);
            return n; }
        case 'p': {
            static const float p[] = { 0.11f, 0.37f, 0.11f, 1.18f };
            static const float q[] = { 0.11f, 0.52f, 0.18f, 0.38f, 0.30f, 0.35f, 0.40f, 0.44f, 0.43f, 0.62f, 0.42f, 0.78f, 0.34f, 0.92f, 0.22f, 0.96f, 0.11f, 0.84f };
            n = addPath(s, n, p, 2);
            n = addPath(s, n, q, 9);
            return n; }
        case 'm': {
            static const float p[] = { 0.07f, 0.37f, 0.07f, 0.97f };
            static const float q[] = { 0.07f, 0.56f, 0.12f, 0.40f, 0.22f, 0.36f, 0.29f, 0.44f, 0.30f, 0.60f, 0.30f, 0.97f };
            static const float r[] = { 0.30f, 0.56f, 0.36f, 0.40f, 0.46f, 0.36f, 0.53f, 0.44f, 0.54f, 0.60f, 0.54f, 0.97f };
            n = addPath(s, n, p, 2);
            n = addPath(s, n, q, 6);
            n = addPath(s, n, r, 6);
            return n; }
        }
        return 0;
    }

    CHRONO_HD float charAdvance(int ch)
    {
        switch (ch) {
        case '.': return 0.30f;
        case '/': return 0.52f;
        case ' ': return 0.34f;
        case 't': return 0.46f;
        case 'e': return 0.56f;
        case 'a': return 0.56f;
        case 'm': return 0.68f;
        case 'b': case 'p': return 0.58f;
        default: return 0.58f;
        }
    }

    CHRONO_HD float stringWidth(const char *str, int n, float H, float spacing)
    {
        float w = 0.0f;
        for (int i = 0; i < n; i++) w += charAdvance(str[i]) * H * spacing;
        return w - 0.07f * H;
    }

    CHRONO_HD float glyphCov(int ch, float lx, float ly, float H, float stroke, float px)
    {
        Seg segs[kMaxSegs];
        int n = makeGlyph(ch, segs);
        if (n <= 0) return 0.0f;
        float u = lx / H, v = ly / H;
        float r = 0.5f * stroke / H;
        float pu = px / H;
        float best = 0.0f;
        for (int i = 0; i < n; i++) {
            float ax = segs[i].x1, ay = segs[i].y1, bx = segs[i].x2, by = segs[i].y2;
            float vx = bx - ax, vy = by - ay;
            float wx = u - ax, wy = v - ay;
            float len2 = vx * vx + vy * vy;
            float t = len2 > 1e-12f ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
            float qx = u - (ax + t * vx), qy = v - (ay + t * vy);
            float dist = sqrtf(qx * qx + qy * qy) - r;
            float cov = clampf(0.5f - dist / pu, 0.0f, 1.0f);
            if (cov > best) best = cov;
        }
        return best;
    }

    // xLeft / yTop are in design units; yTop is the top of the uppercase box.
    // pixX / pixY is the design-space position of the pixel being shaded.
    CHRONO_HD void drawString(RGBA &dst, const char *str, int n, float xLeft, float yTop, float H, float stroke, float spacing,
                              float cr, float cg, float cb, float alpha, float px, float pixX, float pixY)
    {
        float pen = xLeft;
        for (int i = 0; i < n; i++) {
            int ch = str[i];
            if (ch != ' ') {
                float cov = glyphCov(ch, pixX - pen, pixY - yTop, H, stroke, px);
                if (cov > 0.0005f) over(dst, cr, cg, cb, alpha * cov);
            }
            pen += charAdvance(ch) * H * spacing;
        }
    }

    CHRONO_HD void drawStringRight(RGBA &dst, const char *str, int n, float xRight, float yTop, float H, float stroke, float spacing,
                                   float cr, float cg, float cb, float alpha, float px, float pixX, float pixY)
    {
        float w = stringWidth(str, n, H, spacing);
        drawString(dst, str, n, xRight - w, yTop, H, stroke, spacing, cr, cg, cb, alpha, px, pixX, pixY);
    }

    CHRONO_HD void drawStringCenter(RGBA &dst, const char *str, int n, float xCenter, float yTop, float H, float stroke, float spacing,
                                    float cr, float cg, float cb, float alpha, float px, float pixX, float pixY)
    {
        float w = stringWidth(str, n, H, spacing);
        drawString(dst, str, n, xCenter - 0.5f * w, yTop, H, stroke, spacing, cr, cg, cb, alpha, px, pixX, pixY);
    }

    // Formats a non-negative number with a fixed number of decimals. Returns the length.
    CHRONO_HD int formatNumber(char *out, float value, int decimals)
    {
        if (!(value >= 0.0f)) value = 0.0f;
        if (value > 9999999.0f) value = 9999999.0f;
        if (decimals < 0) decimals = 0;
        if (decimals > 4) decimals = 4;
        float scale = 1.0f;
        for (int i = 0; i < decimals; i++) scale *= 10.0f;
        float rounded = floorf(value * scale + 0.5f);
        float ipf = floorf(rounded / scale);
        int frac = (int)(rounded - ipf * scale + 0.5f);
        int iv = (int)ipf;
        char tmp[16];
        int tn = 0;
        if (iv <= 0) { tmp[tn++] = '0'; }
        else {
            while (iv > 0 && tn < 12) { tmp[tn++] = (char)('0' + (iv % 10)); iv /= 10; }
        }
        int len = 0;
        for (int i = tn - 1; i >= 0; i--) out[len++] = tmp[i];
        if (decimals > 0) {
            out[len++] = '.';
            char fd[6];
            for (int i = 0; i < decimals; i++) { fd[i] = (char)('0' + (frac % 10)); frac /= 10; }
            for (int i = decimals - 1; i >= 0; i--) out[len++] = fd[i];
        }
        out[len] = 0;
        return len;
    }

    // ---------------------------------------------------------------- main shading

    CHRONO_HD RGBA shadePixel(const RenderParams &P, float bx, float by, RGBA src)
    {
        // Buffer pixel -> layer coordinates -> design coordinates.
        float lx = P.originX + (bx + 0.5f) * P.pixelToLayer;
        float ly = P.originY + (by + 0.5f) * P.pixelToLayer;
        float minDim = P.layerW < P.layerH ? P.layerW : P.layerH;
        float S = P.scale * minDim / 250.0f;
        if (S < 1e-4f) S = 1e-4f;
        float cx = P.centerX * P.layerW;
        float cy = P.centerY * P.layerH;
        float x = (lx - cx) / S;
        float y = (ly - cy) / S;
        float px = P.pixelToLayer / S;
        if (px < 1e-4f) px = 1e-4f;

        float d = sqrtf(x * x + y * y);
        float ang = atan2f(x, -y) / CHRONO_DEG;          // clockwise from up, -180..180
        if (ang < 0.0f) ang += 360.0f;

        float mBeats = P.beatsPerMeasure > 0.5f ? P.beatsPerMeasure : 1.0f;
        float beatLevel = P.beatLevel;
        float bp = P.beatPos;
        float beatInMeasure = modPos(bp, mBeats);
        float progress = beatInMeasure / mBeats;   // 0..1 through the measure
        float beatFrac = fracf(bp);                // 0..1 through the beat
        float longAng = 360.0f * beatFrac;
        float shortAng = 360.0f * bp * beatLevel / (4.0f * mBeats);

        RGBA g; g.r = 0.0f; g.g = 0.0f; g.b = 0.0f; g.a = 0.0f;

        // ---------------- Backdrop ----------------
        if (P.backdropMode == 1) {
            float cov = discCov(d, P.backdropRadius, px, px);
            over(g, P.baseColor[0], P.baseColor[1], P.baseColor[2], P.backdropOpacity * cov);
        } else if (P.backdropMode == 2) {
            over(g, P.baseColor[0], P.baseColor[1], P.baseColor[2], P.backdropOpacity);
        }

        // ---------------- Clock face ----------------
        if (P.showPulse) {
            float inner = P.ringOuter - P.ringWidth;
            float cov = bandCov(d, inner, P.ringOuter, P.ringFeather, px);
            if (cov > 0.0005f) {
                float fade = powf(clampf(1.0f - beatFrac, 0.0f, 1.0f), P.pulseFadePower);
                float pulseA = fade > P.ringBaseOpacity ? fade : P.ringBaseOpacity;
                int bi = (int)floorf(beatInMeasure + 1e-4f);
                bool accent = (bi == 0);
                float cr = accent ? P.accentColor[0] : P.contrastColor[0];
                float cg = accent ? P.accentColor[1] : P.contrastColor[1];
                float cb = accent ? P.accentColor[2] : P.contrastColor[2];
                over(g, cr, cg, cb, cov * pulseA);
            }
        }

        // Sweep trail behind the long hand.
        if (P.showTrail) {
            float delta = longAng - ang;
            if (delta < 0.0f) delta += 360.0f;
            if (delta < P.trailLength) {
                float cR = bandCov(d, P.longInner, P.longOuter, 3.5f, px);
                if (cR > 0.0005f) {
                    float t = delta / P.trailLength;
                    float fade = powf(clampf(1.0f - t, 0.0f, 1.0f), P.trailFade);
                    over(g, P.accentColor[0], P.accentColor[1], P.accentColor[2], cR * fade * P.trailOpacity);
                }
            }
        }

        // Guide ticks (cardinal lines + substep ticks).
        if (P.showTicks) {
            float tickA = 0.95f;
            for (int k = 0; k < 4; k++) {
                float ddx, ddy;
                dirCW((float)k * 90.0f, ddx, ddy);
                float cov = capsuleCov(x, y, 0.0f, 0.0f, ddx * (P.ringOuter + 3.0f), ddy * (P.ringOuter + 3.0f), 1.2f, px);
                if (cov > 0.0005f) over(g, P.contrastColor[0], P.contrastColor[1], P.contrastColor[2], cov * tickA);
            }
            int steps = (int)floorf(P.subSteps + 0.5f);
            if (steps < 1) steps = 1;
            int base = (int)floorf(mBeats + 0.5f);
            if (base < 1) base = 1;
            int numLines = base * steps;
            if (numLines <= 128) {
                for (int i = 0; i < numLines; i++) {
                    if ((i % steps) == 0) continue;
                    float a = (float)i * 360.0f / (float)numLines;
                    float ddx, ddy;
                    dirCW(a, ddx, ddy);
                    float r0 = P.ringOuter - 7.0f, r1 = P.ringOuter + 4.5f;
                    float cov = capsuleCov(x, y, ddx * r0, ddy * r0, ddx * r1, ddy * r1, 0.9f, px);
                    if (cov > 0.0005f) over(g, P.contrastColor[0], P.contrastColor[1], P.contrastColor[2], cov * 0.85f);
                }
            }
        }

        // Clock hands.
        if (P.showHands) {
            // Long hand: thin bar, one revolution per beat.
            {
                float ddx, ddy;
                dirCW(longAng, ddx, ddy);
                float hw = 0.5f * P.longWidth;
                float r0 = P.longInner + hw, r1 = P.longOuter - hw;
                float cov = capsuleCov(x, y, ddx * r0, ddy * r0, ddx * r1, ddy * r1, hw, px);
                if (cov > 0.0005f) over(g, P.accentColor[0], P.accentColor[1], P.accentColor[2], cov);
            }
            // Short hand: tapered wedge, one revolution per measure.
            {
                float ddx, ddy, tx, ty;
                dirCW(shortAng, ddx, ddy);
                tx = -ddy; ty = ddx; // tangent (clockwise)
                float u = x * tx + y * ty;
                float r = x * ddx + y * ddy;
                float span = P.shortOuter - P.shortInner;
                if (span > 0.001f && r > P.shortInner - px * 2.0f && r < P.shortOuter + px * 2.0f) {
                    float t = clampf((r - P.shortInner) / span, 0.0f, 1.0f);
                    float halfW = 0.5f * P.shortWidth * (1.0f - P.shortTaper * t);
                    float slope = 0.5f * P.shortWidth * P.shortTaper / span;
                    float dSide = (halfW - fabsf(u)) / sqrtf(1.0f + slope * slope);
                    float dRad = (r - P.shortInner) < (P.shortOuter - r) ? (r - P.shortInner) : (P.shortOuter - r);
                    float cov = clampf((dSide < dRad ? dSide : dRad) / px + 0.5f, 0.0f, 1.0f);
                    if (cov > 0.0005f) over(g, P.accentColor[0], P.accentColor[1], P.accentColor[2], cov);
                }
            }
        }

        // ---------------- Quadrant dial (Sound Sync) ----------------
        if (P.showQuad) {
            float R = P.quadRadius;
            float lw = P.quadLineWidth;
            float handDeg = 360.0f * progress;
            int q = (int)floorf(progress * 4.0f);
            if (q < 0) q = 0; if (q > 3) q = 3;
            // wedge
            if (handDeg > (float)q * 90.0f + 0.02f) {
                float wc = sectorCov(x, y, (float)q * 90.0f, handDeg, R, px, px);
                if (wc > 0.0005f)
                    over(g, P.qColors[q][0], P.qColors[q][1], P.qColors[q][2], wc * P.quadWedgeOpacity);
            }
            // circle outline
            {
                float cov = bandCov(d, R - lw, R, px, px);
                if (cov > 0.0005f) over(g, P.textColor[0], P.textColor[1], P.textColor[2], cov * 0.92f);
            }
            // 4 cardinal ticks
            for (int k = 0; k < 4; k++) {
                float ddx, ddy;
                dirCW((float)k * 90.0f, ddx, ddy);
                float r0 = R - P.quadTickLen, r1 = R;
                float cov = capsuleCov(x, y, ddx * r0, ddy * r0, ddx * r1, ddy * r1, 1.7f, px);
                if (cov > 0.0005f) over(g, P.textColor[0], P.textColor[1], P.textColor[2], cov * 0.95f);
            }
            // 4 diagonal ticks
            for (int k = 0; k < 4; k++) {
                float ddx, ddy;
                dirCW(45.0f + (float)k * 90.0f, ddx, ddy);
                float r0 = R - P.quadTickLen * 0.92f, r1 = R;
                float cov = capsuleCov(x, y, ddx * r0, ddy * r0, ddx * r1, ddy * r1, 1.1f, px);
                if (cov > 0.0005f) over(g, P.textColor[0], P.textColor[1], P.textColor[2], cov * 0.60f);
            }
            // rotating hand line
            {
                float ddx, ddy;
                dirCW(handDeg, ddx, ddy);
                float cov = capsuleCov(x, y, 0.0f, 0.0f, ddx * (R - 0.5f), ddy * (R - 0.5f), 0.5f * P.quadHandWidth, px);
                if (cov > 0.0005f) over(g, P.textColor[0], P.textColor[1], P.textColor[2], cov * 0.97f);
            }
        }

        // ---------------- Text: clock (clk) ----------------
        float tr = P.textColor[0], tg = P.textColor[1], tb = P.textColor[2];
        if (P.showClockText) {
            char buf[24];
            // Big beat-in-measure readout (right aligned, ending at x=44).
            {
                float shortMod = modPos(shortAng, 360.0f);
                float readout = (shortMod / 360.0f) * floorf(mBeats);
                int len = formatNumber(buf, readout, P.beatDecimals);
                drawStringRight(g, buf, len, 44.0f, -5.0f - 32.0f, 32.0f, 4.5f, 1.08f, tr, tg, tb, 1.0f, px, x, y);
            }
            if (P.showLabels) {
                char slash = '/';
                drawStringRight(g, &slash, 1, 59.0f, -6.0f - 22.0f, 22.0f, 3.1f, 1.0f, tr, tg, tb, 1.0f, px, x, y);
                char mbuf[16];
                int mlen = formatNumber(mbuf, floorf(mBeats + 0.5f), 0);
                drawStringRight(g, mbuf, mlen, 78.0f, -6.0f - 22.0f, 22.0f, 3.1f, 1.0f, tr, tg, tb, 1.0f, px, x, y);
                static const char kBeat[] = { 'b', 'e', 'a', 't' };
                static const char kBpm[] = { 'b', 'p', 'm' };
                drawStringRight(g, kBeat, 4, -9.0f, 19.0f - 14.0f, 14.0f, 1.65f, 1.05f, tr, tg, tb, 1.0f, px, x, y);
                drawStringRight(g, kBpm, 3, 57.0f, 19.0f - 14.0f, 14.0f, 1.65f, 1.05f, tr, tg, tb, 1.0f, px, x, y);
            }
            // Bottom numbers: total beats and BPM.
            {
                char buf2[24];
                float totalBeat = floorf(bp * beatLevel / 4.0f + 1e-4f);
                int len = formatNumber(buf2, totalBeat, 0);
                drawStringRight(g, buf2, len, -8.0f, 51.0f - 23.0f, 23.0f, 2.7f, 1.08f, tr, tg, tb, 1.0f, px, x, y);
                float bpm = P.bpmNow > 0.0f ? P.bpmNow : 0.0f;
                len = formatNumber(buf2, floorf(bpm + 0.5f), 0);
                drawStringRight(g, buf2, len, 57.0f, 51.0f - 23.0f, 23.0f, 2.7f, 1.08f, tr, tg, tb, 1.0f, px, x, y);
            }
        }

        // ---------------- Text: quadrant dial (Sound Sync) ----------------
        if (P.showQuadText) {
            char buf[24];
            // Top: measure progress 0-100.
            {
                int len = formatNumber(buf, floorf(progress * 100.0f + 0.5f), 0);
                drawStringCenter(g, buf, len, 0.0f, -63.0f - 21.0f, 21.0f, 3.9f, 1.14f, tr, tg, tb, 1.0f, px, x, y);
            }
            // Center: percentage at the start of the current beat.
            {
                float v = floorf(beatInMeasure + 1e-4f) / mBeats * 100.0f;
                int len = formatNumber(buf, v, 0);
                drawStringCenter(g, buf, len, 0.0f, 16.0f - 25.0f, 25.0f, 4.3f, 1.08f, tr, tg, tb, 1.0f, px, x, y);
            }
            // Bottom-left upper: total beat count (+1).
            {
                int len = formatNumber(buf, floorf(bp + 1e-4f) + 1.0f, 0);
                drawStringRight(g, buf, len, -12.0f, 80.0f - 23.0f, 23.0f, 3.4f, 1.06f, tr, tg, tb, 1.0f, px, x, y);
            }
            // Bottom-left lower: measure count (+1).
            {
                int len = formatNumber(buf, floorf(bp / mBeats + 1e-4f) + 1.0f, 0);
                drawStringRight(g, buf, len, -12.0f, 116.0f - 21.0f, 21.0f, 3.0f, 1.06f, tr, tg, tb, 1.0f, px, x, y);
            }
            // Bottom-right big: beat within the measure (1-based).
            {
                float v = floorf(beatInMeasure + 1e-4f) + 1.0f;
                int len = formatNumber(buf, v, 0);
                drawStringCenter(g, buf, len, 39.0f, 110.0f - 44.0f, 44.0f, 5.9f, 1.06f, tr, tg, tb, 1.0f, px, x, y);
            }
        }

        // Master opacity.
        float op = clampf(P.opacity, 0.0f, 1.0f);
        if (op < 1.0f) { g.r *= op; g.g *= op; g.b *= op; g.a *= op; }

        RGBA out;
        if (P.overSource) {
            out = overPremul(g, src);
        } else {
            out = g;
        }
        out.r = clampf(out.r, 0.0f, 1.0f);
        out.g = clampf(out.g, 0.0f, 1.0f);
        out.b = clampf(out.b, 0.0f, 1.0f);
        out.a = clampf(out.a, 0.0f, 1.0f);
        return out;
    }

} // namespace chrono

