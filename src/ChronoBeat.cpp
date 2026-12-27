// ChronoBeat - After Effects effect plug-in
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
// GPU accelerated (CUDA via the AE GPU device suite) with a pixel-identical CPU fallback.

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

#include <windows.h>
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

// ---------------------------------------------------------------------------------------------
// Logging (opt-in through the CHRONOBEAT_LOG environment variable)

static void ChronoLog(const char *fmt, ...)
{
    char path[1024];
    DWORD n = GetEnvironmentVariableA("CHRONOBEAT_LOG", path, sizeof(path));
    if (n == 0 || n >= sizeof(path)) return;
    FILE *f = _fsopen(path, "a", _SH_DENYNO);
    if (f) {
        char line[1024];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(line, sizeof(line), fmt, ap);
        va_end(ap);
        fprintf(f, "%s\n", line);
        fclose(f);
    }
}

// ---------------------------------------------------------------------------------------------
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
typedef CUresult (__stdcall *PFN_cuGetErrorString)(CUresult, const char **);

struct CudaDriver
{
    bool loaded;
    PFN_cuModuleLoadDataEx cuModuleLoadDataEx;
    PFN_cuModuleGetFunction cuModuleGetFunction;
    PFN_cuModuleUnload cuModuleUnload;
    PFN_cuLaunchKernel cuLaunchKernel;
    PFN_cuCtxPushCurrent cuCtxPushCurrent;
    PFN_cuCtxPopCurrent cuCtxPopCurrent;
    PFN_cuGetErrorString cuGetErrorString;
};

static CudaDriver LoadCudaDriver()
{
    CudaDriver d;
    memset(&d, 0, sizeof(d));
    HMODULE h = LoadLibraryW(L"nvcuda.dll");
    if (!h) {
        ChronoLog("cuda: LoadLibrary(nvcuda.dll) failed err=%lu", GetLastError());
        return d;
    }
    d.cuModuleLoadDataEx = (PFN_cuModuleLoadDataEx)GetProcAddress(h, "cuModuleLoadDataEx");
    d.cuModuleGetFunction = (PFN_cuModuleGetFunction)GetProcAddress(h, "cuModuleGetFunction");
    d.cuModuleUnload = (PFN_cuModuleUnload)GetProcAddress(h, "cuModuleUnload");
    d.cuLaunchKernel = (PFN_cuLaunchKernel)GetProcAddress(h, "cuLaunchKernel");
    d.cuCtxPushCurrent = (PFN_cuCtxPushCurrent)GetProcAddress(h, "cuCtxPushCurrent_v2");
    if (!d.cuCtxPushCurrent) d.cuCtxPushCurrent = (PFN_cuCtxPushCurrent)GetProcAddress(h, "cuCtxPushCurrent");
    d.cuCtxPopCurrent = (PFN_cuCtxPopCurrent)GetProcAddress(h, "cuCtxPopCurrent_v2");
    if (!d.cuCtxPopCurrent) d.cuCtxPopCurrent = (PFN_cuCtxPopCurrent)GetProcAddress(h, "cuCtxPopCurrent");
    d.cuGetErrorString = (PFN_cuGetErrorString)GetProcAddress(h, "cuGetErrorString");
    d.loaded = d.cuModuleLoadDataEx && d.cuModuleGetFunction && d.cuModuleUnload && d.cuLaunchKernel;
    ChronoLog("cuda: driver loaded=%d", d.loaded ? 1 : 0);
    return d;
}

static CudaDriver &Cuda()
{
    static CudaDriver drv = LoadCudaDriver();
    return drv;
}

static const char *CudaErrStr(CudaDriver &drv, CUresult r)
{
    const char *s = NULL;
    if (drv.cuGetErrorString && drv.cuGetErrorString(r, &s) == 0 && s) return s;
    return "unknown CUDA error";
}

struct CudaGpuData
{
    CUmodule module;
    CUfunction kernel;
    CUcontext ctx;
};

// ---------------------------------------------------------------------------------------------
// Parameter helpers

static PF_Err ReadFloat(PF_InData *in_data, int id, float *out)
{
    PF_Err err = PF_Err_NONE;
    PF_ParamDef pd;
    AEFX_CLR_STRUCT(pd);
    ERR(PF_CHECKOUT_PARAM(in_data, id, in_data->current_time, in_data->time_step, in_data->time_scale, &pd));
    *out = (float)pd.u.fs_d.value;
    ERR(PF_CHECKIN_PARAM(in_data, &pd));
    return PF_Err_NONE;
}

