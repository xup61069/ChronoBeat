// ChronoBeat - After Effects effect plug-in
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// GPU accelerated (CUDA via the AE GPU device suite) with a shared CPU fallback.

#include "ChronoBeat.h"

#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_EffectCBSuites.h"
#include "AE_EffectGPUSuites.h"
#include "AE_Macros.h"
#include "AE_PluginData.h"
#include "Param_Utils.h"
#include "AEFX_SuiteHelper.h"
#include "AEGP_SuiteHandler.h"
#include "Smart_Utils.h"

#include "ChronoParams.h"
#include "RenderCore.h"
#include "gpu/ChronoKernelImage.h"

#include <algorithm>
#include <vector>
#include <windows.h>
#include <math.h>
#include <new>
#include <memory>
#include "AE_EffectSuites.h"

static void Check(PF_Err err)
{
    if (err) throw err;
}

// CUDA driver API (loaded dynamically so the plug-in has no link-time CUDA dependency)

typedef int CUresult;
typedef struct CUmod_st *CUmodule;
typedef struct CUfunc_st *CUfunction;
typedef struct CUctx_st *CUcontext;
typedef struct CUstream_st *CUstream;

typedef CUresult (__stdcall *PFN_cuModuleLoadDataEx)(CUmodule *, const void *, unsigned int, int *, void **);
typedef CUresult (__stdcall *PFN_cuModuleGetFunction)(CUfunction *, CUmodule, const char *);
typedef CUresult (__stdcall *PFN_cuModuleUnload)(CUmodule);
typedef CUresult (__stdcall *PFN_cuLaunchKernel)(CUfunction, unsigned int, unsigned int, unsigned int,
                                                  unsigned int, unsigned int, unsigned int,
                                                  unsigned int, CUstream, void **, void **);
typedef CUresult (__stdcall *PFN_cuCtxPushCurrent)(CUcontext);
typedef CUresult (__stdcall *PFN_cuCtxPopCurrent)(CUcontext *);

struct CudaDriver
{
    bool loaded;
    PFN_cuModuleLoadDataEx cuModuleLoadDataEx;
    PFN_cuModuleGetFunction cuModuleGetFunction;
    PFN_cuModuleUnload cuModuleUnload;
    PFN_cuLaunchKernel cuLaunchKernel;
    PFN_cuCtxPushCurrent cuCtxPushCurrent;
    PFN_cuCtxPopCurrent cuCtxPopCurrent;
};

