// ChronoBeat - After Effects effect plug-in (GPU accelerated, SmartFX).
// Copyright (C) 2026 xup61069
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#define CHRONO_NAME          "ChronoBeat"
#define CHRONO_DISPLAY_NAME  "ChronoBeat"
#define CHRONO_MATCH_NAME    "ChronoBeat BPM Clock"
#define CHRONO_CATEGORY      "Generate"
#define CHRONO_DESCRIPTION "GPU beat clock and mozuya sound sync dial."
#define CHRONO_SUPPORT_URL   "https://github.com/xup61069/ChronoBeat"

#define CHRONO_MAJOR_VERSION 2
#define CHRONO_MINOR_VERSION 4
#define CHRONO_BUG_VERSION   1
#define CHRONO_STAGE_VERSION PF_Stage_RELEASE
#define CHRONO_BUILD_VERSION 1

// Parameter indices. Topic start/end parameters count as well.
enum ChronoParamID
{
    P_INPUT = 0,

    // ---- Tempo ----
    P_TOP_TEMPO,            // 1
    P_BPM,                  // 2
    P_BEATS,                // 3
    P_BEATLEVEL,            // 4
    P_ANIMATED,             // 5
    P_BEAT_OFFSET,          // 6
    P_END_TEMPO,            // 7

    // ---- Backdrop & Colors ----
    P_TOP_BACKDROP,         // 8
    P_BACKDROP_MODE,        // 9
    P_BACKDROP_RADIUS,      // 10
    P_BACKDROP_OPACITY,     // 11
    P_BASE_COLOR,           // 12
    P_CONTRAST_COLOR,       // 13
    P_ACCENT_COLOR,         // 14
    P_TEXT_COLOR,           // 15
    P_END_BACKDROP,         // 16

    // ---- Clock Face (clk) ----
    P_TOP_CLOCK,            // 17
    P_SHOW_TICKS,           // 18
    P_SUBSTEPS,             // 19
    P_SHOW_PULSE,           // 20
    P_RING_OUTER,           // 21
    P_RING_WIDTH,           // 22
    P_RING_FEATHER,         // 23
    P_RING_FADE,            // 24
    P_RING_BASE,            // 25
    P_SHOW_HANDS,           // 26
    P_LONG_INNER,           // 27
    P_LONG_WIDTH,           // 28
    P_SHORT_INNER,          // 29
    P_SHORT_OUTER,          // 30
    P_SHORT_WIDTH,          // 31
    P_SHORT_TAPER,          // 32
    P_SHOW_TRAIL,           // 33
    P_TRAIL_LENGTH,         // 34
    P_TRAIL_OPACITY,        // 35
    P_END_CLOCK,            // 36

    // ---- Quadrant Dial (Sound Sync) ----
    P_TOP_QUAD,             // 37
    P_SHOW_QUAD,            // 38
    P_QUAD_RADIUS,          // 39
    P_QUAD_LINE,            // 40
    P_QUAD_WEDGE_OPACITY,   // 41
    P_QUAD_HAND,            // 42
    P_Q1_COLOR,             // 43
    P_Q2_COLOR,             // 44
    P_Q3_COLOR,             // 45
    P_Q4_COLOR,             // 46
    P_END_QUAD,             // 47

    // ---- Readouts ----
    P_TOP_TEXT,             // 48
    P_SHOW_CLOCK_TEXT,      // 49
    P_BEAT_DECIMALS,        // 50
    P_SHOW_LABELS,          // 51
    P_SHOW_QUAD_TEXT,       // 52
    P_END_TEXT,             // 53

    // ---- Layout & Composite ----
    P_TOP_LAYOUT,           // 54
    P_CENTER_X,             // 55
    P_CENTER_Y,             // 56
    P_SIZE,                 // 57
    P_OPACITY,              // 58
    P_OVER_SOURCE,          // 59
    P_END_LAYOUT,           // 60

    P_REVERSE,              // 61
    P_SWING,                // 62
    P_DENOMINATOR,          // 63
    P_TOP_MIDI,             // 64
    P_MIDI_ENABLE,          // 65
    P_MIDI_TOTAL,           // 66
    P_MIDI_ORIGIN,          // 67
    P_MIDI_BAR,             // 68
    P_END_MIDI,             // 69
    P_STYLE,                // 70
    P_TRACK_HEIGHT, P_CURSOR_WIDTH,
    P_NODE_RADIUS, P_SATELLITE_RADIUS,
    P_BOUNCE_HEIGHT, P_BALL_RADIUS,
    P_ARM_ANGLE, P_WEIGHT_POSITION,
    P_NUM_PARAMS
};

// Parameter defaults (kept in one place so the preset script and the plug-in agree).
#define DEF_BPM             128.0f
#define DEF_BEATS           4.0f
#define DEF_BEATLEVEL       4.0f
#define DEF_BEAT_OFFSET     0.0f
#define DEF_BACKDROP_MODE   2       // 1 = Off, 2 = Disc, 3 = Full Frame
#define DEF_BACKDROP_RADIUS 70.0f
#define DEF_BACKDROP_OPACITY 70.0f
#define DEF_SUBSTEPS        4.0f
#define DEF_RING_OUTER      100.0f
#define DEF_RING_WIDTH      30.0f
#define DEF_RING_FEATHER    2.0f
#define DEF_RING_FADE       1.0f
#define DEF_RING_BASE       0.0f
#define DEF_LONG_INNER      60.0f
#define DEF_LONG_WIDTH      4.0f
#define DEF_SHORT_INNER     54.0f
#define DEF_SHORT_OUTER     85.0f
#define DEF_SHORT_WIDTH     8.0f
#define DEF_SHORT_TAPER     95.0f
#define DEF_TRAIL_LENGTH    62.0f
#define DEF_TRAIL_OPACITY   90.0f
#define DEF_QUAD_RADIUS     50.0f
#define DEF_QUAD_LINE       2.5f
#define DEF_QUAD_WEDGE_OPACITY 100.0f
#define DEF_QUAD_HAND       2.6f
#define DEF_BEAT_DECIMALS   1.0f