static PF_Err ReadCheck(PF_InData *in_data, int id, int *out)
{
    PF_Err err = PF_Err_NONE;
    PF_ParamDef pd;
    AEFX_CLR_STRUCT(pd);
    ERR(PF_CHECKOUT_PARAM(in_data, id, in_data->current_time, in_data->time_step, in_data->time_scale, &pd));
    *out = pd.u.bd.value ? 1 : 0;
    ERR(PF_CHECKIN_PARAM(in_data, &pd));
    return PF_Err_NONE;
}

static PF_Err ReadPopup(PF_InData *in_data, int id, int *out)
{
    PF_Err err = PF_Err_NONE;
    PF_ParamDef pd;
    AEFX_CLR_STRUCT(pd);
    ERR(PF_CHECKOUT_PARAM(in_data, id, in_data->current_time, in_data->time_step, in_data->time_scale, &pd));
    *out = (int)pd.u.pd.value;
    ERR(PF_CHECKIN_PARAM(in_data, &pd));
    return PF_Err_NONE;
}

static PF_Err ReadColor(PF_InData *in_data, int id, float *rgb)
{
    PF_Err err = PF_Err_NONE;
    PF_ParamDef pd;
    AEFX_CLR_STRUCT(pd);
    ERR(PF_CHECKOUT_PARAM(in_data, id, in_data->current_time, in_data->time_step, in_data->time_scale, &pd));
    rgb[0] = (float)pd.u.cd.value.red / 255.0f;
    rgb[1] = (float)pd.u.cd.value.green / 255.0f;
    rgb[2] = (float)pd.u.cd.value.blue / 255.0f;
    ERR(PF_CHECKIN_PARAM(in_data, &pd));
    return PF_Err_NONE;
}

static double SampleBpmAt(PF_InData *in_data, double seconds)
{
    PF_ParamDef pd;
    AEFX_CLR_STRUCT(pd);
    A_long tt = (A_long)(seconds * (double)in_data->time_scale + 0.5);
    if (tt < 0) tt = 0;
    PF_Err e = PF_CHECKOUT_PARAM(in_data, P_BPM, tt, in_data->time_step, in_data->time_scale, &pd);
    double v = 0.0;
    if (!e) {
        v = (double)pd.u.fs_d.value;
        if (v < 0.0) v = 0.0;
        PF_CHECKIN_PARAM(in_data, &pd);
    }
    return v;
}

// ---------------------------------------------------------------------------------------------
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
    ChronoLog("GlobalSetup");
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
    PF_ADD_FLOAT_SLIDERX("Beats per Measure", 1.0, 16.0, 1.0, 16.0, DEF_BEATS, 0, PF_ValueDisplayFlag_NONE, 0, P_BEATS);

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

    out_data->num_params = P_NUM_PARAMS;
    return PF_Err_NONE;
}

// ---------------------------------------------------------------------------------------------
// PreRender

struct PreRenderData
{
    RenderParams P;
};

static void DisposePreRenderData(void *pv)
{
    if (pv) free(pv);
}