static CudaDriver LoadCudaDriver()
{
    CudaDriver d{};
    HMODULE h = LoadLibraryExW(L"nvcuda.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!h) return d;
    d.cuModuleLoadDataEx = (PFN_cuModuleLoadDataEx)GetProcAddress(h, "cuModuleLoadDataEx");
    d.cuModuleGetFunction = (PFN_cuModuleGetFunction)GetProcAddress(h, "cuModuleGetFunction");
    d.cuModuleUnload = (PFN_cuModuleUnload)GetProcAddress(h, "cuModuleUnload");
    d.cuLaunchKernel = (PFN_cuLaunchKernel)GetProcAddress(h, "cuLaunchKernel");
    d.cuCtxPushCurrent = (PFN_cuCtxPushCurrent)GetProcAddress(h, "cuCtxPushCurrent_v2");
    if (!d.cuCtxPushCurrent) d.cuCtxPushCurrent = (PFN_cuCtxPushCurrent)GetProcAddress(h, "cuCtxPushCurrent");
    d.cuCtxPopCurrent = (PFN_cuCtxPopCurrent)GetProcAddress(h, "cuCtxPopCurrent_v2");
    if (!d.cuCtxPopCurrent) d.cuCtxPopCurrent = (PFN_cuCtxPopCurrent)GetProcAddress(h, "cuCtxPopCurrent");
    d.loaded = d.cuModuleLoadDataEx && d.cuModuleGetFunction && d.cuModuleUnload &&
               d.cuLaunchKernel && d.cuCtxPushCurrent && d.cuCtxPopCurrent;
    return d;
}

static CudaDriver &Cuda()
{
    static CudaDriver drv = LoadCudaDriver();
    return drv;
}

struct CudaScope
{
    bool active;
    explicit CudaScope(CUcontext ctx) : active(ctx && Cuda().cuCtxPushCurrent(ctx) == 0) {}
    ~CudaScope() {
        CUcontext popped = nullptr;
        if (active) Cuda().cuCtxPopCurrent(&popped);
    }
};

struct CudaGpuData
{
    CUmodule module;
    CUfunction kernel;
    CUcontext ctx;
};

// ---------------------------------------------------------------------------------------------
// Parameter helpers

// Consume values only after a successful checkout. Never keep a host-owned
// reference after checkin, even when evaluating many samples of a BPM curve.
class Parameters
{
    PF_InData *host;

    template<class Extract>
    auto read(int id, A_long tick, Extract extract) const
    {
        PF_ParamDef pd{};
        Check(PF_CHECKOUT_PARAM(host, id, tick, host->time_step, host->time_scale, &pd));
        const auto result = extract(pd);
        Check(PF_CHECKIN_PARAM(host, &pd));
        return result;
    }

    double bpm(A_long tick) const
    {
        return read(P_BPM, tick, [](const PF_ParamDef &p) { return double(p.u.fs_d.value); });
    }

    // Symmetric Gauss-Legendre quadrature inside each key interval. Interior
    // points avoid sampling the next value at a Hold key. Round ties as a
    // pair so a linear ramp stays exact at the host's tick precision.
    double interval(A_long a, A_long b) const
    {
        constexpr double nodes[] = {0.1834346425, 0.5255324099, 0.7966664774, 0.9602898565};
        constexpr double weights[] = {0.3626837834, 0.3137066459, 0.2223810345, 0.1012285363};
        const double width = double(b) - a;
        if (width <= 1) return width * bpm(a);
        double sum = 0;
        for (int i = 0; i < 4; ++i) {
            const A_long delta = (A_long)fmax(1.0, round(width * (1.0 - nodes[i]) * 0.5));
            sum += weights[i] * (bpm(a + delta) + bpm(b - delta));
        }
        return sum * width * 0.5;
    }

public:
    explicit Parameters(PF_InData *in) : host(in) {}

    double precise(int id, A_long tick) const {
        return read(id, tick, [](const PF_ParamDef &p) { return double(p.u.fs_d.value); });
    }
    float slider(int id) const {
        return read(id, host->current_time, [](const PF_ParamDef &p) { return float(p.u.fs_d.value); });
    }
    float percent(int id) const { return slider(id) / 100.0f; }
    int enabled(int id) const {
        return read(id, host->current_time, [](const PF_ParamDef &p) { return p.u.bd.value ? 1 : 0; });
    }
    int popup(int id) const {
        return read(id, host->current_time, [](const PF_ParamDef &p) { return int(p.u.pd.value); });
    }
    void color(int id, float *rgb) const {
        const auto c = read(id, host->current_time, [](const PF_ParamDef &p) { return p.u.cd.value; });
        rgb[0] = c.red / 255.0f;
        rgb[1] = c.green / 255.0f;
        rgb[2] = c.blue / 255.0f;
    }

    double animatedBeats(PF_OutData *out) const
    {
        const A_long tick = host->current_time;
        return tick < 0 ? -integrate(out, tick, 0) : integrate(out, 0, tick);
    }

    double integrate(PF_OutData *out, A_long start, A_long end) const
    {
        if (start == end) return 0;
        const double scale = host->time_scale;
        AEFX_SuiteScoper<PF_ParamUtilsSuite3> utils(host, kPFParamUtilsSuite, kPFParamUtilsSuiteVersion3, out);
        PF_KeyIndex count = 0;
        Check(utils->PF_GetKeyframeCount(host->effect_ref, P_BPM, &count));
        double total = 0;
        if (count > 0 && count <= 1024) {
            A_long a = start;
            for (PF_KeyIndex i = 0; i < count; ++i) {
                if (!(i % 32)) Check(PF_ABORT(host));
                A_long time = 0;
                A_u_long rate = 0;
                Check(utils->PF_KeyIndexToTime(host->effect_ref, P_BPM, i, &time, &rate));
                if (!rate) throw PF_Err(PF_Err_BAD_CALLBACK_PARAM);
                const double key = round(time * scale / rate);
                if (key >= end) break;
                if (key <= a) continue;
                total += interval(a, (A_long)key);
                a = (A_long)key;
            }
            total += interval(a, end);
        } else {
            // Expressions without keys and dense baked curves: bounded midpoint
            // sampling, including fractional frames and reversed layer time.
            double step = fabs(double(host->local_time_step));
            if (step < 1) step = fmax(1.0, scale / 30);
            const double width = double(end) - start;
            step = fmax(step, width / 8192);
            for (int i = 0; i * step < width; ++i) {
                if (!(i % 128)) Check(PF_ABORT(host));
                const double a = start + i * step;
                const double b = fmin(double(end), a + step);
                total += (b - a) * bpm((A_long)floor((a + b) * 0.5));
            }
        }
        return total / (60.0 * scale);
    }

    int denominator(A_long tick) const {
        const int choice = read(P_DENOMINATOR, tick, [](const PF_ParamDef &d) { return int(d.u.pd.value); });
        return choice >= 2 && choice <= 8 ? 1 << (choice - 2) : 0;
    }

    // Imported positions are linear between MIDI events. The origin and bar
    // number are held, so scrubbing never integrates the entire file.
    void timing(RenderParams &p, PF_OutData *out) const {
        const auto now = host->current_time;
        p.bpmNow = slider(P_BPM);
        p.beatsPerMeasure = slider(P_BEATS);
        p.beatLevel = slider(P_BEATLEVEL);
        p.denominator = denominator(now);
        const double offset = precise(P_BEAT_OFFSET, now);
        if (enabled(P_MIDI_ENABLE)) {
            if (!p.denominator) p.denominator = 4;
            p.totalOffset = precise(P_MIDI_ORIGIN, now);
            p.barOffset = round(precise(P_MIDI_BAR, now));
            p.beatPos = precise(P_MIDI_TOTAL, now) - p.totalOffset + offset;
            return;
        }
        const bool animated = enabled(P_ANIMATED) != 0;
        if (!p.denominator || now <= 0) {
            const double quarters = animated ? animatedBeats(out) : precise(P_BPM, now)*now/(60.0*host->time_scale);
            p.beatPos = offset + quarters * (p.denominator ? p.denominator * .25 : 1);
            return;
        }

        // Manual Hold meter changes start a fresh bar, including partial
        // measures. Coincident numerator and denominator keys count once.
        AEFX_SuiteScoper<PF_ParamUtilsSuite3> utils(host, kPFParamUtilsSuite, kPFParamUtilsSuiteVersion3, out);
        std::vector<A_long> changes;
        for (int id : {P_BEATS, P_DENOMINATOR}) {
            PF_KeyIndex count = 0;
            Check(utils->PF_GetKeyframeCount(host->effect_ref, id, &count));
            for (PF_KeyIndex i = 0; i < count; ++i) {
                if (!(i % 128)) Check(PF_ABORT(host));
                A_long t = 0;
                A_u_long rate = 0;
                Check(utils->PF_KeyIndexToTime(host->effect_ref, id, i, &t, &rate));
                if (!rate) throw PF_Err(PF_Err_BAD_CALLBACK_PARAM);
                const double tick = round(double(t) * host->time_scale / rate);
                if (tick > now) break;
                if (tick > 0) changes.push_back(A_long(tick));
            }
        }
        std::sort(changes.begin(), changes.end());
        const double qps = precise(P_BPM, now) / (60.0 * host->time_scale);
        A_long start = 0;
        auto span = [&](A_long end, int unit) {
            return (animated ? integrate(out, start, end) : (end-start)*qps) * (unit ? unit*.25 : 1);
        };
        if (!changes.empty()) {
            int unit = denominator(0);
            double meter = fmax(1.0, round(precise(P_BEATS, 0)));
            for (A_long t : changes) {
                if (t == start) continue;
                const int nextUnit = denominator(t);
                const double nextMeter = fmax(1.0, round(precise(P_BEATS, t)));
                if (unit == nextUnit && meter == nextMeter) continue;
                const double beats = span(t, unit);
                p.barOffset += ceil(beats / meter - 1e-9);
                p.totalOffset += beats;
                start = t;
                unit = nextUnit;
                meter = nextMeter;
            }
        }
        p.beatPos = offset + span(now, p.denominator);
    }
};

// Global setup / parameters

static PF_Err About(PF_InData *in_data, PF_OutData *out_data, PF_ParamDef *params[], PF_LayerDef *output)
{
    PF_SPRINTF(out_data->return_msg, "%s, v%d.%d\r%s", CHRONO_NAME, CHRONO_MAJOR_VERSION, CHRONO_MINOR_VERSION, CHRONO_DESCRIPTION);
    return PF_Err_NONE;
}

static PF_Err GlobalSetup(PF_InData *in_dataP, PF_OutData *out_data, PF_ParamDef *params[], PF_LayerDef *output)
{
    out_data->my_version = PF_VERSION(CHRONO_MAJOR_VERSION, CHRONO_MINOR_VERSION, CHRONO_BUG_VERSION, CHRONO_STAGE_VERSION, CHRONO_BUILD_VERSION);
    out_data->out_flags = PF_OutFlag_DEEP_COLOR_AWARE |
                          PF_OutFlag_NON_PARAM_VARY |     // output changes with time even on a still layer
                          PF_OutFlag_WIDE_TIME_INPUT;     // Animated BPM samples BPM at other times
    out_data->out_flags2 = PF_OutFlag2_FLOAT_COLOR_AWARE |
                           PF_OutFlag2_SUPPORTS_SMART_RENDER |
                           PF_OutFlag2_SUPPORTS_THREADED_RENDERING |
                           PF_OutFlag2_SUPPORTS_GPU_RENDER_F32 |
                           PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT;
    return PF_Err_NONE;
}

#define TOPIC_BEGIN(NAME, ID, COLLAPSED) \
    do { AEFX_CLR_STRUCT(def); if (COLLAPSED) def.flags = PF_ParamFlag_START_COLLAPSED; PF_ADD_TOPIC(NAME, ID); } while (0)
#define TOPIC_END(ID) \
    do { AEFX_CLR_STRUCT(def); PF_END_TOPIC(ID); } while (0)

static PF_Err ParamsSetup(PF_InData *in_data, PF_OutData *out_data, PF_ParamDef *params[], PF_LayerDef *output)
{
    PF_ParamDef def;

    // ---------------- Tempo ----------------
    AEFX_CLR_STRUCT(def);
    PF_ADD_TOPIC("Tempo", P_TOP_TEMPO);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("BPM", 1.0, 1000.0, 40.0, 300.0, DEF_BPM, 2, PF_ValueDisplayFlag_NONE, 0, P_BPM);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Beats per Measure", 1.0, 32.0, 1.0, 32.0, DEF_BEATS, 0, PF_ValueDisplayFlag_NONE, 0, P_BEATS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Beat Level", 1.0, 16.0, 1.0, 16.0, DEF_BEATLEVEL, 0, PF_ValueDisplayFlag_NONE, 0, P_BEATLEVEL);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Animated BPM", "", FALSE, 0, P_ANIMATED);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Beat Offset", -64.0, 64.0, -8.0, 8.0, DEF_BEAT_OFFSET, 2, PF_ValueDisplayFlag_NONE, 0, P_BEAT_OFFSET);

    TOPIC_END(P_END_TEMPO);

    // ---------------- Backdrop & Colors ----------------
    AEFX_CLR_STRUCT(def);
    def.flags = PF_ParamFlag_START_COLLAPSED;
    PF_ADD_TOPIC("Backdrop & Colors", P_TOP_BACKDROP);

    AEFX_CLR_STRUCT(def);
    PF_ADD_POPUP("Backdrop", 3, DEF_BACKDROP_MODE, "Off|Disc|Full Frame", P_BACKDROP_MODE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Backdrop Radius", 1.0, 500.0, 1.0, 200.0, DEF_BACKDROP_RADIUS, 1, PF_ValueDisplayFlag_NONE, 0, P_BACKDROP_RADIUS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Backdrop Opacity", 0.0, 100.0, 0.0, 100.0, DEF_BACKDROP_OPACITY, 1, PF_ValueDisplayFlag_PERCENT, 0, P_BACKDROP_OPACITY);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Base Color", 14, 13, 28, P_BASE_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Contrast Color", 214, 239, 249, P_CONTRAST_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Accent Color", 214, 24, 60, P_ACCENT_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Text Color", 255, 255, 255, P_TEXT_COLOR);

    TOPIC_END(P_END_BACKDROP);

    // ---------------- Clock Face ----------------
    TOPIC_BEGIN("Clock Face", P_TOP_CLOCK, 1);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Guide Ticks", "", TRUE, 0, P_SHOW_TICKS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Sub-steps per Beat", 1.0, 12.0, 1.0, 12.0, DEF_SUBSTEPS, 0, PF_ValueDisplayFlag_NONE, 0, P_SUBSTEPS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Pulse Ring", "", TRUE, 0, P_SHOW_PULSE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Ring Outer Radius", 10.0, 200.0, 20.0, 160.0, DEF_RING_OUTER, 1, PF_ValueDisplayFlag_NONE, 0, P_RING_OUTER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Ring Width", 1.0, 120.0, 1.0, 80.0, DEF_RING_WIDTH, 1, PF_ValueDisplayFlag_NONE, 0, P_RING_WIDTH);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Ring Feather", 0.0, 30.0, 0.0, 12.0, DEF_RING_FEATHER, 1, PF_ValueDisplayFlag_NONE, 0, P_RING_FEATHER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Ring Fade Power", 0.2, 6.0, 0.2, 4.0, DEF_RING_FADE, 2, PF_ValueDisplayFlag_NONE, 0, P_RING_FADE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Ring Base Opacity", 0.0, 100.0, 0.0, 100.0, DEF_RING_BASE, 1, PF_ValueDisplayFlag_PERCENT, 0, P_RING_BASE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Hands", "", TRUE, 0, P_SHOW_HANDS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Long Hand Inner Radius", 0.0, 300.0, 0.0, 120.0, DEF_LONG_INNER, 1, PF_ValueDisplayFlag_NONE, 0, P_LONG_INNER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Long Hand Width", 0.5, 40.0, 0.5, 20.0, DEF_LONG_WIDTH, 1, PF_ValueDisplayFlag_NONE, 0, P_LONG_WIDTH);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Short Hand Inner Radius", 0.0, 300.0, 0.0, 120.0, DEF_SHORT_INNER, 1, PF_ValueDisplayFlag_NONE, 0, P_SHORT_INNER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Short Hand Length", 1.0, 400.0, 10.0, 160.0, DEF_SHORT_OUTER, 1, PF_ValueDisplayFlag_NONE, 0, P_SHORT_OUTER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Short Hand Width", 0.5, 40.0, 0.5, 20.0, DEF_SHORT_WIDTH, 1, PF_ValueDisplayFlag_NONE, 0, P_SHORT_WIDTH);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Short Hand Taper", 0.0, 100.0, 0.0, 100.0, DEF_SHORT_TAPER, 0, PF_ValueDisplayFlag_PERCENT, 0, P_SHORT_TAPER);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Sweep Trail", "", TRUE, 0, P_SHOW_TRAIL);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Trail Length", 0.0, 359.0, 0.0, 180.0, DEF_TRAIL_LENGTH, 1, PF_ValueDisplayFlag_NONE, 0, P_TRAIL_LENGTH);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Trail Opacity", 0.0, 100.0, 0.0, 100.0, DEF_TRAIL_OPACITY, 1, PF_ValueDisplayFlag_PERCENT, 0, P_TRAIL_OPACITY);

    TOPIC_END(P_END_CLOCK);

    // ---------------- Quadrant Dial ----------------
    TOPIC_BEGIN("Quadrant Dial (Sound Sync)", P_TOP_QUAD, 1);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Quadrant Dial", "", FALSE, 0, P_SHOW_QUAD);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Dial Radius", 5.0, 200.0, 10.0, 100.0, DEF_QUAD_RADIUS, 1, PF_ValueDisplayFlag_NONE, 0, P_QUAD_RADIUS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Dial Outline Width", 0.5, 20.0, 0.5, 8.0, DEF_QUAD_LINE, 2, PF_ValueDisplayFlag_NONE, 0, P_QUAD_LINE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Wedge Opacity", 0.0, 100.0, 0.0, 100.0, DEF_QUAD_WEDGE_OPACITY, 1, PF_ValueDisplayFlag_PERCENT, 0, P_QUAD_WEDGE_OPACITY);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Dial Hand Width", 0.5, 20.0, 0.5, 8.0, DEF_QUAD_HAND, 2, PF_ValueDisplayFlag_NONE, 0, P_QUAD_HAND);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Quadrant 1 Color", 212, 212, 212, P_Q1_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Quadrant 2 Color", 173, 132, 132, P_Q2_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Quadrant 3 Color", 132, 173, 132, P_Q3_COLOR);

    AEFX_CLR_STRUCT(def);
    PF_ADD_COLOR("Quadrant 4 Color", 132, 132, 173, P_Q4_COLOR);

    TOPIC_END(P_END_QUAD);

    // ---------------- Readouts ----------------
    TOPIC_BEGIN("Readouts", P_TOP_TEXT, 1);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Clock Readouts", "", TRUE, 0, P_SHOW_CLOCK_TEXT);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Beat Decimals", 0.0, 4.0, 0.0, 4.0, DEF_BEAT_DECIMALS, 0, PF_ValueDisplayFlag_NONE, 0, P_BEAT_DECIMALS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Labels & Meter Suffix", "", TRUE, 0, P_SHOW_LABELS);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Quadrant Readouts", "", FALSE, 0, P_SHOW_QUAD_TEXT);

    TOPIC_END(P_END_TEXT);

    // ---------------- Layout & Composite ----------------
    TOPIC_BEGIN("Layout & Composite", P_TOP_LAYOUT, 1);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Center X", -100.0, 200.0, 0.0, 100.0, 50.0, 1, PF_ValueDisplayFlag_PERCENT, 0, P_CENTER_X);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Center Y", -100.0, 200.0, 0.0, 100.0, 50.0, 1, PF_ValueDisplayFlag_PERCENT, 0, P_CENTER_Y);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Size", 10.0, 1000.0, 10.0, 400.0, 100.0, 1, PF_ValueDisplayFlag_PERCENT, 0, P_SIZE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Opacity", 0.0, 100.0, 0.0, 100.0, 100.0, 1, PF_ValueDisplayFlag_PERCENT, 0, P_OPACITY);

    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Composite Over Source", "", TRUE, 0, P_OVER_SOURCE);

    TOPIC_END(P_END_LAYOUT);

    // Keep the first 60 disk IDs and indices stable for saved projects.
    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Reverse", "", FALSE, 0, P_REVERSE);

    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("Swing", 50.0, 75.0, 50.0, 75.0, 50.0, 1, PF_ValueDisplayFlag_PERCENT, 0, P_SWING);

    AEFX_CLR_STRUCT(def);
    PF_ADD_POPUP("Beat Unit", 8, 1, "Legacy|1|2|4|8|16|32|64", P_DENOMINATOR);

    TOPIC_BEGIN("MIDI Map", P_TOP_MIDI, 1);
    AEFX_CLR_STRUCT(def);
    PF_ADD_CHECKBOX("Use MIDI Map", "", FALSE, 0, P_MIDI_ENABLE);
    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("MIDI Total Beats", -1000000, 1000000, 0, 1024, 0, 3, PF_ValueDisplayFlag_NONE, 0, P_MIDI_TOTAL);
    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("MIDI Beat Origin", -1000000, 1000000, 0, 1024, 0, 3, PF_ValueDisplayFlag_NONE, 0, P_MIDI_ORIGIN);
    AEFX_CLR_STRUCT(def);
    PF_ADD_FLOAT_SLIDERX("MIDI Bar Index", -1000000, 1000000, 0, 256, 0, 0, PF_ValueDisplayFlag_NONE, 0, P_MIDI_BAR);
    TOPIC_END(P_END_MIDI);

    AEFX_CLR_STRUCT(def);
    PF_ADD_POPUP("Style", 5, 1, "Clock and Dial|Timeline|Orbit|Bounce|Pendulum", P_STYLE);
    out_data->num_params = P_NUM_PARAMS;
    return PF_Err_NONE;
}

