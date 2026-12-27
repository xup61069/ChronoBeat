// SPDX-License-Identifier: GPL-3.0-or-later
// Dockable After Effects panel: Beat Grid (Beatgrid workflow + phrase markers),
// clicktrack WAV generator, MIDI SMF 0/1 import, BPM detection and ChronoBeat visuals.
(function (thisObj) {
#include "midi.jsxinc"
#include "clicktrack.jsxinc"
#include "chronobeat_core.jsxinc"

    var TITLE = "ChronoBeat · 節拍格線與 MIDI";
    var STYLES = ["時鐘", "mozuya", "混合", "時間軸", "軌道", "彈跳", "鐘擺"];
    var DENOMS = ["1", "2", "4", "8", "16", "32", "64"];
    var DENOM_VALUES = [1, 2, 4, 8, 16, 32, 64];
    var GRID_UNITS = ["Beats", "Bars", "Subdivisions"];
    var GRID_UNIT_LABELS = ["拍點", "小節", "細分"];
    var START_MODES = ["合成起點", "目前時間", "工作區起點", "自訂秒數"];
    var END_MODES = ["合成結尾", "工作區結尾", "固定小節數", "自訂秒數"];
    var PHRASE_STYLE_KEYS = ["seq", "bar", "seq_bar", "seq_meter", "range", "custom"];
    var PHRASE_STYLE_LABELS = [
        "遞進編號 (1, 2, 3, 4, 5)",
        "小節編號 (1, 5, 9, 13)",
        "編號與小節 (1 · 1)",
        "遞進 · 拍號 (1 · 4/4)",
        "小節範圍 (1-4, 5-8)",
        "自訂模板 ({p}/{b}/{end}/{m})"
    ];
    var PHRASE_TARGET_KEYS = ["comp", "layer", "both", "none"];
    var PHRASE_TARGET_LABELS = ["合成時間軸", "格線圖層", "兩者皆加", "不加入"];
    var CLICK_PRESET_LABELS = ["木魚", "電子嗶聲", "柔和節拍"];
    var CLICK_RATE_VALUES = [22050, 44100];
    var KEY_MODE_KEYS = ["beatgrid", "aligned"];
    var KEY_MODE_LABELS = ["錨點對齊小節", "錨點對齊格線"];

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

    function savedIndex(key, fallback, maxLen) {
        var n = Math.floor(Number(setting(key, String(fallback))));
        if (!isFinite(n) || n < 0 || n >= maxLen) return fallback;
        return n;
    }

    function trim(text) {
        return String(text === undefined || text === null ? "" : text).replace(/^\s+|\s+$/g, "");
    }

    function readMidi(file) {
        if (file.length > 16 * 1024 * 1024) throw new Error("檔案超過 16 MiB，請先匯出需要的音軌。");
        file.encoding = "BINARY";
        if (!file.open("r")) throw new Error("無法開啟檔案。" + (file.error || ""));
        var data;
        try {
            file.seek(0);
            data = file.read();
            if (file.error || data.length !== file.length) throw new Error("無法完整讀取 MIDI 檔案。" + (file.error || ""));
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
        var mp = null, sourceName = "合成標記", i, times = [];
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
            sourceName = "合成標記";
        }
        if (!mp) throw new Error("請在選取圖層或合成上至少加入 2 個標記再測速。");
        for (i = 1; i <= mp.numKeys; i++) {
            times.push(mp.keyTime(i));
        }
        return {times: times, sourceName: sourceName};
    }

    function buildPanel(host) {
        var docked = typeof Panel !== "undefined" && host instanceof Panel;
        var w = docked ? host : new Window("palette", TITLE, undefined, {resizeable: true});
        panel = w;
        w.alignChildren = ["fill", "top"];
        w.margins = 10;
        w.spacing = 6;

        // ---- Header ----
        var head = rowOf(w, 6);
        head.alignChildren = ["fill", "center"];
        var compLabel = head.add("statictext", undefined, "目前合成：請先開啟合成");
        compLabel.alignment = ["fill", "center"];
        var refreshBtn = widthOf(head.add("button", undefined, "重新整理"), 70);

        // ---- Main Tabs ----
        var tabs = w.add("tabbedpanel");
        tabs.alignChildren = ["fill", "top"];

        // Tab 1: Manual Tempo & Beatgrid controls
        var manualTab = tabs.add("tab", undefined, "節拍");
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
            bpmHalf.helpTip = "速度減半";
            bpmDouble.helpTip = "速度加倍";
        } catch (ignoreTip) {}

        var tapRow = rowOf(manualTab, 5);
        var tapBtn = widthOf(tapRow.add("button", undefined, "連點測速"), 84);
        var detectBtn = widthOf(tapRow.add("button", undefined, "從標記測速"), 88);
        tapBtn.helpTip = detectBtn.helpTip = "以拍號分母為一拍，換算成四分音符 BPM。";
        var tapHint = tapRow.add("statictext", undefined, "每拍點一下");
        tapHint.alignment = ["fill", "center"];

        var meterRow = rowOf(manualTab, 5);
        meterRow.add("statictext", undefined, "拍號");
        var numerator = widthOf(meterRow.add("edittext", undefined, setting("numerator", "4")), 38);
        meterRow.add("statictext", undefined, "/");
        var denominator = widthOf(meterRow.add("dropdownlist", undefined, DENOMS), 56);
        denominator.selection = denomIndexOf(setting("denominator", "4"));
        meterRow.add("statictext", undefined, "搖擺 %");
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
        var loadMidiBtn = widthOf(midiFileRow.add("button", undefined, "載入 MIDI…"), 86);
        var clearMidiBtn = widthOf(midiFileRow.add("button", undefined, "清除"), 46);
        var midiFileLabel = midiFileRow.add("statictext", undefined, "尚未載入");
        midiFileLabel.alignment = ["fill", "center"];

        var midiSummary = midiTab.add("statictext", undefined, "選擇標準 MIDI（格式 0／1）以讀取變速與變拍曲線。", {multiline: true});
        midiSummary.characters = 36;
        try { midiSummary.preferredSize.height = 38; } catch (ignoreMH) {}

        var noteToggleRow = rowOf(midiTab, 6);
        var noteMarkers = noteToggleRow.add("checkbox", undefined, "加入音符起點標記");
        noteMarkers.value = false;
        noteToggleRow.add("statictext", undefined, "最低力度");
        var minVelocity = widthOf(noteToggleRow.add("edittext", undefined, setting("minVelocity", "0")), 38);

        var filters = rowOf(midiTab, 4);
        filters.enabled = false;
        filters.add("statictext", undefined, "軌");
        var trackMenu = widthOf(filters.add("dropdownlist", undefined, ["全部"]), 60);
        trackMenu.selection = 0;
        filters.add("statictext", undefined, "通道");
        var channelMenu = widthOf(filters.add("dropdownlist", undefined, ["全部"]), 60);
        channelMenu.selection = 0;
        filters.add("statictext", undefined, "音高");
        var pitchMenu = widthOf(filters.add("dropdownlist", undefined, ["全部"]), 84);
        pitchMenu.selection = 0;

        // Tab 3: Phrase Markers (every N bars, 1 2 3 4 5...)
        var markerTab = tabs.add("tab", undefined, "段落");
        markerTab.alignChildren = ["fill", "top"];
        markerTab.margins = 8;
        markerTab.spacing = 5;

        var phraseTop = rowOf(markerTab, 5);
        var phraseEnabled = phraseTop.add("checkbox", undefined, "每");
        phraseEnabled.value = setting("phraseEnabled", "1") === "1";
        var phraseInterval = widthOf(phraseTop.add("edittext", undefined, setting("phraseInterval", "4")), 36);
        phraseTop.add("statictext", undefined, "小節加標記");
        var pBtn2 = widthOf(phraseTop.add("button", undefined, "2"), 26);
        var pBtn4 = widthOf(phraseTop.add("button", undefined, "4"), 26);
        var pBtn8 = widthOf(phraseTop.add("button", undefined, "8"), 26);
        var pBtn16 = widthOf(phraseTop.add("button", undefined, "16"), 30);

        var phraseRangeRow = rowOf(markerTab, 6);
        phraseRangeRow.add("statictext", undefined, "起算小節");
        var phraseStartBar = widthOf(phraseRangeRow.add("edittext", undefined, setting("phraseStartBar", "1")), 38);
        phraseRangeRow.add("statictext", undefined, "起始編號");
        var phraseStartIndex = widthOf(phraseRangeRow.add("edittext", undefined, setting("phraseStartIndex", "1")), 38);
        var phraseExtend = phraseRangeRow.add("checkbox", undefined, "延伸至下一段");
        phraseExtend.value = setting("phraseExtend", "1") === "1";

        var phraseStyleRow = rowOf(markerTab, 5);
        phraseStyleRow.add("statictext", undefined, "格式");
        var phraseStyle = widthOf(phraseStyleRow.add("dropdownlist", undefined, PHRASE_STYLE_LABELS), 175);
        phraseStyle.selection = savedIndex("phraseStyleIdx", 0, PHRASE_STYLE_LABELS.length);

        var phraseCustomRow = rowOf(markerTab, 5);
        var phraseTextLabel = labelWidth(phraseCustomRow.add("statictext", undefined, "前綴"), 42);
        var phrasePrefix = widthOf(phraseCustomRow.add("edittext", undefined, setting("phrasePrefix", "")), 90);
        var phraseTemplate = widthOf(phraseCustomRow.add("edittext", undefined, setting("phraseTemplate", "{p}")), 120);
        try {
            phrasePrefix.helpTip = "加在標記文字前方（留空即為純 1、2、3、4、5）";
            phraseTemplate.helpTip = "自訂模板可用：{p} 段落號、{b} 小節、{end} 結束小節、{m} 拍號、{bpm} 速度、{total} 總段數";
        } catch (ignorePTip) {}

        var phraseTargetRow = rowOf(markerTab, 5);
        phraseTargetRow.add("statictext", undefined, "寫入");
        var phraseTarget = widthOf(phraseTargetRow.add("dropdownlist", undefined, PHRASE_TARGET_LABELS), 96);
        phraseTarget.selection = savedIndex("phraseTargetIdx", 0, PHRASE_TARGET_LABELS.length);
        phraseTargetRow.add("statictext", undefined, "顏色");
        var phraseColor = widthOf(phraseTargetRow.add("dropdownlist", undefined, colorLabels()), 108);
        phraseColor.selection = savedColorIndex();

        var phraseMiscRow = rowOf(markerTab, 6);
        var replaceCompMarkers = phraseMiscRow.add("checkbox", undefined, "覆蓋範圍內既有合成標記");
        replaceCompMarkers.value = setting("replaceCompMarkers", "0") === "1";

        var phrasePreview = markerTab.add("statictext", undefined, "預覽：1  →  2  →  3  →  4  →  5");
        phrasePreview.characters = 36;

        // Tab 4: Clicktrack WAV generator
        var clickTab = tabs.add("tab", undefined, "音軌");
        clickTab.alignChildren = ["fill", "top"];
        clickTab.margins = 8;
        clickTab.spacing = 6;

        var clickTop = rowOf(clickTab, 8);
        var createClick = clickTop.add("checkbox", undefined, "產生節拍器音軌 (WAV)");
        createClick.value = setting("createClick", "0") === "1";

        var clickToneRow = rowOf(clickTab, 5);
        clickToneRow.add("statictext", undefined, "音色");
        var clickPreset = widthOf(clickToneRow.add("dropdownlist", undefined, CLICK_PRESET_LABELS), 128);
        clickPreset.selection = savedIndex("clickPresetIdx", 0, CLICK_PRESET_LABELS.length);
        clickToneRow.add("statictext", undefined, "音量%");
        var clickVolume = widthOf(clickToneRow.add("edittext", undefined, setting("clickVolume", "70")), 40);

        var clickOptRow = rowOf(clickTab, 8);
        var clickPhraseAccent = clickOptRow.add("checkbox", undefined, "段落重音");
        clickPhraseAccent.value = setting("clickPhraseAccent", "1") === "1";
        var clickSubTicks = clickOptRow.add("checkbox", undefined, "細分滴答");
        clickSubTicks.value = setting("clickSubTicks", "0") === "1";
        var clickRate = widthOf(clickOptRow.add("dropdownlist", undefined, ["22.05k", "44.1k"]), 68);
        clickRate.selection = savedIndex("clickRateIdx", 0, 2);

        var clickPathRow = rowOf(clickTab, 5);
        var chooseClickPathBtn = widthOf(clickPathRow.add("button", undefined, "另存 WAV…"), 82);
        var autoClickPathBtn = widthOf(clickPathRow.add("button", undefined, "自動路徑"), 68);
        var clickPathLabel = clickPathRow.add("statictext", undefined, "自動（專案旁資料夾）");
        clickPathLabel.alignment = ["fill", "center"];

        // The time source is independent of the open settings tab.
        var useMidi = w.add("checkbox", undefined, "使用 MIDI 速度與拍號");
        useMidi.alignment = ["fill", "center"];
        useMidi.enabled = useMidi.value = false;

        // ---- Shared Range, Grid & Outputs ----
        var rangePanel = w.add("panel", undefined, "範圍與輸出");
        rangePanel.alignChildren = ["fill", "top"];
        rangePanel.margins = 8;
        rangePanel.spacing = 5;

        var rangeRow = rowOf(rangePanel, 4);
        rangeRow.add("statictext", undefined, "起");
        var startMenu = widthOf(rangeRow.add("dropdownlist", undefined, START_MODES), 86);
        startMenu.selection = savedIndex("startMode", 0, START_MODES.length);
        var startCustom = widthOf(rangeRow.add("edittext", undefined, setting("startCustom", "0")), 42);
        rangeRow.add("statictext", undefined, "至");
        var endMenu = widthOf(rangeRow.add("dropdownlist", undefined, END_MODES), 86);
        endMenu.selection = savedIndex("endMode", 0, END_MODES.length);
        var endCustom = widthOf(rangeRow.add("edittext", undefined, setting("endCustom", "16")), 42);

        var gridTab = tabs.add("tab", undefined, "格線");
        gridTab.alignChildren = ["fill", "top"];
        gridTab.margins = 8;
        gridTab.spacing = 6;
        var gridRow = rowOf(gridTab, 5);
        gridRow.add("statictext", undefined, "格線");
        var gridUnit = widthOf(gridRow.add("dropdownlist", undefined, GRID_UNIT_LABELS), 76);
        gridUnit.selection = savedIndex("unit", 0, GRID_UNITS.length);
        gridRow.add("statictext", undefined, "細分");
        var subdivisions = widthOf(gridRow.add("edittext", undefined, setting("subdivisions", "2")), 34);
        var snapFrames = gridRow.add("checkbox", undefined, "對齊影格");
        snapFrames.value = setting("snapFrames", "0") === "1";

        var visualRow = rowOf(rangePanel, 6);
        var guideRow = rowOf(gridTab, 8);
        var makeGuide = visualRow.add("checkbox", undefined, "格線圖層");
        makeGuide.value = setting("makeGuide", "1") === "1";
        var makeMarkers = guideRow.add("checkbox", undefined, "格線標記");
        makeMarkers.value = setting("makeMarkers", "1") === "1";
        var makeKeys = guideRow.add("checkbox", undefined, "關鍵影格");
        makeKeys.value = setting("makeKeys", "1") === "1";
        var extraSliders = guideRow.add("checkbox", undefined, "小節與拍數滑桿");
        extraSliders.value = setting("extraSliders", "0") === "1";

        var keyRow = rowOf(gridTab, 5);
        keyRow.add("statictext", undefined, "模式");
        var keyMode = widthOf(keyRow.add("dropdownlist", undefined, KEY_MODE_LABELS), 138);
        keyMode.selection = savedIndex("keyModeIdx", 0, KEY_MODE_LABELS.length);
        var holdDownbeats = keyRow.add("checkbox", undefined, "重拍定格");
        holdDownbeats.value = setting("holdDownbeats", "1") === "1";

        var makeVisual = visualRow.add("checkbox", undefined, "視覺");
        makeVisual.value = setting("makeVisual", "1") === "1";
        var styleMenu = widthOf(visualRow.add("dropdownlist", undefined, STYLES), 116);
        styleMenu.selection = savedIndex("style", 3, STYLES.length);

        var markerHint = gridTab.add("statictext", undefined,
            "標記格式：小節.拍.細分  （例 2.3.1）");
        try { tabs.selection = manualTab; } catch (ignoreTabs) {}

        // ---- Action Row & Status ----
        var actions = rowOf(w, 6);
        actions.alignChildren = ["fill", "center"];
        var applyButton = actions.add("button", undefined, "套用至目前合成", {name: "ok"});
        applyButton.alignment = ["fill", "center"];
        var updateButton = widthOf(actions.add("button", undefined, "更新選取"), 76);
        var clearButton = widthOf(actions.add("button", undefined, "重設"), 56);

        var status = w.add("statictext", undefined, " ", {multiline: true});
        status.characters = 38;
        status.preferredSize.height = 45;

        var controls = {
            compLabel: compLabel, refresh: refreshBtn, tabs: tabs, manualTab: manualTab,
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
                metricsLabel.text = "正在使用 MIDI 的速度與拍號。取消勾選後可手動設定。";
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
            metricsLabel.text = "1 拍 " + beatSec.toFixed(3) + "s (" + (beatSec * fps).toFixed(1) + "f)  ·  " +
                "1 小節 " + barSec.toFixed(2) + "s (" + (barSec * fps).toFixed(1) + "f)\r" +
                pBars + " 小節一段 = " + phraseSec.toFixed(2) + "s (" + (phraseSec * fps).toFixed(1) + "f @" + fps.toFixed(2) + "fps)";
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
                phrasePreview.text = "預覽：" + preview;
            } catch (e) {
                phrasePreview.text = "預覽錯誤：" + e.message;
            }
        }

        function refreshComp() {
            var comp = activeComp();
            if (comp) {
                var fpsText = comp.frameRate ? " · " + comp.frameRate.toFixed(2).replace(/\.00$/, "") + "fps" : "";
                compLabel.text = "合成：" + comp.name + " · " + comp.duration.toFixed(2) + "s" + fpsText;
            } else {
                compLabel.text = "目前合成：請先開啟合成";
            }
        }

        function refreshControls() {
            var unitIdx = gridUnit.selection ? gridUnit.selection.index : 0;
            subdivisions.enabled = unitIdx === 2 || createClick.value && clickSubTicks.value;
            makeMarkers.enabled = makeKeys.enabled = makeGuide.value;
            keyMode.enabled = holdDownbeats.enabled = extraSliders.enabled = makeGuide.value && makeKeys.value;
            useMidi.visible = useMidi.enabled = !!midi;
            useMidi.text = useMidi.value ? "使用 MIDI · " + midiName : "使用 MIDI 速度與拍號";
            bpmRow.enabled = tapRow.enabled = meterRow.enabled = !useMidi.value;
            noteMarkers.enabled = makeGuide.value && useMidi.value;
            minVelocity.enabled = filters.enabled = noteMarkers.value && noteMarkers.enabled;
            markerHint.text = ["標記：小節.拍  （例 2.3）", "標記：小節  （例 2）",
                               "標記：小節.拍.細分  （例 2.3.1）"][unitIdx];
            clearMidiBtn.enabled = !!midi;
            styleMenu.enabled = makeVisual.value;

            var pOn = phraseEnabled.value;
            phraseInterval.enabled = pBtn2.enabled = pBtn4.enabled = pBtn8.enabled = pBtn16.enabled = pOn;
            phraseStartBar.enabled = phraseStartIndex.enabled = phraseExtend.enabled = pOn;
            phraseStyle.enabled = phrasePrefix.enabled = phraseTarget.enabled = phraseColor.enabled = pOn;
            var isCustomStyle = phraseStyle.selection && phraseStyle.selection.index === 5;
            phraseTemplate.visible = !!isCustomStyle;
            phraseTemplate.enabled = pOn && isCustomStyle;
            phraseTextLabel.text = isCustomStyle ? "前綴／模板" : "前綴";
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
            menu.add("item", "全部");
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
            var file = File.openDialog("選擇標準 MIDI 檔案", "MIDI:*.mid;*.midi", false);
            if (!file) return;
            var parsed = readMidi(file);
            midi = parsed;
            useMidi.value = true;
            midiName = file.displayName;
            midiFileLabel.text = midiName;
            var info = ChronoMidi.summarize(midi);
            var bpmRange = info.minBpm === info.maxBpm
                ? info.startBpm.toFixed(1) + " BPM"
                : info.minBpm.toFixed(1) + "–" + info.maxBpm.toFixed(1) + " BPM（變速 " + info.tempoChanges + " 次）";
            midiSummary.text = info.duration.toFixed(2) + " 秒 · " + info.bars + " 小節 · " + bpmRange +
                "\r拍號：" + info.meters.slice(0, 6).join("、") + (info.meters.length > 6 ? "…" : "") +
                " · " + info.noteCount + " 個音符";
            resetFilters();
            refreshControls();
            setStatus("已載入 " + midiName + "；按「套用」或「更新選取」。");
        }

        function clearMidi() {
            midi = null;
            useMidi.value = false;
            midiName = "";
            midiFileLabel.text = "尚未載入";
            midiSummary.text = "選擇標準 MIDI（格式 0／1）以讀取變速與變拍曲線。";
            noteMarkers.value = false;
            resetFilters();
            refreshControls();
            setStatus("已清除 MIDI。");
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
                    throw new Error("自訂起點秒數必須是大於或等於 0 的數字。");
                }
            }
            var end;
            if (eIdx === 0) end = comp.duration;
            else if (eIdx === 1) end = comp.workAreaStart + comp.workAreaDuration;
            else if (eIdx === 2) {
                var barCount = Number(trim(endCustom.text));
                if (!isFinite(barCount) || barCount < 1 || barCount !== Math.floor(barCount)) {
                    throw new Error("固定小節數必須是正整數。");
                }
                if (useMidi.value && midi) end = start + ChronoBeatCore.midiBarEnd(midi, barCount);
                else end = start + barCount * currentNumeratorValue() *
                    ChronoBeatCore.beatDurationSeconds(currentBpmValue(), currentDenominatorValue());
            } else {
                end = Number(trim(endCustom.text));
                if (!isFinite(end) || trim(endCustom.text) === "") throw new Error("自訂結束秒數必須是有效數字。");
            }
            ChronoBeatCore.validateRange(start, end);
            if (end > comp.duration + 1e-7) throw new Error("結束時間超出合成長度，請縮短範圍。");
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

            if (tabs.selection === midiTab && !midi) throw new Error("請先載入 MIDI 或切換至節拍分頁。");
            if (useMidi.value) {
                if (!midi) throw new Error("請先按「載入 MIDI…」選擇檔案。");
                var vel = noteMarkers.value && makeGuide.value ? Number(trim(minVelocity.text)) : 0;
                if (!isFinite(vel) || vel < 0 || vel > 127) throw new Error("最低力度必須介於 0 到 127。");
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
                    throw new Error("範圍內沒有符合篩選條件的音符。");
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
                throw new Error("節拍音軌音量必須介於 0 到 100%。");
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
            if (!comp) throw new Error("請先開啟要建立格線的合成。");
            var built = buildPlanAndOptions(comp);
            var report = ChronoBeatCore.applyToComp(comp, built.plan, built.options);
            saveSettings();
            var msg = "已建立 " + report.layers + " 個圖層，格線事件 " + report.events + " 個";
            if (report.compMarkers) msg += "，合成段落標記 " + report.compMarkers + " 個";
            else if (report.phraseMarkers && built.options.phraseTarget === "layer") msg += "，圖層段落 " + report.phraseMarkers + " 個";
            if (report.clickFile) msg += "，節拍音軌 " + report.clicks + " 拍";
            if (built.phraseEnabled && built.options.phraseTarget !== "none" && !report.phraseMarkers) {
                msg += "（範圍內無符合的段落標記）";
            }
            setStatus(msg + "。");
        }

        function updateSelected() {
            var comp = activeComp();
            if (!comp) throw new Error("請先開啟合成並選取要更新的 ChronoBeat 圖層。");
            var built = buildPlanAndOptions(comp);
            var report = ChronoBeatCore.updateSelectedInComp(comp, built.plan, built.options);
            saveSettings();
            var msg = "已更新 " + report.updated + " 個圖層，格線事件 " + report.events + " 個";
            if (report.compMarkers) msg += "，合成段落標記 " + report.compMarkers + " 個";
            setStatus(msg + "。");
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
                tapHint.text = "平均 " + bpmValue.toFixed(1) + " BPM (" + tapTimes.length + " 拍)";
                refreshControls();
            } else {
                tapHint.text = "再點一下…";
            }
        };

        detectBtn.onClick = function () {
            try {
                var comp = activeComp();
                if (!comp) throw new Error("請先開啟合成。");
                var found = collectMarkerTimesFromComp(comp);
                var result = ChronoBeatCore.detectBpmFromMarkers(found.times, currentDenominatorValue());
                setBpmField(bpmInput, result.bpm);
                tapHint.text = "測得 " + result.bpm.toFixed(1) + " BPM (誤差 " + result.spreadPct + "%)";
                refreshControls();
                setStatus("已從「" + found.sourceName + "」的 " + result.markers + " 個標記推算：" + result.bpm + " BPM。");
            } catch (e) {
                setStatus("錯誤：" + e.message);
            }
        };

        loadMidiBtn.onClick = function () {
            try { loadMidiFile(); } catch (e) { setStatus("錯誤：" + e.message); }
        };
        clearMidiBtn.onClick = clearMidi;

        pBtn2.onClick = function () { phraseInterval.text = "2"; refreshControls(); };
        pBtn4.onClick = function () { phraseInterval.text = "4"; refreshControls(); };
        pBtn8.onClick = function () { phraseInterval.text = "8"; refreshControls(); };
        pBtn16.onClick = function () { phraseInterval.text = "16"; refreshControls(); };

        chooseClickPathBtn.onClick = function () {
            try {
                var f = File.saveDialog("儲存節拍器 WAV 音軌", "WAV:*.wav");
                if (!f) return;
                var p = f.fsName;
                if (!/\.wav$/i.test(p)) p += ".wav";
                customClickPath = p;
                clickPathLabel.text = f.displayName || p;
            } catch (e) {
                setStatus("錯誤：" + e.message);
            }
        };
        autoClickPathBtn.onClick = function () {
            customClickPath = "";
            clickPathLabel.text = "自動（專案旁資料夾）";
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
            try { applyCurrent(); } catch (e) { setStatus("錯誤：" + e.message); }
        };
        updateButton.onClick = function () {
            try { updateSelected(); } catch (e) { setStatus("錯誤：" + e.message); }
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
            customClickPath = ""; clickPathLabel.text = "自動（專案旁資料夾）";
            startMenu.selection = 0; startCustom.text = "0";
            endMenu.selection = 0; endCustom.text = "16";
            gridUnit.selection = 0; subdivisions.text = "2"; snapFrames.value = false;
            makeGuide.value = true; makeMarkers.value = true; makeKeys.value = true;
            extraSliders.value = false; keyMode.selection = 0; holdDownbeats.value = true;
            makeVisual.value = true; styleMenu.selection = 3;
            tapTimes = []; tapHint.text = "每拍點一下";
            clearMidi();
            tabs.selection = manualTab;
            refreshComp();
            refreshControls();
            setStatus("已重設所有選項。");
        };

        w.onResizing = w.onResize = function () {
            try { this.layout.resize(); } catch (ignore) {}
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
            if (!docked) { w.center(); w.show(); }
            return w;
        } catch (e) {
            alert("ChronoBeat\n" + e.message);
            return null;
        }
    }

    // AE panels pass their dock host; running from File > Scripts passes no host.
    return open(thisObj);
})(typeof this === "undefined" ? null : this);
