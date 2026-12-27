# ChronoBeat — GPU BPM Clock + Sound Sync for After Effects

**繁體中文（台灣）**：[../README.md](../README.md) ｜ **English**

**ChronoBeat** is a native, GPU-accelerated After Effects effect plug-in that fuses two classic BPM / beat visualiser templates into one SmartFX effect:

- **`clk_cc2023.aep`** — a clock-style beat visualiser: long / short hands, a pulsing beat ring, cross and sub-step ticks, a sweep trail and BPM / beat read-outs.
- **`mozuya BPM(RE2020)14.x.aep`** (`Sound_Sync`) — a quadrant beat dial: four coloured wedges, a rotating hand, a ring with eight ticks and measure / beat read-outs.

Everything is drawn procedurally, per pixel, in one pass — no precomps, baked keyframes, shape layers or third-party plug-ins. On NVIDIA GPUs the frame is rendered by a CUDA kernel through After Effects' native GPU device suite; anywhere else the plug-in transparently falls back to a pixel-identical CPU renderer.

![ChronoBeat overview](../previews/00_overview.png)

| | |
| --- | --- |
| Plug-in | `ChronoBeat.aex` (Windows x64, match name `ChronoBeat BPM Clock`) |
| Hosts tested | After Effects 2027 (27.0.1), After Effects 2026 (26.0) |
| GPU path | NVIDIA CUDA (AE GPU Device Suite, `PF_Cmd_SMART_RENDER_GPU`) |
| Fallback | Full-feature CPU renderer (8 / 16 / 32-bit float), pixel-identical |
| Parameters | 48 adjustable parameters in 6 collapsible groups |
| License | GPL-3.0 (GNU General Public License v3.0 or later) |

---

## Highlights

- **One effect, both visual languages** — the clk clock face and the mozuya Sound Sync dial live in the same effect and can be enabled separately or together (Hybrid).
- **Real GPU acceleration** — the CUDA kernel writes directly into After Effects' GPU world buffers (no CPU↔GPU round trips). An embedded fatbin covers `sm_75 / sm_86 / sm_89 / sm_120` plus PTX, loaded through the CUDA Driver API (`nvcuda.dll`); no CUDA Toolkit install is required on the user's machine.
- **Zero-asset, resolution-independent** — geometry and text are drawn from signed-distance shapes and a built-in vector stroke font, so the clock stays sharp at 250 px or 4K.
- **Time-aware engine** — keyframe `BPM`; enable `Animated BPM` and the hands follow the integrated tempo (90 → 128 → 160 BPM in the demo). `Beat Offset`, `Beats per Measure`, `Beat Level` and `Sub-steps per Beat` cover odd meters and pick-up starts.
- **Compositing built in** — turn `Composite Over Source` on to overlay the clock on footage / an adjustment layer, or off to replace the layer. `Backdrop` can be `Off`, `Disc` or `Full Frame`.
- **Presets and a demo project** — five ready-made `.ffx` animation presets and six demo comps that reproduce both source templates and show off the extras.

## Previews

| Clock (clk) | Sound Sync (mozuya) | Hybrid |
| --- | --- | --- |
| ![](../previews/01_clock_clk.png) | ![](../previews/02_sound_sync_mozuya.png) | ![](../previews/03_hybrid.png) |

| Neon Pulse | Mono Overlay (on gradient) | Animated BPM |
| --- | --- | --- |
| ![](../previews/04_neon_pulse.png) | ![](../previews/05_mono_overlay.png) | ![](../previews/06_animated_bpm.png) |

All previews are straight frames rendered by the CUDA path from `demo/ChronoBeat_Demo.aep`.

---

## Install