// ---------------------------------------------------------------------------------------------
// PreRender

static void DisposePreRenderData(void *pv)
{
    delete static_cast<RenderParams *>(pv);
}

static float PixelStep(PF_RationalScale scale)
{
    return scale.num > 0 && scale.den > 0 ? float(scale.den) / scale.num : 1.0f;
}

static PF_Err PreRender(PF_InData *in, PF_OutData *out, PF_PreRenderExtra *extra)
{
    if (!in->time_scale) return PF_Err_BAD_CALLBACK_PARAM;
    Parameters param(in);
    std::unique_ptr<RenderParams> data(new RenderParams{});
    auto &p = *data;
    p.layerW = float(in->width);
    p.layerH = float(in->height);
    p.pixelToLayer = PixelStep(in->downsample_x);
    p.pixelToLayerY = PixelStep(in->downsample_y);
    p.centerX = param.percent(P_CENTER_X);
    p.centerY = param.percent(P_CENTER_Y);
    p.scale = param.percent(P_SIZE);
    p.opacity = param.percent(P_OPACITY);
    p.overSource = param.enabled(P_OVER_SOURCE);

    param.timing(p, out);
    p.reverse = param.enabled(P_REVERSE);
    p.swing = param.percent(P_SWING);

    p.backdropMode = param.popup(P_BACKDROP_MODE) - 1;
    p.backdropRadius = param.slider(P_BACKDROP_RADIUS);
    p.backdropOpacity = param.percent(P_BACKDROP_OPACITY);
    param.color(P_BASE_COLOR, p.baseColor);
    param.color(P_CONTRAST_COLOR, p.contrastColor);
    param.color(P_ACCENT_COLOR, p.accentColor);
    param.color(P_TEXT_COLOR, p.textColor);

    p.showTicks = param.enabled(P_SHOW_TICKS);
    p.subSteps = param.slider(P_SUBSTEPS);
    p.showPulse = param.enabled(P_SHOW_PULSE);
    p.ringOuter = param.slider(P_RING_OUTER);
    p.ringWidth = param.slider(P_RING_WIDTH);
    p.ringFeather = param.slider(P_RING_FEATHER);
    p.pulseFadePower = param.slider(P_RING_FADE);
    p.ringBaseOpacity = param.percent(P_RING_BASE);
    p.showHands = param.enabled(P_SHOW_HANDS);
    p.longInner = param.slider(P_LONG_INNER);
    p.longWidth = param.slider(P_LONG_WIDTH);
    p.longOuter = p.ringOuter;
    p.shortInner = param.slider(P_SHORT_INNER);
    p.shortOuter = param.slider(P_SHORT_OUTER);
    p.shortWidth = param.slider(P_SHORT_WIDTH);
    p.shortTaper = param.percent(P_SHORT_TAPER);
    p.showTrail = param.enabled(P_SHOW_TRAIL);
    p.trailLength = param.slider(P_TRAIL_LENGTH);
    p.trailOpacity = param.percent(P_TRAIL_OPACITY);
    p.trailFade = 1.7f;

    p.showQuad = param.enabled(P_SHOW_QUAD);
    p.quadRadius = param.slider(P_QUAD_RADIUS);
    p.quadLineWidth = param.slider(P_QUAD_LINE);
    p.quadWedgeOpacity = param.percent(P_QUAD_WEDGE_OPACITY);
    p.quadHandWidth = param.slider(P_QUAD_HAND);
    p.quadTickLen = fmaxf(2, p.quadRadius * 0.24f);
    for (int i = 0; i < 4; ++i) param.color(P_Q1_COLOR + i, p.qColors[i]);
    p.showClockText = param.enabled(P_SHOW_CLOCK_TEXT);
    p.beatDecimals = int(round(param.slider(P_BEAT_DECIMALS)));
    p.showLabels = param.enabled(P_SHOW_LABELS);
    p.showQuadText = param.enabled(P_SHOW_QUAD_TEXT);
    p.style = int(chrono::clampf(float(param.popup(P_STYLE) - 1), 0, 4));

    // A generator can draw anywhere in the layer, even on empty input.
    // AE requests and world origins are in downsampled pixels.
    const auto &req = extra->input->output_request;
    auto &result = *extra->output;
    PF_LRect bounds{0, 0, A_long(ceil(p.layerW / p.pixelToLayer)), A_long(ceil(p.layerH / p.pixelToLayerY))};
    PF_LRect roi = req.rect;
    if (roi.left < 0) roi.left = 0;
    if (roi.top < 0) roi.top = 0;
    if (roi.right > bounds.right) roi.right = bounds.right;
    if (roi.bottom > bounds.bottom) roi.bottom = bounds.bottom;
    result.max_result_rect = bounds;
    result.result_rect = IsEmptyRect(&roi) ? PF_LRect{} : roi;
    if (p.overSource) {
        PF_CheckoutResult src{};
        Check(extra->cb->checkout_layer(in->effect_ref, P_INPUT, P_INPUT, &req,
                                        in->current_time, in->time_step, in->time_scale, &src));
        UnionLRect(&src.max_result_rect, &result.max_result_rect);
        UnionLRect(&src.result_rect, &result.result_rect);
    }
    // Advertise capability before AE chooses a device. GPUDeviceSetup
    // separately accepts only CUDA devices that loaded the kernel.
    result.flags |= PF_RenderOutputFlag_GPU_RENDER_POSSIBLE;
    result.pre_render_data = data.release();
    result.delete_pre_render_data_func = DisposePreRenderData;
    return PF_Err_NONE;
}