static PF_Err PreRender(PF_InData *in_data, PF_OutData *out_data, PF_PreRenderExtra *extraP)
{
    PF_Err err = PF_Err_NONE;
    PF_RenderRequest req = extraP->input->output_request;

    PreRenderData *info = (PreRenderData *)malloc(sizeof(PreRenderData));
    if (!info) return PF_Err_OUT_OF_MEMORY;
    memset(info, 0, sizeof(PreRenderData));
    RenderParams &P = info->P;

    P.layerW = (float)in_data->width; P.layerH = (float)in_data->height;
    if (P.layerW < 1.0f) P.layerW = 1.0f;
    if (P.layerH < 1.0f) P.layerH = 1.0f;
    if (in_data->downsample_x.num > 0 && in_data->downsample_x.den > 0)
        P.pixelToLayer = (float)in_data->downsample_x.den / (float)in_data->downsample_x.num;
    else
        P.pixelToLayer = 1.0f;

    float f1 = 0.0f, f2 = 0.0f, f3 = 0.0f;
    int i1 = 0, i2 = 0, i3 = 0, i4 = 0, i5 = 0, i6 = 0, i7 = 0, i8 = 0;

    // ---- Tempo ----
    ERR(ReadFloat(in_data, P_BPM, &f1));                 // bpm at current time
    ERR(ReadFloat(in_data, P_BEATS, &f2));
    ERR(ReadFloat(in_data, P_BEATLEVEL, &f3));
    ERR(ReadCheck(in_data, P_ANIMATED, &i1));
    ERR(ReadFloat(in_data, P_BEAT_OFFSET, &P.beatPos));  // temporarily holds offset

    double bpmNow = f1;
    double t = (double)in_data->current_time / (double)in_data->time_scale;
    double bp = 0.0;
    if (i1) {
        double frameStep = (double)in_data->local_time_step / (double)in_data->time_scale;
        if (frameStep <= 0.0) frameStep = 1.0 / 30.0;
        double step = frameStep;
        const int kMaxSamples = 6000;
        if (t / step > (double)kMaxSamples) step = t / (double)kMaxSamples;
        double tt = 0.0;
        while (tt < t - 1e-9) {
            double t1 = tt + step;
            if (t1 > t) t1 = t;
            double mid = 0.5 * (tt + t1);
            bp += SampleBpmAt(in_data, mid) * (t1 - tt) / 60.0;
            tt = t1;
        }
    } else {
        bp = bpmNow * t / 60.0;
    }
    bp += (double)P.beatPos;
    P.beatPos = (float)bp;
    P.bpmNow = (float)bpmNow;
    P.beatsPerMeasure = f2 < 1.0f ? 1.0f : (f2 > 16.0f ? 16.0f : f2);
    P.beatLevel = f3 < 1.0f ? 1.0f : (f3 > 16.0f ? 16.0f : f3);

    // ---- Backdrop & Colors ----
    ERR(ReadPopup(in_data, P_BACKDROP_MODE, &i1));
    P.backdropMode = i1 - 1; if (P.backdropMode < 0) P.backdropMode = 0; if (P.backdropMode > 2) P.backdropMode = 2;
    ERR(ReadFloat(in_data, P_BACKDROP_RADIUS, &P.backdropRadius));
    ERR(ReadFloat(in_data, P_BACKDROP_OPACITY, &f1)); P.backdropOpacity = f1 / 100.0f;
    ERR(ReadColor(in_data, P_BASE_COLOR, P.baseColor));
    ERR(ReadColor(in_data, P_CONTRAST_COLOR, P.contrastColor));
    ERR(ReadColor(in_data, P_ACCENT_COLOR, P.accentColor));
    ERR(ReadColor(in_data, P_TEXT_COLOR, P.textColor));

    // ---- Clock ----
    ERR(ReadCheck(in_data, P_SHOW_TICKS, &P.showTicks));
    ERR(ReadFloat(in_data, P_SUBSTEPS, &P.subSteps));
    ERR(ReadCheck(in_data, P_SHOW_PULSE, &P.showPulse));
    ERR(ReadFloat(in_data, P_RING_OUTER, &P.ringOuter));
    ERR(ReadFloat(in_data, P_RING_WIDTH, &P.ringWidth));
    ERR(ReadFloat(in_data, P_RING_FEATHER, &P.ringFeather));
    ERR(ReadFloat(in_data, P_RING_FADE, &P.pulseFadePower));
    ERR(ReadFloat(in_data, P_RING_BASE, &f1)); P.ringBaseOpacity = f1 / 100.0f;
    ERR(ReadCheck(in_data, P_SHOW_HANDS, &P.showHands));
    ERR(ReadFloat(in_data, P_LONG_INNER, &P.longInner));
    ERR(ReadFloat(in_data, P_LONG_WIDTH, &P.longWidth));
    P.longOuter = P.ringOuter;
    ERR(ReadFloat(in_data, P_SHORT_INNER, &P.shortInner));
    ERR(ReadFloat(in_data, P_SHORT_OUTER, &P.shortOuter));
    ERR(ReadFloat(in_data, P_SHORT_WIDTH, &P.shortWidth));
    ERR(ReadFloat(in_data, P_SHORT_TAPER, &f1)); P.shortTaper = f1 / 100.0f;
    ERR(ReadCheck(in_data, P_SHOW_TRAIL, &P.showTrail));
    ERR(ReadFloat(in_data, P_TRAIL_LENGTH, &P.trailLength));
    ERR(ReadFloat(in_data, P_TRAIL_OPACITY, &f1)); P.trailOpacity = f1 / 100.0f;
    P.trailFade = 1.7f;

    // ---- Quadrant dial ----
    ERR(ReadCheck(in_data, P_SHOW_QUAD, &P.showQuad));
    ERR(ReadFloat(in_data, P_QUAD_RADIUS, &P.quadRadius));
    ERR(ReadFloat(in_data, P_QUAD_LINE, &P.quadLineWidth));
    ERR(ReadFloat(in_data, P_QUAD_WEDGE_OPACITY, &f1)); P.quadWedgeOpacity = f1 / 100.0f;
    ERR(ReadFloat(in_data, P_QUAD_HAND, &P.quadHandWidth));
    P.quadTickLen = P.quadRadius * 0.24f;
    if (P.quadTickLen < 2.0f) P.quadTickLen = 2.0f;
    ERR(ReadColor(in_data, P_Q1_COLOR, P.qColors[0]));
    ERR(ReadColor(in_data, P_Q2_COLOR, P.qColors[1]));
    ERR(ReadColor(in_data, P_Q3_COLOR, P.qColors[2]));
    ERR(ReadColor(in_data, P_Q4_COLOR, P.qColors[3]));

    // ---- Readouts ----
    ERR(ReadCheck(in_data, P_SHOW_CLOCK_TEXT, &P.showClockText));
    ERR(ReadFloat(in_data, P_BEAT_DECIMALS, &f1));
    P.beatDecimals = (int)floor(f1 + 0.5f);
    if (P.beatDecimals < 0) P.beatDecimals = 0;
    if (P.beatDecimals > 4) P.beatDecimals = 4;
    ERR(ReadCheck(in_data, P_SHOW_LABELS, &P.showLabels));
    ERR(ReadCheck(in_data, P_SHOW_QUAD_TEXT, &P.showQuadText));

    // ---- Layout ----
    ERR(ReadFloat(in_data, P_CENTER_X, &f1)); P.centerX = f1 / 100.0f;
    ERR(ReadFloat(in_data, P_CENTER_Y, &f2)); P.centerY = f2 / 100.0f;
    ERR(ReadFloat(in_data, P_SIZE, &f3)); P.scale = f3 / 100.0f;
    ERR(ReadFloat(in_data, P_OPACITY, &f1)); P.opacity = f1 / 100.0f;
    ERR(ReadCheck(in_data, P_OVER_SOURCE, &P.overSource));

    (void)i2; (void)i3; (void)i4; (void)i5; (void)i6; (void)i7; (void)i8;

    if (err) { free(info); return err; }

    extraP->output->flags |= PF_RenderOutputFlag_GPU_RENDER_POSSIBLE;

    PF_CheckoutResult in_result;
    ERR(extraP->cb->checkout_layer(in_data->effect_ref, P_INPUT, P_INPUT, &req,
                                   in_data->current_time, in_data->time_step, in_data->time_scale, &in_result));
    if (err) { free(info); return err; }
    UnionLRect(&in_result.result_rect, &extraP->output->result_rect);
    UnionLRect(&in_result.max_result_rect, &extraP->output->max_result_rect);

    extraP->output->pre_render_data = info;
    extraP->output->delete_pre_render_data_func = DisposePreRenderData;
    return PF_Err_NONE;
}

