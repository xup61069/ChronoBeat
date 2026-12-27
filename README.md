# ChronoBeat — GPU BPM Clock + Sound Sync（After Effects 原生外掛）

[English](docs/README.en.md) ｜ **繁體中文（台灣）**

![授權：GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)
![平台：Windows x64](https://img.shields.io/badge/platform-Windows%20x64-lightgrey.svg)
![After Effects 2026／2027](https://img.shields.io/badge/After%20Effects-2026%20%2F%202027-9999ff.svg)

**ChronoBeat** 是一個原生、GPU 加速的 After Effects 特效外掛，把兩個經典的 BPM／節拍視覺化範本合而為一：

- **`clk_cc2023.aep`（`clk` 節拍時鐘）** — 長短指針、拍脈衝環、十字與細分刻度、紅色掃描拖尾、BPM／拍數讀數。
- **`mozuya BPM(RE2020)14.x.aep`（`Sound_Sync` 音拍同步盤）** — 四象限色塊、旋轉指針、8 刻度圓盤、進度／拍號／小節讀數。

合併後是一個**單一原生特效 `ChronoBeat`**（match name：`ChronoBeat BPM Clock`）。所有畫面都以程式化方式逐像素即時繪製，不需要預先合成、烘焙關鍵影格、形狀圖層或第三方外掛；在 NVIDIA 顯示卡上由 CUDA kernel 透過 After Effects 原生的 GPU 裝置介面算圖，其他情況自動改用逐像素完全相同的 CPU 算圖路徑。

![ChronoBeat 總覽](previews/00_overview.png)

| 項目 | 內容 |
| --- | --- |
| 外掛檔 | `ChronoBeat.aex`（Windows x64，match name `ChronoBeat BPM Clock`） |
| 已通過測試 | After Effects 2027（27.0.1）、After Effects 2026（26.0） |
| GPU 路徑 | NVIDIA CUDA（AE GPU Device Suite、`PF_Cmd_SMART_RENDER_GPU`） |
| 回退路徑 | 完整功能 CPU 算圖（8／16／32-bit、Float），與 GPU 逐像素一致 |
| 參數 | 48 個可調參數，分 6 個可收合分類 |
| 授權 | GPL-3.0（GNU General Public License v3.0 或更新版本） |

---

## 特色

- **一個特效，兩種視覺語言** — `clk` 時鐘面與 mozuya Sound Sync 象限盤在同一個特效裡，可各自開關，也能同時開啟（Hybrid 混合風格）。
- **真正的 GPU 加速** — CUDA kernel 直接寫入 After Effects 的 GPU world 緩衝區（沒有 CPU↔GPU 來回搬移）。外掛內嵌 fatbin，包含 `sm_75 / sm_86 / sm_89 / sm_120` 原生 cubin 與 PTX，透過 CUDA Driver API（`nvcuda.dll`）在執行期載入，使用者不需要安裝 CUDA Toolkit。
- **零素材、解析度無關** — 幾何圖形用 SDF（有號距離場）繪製，文字用內建向量筆畫字型，250 px 到 4K 都保持銳利。
- **懂時間的節拍引擎** — `BPM` 可設關鍵影格；開啟 `Animated BPM` 後會對 BPM 曲線做積分，讓指針跟著真實拍速前進（示範專案有 90→128→160 BPM 的動態節奏）。`Beat Offset`、`Beats per Measure`、`Beat Level`、`Sub-steps per Beat` 可處理變拍子、弱起拍與混合細分。
- **內建合成控制** — `Composite Over Source` 開啟時可把時鐘疊在影片或調整圖層上；關閉則完全取代圖層。`Backdrop` 可選 `Off`、`Disc`、`Full Frame`。
- **預設與示範專案** — 5 個即用 `.ffx` 動畫預設、6 個 comp 的示範專案，重現兩個原始範本並展示延伸功能。

## 畫面預覽

| Clock（clk） | Sound Sync（mozuya） | Hybrid |
| --- | --- | --- |
| ![](previews/01_clock_clk.png) | ![](previews/02_sound_sync_mozuya.png) | ![](previews/03_hybrid.png) |

| Neon Pulse | Mono Overlay（疊在漸層上） | Animated BPM |
| --- | --- | --- |
| ![](previews/04_neon_pulse.png) | ![](previews/05_mono_overlay.png) | ![](previews/06_animated_bpm.png) |

以上皆為 `demo/ChronoBeat_Demo.aep` 以 CUDA GPU 路徑直接輸出的畫面。

---

## 安裝

1. 到 [Releases](../../releases) 下載 `ChronoBeat_v1.0.0_win64.zip`（或自行從原始碼建置，見下方）。
2. 把 `ChronoBeat.aex` 複製到
   `C:\Program Files\Adobe\Adobe After Effects <版本>\Support Files\Plug-ins\ChronoBeat\`（沒有 `ChronoBeat` 資料夾就自行建立）。
3. 重新啟動 After Effects。
4. 在 **效果與預設集 → ChronoBeat → ChronoBeat**（或 **Effect → ChronoBeat → ChronoBeat**）套用到任一圖層。

### 套用預設

先選取圖層，再用 **動畫 → 套用動畫預設集…（Animation → Apply Animation Preset…）** 選擇 `presets/` 裡的 `.ffx`，或直接把 `.ffx` 拖到圖層上。也可以直接開啟 `demo/ChronoBeat_Demo.aep`（六個 comp 都已套好設定）。

| 預設 | 風格 |
| --- | --- |
| `01 Clock (clk).ffx` | 還原 `clk_cc2023.aep`：128 BPM、4/4、深藍圓底、青色脈衝環、紅色指針與掃描拖尾、白色讀數。 |
| `02 Sound Sync (mozuya).ffx` | 還原 `mozuya BPM(RE2020)14.x.aep`：150 BPM、透明背景、白色圓盤與四象限色塊讀數。 |
| `03 Hybrid Clock x Sync.ffx` | 兩者合一：時鐘外環＋指針＋拖尾，中心是 Sound Sync 象限盤與讀數。 |
| `04 Neon Pulse.ffx` | 全畫面深藍底、青／桃紅霓虹配色、3/4 拍、象限盤、脈衝環與長拖尾。 |
| `05 Mono Overlay.ffx` | 透明背景、白色單色時鐘，適合疊在素材上（請把特效加在素材圖層或調整圖層，並保持 `Composite Over Source` 開啟）。 |

### 要套在哪裡？

- **一般圖層／實色層**：預設 `Composite Over Source` 開啟，效果會疊在圖層原有內容上；若 `Backdrop` 設為 `Off` 且圖層本身不透明，背景仍會是該實色層。
- **要疊在影片上**：把特效加在影片圖層本身，或加在**調整圖層**上（調整圖層的輸入是下方合成畫面），設定 `Backdrop = Off`、`Composite Over Source = On`。
- **只要特效、不要原圖層**：關閉 `Composite Over Source`。

---

## 功能對照

### 來自 `clk_cc2023.aep`（`clk`）

| 原始範本 | ChronoBeat 對應 |
| --- | --- |
| `clk_ctrl` → `bpm`（128，可關鍵影格） | **Tempo → BPM**（1～1000，可設關鍵影格） |
| `clk_ctrl` → `beat`（4） | **Beats per Measure**（1～16） |
| `clk_ctrl` → `beatlevel`（4） | **Beat Level**（1～16，短指針與總拍數沿用原表達式公式） |
| `clk_ctrl` → `is_animated`（逐幀積分 BPM） | **Animated BPM**（開啟後對 BPM 做客積分） |
| `ui_beat_substeps`（3.9 → 4） | **Sub-steps per Beat**（1～12） |
| `long` 指針（每拍一圈） | **Hands** 的長指針（`Long Hand Inner Radius`、`Long Hand Width`；外緣跟隨 `Ring Outer Radius`） |
| `short` 指針（每小節一圈） | **Hands** 的短指針（`Short Hand Inner Radius`、`Short Hand Length`、`Short Hand Width`、`Short Hand Taper`） |
| `long-blur`（Radial Wipe＋CC Radial Blur＋Linear Wipe） | **Sweep Trail**（`Trail Length`、`Trail Opacity`） |
| `blink`（每拍淡出、每小節第一拍變 Accent 色） | **Pulse Ring**（`Ring Outer Radius`、`Ring Width`、`Ring Feather`、`Ring Fade Power`、`Ring Base Opacity`） |
| `guide_cross_bar`、`guide_substep_bar` | **Guide Ticks**（＋`Sub-steps per Beat`） |
| `bg`／`circle` 深藍圓底 | **Backdrop & Colors**：`Backdrop = Disc`、`Backdrop Radius`、`Backdrop Opacity`、`Base Color` |
| `ui_contrast_color`、`ui_accent_color` | `Contrast Color`、`Accent Color`（讀數另用 `Text Color`） |
| 文字：`beat`（0.000／/4）、`beat` 標籤、`bpm` 標籤、`totalbeat`、`bpm` | **Readouts → Clock Readouts**：大字拍內進度（`Beat Decimals` 0～4 位）、`/N` 拍號後綴、`beat`／`bpm` 標籤（`Labels & Meter Suffix`）、總拍數、BPM |
| 字型（Cascadia Mono／Arial） | 內建**向量筆畫字型**（解析度無關，capsule SDF 反鋸齒） |

### 來自 `mozuya BPM(RE2020)14.x.aep`（`Sound_Sync`）

| 原始範本 | ChronoBeat 對應 |
| --- | --- |
| `======Control======` 旋轉 `time*(BPM/60)*360/4`、`BPM` 滑桿（150） | **BPM**；象限盤進度＝`(beatPos mod 每小節拍數) / 每小節拍數`，四等分 |
| `1/4`、`2/4`、`3/4`、`4/4` 四色象限色塊 | **Quadrant Dial**：`Dial Radius`、`Wedge Opacity`、`Quadrant 1～4 Color` |
| `Circle` 外框＋`to part`／`to part 2` 八個刻度 | 同一開關內的圓框（`Dial Outline Width`）與 4 長 + 4 短（半透明）刻度 |
| 旋轉指針線 | `Dial Hand Width` |
| 上方 `100`：小節內進度 0～100 | **Quadrant Readouts**：頂端整數百分比 |
| 中央 `Beat`：當前拍起點百分比（0/25/50/75） | 中央整數（`floor(拍內位置) / 每小節拍數 × 100`） |
| 下方大數字 `Beat of measure`（1～4） | 右下大數字（拍內第幾拍，1 起算） |
| 左下 `Every beat`（總拍數＋1）、`Measure`（小節＋1） | 左下兩行數字 |
| 白色線條（222 灰）、黑色背景 | `Text Color`（預設 0.90 灰）、`Backdrop = Off` 透明背景 |

---

## 參數一覽

48 個可調參數，分成 6 個分類；除 **Tempo** 外預設收合。

### Tempo

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| BPM | 128 | 每分鐘拍數（1～1000，可設關鍵影格） |
| Beats per Measure | 4 | 每小節拍數（1～16），短指針一圈＝一小節 |
| Beat Level | 4 | 原 `clk` 的 `beatlevel` 換算係數（1～16） |
| Animated BPM | Off | 開啟後逐幀積分 BPM，指針依真實拍速累加 |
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
| Quadrant Readouts | Off | Sound Sync 風格讀數（頂端進度、中央拍起點％、左下總拍數／小節、右下拍內拍號） |

### Layout & Composite

| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Center X / Center Y | 50% / 50% | 時鐘中心在圖層中的正規化位置（可超出 0–100%） |
| Size | 100% | 整體縮放（100% 時，250 高圖層的環半徑＝100 px；1080 高圖層＝432 px） |
| Opacity | 100% | 產生圖形的整體不透明度 |
| Composite Over Source | On | 開啟＝疊在原圖層像素上；關閉＝完全取代原圖層 |

> 所有尺寸以 250×250 原始設計座標定義，套用在大圖層時會依 `min(圖層寬, 高)` 等比放大。

---

## GPU 加速說明

- 在 `PF_Cmd_GLOBAL_SETUP` 宣告 `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32`，使用 SmartFX（`PF_Cmd_SMART_PRE_RENDER`、`PF_Cmd_SMART_RENDER_GPU`）。
- `PF_Cmd_GPU_DEVICE_SETUP` 接受 **CUDA**（`what_gpu = PF_GPU_Framework_CUDA`）：把 After Effects 提供的 CUDA context 推入堆疊，再用 CUDA Driver API（`cuModuleLoadDataEx`／`cuLaunchKernel`，從 `nvcuda.dll` 執行期解析）載入內嵌 fatbin、取得 `ChronoBeatRenderKernel`。沒有連結期 CUDA 相依，也不需要執行期編譯器。
- fatbin 包含 `sm_75`、`sm_86`、`sm_89`、`sm_120` 原生 cubin，以及 `compute_70`、`compute_89` 的 PTX，新顯卡可由驅動程式 JIT。
- `PF_Cmd_SMART_RENDER_GPU` 直接讀取 After Effects 的 BGRA float 輸入 world（padded row stride、premultiplied alpha），一次 launch 寫回輸出 world。
- 如果 After Effects 沒有提供 CUDA（Mercury Software Only、非 NVIDIA 顯卡、遠端桌面…），`GPUDeviceSetup` 不接受裝置，After Effects 會改呼叫 `PF_Cmd_SMART_RENDER`；CPU 路徑與 CUDA 共用同一份 `src/RenderCore.h` 繪製程式碼。

除錯用環境變數（在啟動 After Effects 前設定）：

| 變數 | 作用 |
| --- | --- |
| `CHRONOBEAT_FORCE_CPU=1` | 即使有 CUDA 也拒絕 GPU，用來測試 CPU 路徑與逐像素比對 |
| `CHRONOBEAT_LOG=<檔案路徑>` | 附加外掛事件記錄（GlobalSetup、GPU 框架握手、錯誤訊息） |

### 實測結果（開發機：RTX 5080 16 GB、AE 27.0.1x10）

| 項目 | 結果 |
| --- | --- |
| GPU 握手 | `what_gpu=3 (CUDA)`、`device_framework=3`、接受 CUDA |
| 算圖佇列測試組 | 6 個 comp、共 **399 幀**（時鐘、Sound Sync、Hybrid、霓虹、Animated BPM 60→180、Layout 位移縮放） |
| GPU 對 CPU | 全 399 幀逐像素比對：**最大差異 0/255**，超過門檻的像素為 0 |
| 版面相容 | After Effects 2027（27.0.1x10）與 After Effects 2026（26.0x67）皆成功載入並接受 CUDA |
| 快取正確性 | 已設定 `PF_OutFlag_NON_PARAM_VARY`、`PF_OutFlag_WIDE_TIME_INPUT`、`PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT`，靜態圖層上的動態輸出與 Animated BPM 讀取其他時間的 BPM 都會正確重算 |

---

## 示範專案 `ChronoBeat_Demo.aep`

| Comp | 尺寸 | 內容 |
| --- | --- | --- |
| `01 CLK - Clock 128 BPM` | 250×250 | 預設 01，還原 `clk` 外觀（深藍圓底＋脈衝環＋指針＋拖尾＋讀數） |
| `02 SYNC - Sound Sync 150 BPM` | 250×250 | 預設 02，還原 mozuya `Sound_Sync` 外觀（黑底＋白色象限盤） |
| `03 HYBRID - Clock x Sync` | 1080×1080 | 預設 03，時鐘＋象限盤合體 |
| `04 NEON PULSE - 1920x1080` | 1920×1080 | 預設 04，Full Frame 霓虹風格＋AE 原生標題文字 |
| `05 MONO OVERLAY - over footage` | 1920×1080 | 預設 05，Gradient Ramp 背景上疊白色時鐘（示範 Over Source） |
| `06 ANIMATED BPM - 90 to 160` | 1080×1080 | BPM 關鍵影格 90→128→160、Animated BPM 開啟，展示動態拍速積分 |

`previews/` 內的 PNG 就是上述 comp 以 GPU 路徑輸出的畫面（`06_animated_bpm.png` 為 t=5 秒、BPM 149 的瞬間）。

---

## 從原始碼建置

需求：

- Windows x64、Visual Studio 2022 Build Tools（或更新版本，含 C++ x64 工具集：`cl`、`rc`、`link`）
- [After Effects SDK](https://developer.adobe.com/after-effects/) 25.6 以上（**不隨本專案散布**，請向 Adobe 取得）。把 `AESDK_ROOT` 指向 SDK 的 `Examples` 資料夾（內含 `Headers\`、`Resources\PiPLtool.exe`、`Util\`）。
- CUDA 12.8 以上 `nvcc`（CUDA Toolkit 或 `cuda_nvcc` 獨立壓縮檔）。用 `CUDA_NVCC` 指向 `nvcc.exe`，或安裝在 `%CUDA_PATH%`。
- Node.js（`tools/embed_fatbin.js` 使用）

```bat
set AESDK_ROOT=C:\path\to\AfterEffectsSDK\Examples
set CUDA_NVCC=C:\path\to\cuda\bin\nvcc.exe
build.cmd all
```

`build.cmd` 四個步驟：

1. `nvcc -fatbin` 編譯 `src/gpu/ChronoKernel.cu`（內含共用的 `src/RenderCore.h`、`src/ChronoParams.h`）。
2. `tools/embed_fatbin.js` 把 fatbin 轉成 `src/gpu/ChronoKernelImage.h`。
3. `cl /EP` + `PiPLtool.exe` + `rc` 產生 `ChronoBeatPiPL.res`。
4. `cl /O2 /MT` 編譯 `src/ChronoBeat.cpp`（與 SDK 的 `Smart_Utils.cpp`），`link /DLL` 產生 `dist\ChronoBeat.aex`。

其他目標：`build.cmd kernel`（只做 1–2）、`build.cmd plugin`（只做 3–4，沿用既有 fatbin）、`build.cmd standalone`（建置 `tools/render_test.cpp`，不進 AE 的快速預覽工具；CI 就是跑這個）。

```
src/
  ChronoBeat.h         參數 ID、預設值、名稱、版本
  ChronoBeat.cpp       AE 入口：參數、SmartFX、CUDA 設定／啟動、CPU 回退
  ChronoParams.h       主機與裝置共用的 POD 參數區塊
  RenderCore.h         程序化繪製核心：SDF 圖形、向量筆畫字型、讀數
  gpu/ChronoKernel.cu  CUDA kernel 包裝（BGRA ↔ RGBA、合成）
resources/ChronoBeatPiPL.r
tools/                 embed_fatbin.js、render_test.cpp、compare_frames.py
presets/               5 個 .ffx 動畫預設
demo/                  ChronoBeat_Demo.aep
previews/              預覽畫面 PNG
build.cmd              Windows 建置腳本
```

> CUDA 12.8 對應 AE 27 內建的 `cudart64_12.dll`；外掛以 Driver API 載入 fatbin，執行期不依賴 CUDA Toolkit。`build.cmd` 會優先使用 VS 2022（17.x）的 `cl`，找不到才使用更新版本並加上 `-allow-unsupported-compiler`。

---

## 已知限制

- **GPU 後端僅 CUDA（NVIDIA）**。AMD／Intel 顯卡或關閉 GPU 加速時會使用 CPU 回退，功能與畫面完全相同，只是速度較慢。繪製核心隔離在 `RenderCore.h`，可再擴充其他 GPU 後端。
- **文字是內建向量筆畫字型**（涵蓋 `0–9`、`.`、`/`、`b`、`e`、`a`、`t`、`p`、`m`），不是系統字型，也不是可自由輸入文字的參數；原始兩個 AEP 的讀數同樣是固定格式。
- **沒有音訊 BPM 偵測**：沿用來源 AEP 的設計，拍速由 `BPM` 參數（可設關鍵影格）驅動；`Animated BPM` 只負責對 BPM 曲線做客積分（取樣上限 6000 點，極長片段會自動放大取樣間隔）。
- **象限盤固定四等分**：色塊依小節進度 0–100% 分四段套用 `Quadrant 1～4 Color`；當 `Beats per Measure` ≠ 4 時，讀數與指針仍依實際拍號運算，但色塊仍以四等分呈現。
- 套在不透明實色層且 `Backdrop = Off` 時，背景仍會是該實色；要疊在畫面上請把特效加在影片圖層、透明圖層或調整圖層上（`Composite Over Source` 保持開啟）。
- 4K／8K 圖層的 GPU 緩衝由 After Effects 管理；外掛不額外配置中間緩衝（單一 pass）。

## 驗證方式

- **GPU 與 CPU 逐像素比對**：先用 GPU 路徑算出一組測試序列，再設定 `CHRONOBEAT_FORCE_CPU=1` 重新啟動 After Effects 算同一組，最後用 `tools/compare_frames.py <gpu_dir> <cpu_dir>`（Pillow＋NumPy）逐像素比對。上次結果為 6 個 comp、399 幀、最大差異 0/255。
- **GitHub Actions**：`standalone-renderer` workflow 會執行 `build.cmd standalone` 並煙霧渲染三種主要風格（時鐘、Sound Sync、Hybrid），不需要 Adobe SDK。

---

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