struct RenderJob
{
    PF_InData *host;
    PF_EffectWorld *src, *dst;
    int dx, dy;
    chrono::Frame frame;
};

// Dispatch per buffer, not per pixel. The generic iterator shares AE's worker
// pool across concurrent frames and supports cancellation on the main worker.
template<class Pixel, int Max>
static PF_Err RenderRow(void *ref, A_long thread, A_long y, A_long)
{
    const auto &job = *static_cast<const RenderJob *>(ref);
    if (thread == 0) {
        const auto err = PF_ABORT(job.host);
        if (err) return err;
    }
    const auto src = job.src;
    const auto dst = job.dst;
    auto d = reinterpret_cast<Pixel *>(reinterpret_cast<char *>(dst->data) + ptrdiff_t(y) * dst->rowbytes);
    const int sy = y + job.dy;
    const Pixel *s = nullptr;
    if (src && src->data && sy >= 0 && sy < src->height)
        s = reinterpret_cast<const Pixel *>(reinterpret_cast<const char *>(src->data) + ptrdiff_t(sy) * src->rowbytes);
    constexpr float inv = 1.0f / Max;
    auto encode = [](float v) {
        return Max == 1 ? v : chrono::clampf(v, 0, 1) * Max + 0.5f;
    };
    using Channel = decltype(d->red);
    for (int x = 0; x < dst->width; ++x) {
        const int sx = x + job.dx;
        chrono::RGBA color{};
        if (s && sx >= 0 && sx < src->width) {
            auto &v = s[sx];
            color = {v.red * inv, v.green * inv, v.blue * inv, v.alpha * inv};
        }
        const auto o = chrono::shadePixel(job.frame, float(x), float(y), color);
        d[x].red = Channel(encode(o.r));
        d[x].green = Channel(encode(o.g));
        d[x].blue = Channel(encode(o.b));
        d[x].alpha = Channel(encode(o.a));
    }
    return PF_Err_NONE;
}

