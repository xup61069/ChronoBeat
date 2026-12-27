# ChronoBeat 2.0

[English](docs/README.en.md) · Windows x64 · After Effects 原生外掛與 HotFX 模組

用 BPM 和拍點偏移控制節拍時鐘。長指針每拍一圈，短指針預設每小節一圈。象限盤上方是小節進度百分比，中央是第幾拍，下方是小節編號與累計拍號。

| Clock | Sound Sync | Hybrid |
| --- | --- | --- |
| ![節拍時鐘](previews/v2-clock.png) | ![象限盤](previews/v2-mozuya.png) | ![混合](previews/v2-hybrid.png) |

以上由 2.0 獨立算圖器輸出。舊版預設、示範專案和其餘預覽保留供參考。

## 選擇與安裝

- **原生版**支援 CUDA、AE 多執行緒 CPU、8／16／32 bpc 與變速 BPM。先備份舊版到外掛目錄之外，將 `dist/ChronoBeat.aex` 放入 AE 的 `Support Files/Plug-ins/ChronoBeat/`，下次啟動後選擇「效果 → 產生（Generate）→ ChronoBeat」。避免同時安裝兩份。要復原時關閉 AE 並換回備份。
- **HotFX 版**適合直接切換 Style 與調整音量反應。以 HotFX MCP 的 `write_module` 載入完整 `dist/chronobeat_v2.cpp`，名稱用 `chronobeat_v2`，檢查成功後選取圖層並執行 `apply_module`。啟用 Audio Pulse 再選 Audio Source，以 40 ms 音量均方根控制縮放。BPM 仍需手動設定。此版以 CPU 平行算圖，使用當前 BPM 乘時間，變速請選原生版。
- **舊專案**沿用 `ChronoBeat BPM Clock` 和原有 60 個參數及群組識別碼。新版修正了字形、刻度、負時間、讀數排列和 HDR 合成，成像會有差異。兩組讀數都開啟時只顯示 Clock。建議先用專案副本檢查。HotFX 是獨立效果，無法接手原生版的關鍵影格。

## 快速上手

先設定 BPM，再用 Beat Offset 對齊第一個重拍。例如 120 BPM 的第一拍落在 0.25 秒，將偏移設為 −0.5 拍。原生版需要變速時請開啟 Animated BPM。一般關鍵影格分段取樣，無關鍵影格或超過 1024 個時使用最多 8192 個中點近似。高速表達式可能有積分誤差。

原生版預設顯示 Clock。開啟 Quadrant Dial 即可混合，切換至象限讀數時關掉 Clock Readouts 並開啟 Quadrant Readouts。單獨使用 Sound Sync 時再關掉 Guide Ticks、Pulse Ring、Hands 與 Sweep Trail。

- **Reverse** 反轉指針、色塊與拖尾，文字維持正向。
- **Swing** 在 50% 時均分每拍，約 66.7% 時後半拍落在三連音第 3 個位置，整拍時間不變。

## 原生參數

### Tempo

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| BPM | 128 | 每分鐘拍數（1～1000，可設關鍵影格） |
| Beats per Measure | 4 | 每小節拍數（1～16），Beat Level 為 4 時短指針每小節一圈 |
| Beat Level | 4 | 原 `clk` 的 `beatlevel` 換算係數（1～16） |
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
python tools\build_hotfx.py
```

只跑 standalone 不需要 Adobe SDK 或 CUDA。動過共用標頭請重建核心與外掛。host-test 使用模擬的 AE 回呼。gpu-test 需要 NVIDIA GPU，會比較裁切畫面的每個像素，較大畫面則每軸每隔 7 個像素取樣。可在啟動 AE 前設定 CHRONOBEAT_FORCE_CPU=1 以停用 CUDA。

### 本機效能

Core i7-12700K 單執行緒測試包含每幀準備，預熱後取 5 幀中位數。RTX 5080 使用 CUDA Event，暖機後測 5 組各 100 次相同畫面的核心執行時間，取每幀中位數。兩者都不含 AE 主機處理時間。

| 3840 × 2160 | v1 CUDA | v2 CUDA |
| --- | ---: | ---: |
| Clock | 8.535 ms | 0.365 ms |
| Sound Sync | 3.786 ms | 0.350 ms |
| Hybrid | 3.819 ms | 0.346 ms |

Clock 單執行緒 4K 從 7561 ms 降至 215 ms。9 組 CPU／GPU 比對的最大通道誤差為 0.000167。這些測試未涵蓋 AE 實際載入、舊專案或完整輸出。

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
