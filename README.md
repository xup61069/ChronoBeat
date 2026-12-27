# ChronoBeat 2.3

[English](docs/README.en.md) · Windows x64 · After Effects 原生外掛與 HotFX 模組

用 BPM 和拍點偏移控制節拍時鐘。長指針每拍一圈，短指針預設每小節一圈。象限盤上方是小節進度百分比，中央是第幾拍，下方是小節編號與累計拍號。

| Clock | Sound Sync | Hybrid |
| --- | --- | --- |
| ![節拍時鐘](previews/v2-clock.png) | ![象限盤](previews/v2-mozuya.png) | ![混合](previews/v2-hybrid.png) |

以上由 2.0 獨立算圖器輸出。舊版預設、示範專案和其餘預覽保留供參考。

## 四種新樣式

![7/8，100 BPM，兩個小節的實際渲染](previews/styles.gif)

原生外掛在效果控制項下方的 **Style** 選擇樣式。預設 Clock and Dial 會保留原有時鐘與象限開關。上圖從左上到右下依序是下面四種模式。

| 樣式 | 用途 |
| --- | --- |
| [Timeline](previews/timeline.png) | 逐拍填滿橫條，白色游標顯示精確位置，細分格數由 Sub-steps per Beat 控制。 |
| [Orbit](previews/orbit.png) | 每拍一顆環形節點，外圈游標連續移動，內圈顯示小節進度。 |
| [Bounce](previews/bounce.png) | 球在整拍落到對應踏板，最後一跳回到第一格，適合跟拍練習。 |
| [Pendulum](previews/pendulum.png) | 擺錘在每拍到達左右端點，奇數拍換小節時方向不會重設。 |

這四種樣式共用配色、位置、大小、反轉、Swing 與拍號。原生版可使用 MIDI Map。Clock Readouts 顯示當前拍號位置，改用 Quadrant Readouts 顯示小節編號。兩者都關閉可隱藏文字。Backdrop 設為 Off 可移除底板。HotFX 版在 Style 可直接選擇全部七種外觀。

## 選擇與安裝