static PF_Err RenderWorldCPU(RenderJob &job, PF_OutData *out, PF_PixelFormat fmt)
{
    if (!job.dst->data) return PF_Err_BAD_CALLBACK_PARAM;
    AEFX_SuiteScoper<PF_Iterate8Suite2> iter(job.host, kPFIterate8Suite, kPFIterate8SuiteVersion2, out);
    auto row = RenderRow<PF_PixelFloat, 1>;
    switch (fmt) {
        case PF_PixelFormat_ARGB128: break;
        case PF_PixelFormat_ARGB64: row = RenderRow<PF_Pixel16, 32768>; break;
        case PF_PixelFormat_ARGB32: row = RenderRow<PF_Pixel8, 255>; break;
        default: return PF_Err_BAD_CALLBACK_PARAM;
    }
    return iter->iterate_generic(job.dst->height, &job, row);
}

// GPU setup / render

static PF_Err GPUDeviceSetup(PF_InData *in, PF_OutData *out, PF_GPUDeviceSetupExtra *extra)
{
    if (extra->input->what_gpu != PF_GPU_Framework_CUDA ||
        GetEnvironmentVariableA("CHRONOBEAT_FORCE_CPU", nullptr, 0) || !Cuda().loaded) return PF_Err_NONE;
    AEFX_SuiteScoper<PF_GPUDeviceSuite1> gpu(in, kPFGPUDeviceSuite, kPFGPUDeviceSuiteVersion1, out);
    AEFX_SuiteScoper<PF_HandleSuite1> handles(in, kPFHandleSuite, kPFHandleSuiteVersion1, out);
    PF_GPUDeviceInfo dev{};
    Check(gpu->GetDeviceInfo(in->effect_ref, extra->input->device_index, &dev));
    CudaGpuData data{};
    data.ctx = static_cast<CUcontext>(dev.contextPV);
    CudaScope scope(data.ctx);
    if (!scope.active || Cuda().cuModuleLoadDataEx(&data.module, kChronoKernelImage, 0, nullptr, nullptr))
        return PF_Err_NONE;
    if (Cuda().cuModuleGetFunction(&data.kernel, data.module, "ChronoBeatRenderKernel")) {
        Cuda().cuModuleUnload(data.module);
        return PF_Err_NONE;
    }
    auto handle = handles->host_new_handle(sizeof(data));
    if (!handle || !*handle) {
        if (handle) handles->host_dispose_handle(handle);
        Cuda().cuModuleUnload(data.module);
        return PF_Err_OUT_OF_MEMORY;
    }
    *reinterpret_cast<CudaGpuData *>(*handle) = data;
    extra->output->gpu_data = handle;
    out->out_flags2 = PF_OutFlag2_SUPPORTS_GPU_RENDER_F32;
    return PF_Err_NONE;
}

