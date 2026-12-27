# ChronoBeat 2.4.2

[English](docs/README.en.md) ｜ **繁體中文（台灣）** ｜ [日本語](docs/README.ja.md)

[![版本](https://img.shields.io/badge/version-2.4.2-blue.svg)](#版本沿革)
[![授權：GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](LICENSE)
[![After Effects 2026／2027](https://img.shields.io/badge/After%20Effects-2026%20%2F%202027-9999ff.svg)](#系統需求)
[![平台：Windows x64](https://img.shields.io/badge/platform-Windows%20x64-lightgrey.svg)](#系統需求)

**在 After Effects 用 BPM 或 MIDI 對齊節拍，從同一份時間表產生動畫、格線標記、關鍵影格與節拍音軌。**

**[⬇ 一鍵安裝 Windows x64（Setup.exe）](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-Setup.exe)** ｜ [所有下載](https://github.com/xup61069/ChronoBeat/releases/latest) ｜ [win64 壓縮檔](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-win64.zip)

ChronoBeat 由兩部分組成，共用同一份節拍時間表：

- **原生特效 `ChronoBeat`**（`效果 → 產生 → ChronoBeat`）— 一個 GPU 加速的 SmartFX 效果，提供七種節拍視覺樣式（時鐘、mozuya 同步表盤、混合、時間軸、軌道、彈跳、鐘擺），以程序化方式逐像素繪製，沒有 GPU 時自動使用逐像素相同的 CPU 路徑。
- **ScriptUI 面板 `ChronoBeat`**（`視窗 → ChronoBeat`）— 可停靠面板，提供 BPM 與拍號設定、Tap Tempo、從標記測速、標準 MIDI 匯入（含變速與變拍）、Beatgrid 風格格線、段落標記、節拍音軌 WAV，以及一鍵把格線、視覺效果與音軌寫進目前合成。

![七種樣式一覽](previews/styles.gif)

## 目錄

- [功能總覽](#功能總覽)
- [系統需求](#系統需求)
- [安裝](#安裝)
- [快速上手](#快速上手)
- [七種視覺樣式](#七種視覺樣式)
- [原生特效：完整參數表](#原生特效完整參數表)
- [拍號、變拍、搖擺與 MIDI 對應](#拍號變拍搖擺與-midi-對應)
- [面板完整說明](#面板完整說明)
- [示範與素材](#示範與素材)
- [GPU 加速與算圖](#gpu-加速與算圖)
- [建置與驗證](#建置與驗證)
- [專案結構](#專案結構)
- [版本沿革](#版本沿革)
- [疑難排解](#疑難排解)
- [致謝](#致謝)
- [授權](#授權)

---

## 功能總覽

**原生特效**

- **七種視覺樣式**：時鐘（原 `clk` 風格）、mozuya 同步表盤、混合、時間軸、軌道、彈跳、鐘擺；切換樣式時，各樣式自己的調整值會保留。
- **依拍號變化的讀數**：拍號分子 1–32、分母 1／2／4／8／16／32／64；支援複合拍子、混合拍子、變拍子與 6/8、7/8 等拍號。
- **變拍與變速**：`每小節拍數`、`拍號分母` 可設定格關鍵影格換拍；BPM 可設關鍵影格並以 `變速積分` 精確累加；`搖擺` 50–75%、`反向` 反轉運動方向。
- **mozuya 同步表盤（v2.4 新）**：依每小節拍數等分一圈，扇形每拍重新起算，四種循環拍色；中央顯示節內第幾拍，上方顯示小節進度％與拍號，下方顯示小節數與累計拍數。
- **完整的時鐘可調項目**：刻度、每拍細分、脈衝環（半徑、寬度、羽化、衰減速度、最低亮度）、長短指針（起點、長度、粗細、收尖）、掃描拖尾。
- **MIDI 節拍對應**：面板匯入 MIDI 後可把變速、變拍、累計拍數、小節編號寫成效果關鍵影格，任何時間點都能精確重現 MIDI 的時間表。
- **GPU 加速**：NVIDIA CUDA（After Effects GPU Device Suite），內嵌 fatbin，執行期透過 Driver API 載入；CPU 回退完整支援 8／16／32-bit 與 Float，且與 GPU 逐像素一致。
- **可疊加在素材上**：`疊加原圖`、`背景`（無／底板／全畫面）、`大小`、`水平中心`／`垂直中心`、`不透明度`。

**ScriptUI 面板**

- **節拍**：BPM 加減（`−`／`+`／`÷2`／`×2`，Shift ±10、Alt ±0.1）、Tap Tempo、從標記測速（中位數濾除離群值）、拍號、Swing，即時顯示 1 拍／1 小節／段落秒數與影格數。
- **MIDI**：匯入標準 MIDI 格式 0／1（≤ 16 MiB），讀取變速與變拍曲線，顯示 BPM 範圍、變速次數、拍號、音符數；可依軌道、通道、音高與最低力度篩選，將音符起點加為標記（`♪C4`）。
- **段落**：每 N 小節產生段落標記（`1 → 2 → 3 → 4 → 5`），六種格式（遞進編號、小節編號、編號＋小節、編號＋拍號、小節範圍、自訂模板）、前綴、起始小節／編號、延伸至下一段、顏色標籤（含青／紫奇偶交替）、寫入合成時間軸／格線圖層／兩者。
- **音軌**：在 ExtendScript 內合成 16-bit PCM WAV 節拍器（木魚／電子嗶聲／柔和節拍、音量、段落重音、細分滴答、22.05k／44.1k），自動匯入專案並放上時間軸，可跟隨 MIDI 的變速與變拍。
- **格線**：以拍點／小節／細分為單位，可對齊影格；可產生格線圖層（提示圖層＋標記）、關鍵影格（Beatgrid 模式：錨點對齊小節、位置對齊拍點／細分，或錨點對齊格線）、`Beat Position`、`Bar Index`、`Beat in Bar` 滑桿，以及段落標記。
- **視覺**：把 ChronoBeat 原生效果直接套到新建的視覺圖層並寫好樣式、BPM、拍號、變拍、Swing、MIDI 對應；可一次只做「格線＋視覺＋音軌」整份輸出（單一 Undo 群組）。
- **更新選取**：選取既有 ChronoBeat 格線／視覺／音軌圖層後按「更新選取」，原地更新標記、關鍵影格、效果與音軌。
- **三語介面**：面板右上角可即時切換繁體中文（預設）／日本語／English，語言會被記住，切換時保留已載入的 MIDI 與編輯中的設定；原生效果參數會依 AE 介面語言顯示中文或英文。

---

## 系統需求

| 項目 | 需求 |
| --- | --- |
| 作業系統 | Windows 10／11 x64 |
| After Effects | 2026（26.x）或 2027（27.x）；安裝程式可同時勾選兩者 |
| 原生效果 GPU | NVIDIA 顯示卡（CUDA）可獲 GPU 加速；沒有 CUDA 時自動改用 CPU 算圖，功能相同 |
| 面板 | 使用 ExtendScript／ScriptUI，不需第三方外掛；寫出 WAV 需在 AE 偏好設定允許指令碼寫入檔案 |
| 從原始碼建置 | Visual Studio 2022 或更新版 x64 C++ 工具、Adobe After Effects SDK 25.6 以上、CUDA 12.8 以上（`nvcc`）、Node.js、Python 3（打包與測試）、.NET Framework `csc`（僅安裝程式編譯） |

> 舊版 After Effects 或 32-bit 主機不在支援範圍。HotFX 是選用的替代算圖路徑（見 [GPU 加速與算圖](#gpu-加速與算圖)），安裝程式不會安裝 HotFX。

---

## 安裝

### 方法一：安裝程式（建議）

1. **儲存專案並關閉 After Effects。** 下載上方的 **`ChronoBeat-2.4.2-Setup.exe`**，雙擊後允許 Windows 安裝。
   安裝程式尚未簽章，Windows SmartScreen 可能顯示警告；請確認檔案來自本專案的 GitHub Releases，並可用同一頁的 `.sha256` 檔核對。
2. 勾選 **AE 2026**、**2027** 或兩者（也可自行選擇 AE 安裝目錄或 `Support Files`），按「安裝」。
   安裝程式會先檢查 AE 沒有在執行、系統中沒有其他同名外掛，然後把檔案備份到 `%USERPROFILE%\ChronoBeat-Backups\<時間戳>-…` 再覆寫。
3. 開啟 After Effects：
   - 直接套用效果：**效果 → 產生（Generate）→ ChronoBeat**。
   - 建立格線、匯入 MIDI、產生音軌：**視窗 → ChronoBeat**（面板位於「視窗 → 擴充功能／ScriptUI Panels」分類）。

安裝程式會安裝兩個檔案：

| 檔案 | 位置（AE 安裝目錄下） |
| --- | --- |
| `ChronoBeat.aex` | `Support Files\Plug-ins\ChronoBeat\ChronoBeat.aex` |
| `ChronoBeat.jsx` | `Support Files\Scripts\ScriptUI Panels\ChronoBeat.jsx` |

### 方法二：win64.zip（免安裝程式：執行 `Install.bat` 或直接覆蓋資料夾）

`ChronoBeat-2.4.2-win64.zip` 只含安裝所需檔案，解壓縮後的目錄結構與 After Effects 的 `Support Files` 相同：

```text
（解壓縮後的資料夾）
├─ Install.bat                         ← 雙擊自動安裝
├─ Plug-ins\ChronoBeat\ChronoBeat.aex
├─ Scripts\ScriptUI Panels\ChronoBeat.jsx
├─ README.md
└─ LICENSE
```

- **自動安裝**：關閉 After Effects 後雙擊 `Install.bat`，按 UAC「是」允許系統管理員權限。批次檔會：
  1. 確認 `AfterFX.exe`／`aerender.exe` 沒有在執行；
  2. 從登錄檔與 `%ProgramFiles%\Adobe\Adobe After Effects 20*` 找出所有 AE 安裝（2026／2027 等）並逐一安裝；找不到時會請你把 AE 資料夾（或 `Support Files`）拖進視窗；
  3. 先檢查 `Plug-ins` 底下沒有其他會重複載入的 `ChronoBeat.aex`；
  4. 把舊檔備份到 `%USERPROFILE%\ChronoBeat-Backups\<時間戳>-bat\`，移除舊版殘留檔名（`Scripts\ChronoBeat MIDI.jsx` 等），再複製新的 `ChronoBeat.aex` 與 `ChronoBeat.jsx` 並逐一比對內容。
  完成後重新啟動 AE 即可。也可以指定單一資料夾：`Install.bat "D:\Adobe After Effects 2027"`（或它的 `Support Files`）。
- **直接覆蓋資料夾**：先關閉 AE，把解壓縮出來的 `Plug-ins` 與 `Scripts` 兩個資料夾拖進（或複製貼上到）`...\Adobe After Effects 20xx\Support Files\`，Windows 詢問時選「合併／覆蓋」；或把整個資料夾內容覆蓋到自訂的 AE 安裝路徑。

注意事項：

- 請只保留**一份**同名外掛；`Plug-ins` 底下其他位置若有舊的 `ChronoBeat.aex` 會造成重複載入，`Install.bat` 與安裝程式都會偵測並停止。
- 舊版（v2.1–v2.3）曾使用 `Scripts\ChronoBeat MIDI.jsx`，`Install.bat` 會備份後自動移除；手動覆蓋時請自行刪除。
- `win64.zip` 只含安裝所需檔案；GitHub 自動產生的 Source code 壓縮檔**不含編譯成品**。原始碼、`presets/`、`demo/`、`previews/`、`tools/` 與 HotFX 模組（建置後的 `dist\chronobeat_v2.cpp`）都在 GitHub 專案裡，完整建置才會產生 `dist\ChronoBeat.aex`、`dist\ChronoBeat.jsx` 與 `dist\chronobeat_v2.cpp`。
- 安裝程式不會安裝 HotFX、範例專案或第三方腳本。

### 更新與解除安裝

- **更新**：關閉 AE 後執行新版 Setup（或 `Install.bat`、或直接覆蓋資料夾）即可，舊檔會自動備份到 `%USERPROFILE%\ChronoBeat-Backups\`。
- **解除安裝**：沒有獨立的反安裝程式；刪除上述兩個檔案（必要時從備份資料夾還原舊檔）即可。既有專案中的 ChronoBeat 效果與圖層不會被安裝程式修改。

---

## 快速上手

1. 開啟（或新建）一個合成。
2. 開啟 **視窗 → ChronoBeat**，在「節拍」分頁輸入 BPM 與拍號，或到「MIDI」分頁載入 `.mid`（可用 `demo/Mixed-Meter.mid` 試跑；它是 3/4 → 6/8 → 7/8 → 5/4、120 → 120 → 150 → 100 BPM 的混合拍號示範）。
3. 在「範圍與輸出」選擇起訖範圍，勾選要的輸出：
   - **格線圖層**：建立 `ChronoBeat Grid · …` 提示圖層，內含標記、關鍵影格與滑桿（可細分設定在「格線」分頁）。
   - **視覺**：建立 `ChronoBeat Visual · …` 圖層並套用原生效果，右側可選七種樣式。
   - **音軌**：「音軌」分頁勾選「產生節拍器音軌 (WAV)」。
   - **段落**：在「段落」分頁設定每隔幾小節加段落標記。
4. 按 **套用至目前合成**。想修改既有結果時，先選取那些 ChronoBeat 圖層，再按 **更新選取**。

只想手動套用視覺效果也可以：把 **ChronoBeat** 加在任何固體、調整圖層或影片圖層上，在「效果控制項」直接調整參數（見 [原生特效：完整參數表](#原生特效完整參數表)）。

> **提示**：要疊在影片上時，把效果加在影片圖層或調整圖層，並保持「疊加原圖」開啟、「背景」設為「無」。
> 面板的設定（BPM、拍號、範圍、勾選項目、語言…）會自動記住，下次開啟 AE 時保留。

---

## 七種視覺樣式

在效果控制項的「樣式」切換；切回原樣式仍會保留先前的調整值。新時鐘預設顯示一位小數，可在「讀數 → 拍數小數位」調成 0–4 位。下圖七種樣式都在 **7/8 的第 4 小節第 5 拍**。

| 樣式 | 預覽 | 可調項目 | 說明 |
| --- | --- | --- | --- |
| 時鐘 | <img src="previews/24-0.png" width="180" alt="時鐘"> | 刻度、脈衝環、長短針、拖尾、小數位數 | 原 `clk_cc2023.aep` 風格時鐘：大字顯示本小節已過拍數（從 0 開始），下方三欄為 bar（小節）、beat（累計拍數）、bpm，右側為 `/拍號`。 |
| mozuya 同步表盤 | <img src="previews/24-1.png" width="180" alt="mozuya 同步表盤"> | 表盤半徑、外框、扇形、表針、四種循環拍色、Swing、反向 | 依每小節拍數等分一圈；扇形每拍重新起算，四色依序循環。中央是節內第幾拍，上方是小節進度％與拍號，下方 bar 是小節數、Σ 是累計拍數（三個計數都從 1 開始）。 |
| 混合 | <img src="previews/24-2.png" width="180" alt="混合"> | 時鐘與 mozuya 表盤各自調整 | 同時顯示時鐘元素與新表盤；讀數使用 mozuya 表盤讀數。 |
| 時間軸 | <img src="previews/24-3.png" width="180" alt="時間軸"> | 軌道高度、游標寬度 | 分段軌道＋連續播放頭＋細分刻度；每拍一格，已播放的格子以強調色填滿，播放頭跨小節連續前進。 |
| 軌道 | <img src="previews/24-4.png" width="180" alt="軌道"> | 拍點半徑、衛星半徑 | 圓周上每拍一個站點，目前拍以強調色與光暈標示；衛星指針在站點之間移動。 |
| 彈跳 | <img src="previews/24-5.png" width="180" alt="彈跳"> | 彈跳高度、球體半徑 | 每拍一個墊子，球在拍點落地，墊子受衝擊下沉並亮起；最後一拍把球送回第一個墊子。 |
| 鐘擺 | <img src="previews/24-6.png" width="180" alt="鐘擺"> | 擺幅角度、砝碼位置 | 機械節拍器：擺臂每拍抵達一端，弧形刻度顯示擺幅，砝碼位置可上下調整（不影響計時）。 |

四種節奏樣式（時間軸、軌道、彈跳、鐘擺）與混合樣式在畫面上會顯示同一組讀數欄：小節、目前拍次、拍號與 BPM。所有樣式都支援 `搖擺`、`反向` 與完整拍號（1–32 拍、分母 1–64）。

---

## 原生特效：完整參數表

原生效果 `ChronoBeat`（match name `ChronoBeat BPM Clock`，分類 `Generate`）共有 **64 個可調參數**，其中部分只在特定樣式或模式下顯示（`每小節拍數`、`拍號分母` 等也保留舊版外掛的參數編號，既有專案可直接升級）。

> 中文 AE（繁中／簡中）會顯示中文參數名稱，其他語系顯示英文名稱。若自訂運算式以「顯示名稱」引用 ChronoBeat 的參數，請在切換 AE 語言後檢查引用；用 match name 或參數索引則不受影響。

### 樣式與全域

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 樣式 / Style | 時鐘 | 時鐘、時間軸、軌道、彈跳、鐘擺、mozuya 同步表盤、混合 | 切換視覺樣式；只顯示該樣式相關的參數，其餘樣式的數值會保留 |
| 反向 / Reverse | 關 | 開／關 | 反轉所有運動方向（播放頭、指針、球、擺臂…） |
| 搖擺 / Swing | 50% | 50–75% | 非等分搖擺：重拍不變，非重拍往後推；所有樣式適用 |
| 拍號分母 / Beat Unit | 4 | 舊版、1、2、4、8、16、32、64 | 每拍的音符單位；非「舊版」時，每拍秒數＝`240 / (BPM × 分母)` |
| 軌道高度 / Track Height | 14 | 4–20 | 時間軸樣式：軌道高度 |
| 游標寬度 / Cursor Width | 2.7 | 1–7 | 時間軸樣式：播放頭寬度 |
| 拍點半徑 / Node Radius | 9 | 2–11 | 軌道樣式：站點半徑（會隨拍數自動縮小以保持間距） |
| 衛星半徑 / Satellite Radius | 5.4 | 1–7 | 軌道樣式：衛星指針半徑 |
| 彈跳高度 / Bounce Height | 65 | 10–80 | 彈跳樣式：球彈跳高度 |
| 球體半徑 / Ball Radius | 9 | 3–14 | 彈跳樣式：球半徑 |
| 擺幅角度 / Swing Angle | 41.4° | 12–44 | 鐘擺樣式：擺臂最大擺角 |
| 砝碼位置 / Weight Position | 78 | 30–96 | 鐘擺樣式：砝碼在擺臂上的位置 |

### 節奏 / Tempo

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| BPM | 128 | 1–1000（滑桿 40–300） | 每分鐘四分音符數；可設關鍵影格 |
| 每小節拍數 / Beats per Measure | 4 | 1–32 | 拍號分子（每小節拍數）；可設定格關鍵影格換拍 |
| 舊版拍速 / Beat Level | 4 | 1–16 | 僅在「拍號分母＝舊版」且非 MIDI 對應時顯示；舊版短針與讀數的倍率係數 |
| 變速積分 / Animated BPM | 關 | 開／關 | 開啟後對 BPM 曲線做客積分（四分音符），讓拍點位置隨變速連續累加 |
| 拍點偏移 / Beat Offset | 0 | -64–64（滑桿 -8–8） | 節拍相位偏移（拍） |

### 背景與配色 / Backdrop & Colors

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 背景 / Backdrop | 底板 | 無、底板、全畫面 | 無＝透明；底板＝圓形底；全畫面＝填滿整個圖層 |
| 背景半徑 / Backdrop Radius | 70 | 1–500（滑桿 1–200） | 底板模式半徑（時鐘、mozuya、混合樣式） |
| 背景不透明度 / Backdrop Opacity | 70% | 0–100% | 背景填色不透明度 |
| 底色 / Base Color | 14, 13, 28 | 顏色 | 深色背景、軌道墊底、陰影等使用 |
| 主色 / Contrast Color | 214, 239, 249 | 顏色 | 刻度、標籤、次要圖形（mozuya 同步表盤樣式不顯示） |
| 強調色 / Accent Color | 214, 24, 60 | 顏色 | 指針、拖尾、第一拍脈衝環、播放頭、作用中的拍點（mozuya 同步表盤樣式不顯示） |
| 文字顏色 / Text Color | 255, 255, 255 | 顏色 | 讀數文字 |

### 時鐘 / Clock Face（時鐘、混合樣式）

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 刻度 / Guide Ticks | 開 | 開／關 | 十字主刻度＋細分刻度 |
| 每拍細分 / Sub-steps per Beat | 4 | 1–12 | 每拍細分格數（總刻度線＝拍數×細分） |
| 脈衝環 / Pulse Ring | 開 | 開／關 | 每拍淡出的脈衝環（每小節第一拍用強調色） |
| 外圈半徑 / Ring Outer Radius | 100 | 10–200 | 脈衝環外緣（長指針外緣也跟隨此值） |
| 環寬 / Ring Width | 30 | 1–120 | 脈衝環厚度 |
| 羽化 / Ring Feather | 2 | 0–30 | 環內外邊緣柔化 |
| 衰減速度 / Ring Fade Power | 1.0 | 0.2–6 | 脈衝環淡出曲線指數（1＝線性，越大越早消失） |
| 最低亮度 / Ring Base Opacity | 0% | 0–100% | 常亮底環亮度 |
| 指針 / Hands | 開 | 開／關 | 長針（每拍一圈）與短針（每小節一圈） |
| 長針起點 / Long Hand Inner Radius | 60 | 0–300 | 長針內緣 |
| 長針粗細 / Long Hand Width | 4 | 0.5–40 | 長針寬度 |
| 短針起點 / Short Hand Inner Radius | 54 | 0–300 | 短針內緣 |
| 短針終點 / Short Hand Length | 85 | 1–400 | 短針外緣 |
| 短針粗細 / Short Hand Width | 8 | 0.5–40 | 短針根部寬度 |
| 短針收尖 / Short Hand Taper | 95% | 0–100% | 短針由根到尖的收窄比例 |
| 拖尾 / Sweep Trail | 開 | 開／關 | 長針後方的掃描拖尾 |
| 拖尾角度 / Trail Length | 62 | 0–359 | 拖尾角度長度 |
| 拖尾不透明度 / Trail Opacity | 90% | 0–100% | 拖尾不透明度 |

### mozuya同步表盤 / Quadrant Dial（舊版表盤設定；mozuya、混合樣式使用新表盤）

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 舊版表盤 / Quadrant Dial | 關 | 開／關 | 僅「時鐘」樣式且啟用舊版表盤時出現：開關 v1 的四象限表盤 |
| 表盤半徑 / Dial Radius | 50 | 5–200 | 表盤半徑 |
| 外框粗細 / Dial Outline Width | 2.5 | 0.5–20 | 表盤外框線寬 |
| 扇形不透明度 / Wedge Opacity | 100% | 0–100% | 扇形色塊不透明度 |
| 表針粗細 / Dial Hand Width | 2.6 | 0.5–20 | 表針線寬 |
| 拍色一 / Quadrant 1 Color | 212, 212, 212 | 顏色 | 第一象限循環拍色 |
| 拍色二 / Quadrant 2 Color | 173, 132, 132 | 顏色 | 第二象限循環拍色 |
| 拍色三 / Quadrant 3 Color | 132, 173, 132 | 顏色 | 第三象限循環拍色 |
| 拍色四 / Quadrant 4 Color | 132, 132, 173 | 顏色 | 第四象限循環拍色 |

> 「mozuya 同步表盤」樣式使用 `表盤半徑`、`外框粗細`、`扇形不透明度`、`表針粗細` 與四個拍色（`主色`、`強調色` 不顯示）；它的扇形依每小節拍數等分一圈，與舊版固定四等分不同。

### 讀數 / Readouts

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 顯示讀數 / Clock Readouts | 開 | 開／關 | 顯示／隱藏讀數（mozuya、混合樣式也以此開關控制表盤讀數） |
| 拍數小數位 / Beat Decimals | 1 | 0–4 | 時鐘大字拍數的小數位數（僅時鐘樣式） |
| 標籤與拍號 / Labels & Meter Suffix | 開 | 開／關 | `bar`、`beat`、`bpm` 標籤與 `/拍號` 後綴（時間軸等樣式的小節／拍次讀數亦受此控制） |
| 舊版表盤讀數 / Quadrant Readouts | 關 | 開／關 | 舊版 v1 表盤的進度％、節內拍、「Every beat」讀數（僅時鐘樣式＋舊版表盤） |

### 位置與合成 / Layout & Composite

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 水平中心 / Center X | 50% | -100–200% | 圖形中心在圖層中的水平位置 |
| 垂直中心 / Center Y | 50% | -100–200% | 圖形中心在圖層中的垂直位置 |
| 大小 / Size | 100% | 10–1000%（滑桿 10–400%） | 整體縮放；100% 時 250 px 高圖層的時鐘半徑為 100 px |
| 不透明度 / Opacity | 100% | 0–100% | 產生圖形的整體不透明度 |
| 疊加原圖 / Composite Over Source | 開 | 開／關 | 開＝疊在原圖層像素上；關＝完全取代原圖層 |

### MIDI節拍對應 / MIDI Map

面板載入 MIDI 並套用時會自動寫入這個分類的關鍵影格；也可以手動設定。

| 參數（中文／English） | 預設 | 範圍 | 說明 |
| --- | --- | --- | --- |
| 使用拍數映射 / Use MIDI Map | 關 | 開／關 | 開啟後改由下列參數決定拍點位置（隱藏 `變速積分`、`舊版拍速`） |
| 累計拍數 / MIDI Total Beats | 0 | -1000000–1000000 | 目前的總拍位置（線性關鍵影格）；`beatPos = 累計拍數 − 起始拍數 + 拍點偏移` |
| 起始拍數 / MIDI Beat Origin | 0 | -1000000–1000000 | 目前小節原點對應的累計拍數（定格關鍵影格） |
| 小節偏移 / MIDI Bar Index | 0 | -1000000–1000000 | 目前小節編號偏移（定格關鍵影格）；影響讀數的小節數 |

> 使用 MIDI 對應時，若 `拍號分母` 為「舊版」會以 4 計算；BPM、每小節拍數與拍號分母仍用於讀數與圖形切分。面板產生 MIDI 對應時：BPM、每小節拍數、拍號分母、起始拍數、小節偏移使用定格（Hold）關鍵影格，累計拍數使用線性（Linear）關鍵影格，並把 `搖擺` 設為 50。

---

## 拍號、變拍、搖擺與 MIDI 對應

### 拍號與每拍長度

- 分子（每小節拍數）**1–32**；分母（拍號分母）**1、2、4、8、16、32、64**。
- BPM 以**四分音符**為基準，每拍秒數為 `240 / (BPM × 分母)`。
- 例：120 BPM 時，3/4 與 6/8 每小節都是 1.5 秒——3/4 分三拍、6/8 分六拍（以八分音符計數）；7/8 每小節 1.75 秒。
- 面板與「節拍」分頁會即時換算 1 拍、1 小節與 N 小節段的秒數和影格數。

### 手動變拍與變速

- **變拍**：把「每小節拍數」和／或「拍號分母」設為**定格（Hold）關鍵影格**。每個換拍點都會開啟新小節，沒走完的小節也計為一小節；同一時間同時更換分子與分母只算一次。
- **變速**：直接對 `BPM` 設關鍵影格，並開啟 `變速積分`（讓拍點位置隨曲線積分，而不是用單一時間點的 BPM 乘上時間）。
- **舊版模式**：`拍號分母 = 舊版` 時沿用 v1 的換算：BPM 每拍為四分音符、`舊版拍速（Beat Level）` 為短針與總拍數倍率；適合想完全重現 v1 行為的舊專案。
- **搖擺**：`搖擺` 以分段線性方式移動非重拍（50% 為不搖擺，75% 最搖擺），重拍仍精準對齊影格或 MIDI 事件。

### MIDI 匯入與對應

- 支援標準 MIDI 檔（SMF）**格式 0 與格式 1**，使用 PPQN 時基；**格式 2 與 SMPTE 時基不支援**；檔案上限 16 MiB。
- 讀取所有速度事件（Set Tempo）與拍號事件（Time Signature），建立分段時間表：面板的「使用 MIDI 速度與拍號」開啟後，BPM、拍號、Swing 控制項會停用並改用 MIDI 的時間表。
- 可按**軌道／通道／音高**篩選音符，並以**最低力度**過濾；勾選「加入音符起點標記」後，每個音符起點會在格線圖層加上 `♪C4` 形式的標記（音名依中央 C＝C4 的科學音高記法）。
- 「段落」標記可寫到合成時間軸（`合成標記`）或格線圖層的標記，或兩者。
- 套用 MIDI 對應時，效果控制項的 `MIDI節拍對應` 會被寫入：BPM、每小節拍數、拍號分母為 Hold 關鍵影格，`累計拍數` 為 Linear 關鍵影格，`起始拍數` 與 `小節偏移` 為 Hold 關鍵影格。
- 舊專案相容：v1 的效果識別碼與前 60 個參數編號不變；v1 的「象限讀數／非四拍扇形」在開啟新樣式後仍可透過 `舊版表盤` 與 `舊版表盤讀數` 呈現。

---

## 面板完整說明

開啟方式：**視窗 → ChronoBeat**（ScriptUI 面板，可停靠）。面板頂端顯示目前合成名稱、長度與 fps，右側有「重新整理」與語言選單（**繁體中文／日本語／English**，預設繁中）。面板會記住語言與所有欄位設定；切換語言時已載入的 MIDI 與編輯中的內容都會保留。

### 節拍（Tempo）

- **BPM**：1–1000，可直接輸入或按 `−`、`+`、`÷2`、`×2`；`−`／`+` 每步 1（Shift ±10、Alt ±0.1）。
- **連點測速（Tap tempo）**：依拍號分母的單位每拍點一下，面板換算成四分音符 BPM。
- **從標記測速（From markers）**：使用選取圖層的標記，或合成標記（至少 2 個），以中位數濾除離群值後估算 BPM。
- **拍號**：分子 1–32、分母 1／2／4／8／16／32／64；**搖擺 %** 50–75。
- 下方即時顯示：1 拍、1 小節、目前段落間隔的秒數與影格數（以目前合成 fps 換算）。

### MIDI

- **載入 MIDI…** 選擇 `.mid`／`.midi`（≤ 16 MiB，格式 0／1）；**清除** 卸載。
- 摘要顯示：長度（秒）、小節數、BPM 範圍與變速次數、拍號清單、音符數。
- **加入音符起點標記**：可選最低力度、篩選軌道／通道／音高（音高清單會附音名，例如 `36 · C2`）。
- 載入後可勾選面板下方的 **使用 MIDI 速度與拍號**，之後按套用／更新就會把 MIDI 的速度與拍號地圖寫入視覺效果與格線。

### 段落（Phrase）

每隔 N 小節（1–64，快捷鈕 2／4／8／16）在指定位置加入段落標記：

| 設定 | 說明 |
| --- | --- |
| 起算小節／起始編號 | 第一個段落從第幾小節開始、編號從多少開始 |
| 延伸至下一段 | 標記持續到下一段落開始（段落長度） |
| 格式 | 遞進編號 `1, 2, 3, 4, 5`／小節編號 `1, 5, 9, 13`／編號與小節 `1 · 1`／編號與拍號 `1 · 4/4`／小節範圍 `1-4, 5-8`／自訂模板 |
| 前綴 | 加在標記文字前（留空即純編號） |
| 自訂模板 | 可用 `{p}` 段落號、`{b}` 小節、`{end}` 結束小節、`{m}` 拍號、`{bpm}` 速度、`{total}` 總段數 |
| 寫入 | 合成時間軸／格線圖層／兩者皆加／不加入 |
| 顏色 | 預設、水藍、橘、紅、黃、綠、紫、藍、粉紅、奇偶交替（青／紫） |
| 覆蓋範圍內既有合成標記 | 勾選後會先清除範圍內舊的合成標記再寫入 |

面板提供即時預覽（例如 `1 → 2 → 3 → 4 → 5`）。

### 音軌（Click）

- 勾選 **產生節拍器音軌 (WAV)**，於 ExtendScript 內合成 16-bit PCM WAV。
- **音色**：木魚（Woodblock）／電子嗶聲（Beep）／柔和節拍（Soft）；**音量 %** 可調。
- **段落重音**：在段落起始加重音；**細分滴答**：加入每拍細分音。
- **取樣率**：22.05 kHz／44.1 kHz。
- 儲存位置：按 **另存 WAV…** 自選，或按 **自動路徑** 使用專案旁的 `ChronoBeat Clicks` 資料夾（專案未儲存時改用使用者資料夾或暫存資料夾）。
- 產生後會自動匯入專案（放在 `ChronoBeat Audio` 資料夾）並在合成中加入 `ChronoBeat Click Track · …` 音訊圖層，長度對齊指定範圍。
- 寫檔前需在 **編輯 → 偏好設定 → 指令碼與運算式** 勾選「允許指令碼寫入檔案」。

### 格線（Grid）

| 設定 | 說明 |
| --- | --- |
| 格線單位 | 拍點（Beats）／小節（Bars）／細分（Subdivisions） |
| 細分 | 每拍細分數 1–12（選「細分」或啟用細分滴答時可編輯） |
| 對齊影格 | 把格線時間吸附到合成影格；同一影格有兩個事件時優先保留小節重拍 |
| 格線標記 | 圖層標記，格式依單位：小節 `2`、拍點 `2.3`、細分 `2.3.1`（第 2 小節第 3 拍第 1 細分） |
| 關鍵影格 | 在格線圖層寫入 `Position`（拍點位置）、`Anchor Point`、`Beat Position` 滑桿（Linear） |
| 小節與拍數滑桿 | 額外寫入 `Bar Index`、`Beat in Bar` 兩個定格關鍵影格滑桿 |
| 模式 | **錨點對齊小節**（Beatgrid 模式：`Anchor Point` 只在小節標記關鍵影格，`Position` 在每個格線點）／**錨點對齊格線**（兩者都在每個格線點） |
| 重拍定格 | 在小節重拍使用 Hold 關鍵影格（讓重拍位置保持到下一個重拍） |

### 範圍與輸出

- **起**：合成起點／目前時間／工作區起點／自訂秒數。
- **至**：合成結尾／工作區結尾／固定小節數／自訂秒數。
- 輸出勾選：**格線圖層**、**視覺**（可選樣式：時鐘、mozuya、混合、時間軸、軌道、彈跳、鐘擺），以及「音軌」分頁的節拍音軌。
- 按鈕：**套用至目前合成**（新建圖層，單一 Undo 群組，失敗時自動清除已建立的圖層）、**更新選取**（原地更新選取的 ChronoBeat 格線／視覺／音軌圖層）、**重設**（恢復預設值）。
- 限制：格線事件最多 100,000 個、標記最多 5,000 個；超過時會顯示錯誤訊息並請你縮短範圍或減少細分。

---

## 示範與素材

- `demo/ChronoBeat_Demo.aep` — 六個 comp 的示範專案（250×250 與 1080×1080 等多種尺寸、動態 BPM 與排版範例）。
- `demo/Mixed-Meter.mid` — 混合拍號示範：格式 1、480 PPQ、7.4 秒、4 個小節：**3/4（120 BPM）→ 6/8（120）→ 7/8（150）→ 5/4（100）**，共 21 個音符（軌道 2、通道 10、音高 36／42）。用來測試「使用 MIDI 速度與拍號」、變拍格線與 MIDI 對應。
- `presets/` — 5 個 `.ffx` 動畫預設：`01 Clock (clk)`、`02 Sound Sync (mozuya)`、`03 Hybrid Clock x Sync`、`04 Neon Pulse`、`05 Mono Overlay`。
- `previews/` — 輸出畫面：`24-0.png`–`24-6.png` 為七種樣式（7/8 第 4 小節第 5 拍）；`styles.gif` 動畫；`v2-clock.png`、`v2-mozuya.png`、`v2-hybrid.png`；`timeline.png`、`orbit.png`、`bounce.png`、`pendulum.png`；以及 `01`–`06` 的早期視覺預覽。

---

## GPU 加速與算圖

- 原生效果是 **SmartFX** 外掛，在 `PF_Cmd_GLOBAL_SETUP` 宣告 `PF_OutFlag2_SUPPORTS_GPU_RENDER_F32`，使用 `PF_Cmd_SMART_PRE_RENDER`／`PF_Cmd_SMART_RENDER_GPU`。
- 在 `PF_Cmd_GPU_DEVICE_SETUP` 只接受 **CUDA**（`what_gpu = PF_GPU_Framework_CUDA`）：透過 CUDA Driver API（從 `nvcuda.dll` 執行期取得 `cuModuleLoadDataEx`、`cuLaunchKernel` 等）載入內嵌 fatbin、取得 `ChronoBeatRenderKernel`，不需要安裝 CUDA Toolkit。
- fatbin 含 `sm_75 / sm_86 / sm_89 / sm_120` 原生 cubin 與 PTX（CUDA 12 另含 `compute_70`）；`build.cmd` 會依 `nvcc --list-gpu-arch` 自動調整 PTX 目標（CUDA 13 已移除 `compute_70`）。
- 每幀在 PreRender 由 CPU 計算節拍狀態（BPM、變拍、變速積分、Swing、MIDI 對應、樣式參數）並打包為 `RenderParams`；GPU kernel 直接讀寫 After Effects 的 BGRA float world（padded stride、premultiplied alpha），一次 launch 完成，沒有 CPU↔GPU 來回搬移。
- 沒有 CUDA 時（Mercury Software Only、非 NVIDIA 顯卡、遠端桌面…），外掛拒絕 GPU 裝置，AE 自動呼叫 `PF_Cmd_SMART_RENDER`；CPU 與 CUDA 共用同一份 `src/RenderCore.h`（含 `Styles.h`）繪製程式碼，支援 8／16／32-bit 與 Float，輸出與 GPU 逐像素一致。
- 效果已設定 `PF_OutFlag_NON_PARAM_VARY`、`PF_OutFlag_WIDE_TIME_INPUT`、`PF_OutFlag2_AUTOMATIC_WIDE_TIME_INPUT`，靜態圖層上的動態輸出與 `變速積分` 讀取其他時間的 BPM 都會正確重算快取。
- **HotFX 模組（選用）**：`tools/build_hotfx.py` 會把 `ChronoParams.h`、`RenderCore.h`、`Styles.h` 與 `src/HotFX.inl` 組成 `dist/chronobeat_v2.cpp`，可用於 HotFX 的 `write_module`（參數：Style、BPM、Beat Offset、Beats per Bar、Swing、Reverse、Center、Scale、Opacity、Over Source、Readout、Accent、Ink、Backdrop、Audio Pulse、Audio Source、Beat Unit）。HotFX 是獨立的替代算圖環境，安裝程式不會安裝它，面板與原生效果也不需要它。

除錯與測試用環境變數（請在啟動 AE 前設定）：

| 變數 | 作用 |
| --- | --- |
| `CHRONOBEAT_FORCE_CPU=1` | 即使有 CUDA 也拒絕 GPU，用來測試 CPU 路徑與逐像素比對 |
| `CHRONOBEAT_LOG=<檔案路徑>` | 附加外掛事件記錄（GlobalSetup、GPU 握手、錯誤訊息） |

實測（開發機 RTX 5080 16 GB、AE 27.0.1；資料來自 v2.1–v2.4 測試紀錄）：

- 224 組拍號（分子×分母）× 20 次 CPU／CUDA 逐像素比對全部一致；4K 畫面在 RTX 5080 上 CUDA kernel 約 0.35 ms（不含 AE 本身開銷）。
- 原生效果在 AE 2026（26.0x67）與 AE 2027（27.0.1x10）皆成功載入並接受 CUDA。

---

## 建置與驗證

需求：Windows x64、Visual Studio 2022（或更新版）x64 C++ 工具、Adobe After Effects SDK 25.6 以上、CUDA 12.8 以上（`nvcc`）、Node.js、Python 3（打包與 Node 測試）、.NET Framework `csc.exe`（僅編譯安裝程式時需要）。

環境變數：

- `AESDK_ROOT` — 指向 After Effects SDK 的 `Examples` 資料夾（內含 `Headers\`、`Resources\`、`Util\`）。
- `CUDA_NVCC`（選用）— 指向 `nvcc.exe`；否則會依 `CUDA_PATH` 或 `PATH` 尋找。
- `CUDA_RUNTIME_INCLUDE`（選用）— 另外的 CUDA 標頭資料夾（使用獨立的 `cuda_nvcc` 壓縮檔而非完整 Toolkit 時）。

以下指令在 repo 根目錄的 `cmd.exe` 執行：

```bat
build.cmd all          :: 編譯 CUDA fatbin、嵌入、PiPL、編譯並連結 dist\ChronoBeat.aex
build.cmd host-test    :: 用模擬的 AE 回呼（SDK mocks）測試外掛主機介面
build.cmd gpu-test     :: 重建 kernel，逐像素比對 CUDA 與 CPU，並計時 CUDA launch
build.cmd standalone   :: 只建置 standalone CPU 算圖工具（不需 SDK／CUDA）
build.cmd kernel       :: 只編譯並嵌入 CUDA fatbin
build.cmd plugin       :: 只編譯並連結外掛（沿用既有 fatbin）

build\render_test.exe --test                       :: 構圖、時間與拼貼一致性測試
build\render_test.exe --bench                      :: 算圖效能基準
build\render_test.exe clock 600 0.5 128 out.bmp    :: 樣式 像素 秒 BPM 輸出（mozuya／hybrid／timeline／orbit／bounce／pendulum 同理）
node tools\test_midi.js                            :: MIDI 解析與時間表單元測試
python tools\package.py --jsx-only                 :: 把 4 個指令碼合併成 dist\ChronoBeat.jsx
node tools\test_import.js "dist\ChronoBeat.jsx"    :: 在模擬 AE 環境匯入並測試面板
python tools\package.py                            :: 建置 HotFX 模組、安裝程式、win64.zip 與 .sha256
```

- 只跑 `build.cmd standalone` 不需要 Adobe SDK 或 CUDA；`host-test` 需要 SDK 標頭與已建置的 fatbin；`gpu-test` 需要 NVIDIA GPU 與 CUDA Toolkit 的 `cuda.lib`。
- `python tools\package.py --test-installer` 會在暫存資料夾用假負載測試安裝程式的資源與流程。
- `tools/package.py` 會輸出 `ChronoBeat-<版本>-Setup.exe`、**簡易安裝包** `ChronoBeat-<版本>-win64.zip` 與 `.sha256` 檔（目前版本常數為 `2.4.2`）。win64.zip 只含 `Install.bat`、`Plug-ins\ChronoBeat\ChronoBeat.aex`、`Scripts\ScriptUI Panels\ChronoBeat.jsx`、`README.md` 與 `LICENSE`，目錄結構與 AE 的 `Support Files` 相同，解壓縮後可直接覆蓋資料夾或執行 `Install.bat`。
- CI（GitHub Actions `standalone-renderer`）：執行 `package.py --test-installer`、`test_midi.js`、`package.py --jsx-only`、`test_import.js`、`build.cmd standalone`、`render_test.exe --test`，並煙霧渲染時鐘、Sound Sync、Hybrid 與 7/8 拍的時間軸／軌道／彈跳／鐘擺。

---

## 專案結構

```
ChronoBeat/
├─ README.md                     繁體中文（台灣）主文件（本檔）
├─ docs/README.en.md             English
├─ docs/README.ja.md             日本語
├─ LICENSE                       GNU GPL v3.0
├─ build.cmd                     建置腳本（all／plugin／kernel／standalone／host-test／gpu-test）
├─ src/
│   ├─ ChronoBeat.h              效果名稱、版本、參數 ID 與預設值
│   ├─ ChronoBeat.cpp            原生外掛：參數、SmartFX、CUDA 設定／啟動、CPU 回退、多語標籤
│   ├─ ChronoParams.h            主機與 CUDA 共用的 RenderParams 區塊
│   ├─ RenderCore.h              繪製核心：時鐘、mozuya 表盤、讀數、向量字型
│   ├─ Styles.h                  時間軸／軌道／彈跳／鐘擺樣式
│   ├─ HotFX.inl                 HotFX 模組進入點與參數對應
│   └─ gpu/ChronoKernel.cu       CUDA kernel（BGRA ↔ RGBA）
├─ resources/ChronoBeatPiPL.r    PiPL 資源
├─ scripts/
│   ├─ ChronoBeat.jsx            ScriptUI 面板（標籤、MIDI、段落、音軌、格線）
│   ├─ chronobeat_core.jsxinc    節拍計算、格線、段落、套用與更新
│   ├─ midi.jsxinc               SMF 0／1 解析、速度與拍號地圖、音符
│   └─ clicktrack.jsxinc         節拍音軌合成與 WAV 輸出
├─ presets/                      5 個 .ffx 動畫預設
├─ demo/                         ChronoBeat_Demo.aep、Mixed-Meter.mid
├─ previews/                     輸出畫面與 styles.gif
├─ tools/
│   ├─ embed_fatbin.js           fatbin → C++ 標頭
│   ├─ build_hotfx.py            組成 dist/chronobeat_v2.cpp（HotFX 模組）
│   ├─ package.py                面板合併、安裝程式、簡易 win64.zip、.sha256
│   ├─ install.bat               win64.zip 內的簡易安裝批次檔（自動偵測 AE、備份、複製）
│   ├─ render_test.cpp／render_tests.h／render_bench.h／render_presets.h
│   ├─ host_test.cpp／gpu_test.cpp   主機模擬測試、CUDA 對比與計時
│   ├─ test_midi.js／test_import.js  Node 測試
│   └─ installer/Setup.cs、Test.cs、Setup.manifest   Windows 安裝程式（C#／WinForms，未簽章）
└─ .github/workflows/standalone-renderer.yml
```

---

## 版本沿革

| 版本 | 日期 | 重點 |
| --- | --- | --- |
| **2.4.2** | 2026-12-27 | 面板（Beat Grid 與 MIDI）支援繁體中文／日本語／English 切換並記住語言；保留 MIDI 與編輯設定；原生效果不變。 |
| **2.4.1** | 2026-12-27 | 修正原生效果參數與下拉選單文字在非對應語系 AE 的亂碼：改依 AE 介面語言傳遞中文或英文標籤。 |
| **2.4.0** | 2026-12-27 | 依拍號等分的 mozuya 同步表盤（分子可到 32、6/8、7/8 等）、新讀數與配色控制、中文樣式名稱；精簡格線面板、修正變拍與 MIDI 更新；Windows 一鍵安裝程式（Setup.exe）。 |
| **2.3.0** | 2026-12-27 | 面板完整重寫：Beatgrid 工作流程、段落標記（六種格式／模板）、節拍音軌 WAV、範疇與影格對齊、更新選取、ExtendScript 巢狀錯誤修正。 |
| **2.2.0** | 2026-12-27 | 把 Beat Grid 與 MIDI 合併為單一 ScriptUI 面板；七種視覺與格線共用同一份時間表；長 MIDI 自動改用累計拍數對應。 |
| **2.1.0** | 2026-12-27 | 新增 MIDI 匯入（格式 0／1、變速與變拍）、新樣式 Timeline／Orbit／Bounce／Pendulum、HotFX 模組；224 種拍號 CPU／CUDA 比對測試。 |
| **1.0.0** | 2026-12-27 | 首發：把 `clk_cc2023.aep` 與 `mozuya BPM(RE2020)14.x.aep` 合併成 GPU 加速的原生效果（時鐘、mozuya 表盤、混合、動態 BPM、48 個參數、5 個預設、示範專案）。 |

舊版 `v1.0.0` 的完整說明仍保留在 Git 歷史與 GitHub Releases 中。

---

## 疑難排解

**安裝程式被 SmartScreen 阻擋？**
安裝程式未簽章，Windows 可能顯示「已保護您的電腦」。請點「其他資訊 → 仍要執行」，或先核對 Release 頁的 `.sha256` 檔。若公司電腦限制執行，可改用 win64.zip：解壓縮後雙擊 `Install.bat`（需要系統管理員權限），或直接把 `Plug-ins`、`Scripts` 資料夾覆蓋到 AE 的 `Support Files`。

**安裝時說 AE 正在執行／找不到 AE？**
安裝程式要求先完全關閉 After Effects（含 `aerender` 或背景殘留的 `AfterFX.exe`）。若使用自訂安裝目錄，請選擇 `Adobe After Effects 20xx` 資料夾或其 `Support Files`。

**效果控制項找不到 ChronoBeat？**
確認 `ChronoBeat.aex` 位於 `Support Files\Plug-ins\ChronoBeat\`，且 `Plug-ins` 底下沒有第二份同名外掛；重新啟動 AE 後在 **效果 → 產生 → ChronoBeat** 尋找。

**「視窗」選單找不到 ChronoBeat 面板？**
確認 `ChronoBeat.jsx` 位於 `Support Files\Scripts\ScriptUI Panels\`，並在 **編輯 → 偏好設定 → 指令碼與運算式** 允許指令碼載入 ScriptUI 面板；重新啟動 AE 後在「視窗」選單最下方尋找。

**面板沒有作用／按鈕沒反應？**
請先開啟一個合成（面板頂端會顯示合成名稱、長度與 fps）；若合成被關閉，面板會停在「請先開啟合成」。切換語言或按下「重新整理」可重新載入目前合成資訊。

**產生節拍音軌 WAV 失敗？**
ExtendScript 需要寫入檔案的權限（**編輯 → 偏好設定 → 指令碼與運算式 → 允許指令碼寫入檔案**）。若專案尚未儲存，自動路徑會改用使用者資料夾或暫存資料夾；也可按「另存 WAV…」指定位置。

**MIDI 載入失敗或只有部分內容？**
僅支援標準 MIDI 格式 0／1 與 PPQN 時基；格式 2、SMPTE 時基、超過 16 MiB 的檔案不受支援。若只有部分音符，請檢查面板的軌道／通道／音高／最低力度篩選。

**沒有 GPU 加速？**
本外掛的 GPU 路徑只支援 NVIDIA CUDA。請確認 AE 專案設定為 Mercury GPU Acceleration（CUDA）、顯示卡驅動正常；AMD／Intel 顯示卡或 Software Only 會使用 CPU 回退（畫面相同、速度較慢）。可用 `CHRONOBEAT_LOG` 檢查 GPU 握手記錄。

**切換 AE 語言或升級後，運算式壞了？**
v2.4.0 起中文 AE 的原生參數與下拉選項顯示中文，非中文 AE 顯示英文。若你的自訂運算式以顯示名稱（例如 `effect("BPM")("...")`）引用 ChronoBeat 的參數，請改用 match name 或在切換語言後檢查引用。

**舊版 v1 的外觀不一樣了？**
v2.4 的「mozuya 同步表盤」改用依每小節拍數等分的新表盤。若想重現 v1 的固定四象限表盤：樣式選「時鐘」→ 在「mozuya同步表盤」分類勾選「舊版表盤」→ 在「讀數」勾選「舊版表盤讀數」。舊專案的效果與參數編號不變。

---

## 致謝

- [Battle Axe · Beatgrid](https://battleaxe.co/beatgrid) 提供以錨點和位置對齊音樂的工作流程靈感。ChronoBeat 的格線程式自行實作，未附第三方腳本或 KBar 素材。
- [mozuya](https://x.com/mozuya_) 的 `mozuya BPM(RE2020)14.x.aep` 與 `Sound_Sync` 合成提供表盤、節內拍次、小節及累計拍數設計參考；原始專案未隨附。`mozuya` 同步表盤與其讀數設計源自此範本。
- **yama_ko**（[www.yama-ko.net](https://www.yama-ko.net/)）— 2018 年 AEOFF 發表 `clock.aep` 原作，開創了「用時鐘指針顯示節奏」的設計；ChronoBeat 時鐘風格的源頭。
- **Aodaruma**（[Aodaruma/clock.aep_v2](https://github.com/Aodaruma/clock.aep_v2)）— `clock.aep v2`／`clk_cc2023.aep` 的作者，把 yama_ko 的 `clock.aep` 改造得更方便，加入複合拍子・混合拍子、BPM 動畫、變拍子動畫、UI 色彩自訂、Essential Graphics 支援、拍長顯示、以 comp marker 顯示拍數與反推 BPM 等功能，並以 MIT License 釋出；ChronoBeat 的 **Clock Face**（`clk_cc2023.aep`）即以其為藍本。

也感謝每一位使用、測試與提供建議的人。

## 授權

本專案以 **GNU General Public License v3.0（GPL-3.0，或更新版本）** 釋出，完整條文見 [LICENSE](LICENSE)。

你可以自由使用、修改與散布（包含商業用途），但散布衍生作品時必須以相同授權開源、保留著作權聲明並標示變更。

- After Effects 與 Adobe 為 Adobe Inc. 的商標；After Effects SDK 不隨本專案散布，需自行向 Adobe 取得。
- CUDA 為 NVIDIA Corporation 的商標。