// ---------------------------------------------------------------------------------------------
// CPU rendering

static PF_Err RenderWorldCPU(PF_InData *in_data, PF_OutData *out_data, PF_EffectWorld *input, PF_EffectWorld *output, PreRenderData *info)
{
    PF_Err err = PF_Err_NONE;
    AEFX_SuiteScoper<PF_WorldSuite2> worldSuite = AEFX_SuiteScoper<PF_WorldSuite2>(in_data, kPFWorldSuite, kPFWorldSuiteVersion2, out_data);
    PF_PixelFormat fmt = PF_PixelFormat_INVALID;
    ERR(worldSuite->PF_GetPixelFormat(output, &fmt));

    RenderParams P = info->P;
    P.originX = (float)output->origin_x;
    P.originY = (float)output->origin_y;

    int w = output->width, h = output->height;
    bool hasInput = input != NULL;
    int iw = hasInput ? input->width : 0, ih = hasInput ? input->height : 0;

    for (int y = 0; y < h; y++) {
        const unsigned char *srow = hasInput ? (const unsigned char *)input->data + (size_t)y * input->rowbytes : NULL;
        unsigned char *drow = (unsigned char *)output->data + (size_t)y * output->rowbytes;
        bool rowOk = hasInput && y < ih;
        for (int x = 0; x < w; x++) {
            chrono::RGBA src; src.r = src.g = src.b = src.a = 0.0f;
            bool srcOk = rowOk && x < iw;
            if (fmt == PF_PixelFormat_ARGB128) {
                if (srcOk) {
                    const PF_PixelFloat *sp = (const PF_PixelFloat *)srow + x;
                    src.r = sp->red; src.g = sp->green; src.b = sp->blue; src.a = sp->alpha;
                }
                chrono::RGBA o = chrono::shadePixel(P, (float)x, (float)y, src);
                PF_PixelFloat *dp = (PF_PixelFloat *)drow + x;
                dp->red = o.r; dp->green = o.g; dp->blue = o.b; dp->alpha = o.a;
            } else if (fmt == PF_PixelFormat_ARGB64) {
                if (srcOk) {
                    const PF_Pixel16 *sp = (const PF_Pixel16 *)srow + x;
                    const float inv = 1.0f / 32768.0f;
                    src.r = sp->red * inv; src.g = sp->green * inv; src.b = sp->blue * inv; src.a = sp->alpha * inv;
                }
                chrono::RGBA o = chrono::shadePixel(P, (float)x, (float)y, src);
                PF_Pixel16 *dp = (PF_Pixel16 *)drow + x;
                dp->red = (A_u_short)(chrono::clampf(o.r, 0.0f, 1.0f) * 32768.0f + 0.5f);
                dp->green = (A_u_short)(chrono::clampf(o.g, 0.0f, 1.0f) * 32768.0f + 0.5f);
                dp->blue = (A_u_short)(chrono::clampf(o.b, 0.0f, 1.0f) * 32768.0f + 0.5f);
                dp->alpha = (A_u_short)(chrono::clampf(o.a, 0.0f, 1.0f) * 32768.0f + 0.5f);
            } else if (fmt == PF_PixelFormat_ARGB32) {
                if (srcOk) {
                    const PF_Pixel8 *sp = (const PF_Pixel8 *)srow + x;
                    const float inv = 1.0f / 255.0f;
                    src.r = sp->red * inv; src.g = sp->green * inv; src.b = sp->blue * inv; src.a = sp->alpha * inv;
                }
                chrono::RGBA o = chrono::shadePixel(P, (float)x, (float)y, src);
                PF_Pixel8 *dp = (PF_Pixel8 *)drow + x;
                dp->red = (A_u_char)(chrono::clampf(o.r, 0.0f, 1.0f) * 255.0f + 0.5f);
                dp->green = (A_u_char)(chrono::clampf(o.g, 0.0f, 1.0f) * 255.0f + 0.5f);
                dp->blue = (A_u_char)(chrono::clampf(o.b, 0.0f, 1.0f) * 255.0f + 0.5f);
                dp->alpha = (A_u_char)(chrono::clampf(o.a, 0.0f, 1.0f) * 255.0f + 0.5f);
            } else {
                return PF_Err_BAD_CALLBACK_PARAM;
            }
        }
    }
    return PF_Err_NONE;
}