static PF_Err GPUDeviceSetdown(PF_InData *in, PF_OutData *out, PF_GPUDeviceSetdownExtra *extra)
{
    auto handle = (PF_Handle)extra->input->gpu_data;
    if (extra->input->what_gpu != PF_GPU_Framework_CUDA || !handle) return PF_Err_NONE;
    AEFX_SuiteScoper<PF_HandleSuite1> handles(in, kPFHandleSuite, kPFHandleSuiteVersion1, out);
    const auto data = *reinterpret_cast<const CudaGpuData *>(*handle);
    CudaScope scope(data.ctx);
    handles->host_dispose_handle(handle);
    if (!scope.active || Cuda().cuModuleUnload(data.module)) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    return PF_Err_NONE;
}

static PF_Err SmartRenderGPU(RenderJob &job, PF_OutData *out, PF_SmartRenderExtra *extra)
{
    auto handle = (PF_Handle)extra->input->gpu_data;
    if (!handle || !*handle) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    const auto data = *reinterpret_cast<const CudaGpuData *>(*handle);
    auto in = job.host;
    AEFX_SuiteScoper<PF_GPUDeviceSuite1> gpu(in, kPFGPUDeviceSuite, kPFGPUDeviceSuiteVersion1, out);
    PF_GPUDeviceInfo dev{};
    Check(gpu->GetDeviceInfo(in->effect_ref, extra->input->device_index, &dev));
    if (!data.kernel || dev.contextPV != data.ctx) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    void *src = nullptr, *dst = nullptr;
    int sw = 0, sh = 0, srcStride = 0;
    if (job.src && job.src->width > 0 && job.src->height > 0) {
        Check(gpu->GetGPUWorldData(in->effect_ref, job.src, &src));
        if (!src) return PF_Err_BAD_CALLBACK_PARAM;
        sw = job.src->width;
        sh = job.src->height;
        srcStride = job.src->rowbytes / 16;
    }
    Check(gpu->GetGPUWorldData(in->effect_ref, job.dst, &dst));
    if (!dst) return PF_Err_BAD_CALLBACK_PARAM;
    int w = job.dst->width, h = job.dst->height, dstStride = job.dst->rowbytes / 16;
    CudaScope scope(data.ctx);
    if (!scope.active) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    void *args[] = {&dst, &src, &w, &h, &dstStride, &srcStride, &sw, &sh, &job.dx, &job.dy, &job.frame};
    auto stream = static_cast<CUstream>(dev.command_queuePV);
    if (Cuda().cuLaunchKernel(data.kernel, (w + 15) / 16, (h + 15) / 16, 1, 16, 16, 1, 0, stream, args, nullptr))
        return PF_Err_INTERNAL_STRUCT_DAMAGED;
    return PF_Err_NONE;
}