從 [GitHub Releases](https://github.com/xup61069/ChronoBeat/releases/latest) 下載並解壓縮 Windows 套件。外掛與單檔腳本在套件的 `dist/` 下，GitHub 自動產生的原始碼壓縮檔不含編譯成品。

- **原生版**支援 CUDA、AE 多執行緒 CPU、8／16／32 bpc 與變速 BPM。先備份舊版到外掛目錄之外，將 `dist/ChronoBeat.aex` 放入 AE 的 `Support Files/Plug-ins/ChronoBeat/`，下次啟動後選擇「效果 → 產生（Generate）→ ChronoBeat」。避免同時安裝兩份。要復原時關閉 AE 並換回備份。
- **整合面板**把 Beat Grid 與 MIDI 匯入合併成單一 ScriptUI 面板。將 `dist/ChronoBeat.jsx` 放入 `Support Files/Scripts/ScriptUI Panels/`，重新啟動 AE 後從「視窗 → ChronoBeat · Beat Grid + MIDI」開啟。舊版 `BeatGrid.jsx` 與 `ChronoBeat MIDI.jsx` 可先備份再移出選單，只需要這一個入口。
- **HotFX 版**適合直接切換 Style 與調整音量反應。以 HotFX MCP 的 `write_module` 載入完整 `dist/chronobeat_v2.cpp`，名稱用 `chronobeat_v2`，檢查成功後選取圖層並執行 `apply_module`。啟用 Audio Pulse 再選 Audio Source，以 40 ms 音量均方根控制縮放。BPM 仍需手動設定。此版以 CPU 平行算圖，使用當前 BPM 乘時間，變速請選原生版。
- **舊專案**沿用 `ChronoBeat BPM Clock` 和原有 60 個參數及群組識別碼。新版修正了字形、刻度、負時間、讀數排列和 HDR 合成，成像會有差異。兩組讀數都開啟時只顯示 Clock。建議先用專案副本檢查。HotFX 是獨立效果，無法接手原生版的關鍵影格。

## 整合面板：Beat Grid + MIDI（2.3 重寫版）

參考 **Battle Axe Beatgrid** 工作流程並完整重寫為 4 分頁可停靠 ScriptUI 面板（單一入口，共用一套時間表）：

- **節拍（手動）**：BPM 輸入搭配 **`−` / `+`**（Click ±1、Shift ±10、Alt ±0.1）、**`÷2` / `×2`**、**Tap Tempo**（6 拍滾動平均）、**從標記測速**（讀取選取圖層或合成標記，中位數濾除離群值反推 BPM）、拍號分子 1–32／分母 1–64、Swing（50–75%），即時換算 1 拍、1 小節與每段的秒數及影格數。
- **MIDI**：載入標準 MIDI 0／1，顯示長度、總小節數、BPM 範圍、變速次數與拍號；音符起點標記支援音軌、通道、音高（含音名如 `36 · C2`）與**最低力度**篩選，同時間音符合併（上限 5000 個）。
- **段落標記（每 N 小節）**：預設每 **4 小節**產生 **`1 → 2 → 3 → 4 → 5`** 遞進編號，支援快捷鈕 `2 / 4 / 8 / 16`、起算小節（略過前奏）、起始編號、6 種格式（遞進編號、小節編號 `1, 5, 9, 13`、遞進＋小節、遞進＋拍號、小節範圍 `1-4, 5-8`、自訂模板 `{p}/{b}/{end}/{m}/{bpm}/{total}`）、前綴、延伸標記長度、色彩標籤（含青／紫奇偶交替），以及寫入合成時間軸／格線圖層／兩者。
- **節拍音軌（WAV）**：內建純 ExtendScript 16-bit PCM 節拍器音軌產生器（零外部程式），支援木魚／電子嗶聲／柔和節拍、音量%、22.05k／44.1k 取樣率、**段落重音**、**細分滴答**與自訂／自動儲存路徑，支援固定 BPM、Swing 與混合拍號變速 MIDI。
- **範圍、吸附關鍵影格與同步視覺**：起點支援合成起點／目前時間／工作區起點／自訂秒數，結尾支援合成結尾／工作區結尾／**固定小節數**／自訂秒數；支援**時間對齊影格**。格線圖層提供 **Beatgrid 模式**（`Anchor Point` = 小節起點、`Position` = 拍點／細分、可選重拍 `Hold` 方塊關鍵影格、`Beat Position` 滑桿固定 `LINEAR`、可選 `Bar Index`／`Beat in Bar` 滑桿）。可同時建立 7 種 ChronoBeat 視覺樣式，或按**更新選取**原地更新既有 Grid／Visual／Click 圖層，整次作業於單一 Undo 群組執行並在失敗時自動回滾。
- **2.3 修正**：修復 Adobe ExtendScript 巢狀三元運算子結合順序 quirk 導致 `Bars` 模式計算錯誤的問題（`manualEvents`／`midiEvents` 改為明確 `if / else if`），並將二進位 `encoding = "BINARY"` 移至 `File.open()` 之前與加上 WAV 位元組長度校驗。

舊版 Beat Grid 固定 4/4 且只有單一速度，標記與關鍵影格間隔也不一致。新版重新計算小節、複合拍、變拍與 Swing 位置；舊版 Beat Grid 1.2.4 可由使用者自己的下載備份復原。

## 匯入 MIDI（整合面板）

1. 開啟合成，從「視窗 → ChronoBeat · Beat Grid + MIDI」開啟面板，切換到「MIDI 檔案」分頁。也可用「檔案 → 指令碼 → 執行指令碼檔案」直接執行 `dist/ChronoBeat.jsx`。
2. 點「載入 MIDI…」選擇 `.mid` 或 `.midi`。預覽長度、拍號和變速次數後，在面板下方把時間零點對齊合成起點、目前時間或工作區起點。曲首休止會保留。
3. 可選擇將 Note On 寫成圖層標記，依音軌、通道、音高篩選。例如通道 10、音高 36 可擷取示範檔中的小節重拍。同一時間的音符合併為一個標記，最多 5000 個。
4. 選擇格線單位與是否同時建立視覺，點「套用至目前合成」。面板會新建格線圖層（可加上音符標記）及所選 ChronoBeat 視覺圖層，保留既有圖層，整次作業可一次復原。超出合成的事件會截掉，MIDI 提早結束則沿用最後速度與拍號。

試用 [Mixed-Meter.mid](demo/Mixed-Meter.mid) 時請用至少 8 秒的合成。從合成起點匯入後，可核對以下位置。

| 秒 | 拍號 | 四分音符 BPM | 小節 |
| ---: | ---: | ---: | ---: |
| 0 | 3/4 | 120 | 1 |
| 1.5 | 6/8 | 120 | 2 |
| 3.0 | 7/8 | 150 | 3 |
| 4.4 | 5/4 | 100 | 4 |

支援 Standard MIDI File 0／1、PPQ 時基，未指定速度或拍號時使用 120 BPM 或 4/4。上限為 16 MiB、50 萬個 Note On、10 萬筆速度與拍號事件。格式 2、SMPTE、自訂四分音符長度及不完整的音軌會顯示錯誤。匯入不會合成聲音，也不會自動從音訊推估速度。

**MIDI Map** 以線性關鍵影格記錄累計拍數，以保留關鍵影格記錄速度、拍號和小節起點。算圖時不需重讀 MIDI。開啟 Use MIDI Map 時，BPM 是讀數，拍點由 MIDI Total Beats 決定。要手動改速度可關閉 Use MIDI Map 並設定 Animated BPM，或直接重新匯入修改後的檔案。

## 拍號與變拍

**Beats per Measure** 填分子（1～32），**Beat Unit** 選分母（1、2、4、8、16、32、64）。例如 6/8 選 6 和 8，HotFX 的分母選項標為 1/8。BPM 以四分音符計算，120 BPM 的 6/8 每小節 1.5 秒，6/4 為 3 秒。6/8 會跑六個八分音符，不會自動合併成兩個附點四分音符。Clock 由第 0 拍開始顯示經過的拍數，Sound Sync 由第 1 拍開始顯示拍號位置。

原生版手動變拍請先在時間零點設定明確的拍號，再用 **Hold** 關鍵影格改分子與分母。拍號改變時從新小節起算，前一小節未滿也算一節。只變速度時會保留小節進度。預設 Legacy 沿用原先的 Beat Level 算法，適合開啟既有專案。

## 快速上手

先設定 BPM，再用 Beat Offset 對齊第一個重拍。例如 4/4、120 BPM 的第一拍落在 0.25 秒，將偏移設為 −0.5 拍。原生版需要變速時請開啟 Animated BPM。一般關鍵影格分段取樣，無關鍵影格或超過 1024 個時使用最多 8192 個中點近似。高速表達式可能有積分誤差。

原生版預設顯示 Clock。開啟 Quadrant Dial 即可混合，切換至象限讀數時關掉 Clock Readouts 並開啟 Quadrant Readouts。單獨使用 Sound Sync 時再關掉 Guide Ticks、Pulse Ring、Hands 與 Sweep Trail。

- **Reverse** 反轉指針、色塊與拖尾，文字維持正向。
- **Swing** 在 50% 時均分每拍，約 66.7% 時後半拍落在三連音第 3 個位置，整拍時間不變。

## 原生參數

### Tempo

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| BPM | 128 | 每分鐘拍數（1～1000，可設關鍵影格） |
| Beats per Measure | 4 | 每小節拍數（1～32），Beat Level 為 4 時短指針每小節一圈 |
| Beat Level | 4 | Legacy 模式的短指針換算係數（1～16） |
| Animated BPM | Off | 開啟後分段積分 BPM，指針依真實拍速累加 |
| Beat Offset | 0 | 節拍相位偏移（拍） |

### Backdrop & Colors

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Backdrop | Disc | `Off` / `Disc`（圓底） / `Full Frame`（填滿整個圖層） |
| Backdrop Radius | 70 | 圓底半徑（設計單位，250 座標系） |
| Backdrop Opacity | 70% | 圓底不透明度 |
| Base Color | (14, 13, 28) | 底色（原 `ui_base_color`） |
| Contrast Color | (214, 239, 249) | 對比色：脈衝環、刻度、標籤 |
| Accent Color | (214, 24, 60) | 強調色：指針、拖尾、每小節第一拍的脈衝環 |
| Text Color | (255, 255, 255) | 讀數文字色 |

### Clock Face（clk 時鐘）

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Guide Ticks | On | 十字主刻度＋細分刻度 |
| Sub-steps per Beat | 4 | 每拍細分格數（總刻度線＝拍數×細分） |
| Pulse Ring | On | 每拍淡出的脈衝環 |
| Ring Outer Radius | 100 | 環外緣半徑（長指針外緣亦跟隨） |
| Ring Width | 30 | 環厚度 |
| Ring Feather | 2 | 環邊緣柔化（設計單位，0～30） |
| Ring Fade Power | 1.0 | 淡出曲線指數（1＝線性，越大越早消失） |
| Ring Base Opacity | 0% | 常亮底環不透明度 |
| Hands | On | 長／短指針 |
| Long Hand Inner Radius | 60 | 長指針內緣 |
| Long Hand Width | 4 | 長指針寬度 |
| Short Hand Inner Radius | 54 | 短指針內緣 |
| Short Hand Length | 85 | 短指針外緣（長度） |
| Short Hand Width | 8 | 短指針根部寬度 |
| Short Hand Taper | 95% | 短指針由根到尖的收窄比例 |
| Sweep Trail | On | 長指針後方的掃描拖尾 |
| Trail Length | 62° | 拖尾角度長度（0～359） |
| Trail Opacity | 90% | 拖尾不透明度 |

### Quadrant Dial（Sound Sync 象限盤）

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Quadrant Dial | Off | 開關整個 Sound Sync 象限盤（圓框、刻度、指針、色塊） |
| Dial Radius | 50 | 圓盤半徑 |
| Dial Outline Width | 2.5 | 圓框線寬 |
| Wedge Opacity | 100% | 象限色塊不透明度 |
| Dial Hand Width | 2.6 | 旋轉指針線寬 |
| Quadrant 1～4 Color | 灰／淡紅／淡綠／淡藍 | 四象限顏色（依小節進度 0–25–50–75–100% 分段循環） |

### Readouts

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Clock Readouts | On | `clk` 風格讀數（大字拍內進度、`/N`、`beat`、`bpm`、總拍數、BPM） |
| Beat Decimals | 3 | 大字讀數的小數位數（0～4） |
| Labels & Meter Suffix | On | `beat`／`bpm` 標籤與 `/N` 拍號後綴 |
| Quadrant Readouts | Off | Sound Sync 風格讀數（頂端進度、中央為小節中的第幾拍、下方為小節／總拍數） |

### Layout & Composite

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Center X / Center Y | 50% / 50% | 時鐘中心在圖層中的正規化位置（可超出 0–100%） |
| Size | 100% | 整體縮放（100% 時，250 高圖層的環半徑＝100 px；1080 高圖層＝432 px） |
| Opacity | 100% | 產生圖形的整體不透明度 |
| Composite Over Source | On | 開啟＝疊在原圖層像素上；關閉＝完全取代原圖層 |

> 所有尺寸以 250×250 原始設計座標定義，套用在大圖層時會依 `min(圖層寬, 高)` 等比放大。

---

## 建置與驗證

Windows 使用 Visual Studio 2022 或更新版的 x64 C++ 工具、Adobe AE SDK 25.6、CUDA 12.8 與 Node.js。將 AESDK_ROOT 指向 SDK 的 Examples，讓 nvcc 可從 PATH 或 CUDA_PATH 找到。下列指令於 repo 根目錄的 cmd.exe 執行。

```bat
build.cmd all
build.cmd host-test
build.cmd gpu-test
build.cmd standalone
build\render_test.exe --test
build\render_test.exe --bench
node tools\test_midi.js
python tools\package.py --jsx-only
node tools\test_import.js "dist\ChronoBeat.jsx"
python tools\package.py
```

只跑 standalone 不需要 Adobe SDK 或 CUDA。動過共用標頭請重建核心與外掛。host-test 使用模擬的 AE 回呼。gpu-test 需要 NVIDIA GPU，會比較裁切畫面的每個像素，較大畫面則每軸每隔 7 個像素取樣。可在啟動 AE 前設定 CHRONOBEAT_FORCE_CPU=1 以停用 CUDA。

### 本機效能

Core i7-12700K 單執行緒測試包含每幀準備，預熱後取 5 幀中位數。RTX 5080 使用 CUDA Event，暖機後測 5 組各 100 次相同畫面的核心執行時間，取每幀中位數。兩者都不含 AE 主機處理時間。

| 3840 × 2160 | v1 CUDA | v2 CUDA |
| --- | ---: | ---: |
| Clock | 8.535 ms | 0.356 ms |
| Sound Sync | 3.786 ms | 0.347 ms |
| Hybrid | 3.819 ms | 0.354 ms |

Clock 單執行緒 4K 從 7561 ms 降至 217 ms。20 組 CPU／GPU 比對的最大通道誤差為 0.000184。這些測試未涵蓋 AE 實際載入、舊專案或完整輸出。

## 致謝

ChronoBeat 是受到下列作者與作品啟發而重新實作的獨立外掛，與他們沒有隸屬或背書關係；原始 AEP 的著作權屬於各原作者。

- **mozuya**（[@mozuya_](https://x.com/mozuya_)）— 「mozuya BPM」系列的作者，`mozuya BPM(RE2020)14.x.aep`（`Sound_Sync` 音拍同步盤）的原作者；ChronoBeat 的 **Quadrant Dial** 與其讀數設計即源自這個範本。
- **yama_ko**（[www.yama-ko.net](https://www.yama-ko.net/)）— 2018 年 AEOFF 發表 `clock.aep` 原作，開創了「用時鐘指針顯示節奏」的設計；ChronoBeat 時鐘風格的源頭。
- **Aodaruma**（[Aodaruma/clock.aep_v2](https://github.com/Aodaruma/clock.aep_v2)）— `clock.aep v2`／`clk_cc2023.aep` 的作者，把 yama_ko 的 `clock.aep` 改造得更方便，加入複合拍子・混合拍子、BPM 動畫、變拍子動畫、UI 色彩自訂、Essential Graphics 支援、拍長顯示、以 comp marker 顯示拍數與反推 BPM 等功能，並以 MIT License 釋出；ChronoBeat 的 **Clock Face**（`clk_cc2023.aep`）即以其為藍本。

也感謝每一位使用、測試與提供建議的人。

## 授權

本專案以 **GNU General Public License v3.0（GPL-3.0，或更新版本）** 釋出，完整條文見 [LICENSE](LICENSE)。

你可以自由使用、修改與散布（包含商業用途），但散布衍生作品時必須以相同授權開源、保留著作權聲明並標示變更。

- After Effects 與 Adobe 為 Adobe Inc. 的商標；After Effects SDK 不隨本專案散布，需自行向 Adobe 取得。
- CUDA 為 NVIDIA Corporation 的商標。