1. Download `ChronoBeat_v1.0.0_win64.zip` from the [Releases](../../releases) page (or build from source, below).
2. Copy `ChronoBeat.aex` into
   `C:\Program Files\Adobe\Adobe After Effects <version>\Support Files\Plug-ins\ChronoBeat\` (create the folder if needed).
3. Restart After Effects.
4. Apply **ChronoBeat** from *Effects & Presets → ChronoBeat → ChronoBeat* (or *Effect → ChronoBeat → ChronoBeat*).

### Presets

Apply via **Animation → Apply Animation Preset…** with a layer selected, or drag a `.ffx` from `presets/` onto a layer:

| Preset | Look |
| --- | --- |
| `01 Clock (clk).ffx` | Faithful `clk_cc2023.aep` look: 128 BPM, 4/4, navy disc, steel pulse ring, red hands and sweep trail, white read-outs. |
| `02 Sound Sync (mozuya).ffx` | Faithful `mozuya BPM(RE2020)14.x.aep` look: 150 BPM, transparent background, white dial with four quadrant colours. |
| `03 Hybrid Clock x Sync.ffx` | Clock ring, hands and trail outside, Sound Sync quadrant dial and read-outs in the centre. |
| `04 Neon Pulse.ffx` | Full-frame dark backdrop, cyan / pink palette, 3/4 meter, long trail. |
| `05 Mono Overlay.ffx` | Transparent white clock designed to be layered over footage (keep **Composite Over Source** on, put the effect on the footage or an adjustment layer). |

Open `demo/ChronoBeat_Demo.aep` (saved with AE 2027) to see all of them in context, including animated BPM and layout overrides.

---

## Feature map

### From `clk_cc2023.aep` (`clk`)

| Original template | ChronoBeat |
| --- | --- |
| `clk_ctrl` → `bpm` (128, keyframable) | `BPM` |
| `clk_ctrl` → `beat` (4) | `Beats per Measure` |
| `clk_ctrl` → `beatlevel` (4) | `Beat Level` (same short-hand and total-beat formulas as the original expressions) |
| `clk_ctrl` → `is_animated` (frame-by-frame BPM integration) | `Animated BPM` |
| `ui_beat_substeps` (3.9 → 4) | `Sub-steps per Beat` |
| `long` hand (one turn per beat) | Long hand inside **Hands** (`Long Hand Inner Radius`, `Long Hand Width`; outer edge follows `Ring Outer Radius`) |
| `short` hand (one turn per measure) | Short hand inside **Hands** (`Short Hand Inner Radius`, `Short Hand Length`, `Short Hand Width`, `Short Hand Taper`) |
| `long-blur` (radial wipe + radial blur trail) | **Sweep Trail** (`Trail Length`, `Trail Opacity`) |
| `blink` (per-beat fade, accent on beat 1) | **Pulse Ring** (`Ring Outer Radius`, `Ring Width`, `Ring Feather`, `Ring Fade Power`, `Ring Base Opacity`) |
| `guide_cross_bar` / `guide_substep_bar` | **Guide Ticks** (`Sub-steps per Beat`) |
| `bg` / `circle` backdrop | **Backdrop** `Disc`, `Backdrop Radius`, `Backdrop Opacity`, `Base Color` |
| `ui_contrast_color`, `ui_accent_color` | `Contrast Color`, `Accent Color` (`Text Color` for read-outs) |
| `beat`, `bpm`, `totalbeat`, labels, `/4` | **Clock Readouts** (`Beat Decimals`, `Labels & Meter Suffix`) |

### From `mozuya BPM(RE2020)14.x.aep` (`Sound_Sync`)

| Original template | ChronoBeat |
| --- | --- |
| `======Control======` rotation `time*(BPM/60)*360/4`, `BPM` slider (150) | `BPM`; quadrant progress = `(beatPos mod Beats per Measure) / Beats per Measure` |
| `1/4` … `4/4` quadrant wedges (trim paths + offset) | **Quadrant Dial** (`Quadrant Dial`, `Dial Radius`, `Wedge Opacity`, `Quadrant 1–4 Color`) |
| `Circle` outline, `to part`, `to part 2` ticks | Outline + 4 cardinal + 4 diagonal ticks inside **Quadrant Dial** (`Dial Outline Width`) |
| Rotating hand line | `Dial Hand Width` |
| `100` progress, `Beat` start-of-beat percentage, `Beat of measure`, `Every beat`, `Measure` | **Quadrant Readouts** |
| White lines, black comp background | `Text Color` (default 0.90 grey), `Backdrop = Off` |

---

## Parameters

48 adjustable parameters in six groups (only **Tempo** is expanded by default). Full tables are in the Traditional Chinese README; the groups are:

| Group | Contents |
| --- | --- |
| **Tempo** | `BPM` (128), `Beats per Measure` (4), `Beat Level` (4), `Animated BPM` (Off), `Beat Offset` (0) |
| **Backdrop & Colors** | `Backdrop` (`Off` / `Disc` / `Full Frame`), `Backdrop Radius` (70), `Backdrop Opacity` (70%), `Base Color` (14,13,28), `Contrast Color` (214,239,249), `Accent Color` (214,24,60), `Text Color` (255,255,255) |
| **Clock Face** | `Guide Ticks` (On), `Sub-steps per Beat` (4), `Pulse Ring` (On), `Ring Outer Radius` (100), `Ring Width` (30), `Ring Feather` (2), `Ring Fade Power` (1.0), `Ring Base Opacity` (0%), `Hands` (On), `Long Hand Inner Radius` (60), `Long Hand Width` (4), `Short Hand Inner Radius` (54), `Short Hand Length` (85), `Short Hand Width` (8), `Short Hand Taper` (95%), `Sweep Trail` (On), `Trail Length` (62°), `Trail Opacity` (90%) |
| **Quadrant Dial** | `Quadrant Dial` (Off), `Dial Radius` (50), `Dial Outline Width` (2.5), `Wedge Opacity` (100%), `Dial Hand Width` (2.6), `Quadrant 1–4 Color` (212,212,212 / 173,132,132 / 132,173,132 / 132,132,173) |
| **Readouts** | `Clock Readouts` (On), `Beat Decimals` (3, 0–4), `Labels & Meter Suffix` (On), `Quadrant Readouts` (Off) |
| **Layout & Composite** | `Center X` / `Center Y` (50% each, may go outside the layer), `Size` (100%, scales with `min(layer width, height) / 250`), `Opacity` (100%), `Composite Over Source` (On) |

---

## GPU acceleration

- Declares `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32` and uses SmartFX (`PF_Cmd_SMART_PRE_RENDER`, `PF_Cmd_SMART_RENDER_GPU`).
- In `PF_Cmd_GPU_DEVICE_SETUP` the plug-in accepts `PF_GPU_Framework_CUDA`, pushes the AE-provided CUDA context and loads an embedded fatbin with the CUDA Driver API (`cuModuleLoadDataEx` / `cuLaunchKernel`, resolved at runtime from `nvcuda.dll`). No link-time CUDA dependency, no runtime compiler.
- The fatbin is built for `sm_75`, `sm_86`, `sm_89`, `sm_120` and includes PTX for `compute_70` and `compute_89` so newer GPUs JIT from PTX.
- In `PF_Cmd_SMART_RENDER_GPU` the kernel reads the AE BGRA float input world (padded row stride, premultiplied alpha) and writes the output world in a single launch.
- If CUDA is not offered (Mercury Software Only, non-NVIDIA GPU, remote desktop…), `GPUDeviceSetup` simply doesn't accept the device and After Effects calls `PF_Cmd_SMART_RENDER`; the CPU path uses the exact same `src/RenderCore.h` drawing code.

Debug switches (environment variables read by the plug-in):

| Variable | Effect |
| --- | --- |
| `CHRONOBEAT_FORCE_CPU=1` | Decline GPU even when CUDA is offered (for parity tests) |
| `CHRONOBEAT_LOG=<file>` | Append plug-in events (GlobalSetup, GPU framework handshake, errors) |

### Measured on the development machine (RTX 5080 16 GB, AE 27.0.1x10)

| Check | Result |
| --- | --- |
| GPU handshake | `what_gpu=3 (CUDA)`, `device_framework=3`, CUDA accepted |
| Render-queue test set | 6 comps, **399 frames** (clock, Sound Sync, hybrid, neon, animated BPM 60→180, layout transform) |
| GPU vs CPU | pixel comparison of all 399 frames: **max difference 0/255**, zero pixels above threshold |
| Hosts | AE 2027 (27.0.1x10) and AE 2026 (26.0x67) both load the plug-in and accept CUDA |
| Cache correctness | `PF_OutFlag_NON_PARAM_VARY`, `PF_OutFlag_WIDE_TIME_INPUT`, `PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT` set so time-varying output on still layers re-renders every frame |

---

## Building from source

Requirements:

- Windows x64, Visual Studio 2022 Build Tools (or later) with the C++ x64 toolset (`cl`, `rc`, `link`)
- [After Effects SDK](https://developer.adobe.com/after-effects/) 25.6 or later (not included — get it from Adobe). Point `AESDK_ROOT` at the SDK's `Examples` folder (the one containing `Headers\`, `Resources\PiPLtool.exe`, `Util\`).
- CUDA 12.8+ `nvcc` (CUDA Toolkit, or the `cuda_nvcc` redistributable archive). Set `CUDA_NVCC` to `nvcc.exe` or have it under `%CUDA_PATH%`.
- Node.js (used by `tools/embed_fatbin.js`)

```bat
set AESDK_ROOT=C:\path\to\AfterEffectsSDK\Examples
set CUDA_NVCC=C:\path\to\cuda\bin\nvcc.exe
build.cmd all
```

`build.cmd` runs four steps:

1. `nvcc -fatbin` compiles `src/gpu/ChronoKernel.cu` (which includes the shared `src/RenderCore.h` and `src/ChronoParams.h`).
2. `tools/embed_fatbin.js` turns the fatbin into `src/gpu/ChronoKernelImage.h`.
3. `cl /EP` + `PiPLtool.exe` + `rc` build `ChronoBeatPiPL.res`.
4. `cl /O2 /MT` compiles `src/ChronoBeat.cpp` and links `dist/ChronoBeat.aex` with `kernel32.lib user32.lib`.

Other targets: `build.cmd kernel` (steps 1–2 only), `build.cmd plugin` (steps 3–4, reusing the fatbin), `build.cmd standalone` (builds `tools/render_test.cpp`, a tiny CPU renderer for previewing the look without After Effects — this is what CI runs).

```
src/
  ChronoBeat.h        parameter IDs, defaults, names, version
  ChronoBeat.cpp      AE entry point: parameters, SmartFX, CUDA setup/launch, CPU fallback
  ChronoParams.h      POD parameter block shared by host and device
  RenderCore.h        procedural renderer: SDF shapes, vector stroke font, read-outs
  gpu/ChronoKernel.cu CUDA kernel wrapper (BGRA <-> RGBA, compositing)
