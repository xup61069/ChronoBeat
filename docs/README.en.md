# ChronoBeat 2.4.2

[繁體中文（台灣）](../README.md) ｜ **English** ｜ [日本語](README.ja.md)

[![Version](https://img.shields.io/badge/version-2.4.2-blue.svg)](#changelog)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](../LICENSE)
[![After Effects 2026 / 2027](https://img.shields.io/badge/After%20Effects-2026%20%2F%202027-9999ff.svg)](#requirements)
[![Platform: Windows x64](https://img.shields.io/badge/platform-Windows%20x64-lightgrey.svg)](#requirements)

**Align to the beat with BPM or MIDI inside After Effects — and generate motion, grid markers, keyframes and a click track from one shared timeline.**

**[⬇ One-click installer (Windows x64, Setup.exe)](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-Setup.exe)** ｜ [All downloads](../../../releases/latest) ｜ [win64 ZIP](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-win64.zip)

ChronoBeat has two parts that share one beat schedule:

- **Native effect `ChronoBeat`** (*Effect → Generate → ChronoBeat*) — a GPU-accelerated SmartFX effect with seven beat visual styles (Clock, mozuya Sound Sync, Hybrid, Timeline, Orbit, Bounce, Pendulum), drawn procedurally per pixel, with a pixel-identical CPU path when no GPU is available.
- **ScriptUI panel `ChronoBeat`** (*Window → ChronoBeat*) — a dockable panel for BPM and meter, tap tempo, BPM detection from markers, Standard MIDI import (tempo and meter changes), Beatgrid-style grids, phrase markers, click-track WAV synthesis, and one-click creation of grid layers, visual layers and audio layers in the active comp.

![Seven visual styles](../previews/styles.gif)

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installation](#installation)
- [Quick start](#quick-start)
- [Seven visual styles](#seven-visual-styles)
- [Native effect: full parameter reference](#native-effect-full-parameter-reference)
- [Meters, meter changes, swing and MIDI mapping](#meters-meter-changes-swing-and-midi-mapping)
- [Panel reference](#panel-reference)
- [Demo and assets](#demo-and-assets)
- [GPU acceleration and rendering](#gpu-acceleration-and-rendering)
- [Building and testing](#building-and-testing)
- [Repository layout](#repository-layout)
- [Changelog](#changelog)
- [Troubleshooting](#troubleshooting)
- [Credits](#credits)
- [License](#license)

---

## Features

**Native effect**

- **Seven visual styles**: Clock, mozuya Sound Sync, Hybrid, Timeline, Orbit, Bounce, Pendulum. Switching styles keeps the settings of the other styles.
- **Meter-aware read-outs**: numerator 1–32, denominator 1 / 2 / 4 / 8 / 16 / 32 / 64; compound, mixed and odd meters including 6/8 and 7/8.
- **Meter and tempo changes**: keyframe `Beats per Measure` / `Beat Unit` with Hold keys for meter changes; keyframe `BPM` with `Animated BPM` for integrated tempo; `Swing` 50–75 %; `Reverse`.
- **mozuya Sound Sync (new in 2.4)**: the dial is divided by the bar's beat count, the sweep restarts every beat, four beat colours cycle. Centre = beat within the bar, top = bar progress % and meter, bottom = bar number and total beat count.
- **Full clock controls**: ticks, sub-steps, pulse ring (radius, width, feather, fade power, base opacity), long and short hands (inner radius, length, width, taper), sweep trail.
- **MIDI beat mapping**: imported MIDI tempo, meter, total beats and bar index can be written as effect keyframes so every frame reproduces the MIDI timeline exactly.
- **GPU acceleration**: NVIDIA CUDA through the After Effects GPU Device Suite, embedded fatbin loaded via the CUDA Driver API; the CPU fallback supports 8 / 16 / 32-bit and float and matches the GPU pixel for pixel.
- **Composite over footage**: `Composite Over Source`, `Backdrop` (Off / Plate / Full Frame), `Size`, `Center X/Y`, `Opacity`.

**ScriptUI panel**

- **Tempo**: BPM with `−` / `+` / `÷2` / `×2` (Shift ±10, Alt ±0.1), Tap Tempo, From markers (median-filtered), meter, Swing, live seconds/frames for one beat, one bar and one phrase.
- **MIDI**: import SMF format 0/1 (up to 16 MiB), read tempo and meter maps, summary of BPM range, tempo changes, meters and notes; filter by track, channel, pitch and minimum velocity; add note-start markers (`♪C4`).
- **Phrase**: phrase markers every N bars (`1 → 2 → 3 → 4 → 5`), six formats (sequence, bar, sequence + bar, sequence + meter, bar range, custom template), prefix, start bar/number, extend to next phrase, colours (including alternating cyan/purple), written to the comp timeline, the grid layer or both.
- **Click**: synthesize a 16-bit PCM WAV click track in ExtendScript (Woodblock / Beep / Soft, volume, phrase accent, sub-clicks, 22.05 kHz / 44.1 kHz), auto-import it into the project and place it on the timeline; follows MIDI tempo/meter changes.
- **Grid**: Beats / Bars / Subdivisions units, frame snapping, grid layer (guide layer with markers), keyframes (Beatgrid mode: anchor point at bars, position at beats/subdivisions, or anchor to grid), `Beat Position`, `Bar Index` and `Beat in Bar` sliders.
- **Visual**: creates a layer with the ChronoBeat effect already configured (style, BPM, meter, swing, MIDI map). Grid, visual and click track can be built together in one undo group.
- **Update selected**: updates existing ChronoBeat grid / visual / click layers in place.
- **Three languages**: the panel switches live between Traditional Chinese (default), Japanese and English, remembers the choice, and keeps the loaded MIDI and edits. Native parameter labels are Chinese on Chinese AE hosts and English elsewhere.

---

## Requirements

| Item | Requirement |
| --- | --- |
| OS | Windows 10 / 11 x64 |
| After Effects | 2026 (26.x) or 2027 (27.x); the installer can select both |
| GPU | NVIDIA GPU with CUDA offered by AE for GPU acceleration; otherwise the CPU renderer is used automatically |
| Panel | ExtendScript / ScriptUI only, no third-party add-ons; writing WAVs needs script file-write access in AE preferences |
| Building from source | Visual Studio 2022+ x64 C++ tools, Adobe After Effects SDK 25.6+, CUDA 12.8+ (`nvcc`), Node.js, Python 3 (packaging and tests), .NET Framework `csc` (installer only) |

> Older After Effects versions and 32-bit hosts are not supported. HotFX is an optional alternative renderer (see [GPU acceleration and rendering](#gpu-acceleration-and-rendering)); the installer does not install HotFX.

---

## Installation

### Option 1: Installer (recommended)

1. **Save your project and close After Effects.** Download **`ChronoBeat-2.4.2-Setup.exe`** above and allow Windows to run it.
   The installer is unsigned, so SmartScreen may warn you; make sure the file comes from this project's GitHub Releases and verify it against the matching `.sha256` file.
2. Tick **AE 2026**, **2027**, or both (or choose the AE folder / `Support Files` manually) and click **安裝 (Install)**.
   The installer verifies that AE is not running and that no other copy of the plug-in exists, backs up existing files to `%USERPROFILE%\ChronoBeat-Backups\<timestamp>-…`, then copies the new files.
3. Open After Effects:
   - Native effect: **Effect → Generate → ChronoBeat**.
   - Panel: **Window → ChronoBeat** (listed under Window → Extensions / ScriptUI Panels).

The installer places two files under the After Effects folder:

| File | Location |
| --- | --- |
| `ChronoBeat.aex` | `Support Files\Plug-ins\ChronoBeat\ChronoBeat.aex` |
| `ChronoBeat.jsx` | `Support Files\Scripts\ScriptUI Panels\ChronoBeat.jsx` |

### Option 2: win64 ZIP (no installer needed: run `Install.bat` or copy the folders)

`ChronoBeat-2.4.2-win64.zip` contains only what is needed to install, laid out like After Effects' `Support Files` folder:

```text
(extracted folder)
├─ Install.bat                         ← double-click to install
├─ Plug-ins\ChronoBeat\ChronoBeat.aex
├─ Scripts\ScriptUI Panels\ChronoBeat.jsx
├─ README.md
└─ LICENSE
```

- **Automatic install**: close After Effects, then double-click `Install.bat` and approve the UAC prompt. The script will:
  1. verify that `AfterFX.exe` / `aerender.exe` are not running;
  2. detect every After Effects installation (2026, 2027, …) from the registry and `%ProgramFiles%\Adobe\Adobe After Effects 20*` and install into each; if none is found it asks you to drag in your AE folder (or its `Support Files`);
  3. check that no other `ChronoBeat.aex` under `Plug-ins` would load a second copy;
  4. back up existing files to `%USERPROFILE%\ChronoBeat-Backups\<timestamp>-bat\`, remove legacy files (`Scripts\ChronoBeat MIDI.jsx` etc.), copy the new `ChronoBeat.aex` and `ChronoBeat.jsx`, and compare each copy byte for byte.
  Restart AE when it finishes. You can also target one folder: `Install.bat "D:\Adobe After Effects 2027"` (or its `Support Files`).
- **Copy the folders by hand**: close AE, then drag or copy the extracted `Plug-ins` and `Scripts` folders into `...\Adobe After Effects 20xx\Support Files\` and choose *Merge / Replace* when Windows asks; or copy the whole extracted folder over a custom AE installation path.

Notes:

- Keep only **one** copy of the plug-in. Any other `ChronoBeat.aex` under `Plug-ins` causes duplicate loading; both `Install.bat` and the installer detect this and stop.
- Old v2.1–v2.3 used `Scripts\ChronoBeat MIDI.jsx`; `Install.bat` backs it up and removes it automatically. Delete it yourself if you copy the folders by hand.
- `win64.zip` holds only the files needed to install. GitHub's auto-generated source archives contain **no compiled binaries**. Source, `presets/`, `demo/`, `previews/`, `tools/` and the HotFX module (built as `dist\chronobeat_v2.cpp`) live in the GitHub repository; a full build produces `dist\ChronoBeat.aex`, `dist\ChronoBeat.jsx` and `dist\chronobeat_v2.cpp`.
- The installer does not install HotFX, demo projects or third-party scripts.

### Updating and uninstalling

- **Update**: close AE and run the newer Setup (or `Install.bat`, or copy the folders); replaced files are backed up under `%USERPROFILE%\ChronoBeat-Backups\`.
- **Uninstall**: there is no separate uninstaller; delete the two files above (restore from the backup folder if needed). Existing projects are never modified by the installer.

---

## Quick start

1. Open (or create) a composition.
2. Open **Window → ChronoBeat** and enter BPM and meter on the **Tempo** tab, or load a `.mid` on the **MIDI** tab (try `demo/Mixed-Meter.mid`: 3/4 → 6/8 → 7/8 → 5/4 at 120 → 120 → 150 → 100 BPM).
3. In **Range and output** choose the in/out range and tick what you want:
   - **Grid layer**: a `ChronoBeat Grid · …` guide layer with markers, keyframes and sliders (configured on the **Grid** tab).
   - **Visual**: a `ChronoBeat Visual · …` layer with the native effect and a style dropdown (seven styles).
   - **Click**: tick *Generate click track (WAV)* on the **Click** tab.
   - **Phrase**: set phrase markers on the **Phrase** tab.
4. Click **Apply to comp**. To modify the result later, select the ChronoBeat layers and click **Update**.

You can also apply the visual by hand: add **ChronoBeat** to any solid, adjustment layer or footage layer and edit the parameters in Effect Controls (see [Native effect: full parameter reference](#native-effect-full-parameter-reference)).

> **Tip**: to overlay the clock on footage, apply the effect to the footage layer or an adjustment layer, keep **Composite Over Source** on, and set **Backdrop** to Off.
> The panel remembers its settings (BPM, meter, range, checkboxes, language…) between sessions.

---

## Seven visual styles

Switch the **Style** parameter in Effect Controls; switching back restores the previous values of that style. The clock now defaults to one decimal place; `Beat Decimals` (Readouts) selects 0–4. All seven thumbnails below show 7/8 at bar 4, beat 5.

| Style | Preview | Controls | Notes |
| --- | --- | --- | --- |
| Clock | <img src="../previews/24-0.png" width="180" alt="Clock"> | Ticks, pulse ring, hands, trail, decimals | The original `clk_cc2023.aep` look: big elapsed beats in this bar (from 0), bottom row `bar` / `beat` (total) / `bpm`, `/meter` on the right. |
| mozuya Sound Sync | <img src="../previews/24-1.png" width="180" alt="mozuya Sound Sync"> | Dial radius, outline, wedge, hand, four cycling beat colours, Swing, Reverse | Dial divided by the bar's beat count; the sweep restarts every beat with four colours cycling. Centre = beat within the bar (from 1); top = bar progress % and meter; bottom `bar` = bar number and `Σ` = total beats (all counts start at 1). |
| Hybrid | <img src="../previews/24-2.png" width="180" alt="Hybrid"> | Clock and dial settings independently | Shows the clock elements together with the new dial; read-outs use the dial read-outs. |
| Timeline | <img src="../previews/24-3.png" width="180" alt="Timeline"> | Track height, cursor width | Segmented transport with a continuous playhead and a sub-beat ruler; played segments fill with the accent colour. |
| Orbit | <img src="../previews/24-4.png" width="180" alt="Orbit"> | Node radius, satellite radius | One station per beat around a circle; the current beat glows in the accent colour while the satellite travels between stations. |
| Bounce | <img src="../previews/24-5.png" width="180" alt="Bounce"> | Bounce height, ball radius | One pad per beat; the ball lands on each beat and the pad dips and lights up; the last beat sends the ball back to the first pad. |
| Pendulum | <img src="../previews/24-6.png" width="180" alt="Pendulum"> | Swing angle, weight position | A mechanical metronome: the arm reaches an extreme on every beat, an arc scale shows the swing, and the weight slides on the arm (visual only). |

The four rhythm styles (Timeline, Orbit, Bounce, Pendulum) and Hybrid show the same read-out row: bar, current beat, meter and BPM. Every style supports `Swing`, `Reverse` and the full meter range (1–32 beats, denominator 1–64).

---

## Native effect: full parameter reference

The native effect `ChronoBeat` (match name `ChronoBeat BPM Clock`, category `Generate`) has **64 adjustable parameters**; some are shown only for particular styles or modes. Parameter indices of the v1 plug-in are preserved, so existing projects upgrade in place.

> Chinese AE hosts show Chinese parameter names; other hosts show English names. If your custom expressions reference ChronoBeat parameters by display name, review them after changing the AE language; referencing by match name or index is unaffected.

### Style and global

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Style | Clock | Clock, Timeline, Orbit, Bounce, Pendulum, mozuya Sound Sync, Hybrid | Visual style; only relevant parameters are shown, the rest keep their values |
| Reverse | Off | On / Off | Reverses all motion directions |
| Swing | 50% | 50–75% | Swung off-beats; downbeats stay locked |
| Beat Unit | 4 | Legacy, 1, 2, 4, 8, 16, 32, 64 | Note value of one beat; outside Legacy, beat seconds = `240 / (BPM × denominator)` |
| Track Height | 14 | 4–20 | Timeline: track height |
| Cursor Width | 2.7 | 1–7 | Timeline: playhead width |
| Node Radius | 9 | 2–11 | Orbit: station radius (auto-limited at high beat counts) |
| Satellite Radius | 5.4 | 1–7 | Orbit: satellite radius |
| Bounce Height | 65 | 10–80 | Bounce: jump height |
| Ball Radius | 9 | 3–14 | Bounce: ball radius |
| Swing Angle | 41.4° | 12–44 | Pendulum: maximum arm angle |
| Weight Position | 78 | 30–96 | Pendulum: weight position on the arm |

### Tempo

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| BPM | 128 | 1–1000 (slider 40–300) | Quarter notes per minute; keyframable |
| Beats per Measure | 4 | 1–32 | Meter numerator; Hold keys create meter changes |
| Beat Level | 4 | 1–16 | Shown only for Beat Unit = Legacy and no MIDI map; legacy short-hand / total-beat multiplier |
| Animated BPM | Off | On / Off | Integrates the BPM curve (quarter notes) so beat positions follow tempo changes |
| Beat Offset | 0 | -64 to 64 (slider -8 to 8) | Beat phase offset (beats) |

### Backdrop & Colors

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Backdrop | Plate | Off, Plate, Full Frame | Off = transparent; Plate = circular plate; Full Frame = fills the layer |
| Backdrop Radius | 70 | 1–500 (slider 1–200) | Plate radius (Clock, mozuya, Hybrid) |
| Backdrop Opacity | 70% | 0–100% | Backdrop fill opacity |
| Base Color | 14, 13, 28 | Color | Dark background, pads, shadows |
| Contrast Color | 214, 239, 249 | Color | Ticks, labels, secondary shapes (hidden for mozuya Sound Sync) |
| Accent Color | 214, 24, 60 | Color | Hands, trail, first-beat ring, playhead, active pads (hidden for mozuya Sound Sync) |
| Text Color | 255, 255, 255 | Color | Read-out text |

### Clock Face (Clock and Hybrid styles)

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Guide Ticks | On | On / Off | Cross ticks plus sub-step ticks |
| Sub-steps per Beat | 4 | 1–12 | Subdivisions per beat (lines = beats × sub-steps) |
| Pulse Ring | On | On / Off | Per-beat fading ring; accent colour on the first beat of each bar |
| Ring Outer Radius | 100 | 10–200 | Ring outer edge (long hand outer edge follows it) |
| Ring Width | 30 | 1–120 | Ring thickness |
| Ring Feather | 2 | 0–30 | Edge softness |
| Ring Fade Power | 1.0 | 0.2–6 | Fade curve exponent (1 = linear, higher fades earlier) |
| Ring Base Opacity | 0% | 0–100% | Constant ring brightness |
| Hands | On | On / Off | Long hand (one turn per beat) and short hand (one turn per bar) |
| Long Hand Inner Radius | 60 | 0–300 | Long hand inner edge |
| Long Hand Width | 4 | 0.5–40 | Long hand width |
| Short Hand Inner Radius | 54 | 0–300 | Short hand inner edge |
| Short Hand Length | 85 | 1–400 | Short hand outer edge |
| Short Hand Width | 8 | 0.5–40 | Short hand base width |
| Short Hand Taper | 95% | 0–100% | Narrowing from base to tip |
| Sweep Trail | On | On / Off | Blurred trail behind the long hand |
| Trail Length | 62 | 0–359 | Trail angle in degrees |
| Trail Opacity | 90% | 0–100% | Trail opacity |

### Quadrant Dial (legacy dial settings; mozuya Sound Sync and Hybrid use the new dial)

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Quadrant Dial | Off | On / Off | Only shown in Clock style when the legacy dial was enabled: toggles the v1 four-quadrant dial |
| Dial Radius | 50 | 5–200 | Dial radius |
| Dial Outline Width | 2.5 | 0.5–20 | Outline stroke width |
| Wedge Opacity | 100% | 0–100% | Sweep wedge opacity |
| Dial Hand Width | 2.6 | 0.5–20 | Dial hand line width |
| Quadrant 1–4 Color | 212,212,212 / 173,132,132 / 132,173,132 / 132,132,173 | Color | Four cycling beat colours |

> The mozuya Sound Sync style uses Dial Radius, Dial Outline Width, Wedge Opacity, Dial Hand Width and the four beat colours (Contrast/Accent are hidden); its sweep divides the circle by the bar's beat count, unlike the legacy fixed quarters.

### Readouts

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Clock Readouts | On | On / Off | Master read-out visibility (also drives the dial read-outs in mozuya and Hybrid styles) |
| Beat Decimals | 1 | 0–4 | Decimal places of the big beat number (Clock style only) |
| Labels & Meter Suffix | On | On / Off | `bar` / `beat` / `bpm` labels and the `/meter` suffix (also used by the rhythm-style read-outs) |
| Quadrant Readouts | Off | On / Off | Legacy v1 dial read-outs (only with Clock style + legacy dial) |

### Layout & Composite

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Center X | 50% | -100–200% | Horizontal centre inside the layer |
| Center Y | 50% | -100–200% | Vertical centre inside the layer |
| Size | 100% | 10–1000% (slider 10–400%) | Global scale; at 100% a 250 px layer has a 100 px clock radius |
| Opacity | 100% | 0–100% | Opacity of the generated graphics |
| Composite Over Source | On | On / Off | On = composite over the source pixels; Off = replace them |

### MIDI Map

The panel writes these keyframes automatically when MIDI is applied; they can also be set by hand.

| Parameter | Default | Range | Description |
| --- | --- | --- | --- |
| Use MIDI Map | Off | On / Off | When on, beat position comes from the parameters below (`Animated BPM` and `Beat Level` are hidden) |
| MIDI Total Beats | 0 | -1000000 to 1000000 | Current total beat (Linear keyframes); `beatPos = total − origin + offset` |
| MIDI Beat Origin | 0 | -1000000 to 1000000 | Total beat at the current bar origin (Hold) |
| MIDI Bar Index | 0 | -1000000 to 1000000 | Bar number offset used by read-outs (Hold) |

> With a MIDI map active, a Legacy Beat Unit is treated as 4; BPM, Beats per Measure and Beat Unit still drive read-outs and geometry. The panel writes Hold keys for BPM, Beats per Measure, Beat Unit, Beat Origin and Bar Index, Linear keys for MIDI Total Beats, and sets Swing to 50.

---

## Meters, meter changes, swing and MIDI mapping

### Meter and beat length

- Numerator (beats per measure) **1–32**; denominator **1, 2, 4, 8, 16, 32, 64**.
- BPM counts **quarter notes**; one beat lasts `240 / (BPM × denominator)` seconds.
- At 120 BPM, 3/4 and 6/8 both last 1.5 s per bar — three beats versus six eighth-note beats; 7/8 lasts 1.75 s.
- The Tempo tab shows live seconds and frames for one beat, one bar and the current phrase length.

### Manual meter and tempo changes

- **Meter changes**: keyframe `Beats per Measure` and/or `Beat Unit` with **Hold** keys. Every change starts a new bar; an unfinished bar still counts as a bar; simultaneous numerator/denominator changes count once.
- **Tempo changes**: keyframe `BPM` and turn on `Animated BPM` so the beat position is the integral of the curve instead of BPM × time.
- **Legacy mode**: with `Beat Unit = Legacy`, v1 behaviour returns (BPM counts quarter notes; `Beat Level` scales the short hand and total beats).
- **Swing**: 50% is straight, 75% is maximum; off-beats move with a piecewise-linear warp while downbeats stay aligned.

### MIDI import and mapping

- Supports Standard MIDI Files (SMF) **format 0 and 1** with PPQN timing; **format 2 and SMPTE timebases are not supported**; file size limit 16 MiB.
- All Set Tempo and Time Signature events become a tempo/meter map. With **Use MIDI tempo and meter** on, the manual BPM/meter controls are disabled.
- Notes can be filtered by **track, channel and pitch** (with note names such as `36 · C2`) and a **minimum velocity**; ticking *Mark note starts* adds a `♪C4`-style marker at each note start on the grid layer (scientific pitch, middle C = C4).
- Phrase markers can be written to comp markers, the grid layer markers, or both.
- Applying MIDI writes the effect's MIDI Map: Hold keys for BPM, Beats per Measure, Beat Unit, Beat Origin and Bar Index; Linear keys for MIDI Total Beats.
- Compatibility: the effect match name and the first 60 parameter indices are unchanged from v1; the legacy dial and legacy read-outs remain available for old looks.

---

## Panel reference

Open with **Window → ChronoBeat**. The header shows the active comp name, duration and fps, a **Refresh** button and the language menu (**繁體中文 / 日本語 / English**, default Traditional Chinese). The panel remembers the language and every field; switching languages keeps the loaded MIDI and current edits.

### Tempo tab

- **BPM** 1–1000: type a value or use `−`, `+`, `÷2`, `×2`; `−`/`+` step by 1 (Shift ±10, Alt ±0.1).
- **Tap tempo**: tap once per beat of the selected meter unit; converted to quarter-note BPM.
- **From markers**: uses the selected layer's markers or comp markers (at least two); a median filter rejects outliers before estimating BPM.
- **Meter**: numerator 1–32, denominator 1/2/4/8/16/32/64; **Swing %** 50–75.
- Live metrics: time and frames for one beat, one bar and the current phrase interval at the comp frame rate.

### MIDI tab

- **Load MIDI…** (`.mid` / `.midi`, ≤ 16 MiB, format 0/1) and **Clear**.
- Summary: length in seconds, bar count, BPM range and tempo-change count, meter list, note count.
- **Mark note starts**: minimum velocity, filter menus for track, channel and pitch (pitch items include note names).
- After loading, tick **Use MIDI tempo and meter** to make Apply/Update write the MIDI tempo and meter map into the visual effect and grid.

### Phrase tab

Adds phrase markers every N bars (1–64; quick buttons 2 / 4 / 8 / 16):

| Setting | Description |
| --- | --- |
| First bar / Start no. | Bar where the first phrase starts and the first number |
| Extend to next | Each marker lasts until the next phrase starts |
| Format | Sequence `1, 2, 3, 4, 5` / Bar `1, 5, 9, 13` / Sequence + bar `1 · 1` / Sequence + meter `1 · 4/4` / Bar range `1-4, 5-8` / Custom template |
| Prefix | Text placed before each marker (empty for plain numbers) |
| Custom template | `{p}` phrase, `{b}` bar, `{end}` last bar, `{m}` meter, `{bpm}` tempo, `{total}` phrase count |
| Target | Comp timeline / Grid layer / Both / None |
| Color | Default, Cyan, Orange, Red, Yellow, Green, Purple, Blue, Pink, Alternate cyan/purple |
| Replace comp markers in range | Clears existing comp markers inside the range before writing |

A live preview shows the label sequence (e.g. `1 → 2 → 3 → 4 → 5`).

### Click tab

- Tick **Generate click track (WAV)** to synthesize a 16-bit PCM WAV in ExtendScript.
- **Tone**: Woodblock / Beep / Soft; **Level %** adjustable.
- **Accent**: accented phrase starts; **Sub-clicks**: sub-beat ticks.
- **Sample rate**: 22.05 kHz / 44.1 kHz.
- Location: **Save WAV…** to choose a file, or **Auto** to use `ChronoBeat Clicks` next to the project (falling back to the user data or temp folder if unsaved).
- The WAV is imported into the project (`ChronoBeat Audio` bin) and placed on the comp as a `ChronoBeat Click Track · …` audio layer trimmed to the range.
- Writing files requires **Edit → Preferences → Scripting & Expressions → Allow Scripts to Write Files** in AE.

### Grid tab

| Setting | Description |
| --- | --- |
| Grid unit | Beats / Bars / Subdivisions |
| Subdivisions | 1–12 per beat (enabled for Subdivisions or click sub-clicks) |
| Snap to frames | Snaps grid times to comp frames; a bar downbeat wins when two events land on one frame |
| Markers | Layer markers; formats: bar `2`, beat `2.3`, subdivision `2.3.1` (bar 2, beat 3, first subdivision) |
| Keys | `Position` (beat position), `Anchor Point` and the `Beat Position` slider (Linear) |
| Bar & beat sliders | Extra `Bar Index` and `Beat in Bar` Hold-keyframe sliders |
| Mode | **Anchor to bars** (Beatgrid mode: `Anchor Point` keyed at bars only, `Position` at every grid point) / **Anchor to grid** (both at every grid point) |
| Hold downbeats | Uses Hold keys on bar downbeats so downbeat positions persist until the next bar |

### Range and output

- **In**: Comp start / Now / Work area start / Seconds.
- **Out**: Comp end / Work area end / Bar count / Seconds.
- Output checkboxes: **Grid layer**, **Visual** (style dropdown: Clock, mozuya, Hybrid, Timeline, Orbit, Bounce, Pendulum) and the click track on the Click tab.
- Buttons: **Apply to comp** (creates layers in one undo group and rolls back on failure), **Update** (updates selected ChronoBeat grid / visual / click layers in place), **Reset** (defaults).
- Limits: up to 100,000 grid events and 5,000 markers; exceeding them shows an error asking for a shorter range or fewer subdivisions.

---

## Demo and assets

- `demo/ChronoBeat_Demo.aep` — six-comp demo project (250×250, 1080×1080 and 1920×1080 comps, animated BPM, layout and overlay examples).
- `demo/Mixed-Meter.mid` — mixed-meter sample: format 1, 480 PPQ, 7.4 s, four bars: **3/4 (120 BPM) → 6/8 (120) → 7/8 (150) → 5/4 (100)**, 21 notes (track 2, channel 10, pitches 36 / 42). Use it to try *Use MIDI tempo and meter*, meter-change grids and MIDI mapping.
- `presets/` — five `.ffx` animation presets: `01 Clock (clk)`, `02 Sound Sync (mozuya)`, `03 Hybrid Clock x Sync`, `04 Neon Pulse`, `05 Mono Overlay`.
- `previews/` — rendered frames: `24-0.png`–`24-6.png` (seven styles at 7/8, bar 4 beat 5), `styles.gif`, `v2-clock.png`, `v2-mozuya.png`, `v2-hybrid.png`, `timeline.png`, `orbit.png`, `bounce.png`, `pendulum.png`, plus earlier `01`–`06` previews.

---

## GPU acceleration and rendering

- The native effect is a **SmartFX** plug-in: it declares `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32` at `PF_Cmd_GLOBAL_SETUP` and uses `PF_Cmd_SMART_PRE_RENDER` / `PF_Cmd_SMART_RENDER_GPU`.
- In `PF_Cmd_GPU_DEVICE_SETUP` it accepts only **CUDA** (`what_gpu = PF_GPU_Framework_CUDA`): using the CUDA Driver API resolved at runtime from `nvcuda.dll` (`cuModuleLoadDataEx`, `cuLaunchKernel`, …) it loads an embedded fatbin and fetches `ChronoBeatRenderKernel`. No CUDA Toolkit is required on the user machine.
- The fatbin contains native cubins for `sm_75 / sm_86 / sm_89 / sm_120` plus PTX (`compute_70` on CUDA 12); `build.cmd` picks the PTX target from `nvcc --list-gpu-arch` because CUDA 13 dropped `compute_70`.
- Every frame, PreRender computes the beat state on the CPU (BPM, meter changes, tempo integration, swing, MIDI map, style parameters) and packs it into `RenderParams`; the GPU kernel reads and writes After Effects' BGRA float worlds (padded stride, premultiplied alpha) in a single launch with no CPU↔GPU round trips.
- Without CUDA (Mercury Software Only, non-NVIDIA GPU, remote desktop…), the plug-in declines the device and AE falls back to `PF_Cmd_SMART_RENDER`; CPU and CUDA share the same `src/RenderCore.h` (with `Styles.h`) drawing code and produce pixel-identical output at 8 / 16 / 32-bit float.
- The effect sets `PF_OutFlag_NON_PARAM_VARY`, `PF_OutFlag_WIDE_TIME_INPUT` and `PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT` so time-varying output on still layers and `Animated BPM` sampling at other times invalidate caches correctly.
- **HotFX module (optional)**: `tools/build_hotfx.py` assembles `ChronoParams.h`, `RenderCore.h`, `Styles.h` and `src/HotFX.inl` into `dist/chronobeat_v2.cpp` for HotFX `write_module` (parameters: Style, BPM, Beat Offset, Beats per Bar, Swing, Reverse, Center, Scale, Opacity, Over Source, Readout, Accent, Ink, Backdrop, Audio Pulse, Audio Source, Beat Unit). HotFX is a separate alternative renderer; the installer does not install it and neither the panel nor the native effect needs it.

Debug / test environment variables (set before launching After Effects):

| Variable | Effect |
| --- | --- |
| `CHRONOBEAT_FORCE_CPU=1` | Decline GPU even when CUDA is offered (for CPU path tests and pixel comparisons) |
| `CHRONOBEAT_LOG=<file>` | Append plug-in events (GlobalSetup, GPU handshake, errors) |

Measured on the development machine (RTX 5080 16 GB, AE 27.0.1; from v2.1–v2.4 test notes):

- 224 meter combinations (numerator × denominator) × 20 CPU/CUDA sampled pixel comparisons all matched; a 4K frame costs about 0.35 ms in the CUDA kernel on the RTX 5080 (excluding AE overhead).
- The native effect loads and accepts CUDA on both After Effects 2026 (26.0x67) and 2027 (27.0.1x10).

---

## Building and testing

Requirements: Windows x64, Visual Studio 2022+ x64 C++ tools, Adobe After Effects SDK 25.6+, CUDA 12.8+ (`nvcc`), Node.js, Python 3 (packaging and Node tests), .NET Framework `csc.exe` (installer only).

Environment variables:

- `AESDK_ROOT` — the SDK `Examples` folder (containing `Headers\`, `Resources\`, `Util\`).
- `CUDA_NVCC` (optional) — path to `nvcc.exe`; otherwise `CUDA_PATH` or `PATH` is searched.
- `CUDA_RUNTIME_INCLUDE` (optional) — extra CUDA header folder (for the standalone `cuda_nvcc` archive instead of a full Toolkit).

Run from the repository root in `cmd.exe`:

```bat
build.cmd all          :: CUDA fatbin, embed, PiPL, compile and link dist\ChronoBeat.aex
build.cmd host-test    :: exercise the host interface with mocked AE callbacks
build.cmd gpu-test     :: rebuild kernel, compare CUDA vs CPU, time CUDA launches
build.cmd standalone   :: standalone CPU renderer helper (no SDK / CUDA needed)
build.cmd kernel       :: CUDA fatbin + embed only
build.cmd plugin       :: compile and link the plug-in only (reuses the fatbin)

build\render_test.exe --test                    :: composition, timing and tile consistency tests
build\render_test.exe --bench                   :: render benchmark
build\render_test.exe clock 600 0.5 128 out.bmp :: style pixels time bpm output (also mozuya/hybrid/timeline/orbit/bounce/pendulum)
node tools\test_midi.js                         :: MIDI parsing and timing unit tests
python tools\package.py --jsx-only              :: merge the four scripts into dist\ChronoBeat.jsx
node tools\test_import.js "dist\ChronoBeat.jsx" :: import and test the panel in a mock AE host
python tools\package.py                         :: HotFX module, installer, simple win64.zip and .sha256 files
```

- `build.cmd standalone` needs neither the Adobe SDK nor CUDA; `host-test` needs the SDK headers and the built fatbin; `gpu-test` needs an NVIDIA GPU and the CUDA Toolkit `cuda.lib`.
- `python tools\package.py --test-installer` builds and tests the installer with dummy payloads in a temp folder.
- `tools/package.py` outputs `ChronoBeat-<version>-Setup.exe`, the **simple drop-in package** `ChronoBeat-<version>-win64.zip` and `.sha256` files (current version constant `2.4.2`). The win64 ZIP holds only `Install.bat`, `Plug-ins\ChronoBeat\ChronoBeat.aex`, `Scripts\ScriptUI Panels\ChronoBeat.jsx`, `README.md` and `LICENSE`, mirroring AE's `Support Files` layout so it can be copied over that folder or installed by running `Install.bat`.
- CI (GitHub Actions `standalone-renderer`): runs `package.py --test-installer`, `test_midi.js`, `package.py --jsx-only`, `test_import.js`, `build.cmd standalone`, `render_test.exe --test`, and smoke-renders Clock, Sound Sync, Hybrid and Timeline / Orbit / Bounce / Pendulum in 7/8.

---

## Repository layout

```
ChronoBeat/
├─ README.md                     Traditional Chinese (Taiwan) primary README
├─ docs/README.en.md             English (this file)
├─ docs/README.ja.md             Japanese
├─ LICENSE                       GNU GPL v3.0
├─ build.cmd                     build script (all / plugin / kernel / standalone / host-test / gpu-test)
├─ src/
│   ├─ ChronoBeat.h              effect name, version, parameter IDs and defaults
│   ├─ ChronoBeat.cpp            native plug-in: parameters, SmartFX, CUDA setup/launch, CPU fallback, localized labels
│   ├─ ChronoParams.h            RenderParams shared by host and CUDA
│   ├─ RenderCore.h              drawing core: clock, mozuya dial, read-outs, vector font
│   ├─ Styles.h                  Timeline / Orbit / Bounce / Pendulum styles
│   ├─ HotFX.inl                 HotFX module entry and parameter mapping
│   └─ gpu/ChronoKernel.cu       CUDA kernel (BGRA ↔ RGBA)
├─ resources/ChronoBeatPiPL.r    PiPL resource
├─ scripts/
│   ├─ ChronoBeat.jsx            ScriptUI panel (Tempo, MIDI, Phrase, Click, Grid)
│   ├─ chronobeat_core.jsxinc    beat math, grid, phrases, apply and update
│   ├─ midi.jsxinc               SMF 0/1 parser, tempo/meter map, notes
│   └─ clicktrack.jsxinc         click synthesis and WAV output
├─ presets/                      five .ffx animation presets
├─ demo/                         ChronoBeat_Demo.aep, Mixed-Meter.mid
├─ previews/                     rendered frames and styles.gif
├─ tools/
│   ├─ embed_fatbin.js           fatbin → C++ header
│   ├─ build_hotfx.py            assembles dist/chronobeat_v2.cpp (HotFX module)
│   ├─ package.py                panel bundle, installer, simple win64.zip, .sha256
│   ├─ install.bat               simple installer inside win64.zip (detect AE, back up, copy)
│   ├─ render_test.cpp / render_tests.h / render_bench.h / render_presets.h
│   ├─ host_test.cpp / gpu_test.cpp   mock host test, CUDA comparison and timing
│   ├─ test_midi.js / test_import.js  Node tests
│   └─ installer/Setup.cs, Test.cs, Setup.manifest   Windows installer (C# / WinForms, unsigned)
└─ .github/workflows/standalone-renderer.yml
```

---

## Changelog

| Version | Date | Highlights |
| --- | --- | --- |
| **2.4.2** | 2026-12-27 | Localize the Beat Grid and MIDI panel in Traditional Chinese, Japanese and English; language is saved and switching keeps loaded MIDI and edits; native effect unchanged. |
| **2.4.1** | 2026-12-27 | Fix garbled native parameter and popup labels by passing Chinese or English labels according to the AE UI locale. |
| **2.4.0** | 2026-12-27 | Meter-aware mozuya dial (numerators to 32, 6/8, 7/8, …), new read-out and colour controls, Chinese style names; streamlined grid panel and meter/MIDI update fixes; Windows one-click installer (Setup.exe). |
| **2.3.0** | 2026-12-27 | Panel rewrite: Beatgrid workflow, phrase markers (six formats / templates), click-track WAV, range and frame snapping, Update Selected, ExtendScript nested ternary fix. |
| **2.2.0** | 2026-12-27 | Merge Beat Grid and MIDI into one ScriptUI panel; seven visuals share one schedule with the grid; long MIDI files switch to the total-beat map automatically. |
| **2.1.0** | 2026-12-27 | MIDI import (format 0/1, tempo and meter maps), new Timeline / Orbit / Bounce / Pendulum styles, HotFX module; 224-meter CPU/CUDA comparison tests. |
| **1.0.0** | 2026-12-27 | First release: merged `clk_cc2023.aep` and `mozuya BPM(RE2020)14.x.aep` into one GPU-accelerated native effect (Clock, mozuya dial, Hybrid, animated BPM, 48 parameters, 5 presets, demo project). |

The full v1.0.0 documentation remains in Git history and GitHub Releases.

---

## Troubleshooting

**SmartScreen blocks the installer?**
The installer is unsigned, so Windows may show "Windows protected your PC". Choose *More info → Run anyway*, or verify the `.sha256` file on the release page first. On locked-down machines, use the win64 ZIP instead: extract it and double-click `Install.bat` (needs administrator rights), or copy the `Plug-ins` and `Scripts` folders over the AE `Support Files` folder.

**The installer says AE is running, or cannot find AE?**
Close After Effects completely first (including `aerender` or leftover `AfterFX.exe` processes). For custom locations choose the `Adobe After Effects 20xx` folder or its `Support Files`.

**ChronoBeat is missing from Effect Controls?**
Check that `ChronoBeat.aex` is under `Support Files\Plug-ins\ChronoBeat\` and that there is no second copy under `Plug-ins`; restart AE and look under **Effect → Generate → ChronoBeat**.

**The panel is missing from the Window menu?**
Check that `ChronoBeat.jsx` is in `Support Files\Scripts\ScriptUI Panels\` and that *Edit → Preferences → Scripting & Expressions* allows scripts to load ScriptUI panels; restart AE and look at the bottom of the Window menu.

**The panel does nothing / buttons are disabled?**
Open a composition first (the header shows its name, duration and fps; otherwise it reads "Open a comp"). Switching language or pressing Refresh reloads the active comp.

**Click-track WAV generation fails?**
ExtendScript needs file-write permission (*Edit → Preferences → Scripting & Expressions → Allow Scripts to Write Files*). If the project is unsaved, the auto path falls back to the user data or temp folder; use *Save WAV…* to pick a location.

**MIDI loads only partially or not at all?**
Only SMF format 0/1 with PPQN timing and files up to 16 MiB are supported (no format 2 or SMPTE timebase). If notes are missing, check the track / channel / pitch / minimum-velocity filters.

**No GPU acceleration?**
The GPU path supports NVIDIA CUDA only. Make sure the project uses Mercury GPU Acceleration (CUDA) and that the driver works; AMD / Intel GPUs or Software Only use the CPU fallback with identical output. Use `CHRONOBEAT_LOG` to check the GPU handshake.

**Expressions broke after changing the AE language or upgrading?**
Since v2.4.0, Chinese AE hosts show Chinese parameter and popup names, other hosts show English. If your expressions reference ChronoBeat controls by display name, switch to match names or review the references after changing language.

**The look changed compared with v1?**
v2.4's mozuya Sound Sync uses a new dial divided by the bar's beat count. To get the v1 fixed four-quadrant dial back: Style = Clock → tick **Quadrant Dial** in the mozuya topic → tick **Quadrant Readouts** in Readouts. Effect and parameter IDs of old projects are unchanged.

---

## Credits

- [Battle Axe · Beatgrid](https://battleaxe.co/beatgrid) — inspiration for the anchor/position beat-grid workflow. ChronoBeat's grid code is its own implementation; no third-party scripts or KBar assets are bundled.
- [mozuya](https://x.com/mozuya_) — author of `mozuya BPM(RE2020)14.x.aep` / `Sound_Sync`; the dial, beat-in-bar, bar and total-beat read-outs are modelled on this template, which is not redistributed here. The mozuya Sound Sync dial and read-outs are based on this work.
- **yama_ko** ([www.yama-ko.net](https://www.yama-ko.net/)) — creator of the original `clock.aep` released at AEOFF 2018, the clock-hand rhythm display concept at the root of ChronoBeat's clock style.
- **Aodaruma** ([Aodaruma/clock.aep_v2](https://github.com/Aodaruma/clock.aep_v2)) — author of `clock.aep v2` / `clk_cc2023.aep`, who reworked yama_ko's `clock.aep` with compound/mixed meters, BPM animation, odd-meter animation, customisable UI colours, Essential Graphics support, beat-length display and marker-based beat/BPM read-outs, released under the MIT License. ChronoBeat's **Clock Face** is based on this template.

Thanks also to everyone who uses, tests and suggests improvements.

## License

Released under the **GNU General Public License v3.0 (GPL-3.0, or any later version)**. See [LICENSE](../LICENSE) for the full text.

You are free to use, modify and redistribute it (including commercially), provided derivative works are released under the same license with copyright notices and change indications preserved.

- After Effects and Adobe are trademarks of Adobe Inc. The After Effects SDK is not redistributed here; obtain it from Adobe to build the plug-in.
- CUDA is a trademark of NVIDIA Corporation.