struct LayerCheckout
{
    PF_ProgPtr effect;
    PF_SmartRenderExtra *extra;
    bool active;
    PF_Err release() {
        if (!active) return PF_Err_NONE;
        active = false;
        return extra->cb->checkin_layer_pixels(effect, P_INPUT);
    }
    ~LayerCheckout() { release(); }
};

static PF_Err SmartRender(PF_InData *in, PF_OutData *out, PF_SmartRenderExtra *extra, bool isGPU)
{
    if (!extra->input->pre_render_data) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    auto p = *static_cast<const RenderParams *>(extra->input->pre_render_data);
    LayerCheckout layer{in->effect_ref, extra, false};
    PF_EffectWorld *src = nullptr, *dst = nullptr;
    if (p.overSource) {
        Check(extra->cb->checkout_layer_pixels(in->effect_ref, P_INPUT, &src));
        layer.active = true;
    }
    Check(extra->cb->checkout_output(in->effect_ref, &dst));
    if (!dst) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    if (dst->width <= 0 || dst->height <= 0) return layer.release();
    AEFX_SuiteScoper<PF_WorldSuite2> worlds(in, kPFWorldSuite, kPFWorldSuiteVersion2, out);
    PF_PixelFormat fmt = PF_PixelFormat_INVALID;
    Check(worlds->PF_GetPixelFormat(dst, &fmt));
    if (src && src->width > 0 && src->height > 0) {
        PF_PixelFormat srcFmt = PF_PixelFormat_INVALID;
        Check(worlds->PF_GetPixelFormat(src, &srcFmt));
        if (srcFmt != fmt) return PF_Err_BAD_CALLBACK_PARAM;
    }
    p.originX = dst->origin_x * p.pixelToLayer;
    p.originY = dst->origin_y * p.pixelToLayerY;
    RenderJob job{in, src, dst, src ? int(dst->origin_x - src->origin_x) : 0,
                  src ? int(dst->origin_y - src->origin_y) : 0, chrono::prepare(p)};
    if (isGPU) {
        if (fmt != PF_PixelFormat_GPU_BGRA128) return PF_Err_BAD_CALLBACK_PARAM;
        Check(SmartRenderGPU(job, out, extra));
    } else {
        Check(RenderWorldCPU(job, out, fmt));
    }
    return layer.release();
}