resources/ChronoBeatPiPL.r
tools/                embed_fatbin.js, render_test.cpp, compare_frames.py
presets/              five .ffx animation presets
demo/                 ChronoBeat_Demo.aep
previews/             rendered preview frames
docs/README.en.md     this file
build.cmd             Windows build script
```

---

## Limitations

- **CUDA only for GPU.** AMD / Intel GPUs and "Software Only" mode use the CPU fallback (identical output, slower). The renderer is isolated in `RenderCore.h` so other backends can be added.
- **Built-in stroke font.** Read-outs use a vector stroke font covering `0–9 . / b e a t p m`; there is no free-text parameter (the source templates had fixed labels too).
- **No audio analysis.** Like both source templates, tempo comes from the `BPM` parameter (keyframable; `Animated BPM` integrates it). The separate Beatgrid script is not part of this plug-in.
- **Quadrant wedges use fixed quarters.** Colours are applied over four 25 % slices of the measure; read-outs and hands still follow `Beats per Measure` when it isn't 4.
- `Animated BPM` integration samples at most 6000 points, widening the interval automatically for very long comps.
- Applying the effect to an opaque solid with `Backdrop = Off` still yields the solid as the background; use a footage layer, a transparent layer, or an adjustment layer (with **Composite Over Source** on) for overlays.

---

## Verification

- **GPU vs CPU parity** — render a test set with the GPU path, then set `CHRONOBEAT_FORCE_CPU=1` before launching After Effects and render the same set again; `tools/compare_frames.py <gpu_dir> <cpu_dir>` diffs the TIFF sequences pixel by pixel with Pillow + NumPy. The last run covered 6 comps / 399 frames with a maximum difference of 0/255.
- **CI** — GitHub Actions runs `build.cmd standalone` and smoke-renders the three main looks (clock, Sound Sync, hybrid) without needing the Adobe SDK.

## Credits

ChronoBeat is an independent re-implementation inspired by the following authors and works. It is not affiliated with or endorsed by them; the original AEP files remain the property of their respective authors.

- **mozuya** ([@mozuya_](https://x.com/mozuya_)) — author of the mozuya BPM series and of `mozuya BPM(RE2020)14.x.aep` (`Sound_Sync`). ChronoBeat's **Quadrant Dial** and its read-outs are modelled on this template.
- **yama_ko** ([www.yama-ko.net](https://www.yama-ko.net/)) — creator of the original `clock.aep` released at AEOFF 2018, the clock-hand rhythm display concept at the origin of ChronoBeat's clock style.
- **Aodaruma** ([Aodaruma/clock.aep_v2](https://github.com/Aodaruma/clock.aep_v2)) — author of `clock.aep v2` / `clk_cc2023.aep`, who reworked yama_ko's `clock.aep` with compound / mixed meters, BPM animation, odd-meter animation, customisable UI colours, Essential Graphics support, beat-length display and marker-based beat / BPM read-outs, released under the MIT License. ChronoBeat's **Clock Face** is based on this template.

Thanks also to everyone who uses, tests and suggests improvements.

## Trademarks and third-party software

- After Effects and Adobe are trademarks of Adobe Inc. The After Effects SDK is not redistributed here; obtain it from Adobe to build the plug-in.
- CUDA is a trademark of NVIDIA Corporation.

## License

This project is released under the **GNU General Public License v3.0 (GPL-3.0, or any later version)**. See [LICENSE](../LICENSE) for the full text.

You are free to use, modify and redistribute it (including commercially), provided derivative works are released under the same license with copyright notices and change indications preserved.
