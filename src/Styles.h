// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside namespace chrono after the shared coverage functions.
CHRONO_HD float pill(float x, float y, float w, float h, float radius, float px) {
    float a = fabsf(x) - w + radius, b = fabsf(y) - h + radius;
    float inside = fminf(0, fmaxf(a, b));
    a = fmaxf(0, a);
    b = fmaxf(0, b);
    return discCov(sqrtf(a * a + b * b) + inside, radius, px, px);
}

CHRONO_HD float dotAt(float x, float y, float radius, float px) {
    return discCov(sqrtf(x * x + y * y), radius, px, px);
}

CHRONO_HD void drawStyle(const Frame &f, RGBA &g, float x, float y) {
    const auto &p = f.p;
    const float *ink = p.contrastColor, *accent = p.accentColor;
    const float px = f.px;
    const float impact = (1 - f.phase) * (1 - f.phase);
    const float back = p.backdropMode == 1 ? p.backdropOpacity : 0;
    if (p.style == 1 || p.style == 3) {
        const float span = 200.f / f.beats;
        int n = (int)clampf(floorf((x + 100) / span), 0.f, float(f.beats - 1));
        float local = x + 100 - (n + .5f) * span;
        float halfWidth = .5f * span - fminf(2, .1f * span);
        bool active = n == f.current;
        if (p.style == 1) {
            // Segmented transport with a continuous playhead and sub-beat ruler.
            if (fabsf(y) > 46 + px)
                return;
            paint(g, p.baseColor, back * pill(x, y, 114, 45, 11, px));
            float h = p.styleA * .5f, w = p.styleB * .5f;
            float mask = pill(local, y - 3, halfWidth, h, fminf(h, fminf(3, halfWidth)), px);
            float cursor = 200 * f.progress - 100;
            paint(g, ink, .22f * mask);
            paint(g, accent, mask * clampf((cursor - x) / px + .5f, 0, 1));
            if (y > 18 - px && y < 34 + px && fabsf(x) < 101 + px) {
                float tick = tickDelta((x + 100) / span);
                float main = pill(tick * span, y - 26, .92f, 7, .85f, px);
                float minor = 0;
                if (span / f.steps > 2.5f)
                    minor = pill(tickDelta(tick * f.steps) * span / f.steps, y - 23, .55f, 4, .5f, px);
                paint(g, ink, fmaxf(main, .65f * minor));
            }
            paint(g, ink, pill(x - cursor, y - 3, w, h + 3, fminf(w, 1), px));
            paint(g, ink, dotAt(x - cursor, y - 3 - h - 3, w + 1 + impact, px));
        } else {
            // Pad height responds to impact. Reuse the ball's exact position
            // for its floor shadow so repeated or reversed frames are stable.
            paint(g, p.baseColor, back * pill(x, y, 114, 89, 15, px));
            float height = active ? 6 + impact * 3 : 4;
            float pad = pill(local, y - 34, halfWidth, height, fminf(halfWidth, 3), px);
            paint(g, active ? accent : ink, pad * (active ? 1.f : .54f));
            paint(g, ink, pill(local, y - 45, 1.3f, 1.3f, 1.3f, px));
            float dx = x - f.moving.x, dy = y - f.moving.y;
            float ball = p.styleB;
            float lift = (29 - ball - f.moving.y) / 88;
            paint(g, p.baseColor, (.7f - lift * .5f) * dotAt(dx, (y - 34) * 3, .8f*ball + lift*6, px));
            paint(g, accent, .22f * dotAt(dx, dy, ball + 4 + impact * 4, px));
            paint(g, accent, dotAt(dx, dy, ball, px));
            paint(g, ink, .93f * dotAt(dx + .28f*ball, dy + .33f*ball, .26f*ball, px));
        }
        return;
    }
    if (p.style == 2) {
        float d = sqrtf(x * x + y * y);
        paint(g, p.baseColor, back * discCov(d, 108, px, px));
        if (d < 51 - px || d > 110 + px)
            return;
        float turn = atan2f(x, -y) / 6.28318530718f;
        if (turn < 0)
            turn += 1;
        float pos = turn * f.beats;
        int station = (int)floorf(pos + .5f);
        if (station == f.beats)
            station = 0;
        float inner = bandCov(d, 55, 59, px, px);
        paint(g, ink, .20f * inner);
        if (turn < f.progress)
            paint(g, accent, inner);
        paint(g, ink, .3f * bandCov(d, 79, 80.5f, px, px));
        float r = p.styleA;
        float delta = tickDelta(pos) * 6.28318530718f / f.beats;
        float dist = sqrtf(fmaxf(0, (d - 80) * (d - 80) + 160 * d * (1 - cosf(delta))));
        bool current = station == f.current;
        if (current)
            paint(g, accent, .32f * discCov(dist, r * (1.5f + .45f * impact), px, px));
        paint(g, p.baseColor, discCov(dist, r + 1, px, px));
        paint(g, current ? accent : ink, discCov(dist, r, px, px) * (station > f.current ? .44f : 1.f));
        if (!current)
            paint(g, p.baseColor, discCov(dist, r * .58f, px, px));
        paint(g, accent, dotAt(x - 100 * f.dial.x, y - 100 * f.dial.y, p.styleB, px));
        paint(g, ink, dotAt(x - 100 * f.dial.x, y - 100 * f.dial.y, .37f*p.styleB, px));
        return;
    }

    // Mechanical metronome. A cosine swing reaches an extremum on each beat.
    paint(g, p.baseColor, back * pill(x, y, 103, 111, 18, px));
    float rel = y - 51, d = sqrtf(x * x + rel * rel);
    if (rel < 0 && d > 116 - px && d < 148 + px) {
        float angle = atan2f(x, -rel) / (p.styleA * CHRONO_DEG);
        if (fabsf(angle) < 1.02f) {
            paint(g, ink, .52f * bandCov(d, 128, 129.5f, px, px));
            float tick = tickDelta(angle * 8);
            float inner = fabsf(tickDelta(angle * 2)) < .1f ? 118.f : 123.f;
            paint(g, ink, pill(tick * (16 * p.styleA * CHRONO_DEG), (d - (128 + inner) * .5f), .95f, (128 - inner) * .5f, .8f, px));
        }
    }
    for (int k = -1; k <= 1; k += 2) {
        float sign = (float)k;
        paint(g, ink, .45f * capsuleCov(x, y, sign * 47, 60, sign * 14, -35, 1.6f, px));
        paint(g, ink, .9f * dotAt(x - sign * 139 * f.start.x, rel - 139 * f.start.y, 3.1f, px));
    }
    paint(g, ink, .6f * capsuleCov(x, y, -14, -35, 14, -35, 1.6f, px));
    paint(g, ink, pill(x, y - 63, 61, 3, 2, px));
    float u = side(f.moving, x, rel), v = along(f.moving, x, rel);
    paint(g, accent, capsuleCov(u, v, 0, 0, 0, 112, 2.6f, px));
    paint(g, ink, pill(u, v - p.styleB, 12, 9, 3, px));
    paint(g, p.baseColor, pill(u, v - p.styleB, 8, 1, 1, px));
    paint(g, accent, dotAt(u, v - 113, 5 + impact * 2, px));
    paint(g, ink, dotAt(x, rel, 10, px));
    paint(g, p.baseColor, dotAt(x, rel, 6, px));
    paint(g, accent, dotAt(x, rel, 3, px));
}
