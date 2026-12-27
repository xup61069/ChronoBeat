# ChronoBeat 2.4

[繁體中文](../README.md) · [Windows x64 installer](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-Setup.exe)

Save your project and close AE. Run the unsigned installer from the official release, select After Effects 2026 and/or 2027, and click 安裝. Previous files are backed up under `%USERPROFILE%\ChronoBeat-Backups`. For manual installation copy `dist/ChronoBeat.aex` from the win64 ZIP to `Support Files/Plug-ins/ChronoBeat` and `dist/ChronoBeat.jsx` to `Support Files/Scripts/ScriptUI Panels`.

Open **Effects → Generate → ChronoBeat** or **Window → ChronoBeat**. Switch between Traditional Chinese (default), Japanese and English in the top right of the panel. Your language is saved and switching keeps the loaded MIDI and edits. Non-Chinese AE hosts use English native controls. The first link above includes screenshots and build instructions. Existing projects retain effect and parameter IDs. Check expressions that refer to translated controls by display name.

| 樣式 | Style | Controls |
| --- | --- | --- |
| 時鐘 | Clock | Ticks, pulse, hands, trail, 0–4 decimals (default 1) |
| mozuya 同步表盤 | Sound Sync | Dial, outline, sweep, hand and repeating beat colors |
| 混合 | Hybrid | Clock and dial |
| 時間軸 | Timeline | Track height, cursor width |
| 軌道 | Orbit | Node and satellite radii |
| 彈跳 | Bounce | Height and ball radius |
| 鐘擺 | Pendulum | Angle and weight position |

The clock shows elapsed beats from zero. Sound Sync counts beats from one. The center shows the current beat, the top shows bar progress and meter, and the bottom shows bar number and total beat count. Each bar has 1–32 beats with a denominator of 1, 2, 4, 8, 16, 32 or 64. BPM counts quarter notes. At 120 BPM a 6/8 bar lasts 1.5 seconds and contains six eighth-note steps. Use Hold keys for meter changes and enable 變速積分 for animated BPM.

Use Tempo to enter or tap tempo, or MIDI to import a type 0/1 PPQN file. Try [Mixed-Meter.mid](../demo/Mixed-Meter.mid). Set the range, enable Grid layer for a guide or Visual for the effect, then click Apply to comp. Grid markers use bar.beat.subdivision. Phrase adds phrase markers, Click creates a click track, and Grid configures keys and markers. Enable script file writing in AE for WAV output.

Inspired by [Battle Axe Beatgrid](https://battleaxe.co/beatgrid), [mozuya](https://x.com/mozuya_), [yama_ko](https://www.yama-ko.net/) and [Aodaruma](https://github.com/Aodaruma/clock.aep_v2). See [GPL-3.0-or-later](../LICENSE).