// Entry points

extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr inPtr, PF_PluginDataCB2 inPluginDataCallBackPtr,
                                                      SPBasicSuite *inSPBasicSuitePtr, const char *inHostName, const char *inHostVersion)
{
    PF_Err result = PF_Err_INVALID_CALLBACK;
    result = PF_REGISTER_EFFECT_EXT2(inPtr, inPluginDataCallBackPtr, CHRONO_DISPLAY_NAME, CHRONO_MATCH_NAME, CHRONO_CATEGORY,
                                     AE_RESERVED_INFO, "EffectMain", CHRONO_SUPPORT_URL);
    return result;
}

extern "C" DllExport PF_Err EffectMain(PF_Cmd cmd, PF_InData *in_data, PF_OutData *out_data, PF_ParamDef *params[], PF_LayerDef *output, void *extra)
{
    PF_Err err = PF_Err_NONE;
    try {
        switch (cmd) {
        case PF_Cmd_ABOUT:
            err = About(in_data, out_data, params, output);
            break;
        case PF_Cmd_GLOBAL_SETUP:
            err = GlobalSetup(in_data, out_data, params, output);
            break;
        case PF_Cmd_PARAMS_SETUP:
            err = ParamsSetup(in_data, out_data, params, output);
            break;
        case PF_Cmd_GPU_DEVICE_SETUP:
            err = GPUDeviceSetup(in_data, out_data, (PF_GPUDeviceSetupExtra *)extra);
            break;
        case PF_Cmd_GPU_DEVICE_SETDOWN:
            err = GPUDeviceSetdown(in_data, out_data, (PF_GPUDeviceSetdownExtra *)extra);
            break;
        case PF_Cmd_SMART_PRE_RENDER:
            err = PreRender(in_data, out_data, (PF_PreRenderExtra *)extra);
            break;
        case PF_Cmd_SMART_RENDER:
            err = SmartRender(in_data, out_data, (PF_SmartRenderExtra *)extra, false);
            break;
        case PF_Cmd_SMART_RENDER_GPU:
            err = SmartRender(in_data, out_data, (PF_SmartRenderExtra *)extra, true);
            break;
        default:
            break;
        }
    } catch (PF_Err &thrown_err) {
        err = thrown_err;
    } catch (const std::bad_alloc &) {
        err = PF_Err_OUT_OF_MEMORY;
    } catch (...) {
        err = PF_Err_INTERNAL_STRUCT_DAMAGED;
    }
    return err;
}