// ---------------------------------------------------------------------------------------------
// GPU setup / render

static PF_Err GPUDeviceSetup(PF_InData *in_data, PF_OutData *out_data, PF_GPUDeviceSetupExtra *extraP)
{
    PF_Err err = PF_Err_NONE;
    PF_GPU_Framework fw = extraP->input->what_gpu;
    ChronoLog("GPUDeviceSetup what_gpu=%d device_index=%lu", (int)fw, (unsigned long)extraP->input->device_index);
    if (fw != PF_GPU_Framework_CUDA) return PF_Err_NONE;   // decline other frameworks -> CPU fallback
    {
        char dbg[16];
        if (GetEnvironmentVariableA("CHRONOBEAT_FORCE_CPU", dbg, sizeof(dbg)) > 0) {
            ChronoLog("GPUDeviceSetup: CHRONOBEAT_FORCE_CPU set -> declining GPU");
            return PF_Err_NONE;
        }
    }

    AEFX_SuiteScoper<PF_GPUDeviceSuite1> gpuSuite = AEFX_SuiteScoper<PF_GPUDeviceSuite1>(in_data, kPFGPUDeviceSuite, kPFGPUDeviceSuiteVersion1, out_data);
    PF_GPUDeviceInfo dev;
    AEFX_CLR_STRUCT(dev);
    ERR(gpuSuite->GetDeviceInfo(in_data->effect_ref, extraP->input->device_index, &dev));

    CudaDriver &drv = Cuda();
    if (!drv.loaded) { ChronoLog("GPUDeviceSetup: CUDA driver unavailable, falling back"); return PF_Err_NONE; }

    CUcontext ctx = (CUcontext)dev.contextPV;
    CUmodule mod = NULL;
    CUfunction fn = NULL;
    drv.cuCtxPushCurrent(ctx);
    CUresult r = drv.cuModuleLoadDataEx(&mod, kChronoKernelImage, 0, NULL, NULL);
    if (r == 0) r = drv.cuModuleGetFunction(&fn, mod, "ChronoBeatRenderKernel");
    drv.cuCtxPopCurrent(NULL);
    if (r != 0) {
        ChronoLog("GPUDeviceSetup: module load failed r=%d (%s)", (int)r, CudaErrStr(drv, r));
        if (mod) { drv.cuCtxPushCurrent(ctx); drv.cuModuleUnload(mod); drv.cuCtxPopCurrent(NULL); }
        return PF_Err_NONE;
    }

    AEFX_SuiteScoper<PF_HandleSuite1> handleSuite = AEFX_SuiteScoper<PF_HandleSuite1>(in_data, kPFHandleSuite, kPFHandleSuiteVersion1, out_data);
    PF_Handle gpu_dataH = handleSuite->host_new_handle(sizeof(CudaGpuData));
    CudaGpuData *d = (CudaGpuData *)*gpu_dataH;
    d->module = mod;
    d->kernel = fn;
    d->ctx = ctx;

    extraP->output->gpu_data = gpu_dataH;
    out_data->out_flags2 = PF_OutFlag2_SUPPORTS_GPU_RENDER_F32;
    ChronoLog("GPUDeviceSetup: CUDA accepted (device_framework=%d)", (int)dev.device_framework);
    return PF_Err_NONE;
}

