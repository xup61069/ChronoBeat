# ChronoBeat — GPU BPM Clock + Sound Sync（After Effects 原生外掛）

[English README](../README.md)

把兩個 BPM／節拍視覺範本合而為一的原生 After Effects 效果外掛：

- **`clk_cc2023.aep`（`clk` 節拍時鐘）** — 長短指針、拍脈衝環、十字／細分刻度、紅色掃描拖尾、BPM／拍數讀數。
- **`mozuya BPM(RE2020)14.x.aep`（`Sound_Sync` 音拍同步盤）** — 四象限色塊、旋轉指針、8 刻度圓盤、進度／拍號／小節讀數。

合併後是一個**單一原生特效 `ChronoBeat`**（match name：`ChronoBeat BPM Clock`），在 GPU 上以程序化方式直接繪製所有畫面，不需要圖層、預先烘焙的關鍵影格或第三方外掛；沒有 GPU 時自動改用逐像素相同的 CPU 路徑。

| 版本 | 1.0.0（Windows x64） |
| --- | --- |
| 外掛檔 | `ChronoBeat.aex`（約 3.1 MB，內嵌 CUDA fatbin） |
| 已通過測試 | After Effects 2027 (27.0.1)、After Effects 2026 (26.0) |
| GPU 加速 | NVIDIA CUDA（AE GPU Device Suite / `SMART_RENDER_GPU`） |
| 回退 | CPU 完整功能（8 / 16 / 32-bit、Float 皆支援） |

![ChronoBeat 總覽](../previews/00_overview.png)

---

## 1. 專案內容

```
├─ ChronoBeat.aex（Releases 壓縮檔內）   ← 外掛本體
├─ presets\                             ← 5 個動畫預設 (.ffx)
│   ├─ 01 Clock (clk).ffx
│   ├─ 02 Sound Sync (mozuya).ffx
│   ├─ 03 Hybrid Clock x Sync.ffx
│   ├─ 04 Neon Pulse.ffx
│   └─ 05 Mono Overlay.ffx
├─ demo\ChronoBeat_Demo.aep             ← 示範專案（6 個 comp，已套好效果）
├─ previews\                            ← 示範專案輸出畫面（PNG）
├─ src\                                 ← 外掛原始碼（CPU + CUDA 共用 RenderCore.h）
├─ resources\ChronoBeatPiPL.r
├─ tools\                               ← embed_fatbin.js、render_test.cpp、compare_frames.py
├─ build.cmd                            ← 建置腳本
└─ docs\README.zh-TW.md                 ← 本文件
```

---

## 2. 安裝與使用

### 安裝

