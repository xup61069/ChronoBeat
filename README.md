# ChronoBeat 2.4

[一鍵安裝 Windows x64](https://github.com/xup61069/ChronoBeat/releases/download/v2.4.2/ChronoBeat-2.4.2-Setup.exe) · [所有下載](https://github.com/xup61069/ChronoBeat/releases/latest) · [English](docs/README.en.md)

在 After Effects 用 BPM 或 MIDI 對齊節拍，從同一份時間表產生動畫、格線標記、關鍵影格與節拍音軌。

[日本語](docs/README.ja.md)

## 安裝

1. 儲存專案並關閉 AE。下載上方的 **Setup.exe**，雙擊後允許 Windows 安裝。安裝程式尚未簽章，請確認來源為本專案的 GitHub Releases。
2. 勾選 AE 2026、2027 或兩者，按「安裝」。自訂路徑可選 AE 安裝目錄或 Support Files。舊檔備份在 `%USERPROFILE%\ChronoBeat-Backups`。
3. 開啟 AE。直接加效果請找 **效果 → 產生（Generate）→ ChronoBeat**。建立格線和匯入 MIDI 請開 **視窗 → ChronoBeat**。

手動安裝可下載 win64.zip，將 `dist/ChronoBeat.aex` 放入 AE 的 `Support Files/Plug-ins/ChronoBeat`，將 `dist/ChronoBeat.jsx` 放入 `Support Files/Scripts/ScriptUI Panels`。請只保留一份同名外掛。GitHub 自動產生的 Source code 不含編譯成品。安裝程式不會安裝 HotFX、範例或第三方腳本。

原生效果依 AE 介面語言選擇文字編碼，非中文 AE 以英文顯示，腳本面板右上方可即時切換繁體中文、日本語、English，預設繁中。面板會記住語言，切換時保留 MIDI 與編輯中的設定。

## 選擇樣式

在效果控制項切換「樣式」，切回原樣式仍會保留調整值。新時鐘預設顯示一位小數，可在「讀數」調成 0–4 位。圖中的七種樣式都在 7/8 的第 4 小節第 5 拍。

| 樣式 | 預覽 | 可調項目 |
| --- | --- | --- |
| 時鐘 | <img src="previews/24-0.png" width="180" alt="時鐘"> | 刻度、脈衝環、長短針、拖尾 |
| mozuya 同步表盤 | <img src="previews/24-1.png" width="180" alt="mozuya 同步表盤"> | 表盤半徑、外框、扇形、表針及四種循環拍色 |
| 混合 | <img src="previews/24-2.png" width="180" alt="混合"> | 時鐘與 mozuya 表盤各自調整 |
| 時間軸 | <img src="previews/24-3.png" width="180" alt="時間軸"> | 軌道高度、游標寬度 |
| 軌道 | <img src="previews/24-4.png" width="180" alt="軌道"> | 拍點半徑、衛星半徑 |
| 彈跳 | <img src="previews/24-5.png" width="180" alt="彈跳"> | 彈跳高度、球體半徑 |
| 鐘擺 | <img src="previews/24-6.png" width="180" alt="鐘擺"> | 擺幅角度、砝碼位置 |

**mozuya** 的中央數字是節內第幾拍，上方顯示小節進度和拍號，下方的 bar 是第幾小節，Σ 是累計拍數。三個計數都從 1 開始。扇形每拍重新起算，依分子等分一圈，四種顏色依序重複。時鐘的大數字顯示本小節已過拍數，從 0 開始，下方則列出小節、累計拍數與 BPM。

## 做一條節拍格線

- 「節拍」輸入 BPM 與拍號，也能連點或從標記測速。下方選範圍、格線圖層和視覺，按「套用至目前合成」。改動既有圖層可先選取它，再按「更新選取」。
- 「格線」設定標記、關鍵影格、每拍細分與影格對齊。標記如 `2` 是第 2 小節，`2.3` 是第 2 小節第 3 拍，`2.3.1` 再指定第 1 個細分。Beatgrid 模式以錨點標小節、位置標拍點。
- 「MIDI」載入標準格式 0 或 1，使用「使用 MIDI 速度與拍號」跟隨變速和變拍。可依軌道、通道、音高篩選音符，標記例如 `♪C4`。可用 [Mixed-Meter.mid](demo/Mixed-Meter.mid) 試跑。格式 2 與 SMPTE 時基不支援。
- 「段落」可設定每隔幾小節放一次段落標記。「音軌」可輸出 WAV 節拍聲。寫檔時請先在 AE 偏好設定允許指令碼寫入檔案。

## 拍號與換拍

分子 1–32，分母 1、2、4、8、16、32、64。BPM 以四分音符為基準，每拍秒數為 `240 / (BPM × 分母)`。120 BPM 時，3/4 與 6/8 都是每小節 1.5 秒，前者分三拍，後者分六拍。6/8 採八分音符計數。7/8 每小節 1.75 秒。

手動變拍時，將「每小節拍數」和「拍號分母」設為定格關鍵影格。換拍點開新小節，未走完的小節也計一次。手動調速動畫請開「變速積分」。MIDI 由面板自動寫入速度、拍號及累計拍數。舊版參數編號與效果識別碼保留，既有專案的讀數與非四拍扇形外觀會更新。使用英文參數名稱的自訂運算式請檢查引用。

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

## 致謝

- [Battle Axe · Beatgrid](https://battleaxe.co/beatgrid) 提供以錨點和位置對齊音樂的工作流程靈感。ChronoBeat 的格線程式自行實作，未附第三方腳本或 KBar 素材。
- [mozuya](https://x.com/mozuya_) 的 mozuya BPM(RE2020)14.x.aep 與 Sound_Sync 合成提供表盤、節內拍次、小節及累計拍數設計參考。原始專案未隨附。
- **yama_ko**（[www.yama-ko.net](https://www.yama-ko.net/)）— 2018 年 AEOFF 發表 `clock.aep` 原作，開創了「用時鐘指針顯示節奏」的設計；ChronoBeat 時鐘風格的源頭。
- **Aodaruma**（[Aodaruma/clock.aep_v2](https://github.com/Aodaruma/clock.aep_v2)）— `clock.aep v2`／`clk_cc2023.aep` 的作者，把 yama_ko 的 `clock.aep` 改造得更方便，加入複合拍子・混合拍子、BPM 動畫、變拍子動畫、UI 色彩自訂、Essential Graphics 支援、拍長顯示、以 comp marker 顯示拍數與反推 BPM 等功能，並以 MIT License 釋出；ChronoBeat 的 **Clock Face**（`clk_cc2023.aep`）即以其為藍本。

也感謝每一位使用、測試與提供建議的人。

## 授權

本專案以 **GNU General Public License v3.0（GPL-3.0，或更新版本）** 釋出，完整條文見 [LICENSE](LICENSE)。

你可以自由使用、修改與散布（包含商業用途），但散布衍生作品時必須以相同授權開源、保留著作權聲明並標示變更。

- After Effects 與 Adobe 為 Adobe Inc. 的商標；After Effects SDK 不隨本專案散布，需自行向 Adobe 取得。
- CUDA 為 NVIDIA Corporation 的商標。
