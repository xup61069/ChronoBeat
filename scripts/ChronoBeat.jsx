// SPDX-License-Identifier: GPL-3.0-or-later
// Dockable After Effects panel: Beat Grid (Beatgrid workflow + phrase markers),
// clicktrack WAV generator, MIDI SMF 0/1 import, BPM detection and ChronoBeat visuals.
(function (thisObj) {
    var SETTINGS_SECTION = "ChronoBeatPanel";
    var midi = null, midiName = "", tapTimes = [], customClickPath = "";
    var panel = null;

    function setting(key, fallback) {
        try {
            if (typeof app !== "undefined" && app.settings && app.settings.haveSetting(SETTINGS_SECTION, key)) {
                return app.settings.getSetting(SETTINGS_SECTION, key);
            }
        } catch (ignore) {}
        return fallback;
    }

    function remember(key, value) {
        try {
            if (typeof app !== "undefined" && app.settings) {
                app.settings.saveSetting(SETTINGS_SECTION, key, String(value));
            }
        } catch (ignore) {}
    }

    var languageCodes = ["zh-TW", "ja", "en"];
    var language = setting("language", "zh-TW");
    var locale = 0;
    if (language === "ja") locale = 1;
    if (language === "en") locale = 2;

    function cbText(zh, ja, en) {
        if (locale === 1) return ja;
        return locale === 2 ? en : zh;
    }

    // Recreate localized lists and controls while keeping the parsed MIDI and edits.
    function render(host, saved) {
#include "midi.jsxinc"
#include "clicktrack.jsxinc"
#include "chronobeat_core.jsxinc"

    var TITLE = cbText("ChronoBeat · 節拍格線與 MIDI", "ChronoBeat · ビートグリッドと MIDI", "ChronoBeat · Beat Grid & MIDI");
    var STYLES = [cbText("時鐘", "時計", "Clock"), "mozuya", cbText("混合", "ハイブリッド", "Hybrid"), cbText("時間軸", "タイムライン", "Timeline"), cbText("軌道", "軌道", "Orbit"), cbText("彈跳", "バウンド", "Bounce"), cbText("鐘擺", "振り子", "Pendulum")];
    var DENOMS = ["1", "2", "4", "8", "16", "32", "64"];
    var DENOM_VALUES = [1, 2, 4, 8, 16, 32, 64];
    var GRID_UNITS = ["Beats", "Bars", "Subdivisions"];
    var GRID_UNIT_LABELS = [cbText("拍點", "拍", "Beats"), cbText("小節", "小節", "Bars"), cbText("細分", "分割", "Split")];
    var START_MODES = [cbText("合成起點", "コンポ頭", "Comp start"), cbText("目前時間", "現在時間", "Now"), cbText("工作區起點", "作業開始", "Area start"), cbText("自訂秒數", "秒指定", "Seconds")];
    var END_MODES = [cbText("合成結尾", "コンポ末尾", "Comp end"), cbText("工作區結尾", "作業終了", "Area end"), cbText("固定小節數", "小節数", "Bar count"), cbText("自訂秒數", "秒指定", "Seconds")];
    var PHRASE_STYLE_KEYS = ["seq", "bar", "seq_bar", "seq_meter", "range", "custom"];
    var PHRASE_STYLE_LABELS = [
        cbText("遞進編號 (1, 2, 3, 4, 5)", "連番 (1, 2, 3, 4, 5)", "Sequence (1, 2, 3, 4, 5)"),
        cbText("小節編號 (1, 5, 9, 13)", "小節番号 (1, 5, 9, 13)", "Bar (1, 5, 9, 13)"),
        cbText("編號與小節 (1 · 1)", "連番と小節 (1 · 1)", "Sequence + bar (1 · 1)"),
        cbText("遞進 · 拍號 (1 · 4/4)", "連番と拍子 (1 · 4/4)", "Sequence + meter (1 · 4/4)"),
        cbText("小節範圍 (1-4, 5-8)", "小節範囲 (1-4, 5-8)", "Bar range (1-4, 5-8)"),
        cbText("自訂模板 ({p}/{b}/{end}/{m})", "カスタム ({p}/{b}/{end}/{m})", "Custom format")
    ];
    var PHRASE_TARGET_KEYS = ["comp", "layer", "both", "none"];
    var PHRASE_TARGET_LABELS = [cbText("合成時間軸", "コンポ", "Comp"), cbText("格線圖層", "グリッド", "Grid layer"), cbText("兩者皆加", "両方", "Both"), cbText("不加入", "なし", "None")];
    var CLICK_PRESET_LABELS = [cbText("木魚", "ウッドブロック", "Woodblock"), cbText("電子嗶聲", "電子音", "Beep"), cbText("柔和節拍", "ソフト", "Soft")];
    var CLICK_RATE_VALUES = [22050, 44100];
    var KEY_MODE_KEYS = ["beatgrid", "aligned"];
    var KEY_MODE_LABELS = [cbText("錨點對齊小節", "アンカーを小節に", "Anchor to bars"), cbText("錨點對齊格線", "アンカーを拍線に", "Anchor to grid")];

    function savedIndex(key, fallback, maxLen) {
        var n = Math.floor(Number(setting(key, String(fallback))));
        if (!isFinite(n) || n < 0 || n >= maxLen) return fallback;
        return n;
    }

    function trim(text) {
        return String(text === undefined || text === null ? "" : text).replace(/^\s+|\s+$/g, "");
    }

    function readMidi(file) {
        if (file.length > 16 * 1024 * 1024) throw new Error(cbText("檔案超過 16 MiB，請先匯出需要的音軌。", "16 MiB を超えています。必要なトラックだけを書き出してください。", "File exceeds 16 MiB. Export only the tracks you need."));
        file.encoding = "BINARY";
        if (!file.open("r")) throw new Error(cbText("無法開啟檔案。", "ファイルを開けません。", "Cannot open file. ") + (file.error || ""));
        var data;
        try {
            file.seek(0);
            data = file.read();
            if (file.error || data.length !== file.length) throw new Error(cbText("無法完整讀取 MIDI 檔案。", "MIDI ファイルを読み込めません。", "Could not read the full MIDI file. ") + (file.error || ""));
        } finally {
            file.close();
        }
        return ChronoMidi.parse(data);
    }

    function activeComp() {
        return (typeof app !== "undefined" && app.project && app.project.activeItem instanceof CompItem)
            ? app.project.activeItem : null;
    }

    function widthOf(control, width) {
        try { control.preferredSize.width = width; } catch (ignore) {}
        return control;
    }

    function labelWidth(control, width) {
        try { control.preferredSize.width = width; } catch (ignore) {}
        return control;
    }

    function rowOf(parent, spacing) {
        var g = parent.add("group");
        g.orientation = "row";
        g.alignChildren = ["left", "center"];
        g.spacing = spacing === undefined ? 5 : spacing;
        return g;
    }

    function colorLabels() {
        var out = [], opts = ChronoBeatCore.LABEL_COLOR_OPTIONS;
        for (var i = 0; i < opts.length; i++) out.push(opts[i].name);
        return out;
    }

    function colorValueAt(idx) {
        var opts = ChronoBeatCore.LABEL_COLOR_OPTIONS;
        return (idx >= 0 && idx < opts.length) ? opts[idx].value : 0;
    }

    function savedColorIndex() {
        var raw = Number(setting("phraseColor", "14"));
        var opts = ChronoBeatCore.LABEL_COLOR_OPTIONS;
        for (var i = 0; i < opts.length; i++) if (opts[i].value === raw) return i;
        return 1; // Default: Cyan (14)
    }

    function denomIndexOf(value) {
        var n = Number(value);
        for (var i = 0; i < DENOM_VALUES.length; i++) if (DENOM_VALUES[i] === n) return i;
        return 2; // 1/4
    }

    function selectedFilter(menu) {
        if (!menu || !menu.selection || menu.selection.index === 0) return -1;
        var m = String(menu.selection.text).match(/^\d+/);
        return m ? Number(m[0]) : -1;
    }

    function keyboardStep() {
        try {
            if (typeof ScriptUI !== "undefined" && ScriptUI.environment && ScriptUI.environment.keyboardState) {
                var kb = ScriptUI.environment.keyboardState;
                if (kb.shiftKey) return 10;
                if (kb.altKey) return 0.1;
            }
        } catch (ignore) {}
        return 1;
    }

    function setBpmField(bpmCtrl, value) {
        var v = Math.max(1, Math.min(1000, Number(value)));
        if (!isFinite(v)) v = 120;
        bpmCtrl.text = String(Math.round(v * 100) / 100);
    }

    function collectMarkerTimesFromComp(comp) {
        var mp = null, sourceName = cbText("合成標記", "コンポマーカー", "Comp markers"), i, times = [];
        if (comp.selectedLayers && comp.selectedLayers.length) {
            var layer = comp.selectedLayers[0];
            try {
                var lm = layer.property("ADBE Marker");
                if (lm && lm.numKeys >= 2) {
                    mp = lm;
                    sourceName = layer.name;
                }
            } catch (ignore) {}
        }
        if (!mp && comp.markerProperty && comp.markerProperty.numKeys >= 2) {
            mp = comp.markerProperty;
            sourceName = cbText("合成標記", "コンポマーカー", "Comp markers");
        }
        if (!mp) throw new Error(cbText("請在選取圖層或合成上至少加入 2 個標記再測速。", "選択レイヤーかコンポにマーカーを2つ以上追加してください。", "Add at least two markers to the selected layer or comp."));
        for (i = 1; i <= mp.numKeys; i++) {
            times.push(mp.keyTime(i));
        }
        return {times: times, sourceName: sourceName};
    }

    function buildPanel(host) {
        var docked = typeof Panel !== "undefined" && host instanceof Panel;
        var w = (docked || saved) ? host : new Window("palette", TITLE, undefined, {resizeable: true});
        panel = w;
        if (saved && !docked) w.text = TITLE;
        w.alignChildren = ["fill", "top"];
        w.margins = 10;
        w.spacing = 6;

        // ---- Header ----
        var head = rowOf(w, 6);
        head.alignChildren = ["fill", "center"];
        var compLabel = head.add("statictext", undefined, cbText("目前合成：請先開啟合成", "コンポを開いてください", "Open a comp"));
        compLabel.alignment = ["fill", "center"];
        var refreshBtn = widthOf(head.add("button", undefined, cbText("重新整理", "更新", "Refresh")), 70);

        var languageMenu = widthOf(head.add("dropdownlist", undefined, ["繁體中文", "日本語", "English"]), 98);
        languageMenu.selection = locale;

        // ---- Main Tabs ----
        var tabs = w.add("tabbedpanel");
        tabs.alignChildren = ["fill", "top"];

        // Tab 1: Manual Tempo & Beatgrid controls
        var manualTab = tabs.add("tab", undefined, cbText("節拍", "テンポ", "Tempo"));
        manualTab.alignChildren = ["fill", "top"];
        manualTab.margins = 8;
        manualTab.spacing = 6;

        var bpmRow = rowOf(manualTab, 4);
        bpmRow.add("statictext", undefined, "BPM");
        var bpmInput = widthOf(bpmRow.add("edittext", undefined, setting("bpm", "120")), 60);
        var bpmMinus = widthOf(bpmRow.add("button", undefined, "−"), 28);
        var bpmPlus = widthOf(bpmRow.add("button", undefined, "+"), 28);
        var bpmHalf = widthOf(bpmRow.add("button", undefined, "÷2"), 34);
        var bpmDouble = widthOf(bpmRow.add("button", undefined, "×2"), 34);
        try {
            bpmMinus.helpTip = "BPM -1（Shift -10，Alt -0.1）";
            bpmPlus.helpTip = "BPM +1（Shift +10，Alt +0.1）";
            bpmHalf.helpTip = cbText("速度減半", "テンポを半分に", "Half tempo");
            bpmDouble.helpTip = cbText("速度加倍", "テンポを倍に", "Double tempo");
        } catch (ignoreTip) {}

        var tapRow = rowOf(manualTab, 5);
        var tapBtn = widthOf(tapRow.add("button", undefined, cbText("連點測速", "タップ計測", "Tap tempo")), 84);
        var detectBtn = widthOf(tapRow.add("button", undefined, cbText("從標記測速", "マーカー計測", "From markers")), 88);
        tapBtn.helpTip = detectBtn.helpTip = cbText("以拍號分母為一拍，換算成四分音符 BPM。", "分母の音符を1拍とし、四分音符基準のBPMに換算します。", "Tap the meter unit. BPM is measured in quarter notes.");
        var tapHint = tapRow.add("statictext", undefined, cbText("每拍點一下", "拍ごとにタップ", "Tap each beat"));
        tapHint.alignment = ["fill", "center"];

        var meterRow = rowOf(manualTab, 5);
        meterRow.add("statictext", undefined, cbText("拍號", "拍子", "Meter"));
        var numerator = widthOf(meterRow.add("edittext", undefined, setting("numerator", "4")), 38);
        meterRow.add("statictext", undefined, "/");
        var denominator = widthOf(meterRow.add("dropdownlist", undefined, DENOMS), 56);
        denominator.selection = denomIndexOf(setting("denominator", "4"));
        meterRow.add("statictext", undefined, cbText("搖擺 %", "スイング %", "Swing %"));
        var swing = widthOf(meterRow.add("edittext", undefined, setting("swing", "50")), 42);

        var metricsLabel = manualTab.add("statictext", undefined, " ", {multiline: true});
        metricsLabel.characters = 36;
        try { metricsLabel.preferredSize.height = 30; } catch (ignoreH) {}

        // Tab 2: MIDI Import
        var midiTab = tabs.add("tab", undefined, "MIDI");
        midiTab.alignChildren = ["fill", "top"];
        midiTab.margins = 8;
        midiTab.spacing = 6;

        var midiFileRow = rowOf(midiTab, 5);
        var loadMidiBtn = widthOf(midiFileRow.add("button", undefined, cbText("載入 MIDI…", "MIDI 読込…", "Load MIDI…")), 86);
        var clearMidiBtn = widthOf(midiFileRow.add("button", undefined, cbText("清除", "解除", "Clear")), 46);
        var midiFileLabel = midiFileRow.add("statictext", undefined, cbText("尚未載入", "未読込", "No file"));
        midiFileLabel.alignment = ["fill", "center"];

        var midiSummary = midiTab.add("statictext", undefined, cbText("選擇標準 MIDI（格式 0／1）以讀取變速與變拍曲線。", "標準 MIDI（形式0/1）からテンポと拍子の変化を読み込みます。", "Load a type 0/1 MIDI file to import tempo and meter changes."), {multiline: true});
        midiSummary.characters = 36;
        try { midiSummary.preferredSize.height = 38; } catch (ignoreMH) {}

        var noteToggleRow = rowOf(midiTab, 6);
        var noteMarkers = noteToggleRow.add("checkbox", undefined, cbText("加入音符起點標記", "音符の開始にマーカー", "Mark note starts"));
        noteMarkers.value = false;
        noteToggleRow.add("statictext", undefined, cbText("最低力度", "最小強度", "Min velocity"));
        var minVelocity = widthOf(noteToggleRow.add("edittext", undefined, setting("minVelocity", "0")), 38);

        var filters = rowOf(midiTab, 4);
        filters.enabled = false;
        filters.add("statictext", undefined, cbText("軌", "トラック", "Track"));
        var trackMenu = widthOf(filters.add("dropdownlist", undefined, [cbText("全部", "すべて", "All")]), 60);
        trackMenu.selection = 0;
        filters.add("statictext", undefined, cbText("通道", "Ch", "Ch"));
        var channelMenu = widthOf(filters.add("dropdownlist", undefined, [cbText("全部", "すべて", "All")]), 60);
        channelMenu.selection = 0;
        filters.add("statictext", undefined, cbText("音高", "音高", "Pitch"));
        var pitchMenu = widthOf(filters.add("dropdownlist", undefined, [cbText("全部", "すべて", "All")]), 84);
        pitchMenu.selection = 0;

        // Tab 3: Phrase Markers (every N bars, 1 2 3 4 5...)
        var markerTab = tabs.add("tab", undefined, cbText("段落", "区間", "Phrase"));
        markerTab.alignChildren = ["fill", "top"];
        markerTab.margins = 8;
        markerTab.spacing = 5;

        var phraseTop = rowOf(markerTab, 5);
        var phraseEnabled = phraseTop.add("checkbox", undefined, cbText("每", "間隔", "Every"));
        phraseEnabled.value = setting("phraseEnabled", "1") === "1";
        var phraseInterval = widthOf(phraseTop.add("edittext", undefined, setting("phraseInterval", "4")), 36);
        phraseTop.add("statictext", undefined, cbText("小節加標記", "小節ごと", "bars"));
        var pBtn2 = widthOf(phraseTop.add("button", undefined, "2"), 26);
        var pBtn4 = widthOf(phraseTop.add("button", undefined, "4"), 26);
        var pBtn8 = widthOf(phraseTop.add("button", undefined, "8"), 26);
        var pBtn16 = widthOf(phraseTop.add("button", undefined, "16"), 30);

        var phraseRangeRow = rowOf(markerTab, 6);
        phraseRangeRow.add("statictext", undefined, cbText("起算小節", "開始小節", "First bar"));
        var phraseStartBar = widthOf(phraseRangeRow.add("edittext", undefined, setting("phraseStartBar", "1")), 38);
        phraseRangeRow.add("statictext", undefined, cbText("起始編號", "開始番号", "Start no."));
        var phraseStartIndex = widthOf(phraseRangeRow.add("edittext", undefined, setting("phraseStartIndex", "1")), 38);
        var phraseExtend = phraseRangeRow.add("checkbox", undefined, cbText("延伸至下一段", "次まで延長", "Extend"));
        phraseExtend.value = setting("phraseExtend", "1") === "1";

        var phraseStyleRow = rowOf(markerTab, 5);
        phraseStyleRow.add("statictext", undefined, cbText("格式", "形式", "Format"));
        var phraseStyle = widthOf(phraseStyleRow.add("dropdownlist", undefined, PHRASE_STYLE_LABELS), 175);
        phraseStyle.selection = savedIndex("phraseStyleIdx", 0, PHRASE_STYLE_LABELS.length);

        var phraseCustomRow = rowOf(markerTab, 5);
        var phraseTextLabel = labelWidth(phraseCustomRow.add("statictext", undefined, cbText("前綴", "接頭辞", "Prefix")), 42);
        var phrasePrefix = widthOf(phraseCustomRow.add("edittext", undefined, setting("phrasePrefix", "")), 90);
        var phraseTemplate = widthOf(phraseCustomRow.add("edittext", undefined, setting("phraseTemplate", "{p}")), 120);
        try {
            phrasePrefix.helpTip = cbText("加在標記文字前方（留空即為純 1、2、3、4、5）", "マーカーの先頭に付ける文字。空欄で番号のみ。", "Text before each marker. Leave empty for numbers only.");
            phraseTemplate.helpTip = cbText("自訂模板可用：{p} 段落號、{b} 小節、{end} 結束小節、{m} 拍號、{bpm} 速度、{total} 總段數", "{p} 区間番号、{b} 小節、{end} 終了小節、{m} 拍子、{bpm} テンポ、{total} 区間数", "{p} phrase, {b} bar, {end} last bar, {m} meter, {bpm} tempo, {total} phrase count");
        } catch (ignorePTip) {}

        var phraseTargetRow = rowOf(markerTab, 5);
        phraseTargetRow.add("statictext", undefined, cbText("寫入", "対象", "Target"));
        var phraseTarget = widthOf(phraseTargetRow.add("dropdownlist", undefined, PHRASE_TARGET_LABELS), 96);
        phraseTarget.selection = savedIndex("phraseTargetIdx", 0, PHRASE_TARGET_LABELS.length);
        phraseTargetRow.add("statictext", undefined, cbText("顏色", "色", "Color"));
        var phraseColor = widthOf(phraseTargetRow.add("dropdownlist", undefined, colorLabels()), 108);
        phraseColor.selection = savedColorIndex();

        var phraseMiscRow = rowOf(markerTab, 6);
        var replaceCompMarkers = phraseMiscRow.add("checkbox", undefined, cbText("覆蓋範圍內既有合成標記", "範囲内のコンポマーカーを上書き", "Replace comp markers in range"));
        replaceCompMarkers.value = setting("replaceCompMarkers", "0") === "1";

        var phrasePreview = markerTab.add("statictext", undefined, cbText("預覽：1  →  2  →  3  →  4  →  5", "例：1 → 2 → 3 → 4 → 5", "Preview: 1 → 2 → 3 → 4 → 5"));
        phrasePreview.characters = 36;

        // Tab 4: Clicktrack WAV generator
        var clickTab = tabs.add("tab", undefined, cbText("音軌", "音声", "Click"));
        clickTab.alignChildren = ["fill", "top"];
        clickTab.margins = 8;
        clickTab.spacing = 6;

        var clickTop = rowOf(clickTab, 8);
        var createClick = clickTop.add("checkbox", undefined, cbText("產生節拍器音軌 (WAV)", "クリック音源を作成 (WAV)", "Generate click track (WAV)"));
        createClick.value = setting("createClick", "0") === "1";

        var clickToneRow = rowOf(clickTab, 5);
        clickToneRow.add("statictext", undefined, cbText("音色", "音色", "Tone"));
        var clickPreset = widthOf(clickToneRow.add("dropdownlist", undefined, CLICK_PRESET_LABELS), 128);
        clickPreset.selection = savedIndex("clickPresetIdx", 0, CLICK_PRESET_LABELS.length);
        clickToneRow.add("statictext", undefined, cbText("音量%", "音量%", "Level %"));
        var clickVolume = widthOf(clickToneRow.add("edittext", undefined, setting("clickVolume", "70")), 40);

        var clickOptRow = rowOf(clickTab, 8);
        var clickPhraseAccent = clickOptRow.add("checkbox", undefined, cbText("段落重音", "区間強調", "Accent"));
        clickPhraseAccent.value = setting("clickPhraseAccent", "1") === "1";
        var clickSubTicks = clickOptRow.add("checkbox", undefined, cbText("細分滴答", "細分音", "Sub-clicks"));
        clickSubTicks.value = setting("clickSubTicks", "0") === "1";
        var clickRate = widthOf(clickOptRow.add("dropdownlist", undefined, ["22.05k", "44.1k"]), 68);
        clickRate.selection = savedIndex("clickRateIdx", 0, 2);

        var clickPathRow = rowOf(clickTab, 5);
        var chooseClickPathBtn = widthOf(clickPathRow.add("button", undefined, cbText("另存 WAV…", "WAV 保存…", "Save WAV…")), 82);
        var autoClickPathBtn = widthOf(clickPathRow.add("button", undefined, cbText("自動路徑", "自動", "Auto")), 68);
        var clickPathLabel = clickPathRow.add("statictext", undefined, cbText("自動（專案旁資料夾）", "自動（プロジェクトと同じ場所）", "Auto (next to project)"));
        clickPathLabel.alignment = ["fill", "center"];

        // The time source is independent of the open settings tab.
        var useMidi = w.add("checkbox", undefined, cbText("使用 MIDI 速度與拍號", "MIDI のテンポと拍子を使用", "Use MIDI tempo and meter"));
        useMidi.alignment = ["fill", "center"];
        useMidi.enabled = useMidi.value = false;

        // ---- Shared Range, Grid & Outputs ----
        var rangePanel = w.add("panel", undefined, cbText("範圍與輸出", "範囲と出力", "Range and output"));
        rangePanel.alignChildren = ["fill", "top"];
        rangePanel.margins = 8;
        rangePanel.spacing = 5;

        var rangeRow = rowOf(rangePanel, 4);
        rangeRow.add("statictext", undefined, cbText("起", "開始", "In"));
        var startMenu = widthOf(rangeRow.add("dropdownlist", undefined, START_MODES), 86);
        startMenu.selection = savedIndex("startMode", 0, START_MODES.length);
        var startCustom = widthOf(rangeRow.add("edittext", undefined, setting("startCustom", "0")), 42);
        rangeRow.add("statictext", undefined, cbText("至", "終了", "Out"));
        var endMenu = widthOf(rangeRow.add("dropdownlist", undefined, END_MODES), 86);
        endMenu.selection = savedIndex("endMode", 0, END_MODES.length);
        var endCustom = widthOf(rangeRow.add("edittext", undefined, setting("endCustom", "16")), 42);

        var gridTab = tabs.add("tab", undefined, cbText("格線", "グリッド", "Grid"));
        gridTab.alignChildren = ["fill", "top"];
        gridTab.margins = 8;
        gridTab.spacing = 6;
        var gridRow = rowOf(gridTab, 5);
        gridRow.add("statictext", undefined, cbText("格線", "グリッド", "Grid"));
        var gridUnit = widthOf(gridRow.add("dropdownlist", undefined, GRID_UNIT_LABELS), 76);
        gridUnit.selection = savedIndex("unit", 0, GRID_UNITS.length);
        gridRow.add("statictext", undefined, cbText("細分", "分割", "Split"));
        var subdivisions = widthOf(gridRow.add("edittext", undefined, setting("subdivisions", "2")), 34);
        var snapFrames = gridRow.add("checkbox", undefined, cbText("對齊影格", "フレームに合わせる", "Snap to frames"));
        snapFrames.value = setting("snapFrames", "0") === "1";

        var visualRow = rowOf(rangePanel, 6);
        var guideRow = rowOf(gridTab, 8);
        var makeGuide = visualRow.add("checkbox", undefined, cbText("格線圖層", "グリッド", "Grid layer"));
        makeGuide.value = setting("makeGuide", "1") === "1";
        var makeMarkers = guideRow.add("checkbox", undefined, cbText("格線標記", "拍線マーカー", "Markers"));
        makeMarkers.value = setting("makeMarkers", "1") === "1";
        var makeKeys = guideRow.add("checkbox", undefined, cbText("關鍵影格", "キー", "Keys"));
        makeKeys.value = setting("makeKeys", "1") === "1";
        var extraSliders = guideRow.add("checkbox", undefined, cbText("小節與拍數滑桿", "小節と拍のスライダー", "Bar & beat sliders"));
        extraSliders.value = setting("extraSliders", "0") === "1";

        var keyRow = rowOf(gridTab, 5);
        keyRow.add("statictext", undefined, cbText("模式", "モード", "Mode"));
        var keyMode = widthOf(keyRow.add("dropdownlist", undefined, KEY_MODE_LABELS), 138);
        keyMode.selection = savedIndex("keyModeIdx", 0, KEY_MODE_LABELS.length);
        var holdDownbeats = keyRow.add("checkbox", undefined, cbText("重拍定格", "強拍をホールド", "Hold downbeats"));
        holdDownbeats.value = setting("holdDownbeats", "1") === "1";

        var makeVisual = visualRow.add("checkbox", undefined, cbText("視覺", "表示", "Visual"));
        makeVisual.value = setting("makeVisual", "1") === "1";
        var styleMenu = widthOf(visualRow.add("dropdownlist", undefined, STYLES), 116);
        styleMenu.selection = savedIndex("style", 3, STYLES.length);

        var markerHint = gridTab.add("statictext", undefined,
            cbText("標記格式：小節.拍.細分  （例 2.3.1）", "マーカー：小節.拍.分割 (2.3.1)", "Marker: bar.beat.split (2.3.1)"));
        try { tabs.selection = manualTab; } catch (ignoreTabs) {}

        // ---- Action Row & Status ----
        var actions = rowOf(w, 6);
        actions.alignChildren = ["fill", "center"];
        var applyButton = actions.add("button", undefined, cbText("套用至目前合成", "コンポに適用", "Apply to comp"), {name: "ok"});
        applyButton.alignment = ["fill", "center"];
        var updateButton = widthOf(actions.add("button", undefined, cbText("更新選取", "選択を更新", "Update")), 76);
        var clearButton = widthOf(actions.add("button", undefined, cbText("重設", "リセット", "Reset")), 56);

        var status = w.add("statictext", undefined, " ", {multiline: true});
        status.characters = 38;
        status.preferredSize.height = 45;

        var controls = {
            languageMenu: languageMenu, compLabel: compLabel, refresh: refreshBtn, tabs: tabs, manualTab: manualTab,
            midiTab: midiTab, markerTab: markerTab, clickTab: clickTab, gridTab: gridTab, useMidi: useMidi,
            bpm: bpmInput, bpmMinus: bpmMinus, bpmPlus: bpmPlus, bpmHalf: bpmHalf, bpmDouble: bpmDouble,
            tap: tapBtn, detectBtn: detectBtn, tapHint: tapHint,
            numerator: numerator, denominator: denominator, swing: swing, metricsLabel: metricsLabel,
            loadMidi: loadMidiBtn, clearMidi: clearMidiBtn, midiFileLabel: midiFileLabel, midiSummary: midiSummary,
            noteMarkers: noteMarkers, minVelocity: minVelocity, filters: filters,
            trackMenu: trackMenu, channelMenu: channelMenu, pitchMenu: pitchMenu,
            phraseEnabled: phraseEnabled, phraseInterval: phraseInterval,
            pBtn2: pBtn2, pBtn4: pBtn4, pBtn8: pBtn8, pBtn16: pBtn16,
            phraseStartBar: phraseStartBar, phraseStartIndex: phraseStartIndex,
            phraseExtend: phraseExtend, phraseStyle: phraseStyle,
            phrasePrefix: phrasePrefix, phraseTemplate: phraseTemplate,
            phraseTarget: phraseTarget, phraseColor: phraseColor,
            replaceCompMarkers: replaceCompMarkers, phrasePreview: phrasePreview,
            createClick: createClick, clickPreset: clickPreset, clickVolume: clickVolume,
            clickPhraseAccent: clickPhraseAccent, clickSubTicks: clickSubTicks, clickRate: clickRate,
            chooseClickPathBtn: chooseClickPathBtn, autoClickPathBtn: autoClickPathBtn, clickPathLabel: clickPathLabel,
            startMenu: startMenu, startCustom: startCustom, endMenu: endMenu, endCustom: endCustom,
            gridUnit: gridUnit, subdivisions: subdivisions, snapFrames: snapFrames,
            makeGuide: makeGuide, makeMarkers: makeMarkers, makeKeys: makeKeys, extraSliders: extraSliders,
            keyMode: keyMode, holdDownbeats: holdDownbeats,
            makeVisual: makeVisual, styleMenu: styleMenu,
            applyButton: applyButton, updateButton: updateButton, clearButton: clearButton,
            status: status
        };

        function setStatus(text) { status.text = text; status.helpTip = text; }

        function currentBpmValue() {
            var n = Number(trim(bpmInput.text));
            return isFinite(n) && n >= 1 && n <= 1000 ? n : 120;
        }

        function currentNumeratorValue() {
            var n = Math.floor(Number(trim(numerator.text)));
            return isFinite(n) && n >= 1 && n <= 32 ? n : 4;
        }

        function currentDenominatorValue() {
            var idx = denominator.selection ? denominator.selection.index : 2;
            return DENOM_VALUES[idx] || 4;
        }

        function currentPhraseInterval() {
            var n = Math.floor(Number(trim(phraseInterval.text)));
            return isFinite(n) && n >= 1 && n <= 64 ? n : 4;
        }

        function readPhraseOptions() {
            var styleIdx = phraseStyle.selection ? phraseStyle.selection.index : 0;
            var colorIdx = phraseColor.selection ? phraseColor.selection.index : 1;
            return {
                enabled: phraseEnabled.value,
                interval: Number(trim(phraseInterval.text)),
                startBar: Number(trim(phraseStartBar.text)),
                startIndex: Number(trim(phraseStartIndex.text)),
                style: PHRASE_STYLE_KEYS[styleIdx] || "seq",
                prefix: String(phrasePrefix.text || ""),
                template: String(phraseTemplate.text || "{p}"),
                extendDuration: phraseExtend.value,
                color: colorValueAt(colorIdx)
            };
        }

        function refreshMetrics() {
            if (useMidi.value && midi) {
                metricsLabel.text = cbText("正在使用 MIDI 的速度與拍號。取消勾選後可手動設定。", "MIDI のテンポと拍子を使用中。オフにすると手動設定できます。", "MIDI controls tempo and meter. Uncheck to edit manually.");
                return;
            }
            var comp = activeComp();
            var fps = comp && comp.frameRate > 0 ? comp.frameRate : 30;
            var bpm = currentBpmValue();
            var num = currentNumeratorValue();
            var den = currentDenominatorValue();
            var pBars = currentPhraseInterval();
            var beatSec = ChronoBeatCore.beatDurationSeconds(bpm, den);
            var barSec = beatSec * num;
            var phraseSec = barSec * pBars;
            metricsLabel.text = cbText("1 拍 ", "1拍 ", "Beat ") + beatSec.toFixed(3) + "s (" + (beatSec * fps).toFixed(1) + "f)  ·  " +
                cbText("1 小節 ", "1小節 ", "Bar ") + barSec.toFixed(2) + "s (" + (barSec * fps).toFixed(1) + "f)\r" +
                pBars + cbText(" 小節一段 = ", " 小節ごと = ", " bars per phrase = ") + phraseSec.toFixed(2) + "s (" + (phraseSec * fps).toFixed(1) + "f @" + fps.toFixed(2) + "fps)";
        }

        function refreshPhrasePreview() {
            try {
                var opts = readPhraseOptions();
                var bpm = currentBpmValue();
                var meterText = currentNumeratorValue() + "/" + currentDenominatorValue();
                if (useMidi.value && midi && midi.segments.length) {
                    var s0 = midi.segments[0];
                    bpm = s0.bpm;
                    meterText = s0.numerator + "/" + s0.denominator;
                }
                var preview = ChronoBeatCore.previewPhraseLabels(opts, meterText, bpm, 5);
                phrasePreview.text = cbText("預覽：", "例：", "Preview: ") + preview;
            } catch (e) {
                phrasePreview.text = cbText("預覽錯誤：", "プレビューエラー：", "Preview error: ") + e.message;
            }
        }

        function refreshComp() {
            var comp = activeComp();
            if (comp) {
                var fpsText = comp.frameRate ? " · " + comp.frameRate.toFixed(2).replace(/\.00$/, "") + "fps" : "";
                compLabel.text = cbText("合成：", "コンポ：", "Comp: ") + comp.name + " · " + comp.duration.toFixed(2) + "s" + fpsText;
            } else {
                compLabel.text = cbText("目前合成：請先開啟合成", "コンポを開いてください", "Open a comp");
            }
        }

        function refreshControls() {
            var unitIdx = gridUnit.selection ? gridUnit.selection.index : 0;
            subdivisions.enabled = unitIdx === 2 || createClick.value && clickSubTicks.value;
            makeMarkers.enabled = makeKeys.enabled = makeGuide.value;
            keyMode.enabled = holdDownbeats.enabled = extraSliders.enabled = makeGuide.value && makeKeys.value;
            useMidi.visible = useMidi.enabled = !!midi;
            useMidi.text = useMidi.value ? cbText("使用 MIDI · ", "MIDI 使用中 · ", "Using MIDI · ") + midiName : cbText("使用 MIDI 速度與拍號", "MIDI のテンポと拍子を使用", "Use MIDI tempo and meter");
            bpmRow.enabled = tapRow.enabled = meterRow.enabled = !useMidi.value;
            noteMarkers.enabled = makeGuide.value && useMidi.value;
            minVelocity.enabled = filters.enabled = noteMarkers.value && noteMarkers.enabled;
            markerHint.text = [cbText("標記：小節.拍  （例 2.3）", "マーカー：小節.拍 (2.3)", "Marker: bar.beat (2.3)"), cbText("標記：小節  （例 2）", "マーカー：小節 (2)", "Marker: bar (2)"),
                               cbText("標記：小節.拍.細分  （例 2.3.1）", "マーカー：小節.拍.分割 (2.3.1)", "Marker: bar.beat.split (2.3.1)")][unitIdx];
            clearMidiBtn.enabled = !!midi;
            styleMenu.enabled = makeVisual.value;

            var pOn = phraseEnabled.value;
            phraseInterval.enabled = pBtn2.enabled = pBtn4.enabled = pBtn8.enabled = pBtn16.enabled = pOn;
            phraseStartBar.enabled = phraseStartIndex.enabled = phraseExtend.enabled = pOn;
            phraseStyle.enabled = phrasePrefix.enabled = phraseTarget.enabled = phraseColor.enabled = pOn;
            var isCustomStyle = phraseStyle.selection && phraseStyle.selection.index === 5;
            phraseTemplate.visible = !!isCustomStyle;
            phraseTemplate.enabled = pOn && isCustomStyle;
            phraseTextLabel.text = isCustomStyle ? cbText("前綴／模板", "書式", "Format") : cbText("前綴", "接頭辞", "Prefix");
            var pTargetIdx = phraseTarget.selection ? phraseTarget.selection.index : 0;
            replaceCompMarkers.enabled = pOn && (pTargetIdx === 0 || pTargetIdx === 2);

            var cOn = createClick.value;
            clickPreset.enabled = clickVolume.enabled = clickPhraseAccent.enabled = clickSubTicks.enabled = cOn;
            clickRate.enabled = chooseClickPathBtn.enabled = autoClickPathBtn.enabled = cOn;

            startCustom.visible = startCustom.enabled = startMenu.selection && startMenu.selection.index === 3;
            endCustom.visible = endCustom.enabled = endMenu.selection && (endMenu.selection.index === 2 || endMenu.selection.index === 3);

            refreshMetrics();
            refreshPhrasePreview();
        }

        function fillFilterMenu(menu, values, withNoteName) {
            while (menu.items && menu.items.length) menu.remove(menu.items[0]);
            menu.add("item", cbText("全部", "すべて", "All"));
            for (var i = 0; i < values.length; i++) {
                var text = String(values[i]);
                if (withNoteName) {
                    var nn = ChronoMidi.noteName(values[i]);
                    if (nn) text += " · " + nn;
                }
                menu.add("item", text);
            }
            if (menu.items.length) menu.selection = 0;
        }

        function resetFilters() {
            if (!midi) {
                fillFilterMenu(trackMenu, [], false);
                fillFilterMenu(channelMenu, [], false);
                fillFilterMenu(pitchMenu, [], true);
                return;
            }
            var info = ChronoMidi.summarize(midi);
            fillFilterMenu(trackMenu, info.tracks, false);
            fillFilterMenu(channelMenu, info.channels, false);
            fillFilterMenu(pitchMenu, info.pitches, true);
        }

        function loadMidiFile() {
            var file = File.openDialog(cbText("選擇標準 MIDI 檔案", "標準 MIDI を選択", "Choose a MIDI file"), "MIDI:*.mid;*.midi", false);
            if (!file) return;
            var parsed = readMidi(file);
            midi = parsed;
            useMidi.value = true;
            midiName = file.displayName;
            showMidi();
            refreshControls();
            setStatus(cbText("已載入 ", "読込完了：", "Loaded ") + midiName + cbText("；按「套用」或「更新選取」。", "。適用または選択を更新してください。", ". Click Apply or Update."));
        }

        function showMidi() {
            midiFileLabel.text = midiName;
            var info = ChronoMidi.summarize(midi);
            var bpmRange = info.minBpm === info.maxBpm
                ? info.startBpm.toFixed(1) + " BPM"
                : info.minBpm.toFixed(1) + "–" + info.maxBpm.toFixed(1) + cbText(" BPM（變速 ", " BPM（変化 ", " BPM (changes: ") + info.tempoChanges + cbText(" 次）", " 回）", ")");
            midiSummary.text = info.duration.toFixed(2) + cbText(" 秒 · ", " 秒 · ", " s · ") + info.bars + cbText(" 小節 · ", " 小節 · ", " bars · ") + bpmRange +
                cbText("\r拍號：", "\r拍子：", "\rMeter: ") + info.meters.slice(0, 6).join("、") + (info.meters.length > 6 ? "…" : "") +
                " · " + info.noteCount + cbText(" 個音符", " 音符", " notes");
            resetFilters();
        }

        function clearMidi() {
            midi = null;
            useMidi.value = false;
            midiName = "";
            midiFileLabel.text = cbText("尚未載入", "未読込", "No file");
            midiSummary.text = cbText("選擇標準 MIDI（格式 0／1）以讀取變速與變拍曲線。", "標準 MIDI（形式0/1）からテンポと拍子の変化を読み込みます。", "Load a type 0/1 MIDI file to import tempo and meter changes.");
            noteMarkers.value = false;
            resetFilters();
            refreshControls();
            setStatus(cbText("已清除 MIDI。", "MIDI を解除しました。", "MIDI cleared."));
        }

        function resolveRange(comp) {
            var sIdx = startMenu.selection ? startMenu.selection.index : 0;
            var eIdx = endMenu.selection ? endMenu.selection.index : 0;
            var start;
            if (sIdx === 0) start = 0;
            else if (sIdx === 1) start = comp.time;
            else if (sIdx === 2) start = comp.workAreaStart;
            else {
                start = Number(trim(startCustom.text));
                if (!isFinite(start) || trim(startCustom.text) === "" || start < 0) {
                    throw new Error(cbText("自訂起點秒數必須是大於或等於 0 的數字。", "開始秒は0以上の数値で指定してください。", "Start must be zero or more seconds."));
                }
            }
            var end;
            if (eIdx === 0) end = comp.duration;
            else if (eIdx === 1) end = comp.workAreaStart + comp.workAreaDuration;
            else if (eIdx === 2) {
                var barCount = Number(trim(endCustom.text));
                if (!isFinite(barCount) || barCount < 1 || barCount !== Math.floor(barCount)) {
                    throw new Error(cbText("固定小節數必須是正整數。", "小節数は正の整数で指定してください。", "Bar count must be a positive integer."));
                }
                if (useMidi.value && midi) end = start + ChronoBeatCore.midiBarEnd(midi, barCount);
                else end = start + barCount * currentNumeratorValue() *
                    ChronoBeatCore.beatDurationSeconds(currentBpmValue(), currentDenominatorValue());
            } else {
                end = Number(trim(endCustom.text));
                if (!isFinite(end) || trim(endCustom.text) === "") throw new Error(cbText("自訂結束秒數必須是有效數字。", "終了秒を数値で指定してください。", "Enter a valid end time."));
            }
            ChronoBeatCore.validateRange(start, end);
            if (end > comp.duration + 1e-7) throw new Error(cbText("結束時間超出合成長度，請縮短範圍。", "終了がコンポを超えています。範囲を短くしてください。", "End exceeds comp duration. Shorten the range."));
            return {start: start, end: end};
        }

        function buildPlanAndOptions(comp) {
            var bounds = resolveRange(comp);
            var unit = GRID_UNITS[gridUnit.selection ? gridUnit.selection.index : 0];
            var subs = unit === "Subdivisions" || (createClick.value && clickSubTicks.value) ? Number(trim(subdivisions.text)) : 1;
            var phraseOpts = readPhraseOptions();
            if (!phraseOpts.enabled) phraseOpts = {enabled: false, interval: 4, startBar: 1};
            var fps = comp.frameRate && comp.frameRate > 0 ? comp.frameRate : 0;
            var plan;

            if (tabs.selection === midiTab && !midi) throw new Error(cbText("請先載入 MIDI 或切換至節拍分頁。", "MIDI を読み込むかテンポタブに切り替えてください。", "Load MIDI or switch to Tempo."));
            if (useMidi.value) {
                if (!midi) throw new Error(cbText("請先按「載入 MIDI…」選擇檔案。", "先に MIDI ファイルを選択してください。", "Load a MIDI file first."));
                var vel = noteMarkers.value && makeGuide.value ? Number(trim(minVelocity.text)) : 0;
                if (!isFinite(vel) || vel < 0 || vel > 127) throw new Error(cbText("最低力度必須介於 0 到 127。", "最小強度は0～127で指定してください。", "Minimum velocity must be 0–127."));
                plan = ChronoBeatCore.midiPlan(
                    midi,
                    {
                        start: bounds.start,
                        end: bounds.end,
                        subdivisions: subs,
                        fps: fps,
                        snapToFrames: snapFrames.value,
                        phrase: phraseOpts
                    },
                    unit,
                    (noteMarkers.value && makeGuide.value) ? {
                        track: selectedFilter(trackMenu),
                        channel: selectedFilter(channelMenu),
                        pitch: selectedFilter(pitchMenu),
                        minVelocity: vel
                    } : null
                );
                if (noteMarkers.value && makeGuide.value && !plan.markers.length) {
                    throw new Error(cbText("範圍內沒有符合篩選條件的音符。", "範囲内に条件に合う音符がありません。", "No matching notes in range."));
                }
            } else {
                plan = ChronoBeatCore.manualPlan(
                    {
                        bpm: Number(trim(bpmInput.text)),
                        numerator: Number(trim(numerator.text)),
                        denominator: currentDenominatorValue(),
                        subdivisions: subs,
                        swing: Number(trim(swing.text)),
                        start: bounds.start,
                        end: bounds.end,
                        fps: fps,
                        snapToFrames: snapFrames.value,
                        phrase: phraseOpts
                    },
                    unit
                );
            }

            var pTargetIdx = phraseTarget.selection ? phraseTarget.selection.index : 0;
            var cVol = Number(trim(clickVolume.text));
            if (createClick.value && (!isFinite(cVol) || cVol < 0 || cVol > 100)) {
                throw new Error(cbText("節拍音軌音量必須介於 0 到 100%。", "音量は0～100%で指定してください。", "Click volume must be 0–100%."));
            }
            var options = {
                createGuide: makeGuide.value,
                markers: makeMarkers.value,
                keys: makeKeys.value,
                keyMode: KEY_MODE_KEYS[keyMode.selection ? keyMode.selection.index : 0] || "beatgrid",
                holdDownbeats: holdDownbeats.value,
                extraSliders: extraSliders.value,
                phraseTarget: phraseOpts.enabled ? (PHRASE_TARGET_KEYS[pTargetIdx] || "comp") : "none",
                replaceCompMarkers: replaceCompMarkers.value,
                phraseInterval: phraseOpts.interval,
                phraseStartBar: phraseOpts.startBar,
                createVisual: makeVisual.value,
                styleIndex: styleMenu.selection ? styleMenu.selection.index : 3,
                createClick: createClick.value,
                clickPreset: ChronoBeatClick.PRESETS[clickPreset.selection ? clickPreset.selection.index : 0] || "woodblock",
                clickVolume: isFinite(cVol) ? cVol / 100 : 0.7,
                clickPhraseAccent: clickPhraseAccent.value,
                clickSubTicks: clickSubTicks.value,
                clickSampleRate: CLICK_RATE_VALUES[clickRate.selection ? clickRate.selection.index : 0] || 22050,
                clickPath: customClickPath || ""
            };
            return {plan: plan, options: options, phraseEnabled: phraseOpts.enabled};
        }

        function saveSettings() {
            remember("bpm", bpmInput.text);
            remember("numerator", numerator.text);
            remember("denominator", currentDenominatorValue());
            remember("swing", swing.text);
            remember("minVelocity", minVelocity.text);
            remember("phraseEnabled", phraseEnabled.value ? "1" : "0");
            remember("phraseInterval", phraseInterval.text);
            remember("phraseStartBar", phraseStartBar.text);
            remember("phraseStartIndex", phraseStartIndex.text);
            remember("phraseExtend", phraseExtend.value ? "1" : "0");
            remember("phraseStyleIdx", phraseStyle.selection ? phraseStyle.selection.index : 0);
            remember("phrasePrefix", phrasePrefix.text);
            remember("phraseTemplate", phraseTemplate.text);
            remember("phraseTargetIdx", phraseTarget.selection ? phraseTarget.selection.index : 0);
            remember("phraseColor", colorValueAt(phraseColor.selection ? phraseColor.selection.index : 1));
            remember("replaceCompMarkers", replaceCompMarkers.value ? "1" : "0");
            remember("createClick", createClick.value ? "1" : "0");
            remember("clickPresetIdx", clickPreset.selection ? clickPreset.selection.index : 0);
            remember("clickVolume", clickVolume.text);
            remember("clickPhraseAccent", clickPhraseAccent.value ? "1" : "0");
            remember("clickSubTicks", clickSubTicks.value ? "1" : "0");
            remember("clickRateIdx", clickRate.selection ? clickRate.selection.index : 0);
            remember("startMode", startMenu.selection ? startMenu.selection.index : 0);
            remember("startCustom", startCustom.text);
            remember("endMode", endMenu.selection ? endMenu.selection.index : 0);
            remember("endCustom", endCustom.text);
            remember("unit", gridUnit.selection ? gridUnit.selection.index : 0);
            remember("subdivisions", subdivisions.text);
            remember("snapFrames", snapFrames.value ? "1" : "0");
            remember("makeGuide", makeGuide.value ? "1" : "0");
            remember("makeMarkers", makeMarkers.value ? "1" : "0");
            remember("makeKeys", makeKeys.value ? "1" : "0");
            remember("extraSliders", extraSliders.value ? "1" : "0");
            remember("keyModeIdx", keyMode.selection ? keyMode.selection.index : 0);
            remember("holdDownbeats", holdDownbeats.value ? "1" : "0");
            remember("makeVisual", makeVisual.value ? "1" : "0");
            remember("style", styleMenu.selection ? styleMenu.selection.index : 3);
        }

        function applyCurrent() {
            var comp = activeComp();
            if (!comp) throw new Error(cbText("請先開啟要建立格線的合成。", "コンポを開いてください。", "Open a comp first."));
            var built = buildPlanAndOptions(comp);
            var report = ChronoBeatCore.applyToComp(comp, built.plan, built.options);
            saveSettings();
            var msg = cbText("已建立 ", "作成：", "Created ") + report.layers + cbText(" 個圖層，格線事件 ", " レイヤー、グリッドイベント ", " layers, grid events: ") + report.events + cbText(" 個", " 件", "");
            if (report.compMarkers) msg += cbText("，合成段落標記 ", "、コンポ区間マーカー ", ", comp phrases: ") + report.compMarkers + cbText(" 個", " 件", "");
            else if (report.phraseMarkers && built.options.phraseTarget === "layer") msg += cbText("，圖層段落 ", "、レイヤー区間 ", ", layer phrases: ") + report.phraseMarkers + cbText(" 個", " 件", "");
            if (report.clickFile) msg += cbText("，節拍音軌 ", "、クリック ", ", click track: ") + report.clicks + cbText(" 拍", " 拍", " beats");
            if (built.phraseEnabled && built.options.phraseTarget !== "none" && !report.phraseMarkers) {
                msg += cbText("（範圍內無符合的段落標記）", "（範囲内に区間マーカーなし）", " (no phrases in range)");
            }
            setStatus(msg + cbText("。", "。", "."));
        }

        function updateSelected() {
            var comp = activeComp();
            if (!comp) throw new Error(cbText("請先開啟合成並選取要更新的 ChronoBeat 圖層。", "コンポを開き、更新する ChronoBeat レイヤーを選択してください。", "Open a comp and select ChronoBeat layers to update."));
            var built = buildPlanAndOptions(comp);
            var report = ChronoBeatCore.updateSelectedInComp(comp, built.plan, built.options);
            saveSettings();
            var msg = cbText("已更新 ", "更新：", "Updated ") + report.updated + cbText(" 個圖層，格線事件 ", " レイヤー、グリッドイベント ", " layers, grid events: ") + report.events + cbText(" 個", " 件", "");
            if (report.compMarkers) msg += cbText("，合成段落標記 ", "、コンポ区間マーカー ", ", comp phrases: ") + report.compMarkers + cbText(" 個", " 件", "");
            setStatus(msg + cbText("。", "。", "."));
        }

        // ---- Event Wiring ----
        refreshBtn.onClick = function () { refreshComp(); refreshControls(); };

        bpmMinus.onClick = function () {
            setBpmField(bpmInput, currentBpmValue() - keyboardStep());
            refreshControls();
        };
        bpmPlus.onClick = function () {
            setBpmField(bpmInput, currentBpmValue() + keyboardStep());
            refreshControls();
        };
        bpmHalf.onClick = function () {
            setBpmField(bpmInput, currentBpmValue() / 2);
            refreshControls();
        };
        bpmDouble.onClick = function () {
            setBpmField(bpmInput, currentBpmValue() * 2);
            refreshControls();
        };

        tapBtn.onClick = function () {
            var now = new Date().getTime() / 1000;
            if (tapTimes.length && now <= tapTimes[tapTimes.length - 1]) return;
            if (tapTimes.length && now - tapTimes[tapTimes.length - 1] > Math.max(2.5, 10 / currentDenominatorValue())) tapTimes = [];
            tapTimes.push(now);
            if (tapTimes.length > 6) tapTimes.shift();
            if (tapTimes.length >= 2) {
                var bpmValue = 240 * (tapTimes.length - 1) / currentDenominatorValue() / (tapTimes[tapTimes.length - 1] - tapTimes[0]);
                setBpmField(bpmInput, bpmValue);
                tapHint.text = cbText("平均 ", "平均 ", "Average ") + bpmValue.toFixed(1) + " BPM (" + tapTimes.length + cbText(" 拍)", " 拍)", " beats)");
                refreshControls();
            } else {
                tapHint.text = cbText("再點一下…", "もう一度タップ…", "Tap again…");
            }
        };

        detectBtn.onClick = function () {
            try {
                var comp = activeComp();
                if (!comp) throw new Error(cbText("請先開啟合成。", "コンポを開いてください。", "Open a comp first."));
                var found = collectMarkerTimesFromComp(comp);
                var result = ChronoBeatCore.detectBpmFromMarkers(found.times, currentDenominatorValue());
                setBpmField(bpmInput, result.bpm);
                tapHint.text = cbText("測得 ", "計測値 ", "Detected ") + result.bpm.toFixed(1) + cbText(" BPM (誤差 ", " BPM (誤差 ", " BPM (error ") + result.spreadPct + "%)";
                refreshControls();
                setStatus(cbText("已從「", "「", "From ") + found.sourceName + cbText("」的 ", "」の ", " · ") + result.markers + cbText(" 個標記推算：", " 個のマーカーから計測：", " markers: ") + result.bpm + " BPM。");
            } catch (e) {
                setStatus(cbText("錯誤：", "エラー：", "Error: ") + e.message);
            }
        };

        loadMidiBtn.onClick = function () {
            try { loadMidiFile(); } catch (e) { setStatus(cbText("錯誤：", "エラー：", "Error: ") + e.message); }
        };
        clearMidiBtn.onClick = clearMidi;

        pBtn2.onClick = function () { phraseInterval.text = "2"; refreshControls(); };
        pBtn4.onClick = function () { phraseInterval.text = "4"; refreshControls(); };
        pBtn8.onClick = function () { phraseInterval.text = "8"; refreshControls(); };
        pBtn16.onClick = function () { phraseInterval.text = "16"; refreshControls(); };

        chooseClickPathBtn.onClick = function () {
            try {
                var f = File.saveDialog(cbText("儲存節拍器 WAV 音軌", "クリック音源を WAV で保存", "Save click track WAV"), "WAV:*.wav");
                if (!f) return;
                var p = f.fsName;
                if (!/\.wav$/i.test(p)) p += ".wav";
                customClickPath = p;
                clickPathLabel.text = f.displayName || p;
            } catch (e) {
                setStatus(cbText("錯誤：", "エラー：", "Error: ") + e.message);
            }
        };
        autoClickPathBtn.onClick = function () {
            customClickPath = "";
            clickPathLabel.text = cbText("自動（專案旁資料夾）", "自動（プロジェクトと同じ場所）", "Auto (next to project)");
        };

        function hookChange(ctrl) {
            try { ctrl.onChange = refreshControls; } catch (ignore) {}
            try { ctrl.onChanging = refreshControls; } catch (ignore2) {}
        }
        hookChange(bpmInput); hookChange(numerator); hookChange(denominator); hookChange(swing);
        hookChange(phraseInterval); hookChange(phraseStartBar); hookChange(phraseStartIndex);
        hookChange(phraseStyle); hookChange(phrasePrefix); hookChange(phraseTemplate);
        hookChange(phraseTarget); hookChange(phraseColor);
        hookChange(gridUnit); hookChange(startMenu); hookChange(endMenu); hookChange(tabs);

        denominator.onChange = function () { tapTimes = []; refreshControls(); };
        useMidi.onClick = refreshControls;
        phraseEnabled.onClick = refreshControls;
        phraseExtend.onClick = refreshControls;
        createClick.onClick = refreshControls;
        clickSubTicks.onClick = refreshControls;
        makeGuide.onClick = refreshControls;
        makeKeys.onClick = refreshControls;
        noteMarkers.onClick = refreshControls;
        makeVisual.onClick = refreshControls;

        applyButton.onClick = function () {
            try { applyCurrent(); } catch (e) { setStatus(cbText("錯誤：", "エラー：", "Error: ") + e.message); }
        };
        updateButton.onClick = function () {
            try { updateSelected(); } catch (e) { setStatus(cbText("錯誤：", "エラー：", "Error: ") + e.message); }
        };
        clearButton.onClick = function () {
            bpmInput.text = "120"; numerator.text = "4"; denominator.selection = 2; swing.text = "50";
            minVelocity.text = "0";
            phraseEnabled.value = true; phraseInterval.text = "4";
            phraseStartBar.text = "1"; phraseStartIndex.text = "1";
            phraseExtend.value = true; phraseStyle.selection = 0;
            phrasePrefix.text = ""; phraseTemplate.text = "{p}";
            phraseTarget.selection = 0; phraseColor.selection = 1;
            replaceCompMarkers.value = false;
            createClick.value = false; clickPreset.selection = 0; clickVolume.text = "70";
            clickPhraseAccent.value = true; clickSubTicks.value = false; clickRate.selection = 0;
            customClickPath = ""; clickPathLabel.text = cbText("自動（專案旁資料夾）", "自動（プロジェクトと同じ場所）", "Auto (next to project)");
            startMenu.selection = 0; startCustom.text = "0";
            endMenu.selection = 0; endCustom.text = "16";
            gridUnit.selection = 0; subdivisions.text = "2"; snapFrames.value = false;
            makeGuide.value = true; makeMarkers.value = true; makeKeys.value = true;
            extraSliders.value = false; keyMode.selection = 0; holdDownbeats.value = true;
            makeVisual.value = true; styleMenu.selection = 3;
            tapTimes = []; tapHint.text = cbText("每拍點一下", "拍ごとにタップ", "Tap each beat");
            clearMidi();
            tabs.selection = manualTab;
            refreshComp();
            refreshControls();
            setStatus(cbText("已重設所有選項。", "設定をリセットしました。", "Settings reset."));
        };

        w.onResizing = w.onResize = function () {
            try { this.layout.resize(); } catch (ignore) {}
        };

        if (saved) {
            if (midi) showMidi();
            if (customClickPath) clickPathLabel.text = customClickPath;
            for (var key in saved) {
                if (key === "activeTab" || !saved.hasOwnProperty(key)) continue;
                var field = controls[key];
                if (field.type === "dropdownlist") field.selection = saved[key];
                else if (field.type === "edittext") field.text = saved[key];
                else if (field.type === "checkbox") field.value = saved[key];
            }
            tabs.selection = controls[saved.activeTab] || manualTab;
        }
        languageMenu.onChange = function () {
            if (!languageMenu.selection || languageMenu.selection.index === locale) return;
            var next = languageMenu.selection.index;
            var state = {};
            for (var name in controls) {
                if (!controls.hasOwnProperty(name) || name === "languageMenu") continue;
                var item = controls[name];
                if (item === tabs.selection) state.activeTab = name;
                if (item.type === "dropdownlist" && item.selection) state[name] = item.selection.index;
                if (item.type === "edittext") state[name] = item.text;
                if (item.type === "checkbox") state[name] = item.value;
            }
            locale = next;
            remember("language", languageCodes[next]);
            for (var i = w.children.length - 1; i >= 0; --i) w.remove(w.children[i]);
            render(w, state);
        };
        refreshComp();
        refreshControls();
        try { panel._chronobeat = controls; } catch (ignoreControls) {}
        try { panel.layout.layout(true); panel.layout.resize(); } catch (ignoreL) {}
        return panel;
    }

    function open(host) {
        try {
            var w = buildPanel(host);
            var docked = typeof Panel !== "undefined" && host instanceof Panel;
            if (!docked && !saved) { w.center(); w.show(); }
            return w;
        } catch (e) {
            alert("ChronoBeat\n" + e.message);
            return null;
        }
    }

    // AE panels pass their dock host; running from File > Scripts passes no host.
    return open(host);
    }
    return render(thisObj, null);
})(typeof this === "undefined" ? null : this);