static PF_Err GPUDeviceSetdown(PF_InData *in_data, PF_OutData *out_data, PF_GPUDeviceSetdownExtra *extraP)
{
    ChronoLog("GPUDeviceSetdown what_gpu=%d", (int)extraP->input->what_gpu);
    if (extraP->input->what_gpu != PF_GPU_Framework_CUDA) return PF_Err_NONE;
    PF_Handle gpu_dataH = (PF_Handle)extraP->input->gpu_data;
    if (!gpu_dataH) return PF_Err_NONE;
    CudaGpuData *d = (CudaGpuData *)*gpu_dataH;
    CudaDriver &drv = Cuda();
    if (d && d->module && drv.loaded) {
        drv.cuCtxPushCurrent(d->ctx);
        drv.cuModuleUnload(d->module);
        drv.cuCtxPopCurrent(NULL);
    }
    AEFX_SuiteScoper<PF_HandleSuite1> handleSuite = AEFX_SuiteScoper<PF_HandleSuite1>(in_data, kPFHandleSuite, kPFHandleSuiteVersion1, out_data);
    handleSuite->host_dispose_handle(gpu_dataH);
    return PF_Err_NONE;
}

static PF_Err SmartRenderGPU(PF_InData *in_data, PF_OutData *out_data, PF_PixelFormat pixel_format,
                             PF_EffectWorld *input_worldP, PF_EffectWorld *output_worldP,
                             PF_SmartRenderExtra *extraP, PreRenderData *info)
{
    PF_Err err = PF_Err_NONE;
    if (pixel_format != PF_PixelFormat_GPU_BGRA128) {
        ChronoLog("SmartRenderGPU: unexpected pixel format %d", (int)pixel_format);
        return PF_Err_UNRECOGNIZED_PARAM_TYPE;
    }
    PF_Handle gpu_dataH = (PF_Handle)extraP->input->gpu_data;
    if (!gpu_dataH) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    CudaGpuData *d = (CudaGpuData *)*gpu_dataH;
    CudaDriver &drv = Cuda();
    if (!d || !d->kernel || !drv.loaded) return PF_Err_INTERNAL_STRUCT_DAMAGED;

    AEFX_SuiteScoper<PF_GPUDeviceSuite1> gpuSuite = AEFX_SuiteScoper<PF_GPUDeviceSuite1>(in_data, kPFGPUDeviceSuite, kPFGPUDeviceSuiteVersion1, out_data);
    PF_GPUDeviceInfo dev;
    AEFX_CLR_STRUCT(dev);
    ERR(gpuSuite->GetDeviceInfo(in_data->effect_ref, extraP->input->device_index, &dev));

    void *src_mem = NULL;
    void *dst_mem = NULL;
    int srcStride = 0;
    if (input_worldP) {
        ERR(gpuSuite->GetGPUWorldData(in_data->effect_ref, input_worldP, &src_mem));
        srcStride = input_worldP->rowbytes / 16;
    }
    ERR(gpuSuite->GetGPUWorldData(in_data->effect_ref, output_worldP, &dst_mem));

    int width = output_worldP->width;
    int height = output_worldP->height;
    int dstStride = output_worldP->rowbytes / 16;
    if (width <= 0 || height <= 0) return PF_Err_NONE;

    RenderParams P = info->P;
    P.originX = (float)output_worldP->origin_x;
    P.originY = (float)output_worldP->origin_y;

    CUstream stream = (CUstream)dev.command_queuePV;
    drv.cuCtxPushCurrent((CUcontext)dev.contextPV);
    void *args[] = { &dst_mem, &src_mem, &width, &height, &dstStride, &srcStride, &P };
    CUresult r = drv.cuLaunchKernel(d->kernel,
                                    (unsigned int)((width + 15) / 16), (unsigned int)((height + 15) / 16), 1,
                                    16, 16, 1, 0, stream, args, NULL);
    drv.cuCtxPopCurrent(NULL);
    if (r != 0) {
        ChronoLog("SmartRenderGPU: launch failed r=%d (%s) %dx%d", (int)r, CudaErrStr(drv, r), width, height);
        err = PF_Err_INTERNAL_STRUCT_DAMAGED;
    } else {
        // ChronoLog("SRGPU launched %dx%d stride=%d origin=(%d,%d)", width, height, dstStride, output_worldP->origin_x, output_worldP->origin_y);
    }
    return err;
}