1. 從 [Releases](../../../releases) 下載 `ChronoBeat_v1.0.0_win64.zip`（或自行以 `build.cmd all` 建置）。
2. 將 `ChronoBeat.aex` 複製到
   `C:\Program Files\Adobe\Adobe After Effects <版本>\Support Files\Plug-ins\ChronoBeat\`（沒有 `ChronoBeat` 資料夾就自行建立）。
3. 重新啟動 After Effects。
4. 在 **效果與預設集 → ChronoBeat → ChronoBeat**（或 **Effect → ChronoBeat → ChronoBeat**）套用到任一圖層。

### 套用預設（Presets）

- **動畫 → 套用動畫預設集…（Animation → Apply Animation Preset…）**，先選取圖層，再挑 `presets\` 裡的 `.ffx`。
- 或直接把 `.ffx` 拖到時間軸的圖層上。
- 也可以直接開啟 `demo\ChronoBeat_Demo.aep`，裡面六個 comp 都已套用對應設定。

| 預設 | 風格 |
| --- | --- |
| `01 Clock (clk).ffx` | 還原 `clk_cc2023.aep`：128 BPM、4/4、深藍圓底、青色脈衝環、紅色指針與掃描拖尾、白色讀數。 |
| `02 Sound Sync (mozuya).ffx` | 還原 `mozuya BPM(RE2020)14.x.aep`：150 BPM、透明背景、白色圓盤與四象限色塊讀數。 |
| `03 Hybrid Clock x Sync.ffx` | 兩者合一：時鐘外環＋指針＋拖尾，中心是 Sound Sync 象限盤與讀數。 |
| `04 Neon Pulse.ffx` | 全畫面深藍底、青／桃紅霓虹配色、3/4 拍、象限盤、脈衝與長拖尾。 |
| `05 Mono Overlay.ffx` | 透明背景、白色單色時鐘，適合疊在素材上（請把特效加在該素材圖層或調整圖層，並保持 **Composite Over Source** 開啟）。 |

### 套用在哪裡？

- **一般圖層／實色層**：預設 `Composite Over Source` 開啟，效果會疊在圖層原有內容上；若 `Backdrop` 設為 `Off` 且圖層本身不透明，背景仍會是該實色層。
- **要疊在影片上**：把特效加在影片圖層本身，或加在**調整圖層**上（調整圖層的輸入是下方合成畫面），`Backdrop = Off`、`Composite Over Source = On` 即可。
- **純輸出（不要原圖層）**：關閉 `Composite Over Source`。

---

## 3. 功能對照：兩個原始 AEP → ChronoBeat

### 3.1 `clk_cc2023.aep`（`clk`，250×250）

| 原始 AEP 實作 | ChronoBeat 對應 |
| --- | --- |
| `clk_ctrl` → `bpm`（128，可關鍵影格） | **Tempo → BPM**（1～1000，支援關鍵影格） |
| `clk_ctrl` → `beat`（4，每小節拍數） | **Tempo → Beats per Measure**（1～16） |
| `clk_ctrl` → `beatlevel`（4） | **Tempo → Beat Level**（1～16，長短指針換算與總拍數沿用原公式） |
| `clk_ctrl` → `is_animated`（逐幀積分 BPM） | **Tempo → Animated BPM**（開啟後對 BPM 積分，雙手依真實拍速前進） |
| `long` 指針（每拍轉一圈） | **Clock Face → Hands** 的長指針（`Long Hand Inner Radius`、`Long Hand Width`；外緣跟隨 `Ring Outer Radius`） |
| `short` 指針（每小節轉一圈，依 `beatlevel`） | **Hands** 的短指針（`Short Hand Inner Radius`、`Short Hand Length`、`Short Hand Width`、`Short Hand Taper`） |
| `long-blur`（Radial Wipe＋CC Radial Blur＋Linear Wipe 拖尾） | **Sweep Trail**：`Trail Length`（弧度）、`Trail Opacity` |
| `blink`（每拍淡出、每小節第一拍變 Accent 色的厚環） | **Pulse Ring**：`Ring Outer Radius`、`Ring Width`、`Ring Feather`、`Ring Fade Power`、`Ring Base Opacity` |
| `guide_cross_bar`（四條主刻度） | **Guide Ticks** 的主刻度 |
| `guide_substep_bar`＋`ui_beat_substeps` | **Guide Ticks**＋**Sub-steps per Beat**（1～12） |
| `bg`／`circle`（深藍圓底） | **Backdrop & Colors**：`Backdrop = Disc`、`Backdrop Radius`、`Backdrop Opacity`、`Base Color` |
| `ui_contrast_color`、`ui_accent_color` | **Contrast Color**、**Accent Color**（文字另外用 **Text Color**） |
| 文字：`beat`（0.000／/4）、`beat` 標籤、`bpm` 標籤、`totalbeat`、`bpm` | **Readouts → Clock Readouts**：大字拍內進度（`Beat Decimals` 0～4 位）、`/N` 後綴、`beat`／`bpm` 標籤（`Labels & Meter Suffix`）、總拍數、BPM |
| 字型（Cascadia Mono／Arial） | 內建**向量筆畫字型**，以 capsule SDF 反鋸齒繪製，解析度無關 |

### 3.2 `mozuya BPM(RE2020)14.x.aep`（`Sound_Sync`，250×250）

| 原始 AEP 實作 | ChronoBeat 對應 |
| --- | --- |
| `======Control======` 旋轉 `time*(BPM/60)*360/4`、`BPM` 滑桿（150） | **Tempo → BPM**；象限盤進度＝`(beatPos mod 每小節拍數) / 每小節拍數`，四等分 |
| `1/4`、`2/4`、`3/4`、`4/4` 四色象限色塊 | **Quadrant Dial**：`Dial Radius`、`Wedge Opacity`、`Quadrant 1～4 Color` |
| `Circle` 外框＋`to part`／`to part 2` 八個刻度 | 同一開關內的圓框（`Dial Outline Width`）與 4 長 + 4 短（半透明）刻度 |
| 旋轉指針線 | `Dial Hand Width` |
| 上方 `100`：小節內進度 0～100 | **Quadrant Readouts**：頂端整數百分比 |
| 中央 `Beat`：當前拍起點百分比（0/25/50/75） | 中央整數（`floor(拍內位置)/每小節拍數×100`） |
| 下方大數字 `Beat of measure`（1～4） | 右下大數字（拍內第幾拍，1 起算） |
| 左下 `Every beat`（總拍數＋1）、`Measure`（小節數＋1） | 左下兩行數字 |
| 白色線條（222 灰）與黑色背景 | `Text Color`（預設 0.90 灰）、`Backdrop = Off` 透明背景 |

---

## 4. 參數一覽（48 個可調參數，分成 6 個分類；除 Tempo 外預設收合）

### Tempo
| 參數 | 預設 | 說明 |
| --- | --- | --- |
| BPM | 128 | 每分鐘拍數（1～1000，可設關鍵影格） |
| Beats per Measure | 4 | 每小節拍數（1～16），短指針一圈＝一小節 |
| Beat Level | 4 | 原 `clk` 的 `beatlevel` 換算係數（1～16） |
| Animated BPM | Off | 開啟後逐幀積分 BPM（BPM 有關鍵影格時雙手依速度累加） |
| Beat Offset | 0 | 節拍相位偏移（拍） |

### Backdrop & Colors
| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Backdrop | Disc | `Off` / `Disc`（圓底） / `Full Frame`（填滿整個圖層） |
| Backdrop Radius | 70 | 圓底半徑（設計單位，250 座標系） |
| Backdrop Opacity | 70% | 圓底不透明度 |
| Base Color | (14,13,28) | 底色（原 `ui_base_color`） |
| Contrast Color | (214,239,249) | 對比色：脈衝環、刻度、標籤 |
| Accent Color | (214,24,60) | 強調色：指針、拖尾、每小節第一拍的脈衝環 |
| Text Color | (255,255,255) | 讀數文字色 |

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

### Quadrant Dial (Sound Sync)
| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Quadrant Dial | Off | 開關整個 Sound Sync 象限盤（圓框、刻度、指針、色塊） |
| Dial Radius | 50 | 圓盤半徑 |
| Dial Outline Width | 2.5 | 圓框線寬 |
| Wedge Opacity | 100% | 象限色塊不透明度 |
| Dial Hand Width | 2.6 | 旋轉指針線寬 |
| Quadrant 1～4 Color | 灰／淡紅／淡綠／淡藍 | 四象限顏色（依小節進度 0–25–50–75–100% 四等分） |

### Readouts
| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Clock Readouts | On | clk 風格讀數（大字拍內進度、`/N`、`beat`、`bpm`、總拍數、BPM） |
| Beat Decimals | 3 | 大字讀數的小數位數（0～4） |
| Labels & Meter Suffix | On | `beat`／`bpm` 標籤與 `/N` 拍號後綴 |
| Quadrant Readouts | Off | Sound Sync 風格讀數（頂端進度、中央拍起點％、左下總拍數／小節數、右下拍內拍號） |

### Layout & Composite
| 參數 | 預設 | 說明 |
| --- | --- | --- |
| Center X / Center Y | 50% / 50% | 時鐘中心在圖層中的正規化位置（可超出 0–100%） |
| Size | 100% | 整體縮放（100% 時，250 高圖層的環半徑＝100 px；1080 高圖層＝432 px） |
| Opacity | 100% | 產生圖形的整體不透明度 |
| Composite Over Source | On | 開啟＝疊在原圖層像素上；關閉＝完全取代原圖層 |

> 所有尺寸以 250×250 原始設計座標定義，套用在大圖層時會依 `min(圖層寬, 高)` 等比放大。

---

## 5. GPU 加速說明

- 外掛在 `PF_Cmd_GLOBAL_SETUP` 宣告 `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32`（SmartFX 32-bit float GPU 路徑）。
- `PF_Cmd_GPU_DEVICE_SETUP` 接受 **CUDA**（`what_gpu = PF_GPU_Framework_CUDA`）：以 **CUDA Driver API**（動態載入 `nvcuda.dll`）載入內嵌 fatbin，取得 `ChronoBeatRenderKernel`；不連結 CUDA runtime，使用者不需要安裝 CUDA Toolkit。
- fatbin 內含 `sm_75 / sm_86 / sm_89 / sm_120` 原生 cubin 與 `compute_70 / compute_89` PTX（未來顯卡可由驅動 JIT）。
- 每幀在 `PF_Cmd_SMART_PRE_RENDER` 由 CPU 計算節拍狀態（含 Animated BPM 積分）並打包成 `RenderParams`；`PF_Cmd_SMART_RENDER_GPU` 直接對 AE 的 GPU world（BGRA float、premultiplied、padded stride）啟動 kernel，**沒有 CPU↔GPU 來回搬移**。
- **CPU 回退**：若 AE 未提供 CUDA（Mercury Software Only、非 NVIDIA 顯卡、遠端桌面…），`GPUDeviceSetup` 不接受裝置，AE 自動改呼叫 `PF_Cmd_SMART_RENDER`；CPU 與 CUDA 共用同一份 `src\RenderCore.h`，輸出逐像素一致，完整支援 8 / 16 / 32-bit 與 Float。
- 除錯開關（環境變數，於啟動 AE 前設定）：
  - `CHRONOBEAT_FORCE_CPU=1`：強制停用 GPU，驗證 CPU 路徑。
  - `CHRONOBEAT_LOG=<檔案路徑>`：輸出外掛事件記錄（GlobalSetup、GPU 框架握手、錯誤訊息）。

### 實測結果（開發機：RTX 5080 16 GB／AE 27.0.1x10）

| 項目 | 結果 |
| --- | --- |
| GPU 握手 | `what_gpu=3 (CUDA)`、`device_framework=3`、接受 CUDA |
| Render Queue 取樣 | 6 個測試 comp、共 **399 幀**（T_Clock、T_Mozuya、T_Hybrid、T_Neon、T_Anim 60→180 BPM 動態積分、T_Layout 位移／縮放／透明度） |
| GPU vs CPU | 全 399 幀以 Pillow 逐像素比對：**最大差異 0/255，超標像素 0** |
| 尺寸 | 250×250、500×500、1080×1080、1920×1080 皆正常 |
| 相容性 | AE 2027 (27.0.1x10) 與 AE 2026 (26.0x67) 皆載入成功、CUDA 加速生效 |

---

## 6. 示範專案 `ChronoBeat_Demo.aep`

| Comp | 尺寸 | 內容 |
| --- | --- | --- |
| `01 CLK - Clock 128 BPM` | 250×250 | 預設 01，還原 `clk` 外觀（深藍圓底＋脈衝環＋指針＋拖尾＋讀數） |
| `02 SYNC - Sound Sync 150 BPM` | 250×250 | 預設 02，還原 mozuya `Sound_Sync` 外觀（黑底＋白色象限盤） |
| `03 HYBRID - Clock x Sync` | 1080×1080 | 預設 03，時鐘＋象限盤合體 |
| `04 NEON PULSE - 1920x1080` | 1920×1080 | 預設 04，Full Frame 霓虹風格＋AE 原生標題文字 |
| `05 MONO OVERLAY - over footage` | 1920×1080 | 預設 05，Gradient Ramp 背景上疊白色時鐘（示範 Over Source） |
| `06 ANIMATED BPM - 90 to 160` | 1080×1080 | BPM 關鍵影格 90→128→160、Animated BPM 開啟，展示動態拍速積分 |

`previews\` 內的 PNG 即為上述 comp 以 GPU 路徑輸出之畫面（`06_animated_bpm.png` 為 t=5s、BPM 149 的瞬間）。

---

## 7. 已知限制與備註

1. **GPU 後端僅 CUDA（NVIDIA）**。AMD／Intel 顯卡或關閉 GPU 加速時會使用 CPU 回退，功能與畫面完全相同，只是速度較慢。繪製核心隔離在 `RenderCore.h`，可再擴充其他 GPU 後端。
2. **文字是內建向量筆畫字型**（涵蓋 0–9、`.`、`/`、`b`、`e`、`a`、`t`、`p`、`m`），非系統字型，也不是可自由輸入文字的參數；原始兩個 AEP 的讀數同樣是固定格式。
3. **沒有音訊 BPM 偵測**：沿用來源 AEP 的設計，拍速由 `BPM` 參數（可設關鍵影格）驅動；`Animated BPM` 只負責對 BPM 曲線做客積分（取樣上限 6000 點，極長片段會自動放大取樣間隔）。
4. **象限盤固定四等分**：色塊依小節進度 0–100% 分四段套用 `Quadrant 1～4 Color`；當 `Beats per Measure` ≠ 4 時，讀數與指針仍依實際拍號運算，但色塊仍以四等分呈現。
5. 幀快取：外掛已宣告 `PF_OutFlag_NON_PARAM_VARY`、`PF_OutFlag_WIDE_TIME_INPUT` 與 `PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT`，靜態圖層上的動態輸出與 Animated BPM 讀取其他時間的 BPM 都會正確失效重算。
6. 4K／8K 圖層的 GPU 緩衝由 After Effects 管理；外掛不額外配置中間緩衝（單一 pass）。

---

## 8. 從原始碼建置

需求：

- Windows x64、Visual Studio 2022 Build Tools（或更新版本，含 C++ x64 工具集：`cl`、`rc`、`link`）
- [After Effects SDK](https://developer.adobe.com/after-effects/) 25.6 以上（**不隨專案散布**，請向 Adobe 取得）。把 `AESDK_ROOT` 指向 SDK 的 `Examples` 資料夾（內含 `Headers\`、`Resources\PiPLtool.exe`、`Util\`）。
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
4. `cl /O2 /MT` 編譯 `src/ChronoBeat.cpp`，`link /DLL` 產生 `dist\ChronoBeat.aex`（連結 `kernel32.lib`、`user32.lib`）。

其他目標：`build.cmd kernel`（只做 1–2）、`build.cmd plugin`（只做 3–4，沿用既有 fatbin）、`build.cmd standalone`（建置 `tools/render_test.cpp`，不進 AE 的快速預覽工具；CI 就是跑這個）。

> CUDA 12.8 對應 AE 27 內建的 `cudart64_12.dll`；外掛以 Driver API 載入 fatbin，執行期不依賴 CUDA Toolkit。`build.cmd` 會優先用 VS 2022（17.x）的 `cl`，找不到才用更新版本並加 `-allow-unsupported-compiler`。

---

## 9. 授權

[MIT](../LICENSE) © 2026 xup61069

After Effects 與 Adobe 為 Adobe Inc. 的商標，本專案與 Adobe 無隸屬或背書關係；After Effects SDK 不隨本專案散布。CUDA 為 NVIDIA Corporation 的商標。
