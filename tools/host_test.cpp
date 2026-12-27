// SPDX-License-Identifier: GPL-3.0-or-later
// Stand in for AE host callbacks without loading a project.
#include "ChronoBeat.cpp"
#include <cassert>
#include <cstdio>
int calls = 0, reads = 0, mode = 0, added = 0;
PF_ParamUtilsSuite3 utils{};
int unitChoice = 0, numerator = 0;
bool mapped = false;
int main()
{
    static_assert(PF_VERSION(2, 4, 1, PF_Stage_RELEASE, 1) == 1183233, "version");
    char buf[256];
    assert(!strcmp(HostLabel(0, L"節奏", "Tempo", buf), "Tempo"));
    for (UINT page : {950u, 936u}) {
        wchar_t text[64];
        auto value = HostLabel(page, L"節奏", "Tempo", buf);
        assert(MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, value, -1, text, 64));
        assert(!wcscmp(text, L"節奏"));
    }
    SPBasicSuite sp{};
    sp.AcquireSuite = [](const char *, int32, const void **p) -> SPErr {
        *p = &utils;
        return 0;
    };
    sp.ReleaseSuite = [](const char *, int32) -> SPErr { return 0; };
    utils.PF_GetKeyframeCount = [](PF_ProgPtr, PF_ParamIndex id, PF_KeyIndex *n) -> PF_Err {
        assert(!mapped); // the MIDI path must never scan historical keyframes
        *n = mode == 2 ? -1 : 1;
        if (id != P_BPM) *n = mode == 5 ? 2 : -1;
        return 0;
    };
    utils.PF_KeyIndexToTime = [](PF_ProgPtr, PF_ParamIndex id, PF_KeyIndex k, A_long *t, A_u_long *s) -> PF_Err {
        *t = id == P_BPM ? 1 : (k ? 6 : 3);
        *s = 2;
        return 0;
    };
    PF_InData in{};
    in.pica_basicP = &sp;
    in.inter.checkout_param = [](PF_ProgPtr, PF_ParamIndex id, A_long t, A_long, A_u_long, PF_ParamDef *p) -> PF_Err {
        if (mode == 3)
            return PF_Err_BAD_CALLBACK_PARAM;
        calls++;
        if (mode >= 4) {
            if (id == P_DENOMINATOR) p->u.pd.value = mode == 5 ? (t < 1500 ? 4 : 5) : unitChoice;
            if (id == P_BEATS) p->u.fs_d.value = mode == 5 ? (t < 1500 ? 3 : t < 3000 ? 6 : 7) : numerator;
            if (id == P_BPM) p->u.fs_d.value = 120;
            if (id == P_MIDI_ENABLE) p->u.bd.value = mapped;
            if (id == P_MIDI_TOTAL) p->u.fs_d.value = 100009.25;
            if (id == P_MIDI_ORIGIN) p->u.fs_d.value = 100006.125;
            if (id == P_MIDI_BAR) p->u.fs_d.value = 25001;
            return 0;
        }
        if (id == P_BPM)
            p->u.fs_d.value = mode == 1 ? (t < 500 ? 120 : 240) : 120 + t * 0.06;
        return 0;
    };
    in.inter.checkin_param = [](PF_ProgPtr, PF_ParamDef *) -> PF_Err {
        reads++;
        return 0;
    };
    in.inter.abort = [](PF_ProgPtr) -> PF_Err { return 0; };
    in.inter.add_param = [](PF_ProgPtr, PF_ParamIndex, PF_ParamDefPtr param) -> PF_Err {
        assert(++added == param->uu.id);
        return 0;
    };
    in.time_scale = 1000;
    in.current_time = 1000;
    in.local_time_step = 10;
    in.width = 1001;
    in.height = 801;
    in.downsample_x = {1, 2};
    in.downsample_y = {1, 4};
    PF_OutData out{};
    assert(!ParamsSetup(&in, &out, nullptr, nullptr));
    assert(added == 78 && out.num_params == 79);
    for (int style = 1; style <= 7; ++style) {
        assert(Visible(P_TOP_CLOCK, style, false, false, false) == (style == 1 || style == 7));
        assert(Visible(P_TOP_QUAD, style, false, false, false) == (style >= 6));
        for (int id = 71; id <= 78; ++id)
            assert(Visible(id, style, false, false, false) == (style == (id - 71)/2 + 2));
    }
    Parameters p(&in);
    assert(fabs(p.animatedBeats(&out) - 2.5) < 1e-6);
    in.current_time = -1000;
    assert(fabs(p.animatedBeats(&out) + 1.5) < 1e-6);
    in.current_time = 1000;
    mode = 1;
    assert(fabs(p.animatedBeats(&out) - 3) < 1e-6);
    mode = 2;
    assert(fabs(p.animatedBeats(&out) - 2.5) < 1e-6);
    PF_PreRenderInput pi{};
    pi.output_request.rect = {-5, 30, 800, 210};
    PF_PreRenderOutput po{};
    PF_PreRenderExtra pre{&pi, &po, nullptr};
    assert(!PreRender(&in, &out, &pre));
    assert(po.result_rect.left == 0 && po.result_rect.top == 30 && po.result_rect.right == 501 &&
           po.result_rect.bottom == 201);
    po.delete_pre_render_data_func(po.pre_render_data);
    mode = 3;
    assert(EffectMain(PF_Cmd_SMART_PRE_RENDER, &in, &out, nullptr, nullptr, &pre) == PF_Err_BAD_CALLBACK_PARAM);
    // One full notated bar at 120 quarter notes per minute.
    mode = 4;
    for (unitChoice = 2; unitChoice <= 8; ++unitChoice) {
        const int d = 1 << (unitChoice - 2);
        for (numerator = 1; numerator <= 32; ++numerator) {
            in.time_scale = 64000;
            in.current_time = 128000 * numerator / d;
            RenderParams r{};
            p.timing(r, &out);
            assert(r.denominator == d && r.beatsPerMeasure == numerator);
            assert(r.beatPos == numerator && chrono::prepare(r).downbeat);
        }
    }
    // 3/4 -> 6/8 -> 7/8: simultaneous keys must not create extra bars.
    mode = 5;
    in.time_scale = 1000;
    for (int tick : {1499, 1500, 2999, 3000, 3250}) {
        in.current_time = tick;
        RenderParams r{};
        p.timing(r, &out);
        assert(r.barOffset == tick / 1500);
        assert(r.totalOffset == (tick < 1500 ? 0 : tick < 3000 ? 3 : 9));
        assert(std::abs(r.beatPos - (tick % 1500) * (tick < 1500 ? .002 : .004)) < 1e-9);
    }
    mode = 4;
    mapped = true;
    unitChoice = 5;
    numerator = 7;
    RenderParams r{};
    p.timing(r, &out);
    assert(r.denominator == 8 && r.beatPos == 3.125 && r.barOffset == 25001 && r.totalOffset == 100006.125);
    assert(calls == reads);
    PF_PixelFloat src[2] = {{1, 2, -.1f, .2f}, {1, .2f, .3f, .4f}}, dst[16] = {};
    PF_EffectWorld source{}, dest{};
    source.data = (PF_Pixel *)src;
    source.width = 2;
    source.height = 1;
    source.rowbytes = sizeof(src);
    dest.data = (PF_Pixel *)dst;
    dest.width = 4;
    dest.height = 4;
    dest.rowbytes = 4 * sizeof(PF_PixelFloat);
    RenderJob job{&in, &source, &dest, -1, -2, {}};
    job.frame.p.overSource = 1;
    for (int y = 0; y < 4; ++y)
        RenderRow<PF_PixelFloat, 1>(&job, 0, y, 4);
    assert(dst[9].red == 2 && dst[9].green == -.1f && dst[10].red == .2f);
    for (int x = 0; x < 16; ++x)
        if (x != 9 && x != 10)
            assert(!dst[x].alpha);
    printf("PASS AE mock, %d params and %d checkins\n", added, reads);
}