// ---------------------------------------------------------------------------------------------
// SmartRender dispatcher

static PF_Err SmartRender(PF_InData *in_data, PF_OutData *out_data, PF_SmartRenderExtra *extraP, bool isGPU)
{
    PF_Err err = PF_Err_NONE, err2 = PF_Err_NONE;
    PF_EffectWorld *input_worldP = NULL, *output_worldP = NULL;
    PreRenderData *info = (PreRenderData *)extraP->input->pre_render_data;
    if (!info) return PF_Err_INTERNAL_STRUCT_DAMAGED;

    ERR(extraP->cb->checkout_layer_pixels(in_data->effect_ref, P_INPUT, &input_worldP));
    ERR(extraP->cb->checkout_output(in_data->effect_ref, &output_worldP));
    if (err || !output_worldP) {
        if (input_worldP) extraP->cb->checkin_layer_pixels(in_data->effect_ref, P_INPUT);
        return err ? err : PF_Err_INTERNAL_STRUCT_DAMAGED;
    }

    AEFX_SuiteScoper<PF_WorldSuite2> worldSuite = AEFX_SuiteScoper<PF_WorldSuite2>(in_data, kPFWorldSuite, kPFWorldSuiteVersion2, out_data);
    PF_PixelFormat pixel_format = PF_PixelFormat_INVALID;
    ERR(worldSuite->PF_GetPixelFormat(input_worldP ? input_worldP : output_worldP, &pixel_format));

    if (isGPU) {
        ERR(SmartRenderGPU(in_data, out_data, pixel_format, input_worldP, output_worldP, extraP, info));
    } else {
        ERR(RenderWorldCPU(in_data, out_data, input_worldP, output_worldP, info));
    }

    if (input_worldP) ERR2(extraP->cb->checkin_layer_pixels(in_data->effect_ref, P_INPUT));
    return err;
}

// ---------------------------------------------------------------------------------------------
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
    }
    return err;
}
