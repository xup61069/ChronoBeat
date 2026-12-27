// SPDX-License-Identifier: GPL-3.0-or-later
// Stand in for AE host callbacks without loading a project.
#include "ChronoBeat.cpp"
#include <cassert>
#include <cstdio>
int calls = 0, reads = 0, mode = 0, added = 0;
PF_ParamUtilsSuite3 utils{};
int main()
{
    static_assert(PF_VERSION(2, 0, 0, PF_Stage_RELEASE, 1) == 1050113, "version");
    SPBasicSuite sp{};
    sp.AcquireSuite = [](const char *, int32, const void **p) -> SPErr {
        *p = &utils;
        return 0;
    };
    sp.ReleaseSuite = [](const char *, int32) -> SPErr { return 0; };
    utils.PF_GetKeyframeCount = [](PF_ProgPtr, PF_ParamIndex, PF_KeyIndex *n) -> PF_Err {
        *n = mode == 2 ? -1 : 1;
        return 0;
    };
    utils.PF_KeyIndexToTime = [](PF_ProgPtr, PF_ParamIndex, PF_KeyIndex, A_long *t, A_u_long *s) -> PF_Err {
        *t = 1;
        *s = 2;
        return 0;
    };
    PF_InData in{};
    in.pica_basicP = &sp;
    in.inter.checkout_param = [](PF_ProgPtr, PF_ParamIndex id, A_long t, A_long, A_u_long, PF_ParamDef *p) -> PF_Err {
        if (mode == 3)
            return PF_Err_BAD_CALLBACK_PARAM;
        calls++;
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
    assert(added == 62 && out.num_params == 63);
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
