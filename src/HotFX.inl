// SPDX-License-Identifier: GPL-3.0-or-later
// Appended to the shared renderer by tools/build_hotfx.py.
enum Controls {
    STYLE,
    BPM,
    OFFSET,
    METER,
    SWING,
    REVERSE,
    CENTER,
    SCALE,
    MIX,
    OVER,
    READOUT,
    ACCENT,
    INK,
    BACK,
    AUDIO_AMOUNT,
    AUDIO_LAYER,
    GROUP_METER,
    UNIT
};
static const HotFXParam controls[] = {
    HotFXPopup("Style", "Clock|Sound Sync|Hybrid|Timeline|Orbit|Bounce|Pendulum", 1),
    HotFXFloat("BPM", 128, 1, 999, 40, 220, 2),
    HotFXFloat("Beat Offset", 0, -9999, 9999, -4, 4, 3),
    HotFXFloat("Beats per Bar", 4, 1, 32),
    HotFXFloat("Swing", 50, 50, 75, 50, 75, 0, HOTFX_FLOAT_PERCENT),
    HotFXCheckbox("Reverse", 0),
    HotFXPoint("Center", 50, 50),
    HotFXFloat("Scale", 95, 1, 800, 10, 200, 0, HOTFX_FLOAT_PERCENT),
    HotFXFloat("Opacity", 100, 0, 100, 0, 100, 0, HOTFX_FLOAT_PERCENT | HOTFX_OPEN),
    HotFXCheckbox("Over Source", 1),
    HotFXPopup("Readout", "Auto|Clock|Bar|Off", 1),
    HotFXColor("Accent", 1, .23f, .16f),
    HotFXColor("Ink", .93f, .98f, 1),
    HotFXFloat("Backdrop", 90, 0, 100, 0, 100, 0, HOTFX_FLOAT_PERCENT),
    HotFXFloat("Audio Pulse", 0, 0, 100, 0, 100, 0, HOTFX_FLOAT_PERCENT),
    HotFXLayer("Audio Source"),
    HotFXGroup("Meter"),
    HotFXPopup("Beat Unit", "Legacy|1/1|1/2|1/4|1/8|1/16|1/32|1/64", 1),
    HotFXGroupEnd(),
    HotFXEnd()};
static const HotFXDesc2 desc = {HOTFX_API_VERSION_4, "ChronoBeat 2", controls};
HOTFX_EXPORT const HotFXDesc2 *hotfx_describe2() { return &desc; }
HOTFX_EXPORT int hotfx_supervise(HotFXSupervise *s) {
    s->hidden[AUDIO_LAYER] = s->v[AUDIO_AMOUNT].f <= 0;
    return 0;
}
HOTFX_EXPORT int hotfx_prepare(const HotFXPrepareContext *c, HotFXPlan *plan) {
    if (c->v[AUDIO_AMOUNT].f > 0) {
        plan->numAudio = 1;
        plan->audio[0] = {AUDIO_LAYER, -.02f, .04f, 1};
    }
    return 0;
}
HOTFX_EXPORT int hotfx_render2(const HotFXContext2 *ctx) {
    const auto *v = ctx->v;
    RenderParams p = {};
    p.layerW = (float)ctx->layerSize[0];
    p.layerH = (float)ctx->layerSize[1];
    p.pixelToLayer = 1 / ctx->downsample[0];
    p.pixelToLayerY = 1 / ctx->downsample[1];
    p.originX = ctx->bufferOrigin[0] * p.pixelToLayer;
    p.originY = ctx->bufferOrigin[1] * p.pixelToLayerY;
    p.centerX = (v[CENTER].point[0] + ctx->bufferOrigin[0]) * p.pixelToLayer / p.layerW;
    p.centerY = (v[CENTER].point[1] + ctx->bufferOrigin[1]) * p.pixelToLayerY / p.layerH;
    p.bpmNow = v[BPM].f;
    p.denominator = v[UNIT].i >= 2 && v[UNIT].i <= 8 ? 1 << (v[UNIT].i - 2) : 0;
    const double quarters = ctx->time * (double)p.bpmNow / 60;
    p.beatPos = quarters * (p.denominator ? p.denominator * .25 : 1) + v[OFFSET].f;
    p.beatsPerMeasure = v[METER].f;
    p.swing = v[SWING].f * .01f;
    p.reverse = v[REVERSE].i;
    p.scale = v[SCALE].f * .01f;
    if (ctx->numAudio && ctx->audio[0].valid)
        p.scale *= 1 + .0015f * v[AUDIO_AMOUNT].f * fminf(1, 4 * ctx->audio[0].level);
    p.opacity = v[MIX].f * .01f;
    p.overSource = v[OVER].i;
    p.beatLevel = 4;
    p.subSteps = 4;
    p.backdropMode = 1;
    p.backdropRadius = 100;
    p.backdropOpacity = v[BACK].f * .01f;
    p.baseColor[0] = .035f;
    p.baseColor[1] = .055f;
    p.baseColor[2] = .10f;
    for (int i = 0; i < 3; ++i) {
        p.textColor[i] = p.contrastColor[i] = v[INK].color[i];
        p.accentColor[i] = v[ACCENT].color[i];
        for (int q = 0; q < 4; ++q)
            p.qColors[q][i] = (q % 2 ? p.textColor[i] : p.accentColor[i]) * (q < 2 ? .85f : .55f);
    }
    p.style = v[STYLE].i > 3 ? v[STYLE].i - 3 : 0;
    p.showTicks = p.showPulse = p.showHands = p.showTrail = v[STYLE].i != 2;
    p.ringOuter = p.longOuter = 100;
    p.ringWidth = 14;
    p.ringFeather = 1;
    p.pulseFadePower = 2;
    p.ringBaseOpacity = .12f;
    p.longInner = 59;
    p.longWidth = 4;
    p.shortInner = 54;
    p.shortOuter = 84;
    p.shortWidth = 9;
    p.shortTaper = .9f;
    p.trailLength = 78;
    p.trailOpacity = .95f;
    p.trailFade = 1.7f;
    p.showQuad = v[STYLE].i == 2 || v[STYLE].i == 3;
    p.quadRadius = 49;
    p.quadLineWidth = 1.8f;
    p.quadTickLen = 11;
    p.quadHandWidth = 2.8f;
    p.quadWedgeOpacity = .7f;
    int mode = v[READOUT].i == 1 ? (p.showQuad ? 3 : 2) : v[READOUT].i;
    p.showClockText = mode == 2;
    p.showQuadText = mode == 3;
    p.showLabels = 1;
    p.beatDecimals = 2;
    const auto frame = chrono::prepare(p);
    HotFXParallel(ctx, ctx->height, [&](int begin, int end) {
        for (int y = begin; y < end; y++) {
            const float *in = ctx->src + y * ctx->stride;
            float *out = ctx->dst + y * ctx->stride;
            for (int x = 0; x < ctx->width; ++x, in += 4, out += 4) {
                float a = in[3];
                auto o = chrono::shadePixel(frame, (float)x, (float)y, {in[0] * a, in[1] * a, in[2] * a, a});
                float inv = 1 / fmaxf(o.a, 1.e-20f);
                out[0] = o.r * inv;
                out[1] = o.g * inv;
                out[2] = o.b * inv;
                out[3] = o.a;
            }
        }
    });
    return 0;
}
