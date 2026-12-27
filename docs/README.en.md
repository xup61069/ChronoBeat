# ChronoBeat 2.0

[繁體中文與參數表](../README.md) · Windows x64

| Clock | Sound Sync | Hybrid |
| --- | --- | --- |
| ![Clock](../previews/v2-clock.png) | ![Sound Sync](../previews/v2-mozuya.png) | ![Hybrid](../previews/v2-hybrid.png) |

**Native plug-in** — Back up the previous version outside the plug-in folders. Install one copy of `dist/ChronoBeat.aex` under `Support Files/Plug-ins/ChronoBeat/` and restart AE when ready. Choose **Effect → Generate → ChronoBeat**. The match name and original parameter IDs remain stable. Test on a project copy as ticks, type, counters and HDR compositing have changed. Clock takes priority when both readouts are on. The bundled demo and presets are from v1.

Set BPM, adjust Beat Offset in beats, then enable Animated BPM for tempo ramps. Integration uses eight samples per key interval or up to 8192 midpoint samples for unkeyed and densely keyed curves. Rapid expressions may drift. Reverse mirrors the dial while keeping type readable. Swing places the offbeat at 50–75% of the beat. Sound Sync shows bar progress, current beat and bar / cumulative beat.

**HotFX** — Run `python tools/build_hotfx.py` and send the complete `dist/chronobeat_v2.cpp` to HotFX MCP write_module as chronobeat_v2. Check the result and apply to selected layers. Choose a style, raise Audio Pulse and select Audio Source for RMS-driven scale. Set BPM manually. This parallel CPU edition assumes a fixed tempo.

**Build** — Use MSVC x64, Node.js, CUDA 12.8 and the AE SDK 25.6 Examples folder as AESDK_ROOT. Run `build.cmd all`, then `build.cmd host-test` for SDK mocks and `build.cmd gpu-test` on NVIDIA hardware. The SDK-free `build.cmd standalone` produces `build/render_test.exe` with --test and --bench. The new previews come from this renderer. AE project playback and migration require separate verification.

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
