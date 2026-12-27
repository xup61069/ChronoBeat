// SPDX-License-Identifier: GPL-3.0-or-later
// Dockable After Effects panel: Beat Grid, MIDI import and ChronoBeat visuals.
(function (thisObj) {
#include "midi.jsxinc"
#include "chronobeat_core.jsxinc"

    var TITLE = "ChronoBeat · Beat Grid + MIDI";
    var STYLES = ["Clock", "Sound Sync", "Hybrid", "Timeline", "Orbit", "Bounce", "Pendulum"];
    var DENOMS = ["1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64"];
    var GRID_UNITS = ["Beats", "Bars", "Subdivisions"];
    var midi = null, midiName = "", tapTimes = [];
    var panel = null;

    function setting(key, fallback) {
        try {
            if (app.settings && app.settings.haveSetting("ChronoBeatPanel", key)) {
                return app.settings.getSetting("ChronoBeatPanel", key);
            }
        } catch (ignore) {}
        return fallback;
    }

    function remember(key, value) {
        try { if (app.settings) app.settings.saveSetting("ChronoBeatPanel", key, String(value)); } catch (ignore) {}
    }

    function readMidi(file) {
        if (file.length > 16 * 1024 * 1024) throw new Error("檔案超過 16 MiB，請先匯出需要的音軌。");
        if (!file.open("r")) throw new Error("無法開啟檔案。" + file.error);
        var data;
        try {
            file.encoding = "BINARY";
            file.seek(0);
            data = file.read();
            if (file.error || data.length !== file.length) throw new Error("無法完整讀取 MIDI 檔案。" + file.error);
        } finally {
            file.close();
        }
        return ChronoMidi.parse(data);
    }

    function activeComp() {
        return app.project && app.project.activeItem instanceof CompItem ? app.project.activeItem : null;
    }

    function makeFilter(parent, label, notes, field) {
        var items = [], seen = {}, i, value;
        for (i = 0; i < notes.length; i++) {
            value = notes[i][field];
            if (!seen[value]) { items.push(value); seen[value] = true; }
        }
        items.sort(function (a, b) { return a - b; });
        for (i = 0; i < items.length; i++) items[i] = String(items[i]);
        items.unshift("All");
        parent.add("statictext", undefined, label);
        var menu = parent.add("dropdownlist", undefined, items);
        menu.selection = 0;
        return menu;
    }

    function selectedFilter(menu) {
        return menu && menu.selection && menu.selection.index ? Number(menu.selection.text) : -1;
    }

    function controlWidth(control, width) {
        try { control.preferredSize.width = width; } catch (ignore) {}
        return control;
    }

    function buildPanel(host) {
        var docked = typeof Panel !== "undefined" && host instanceof Panel;
        var w = docked ? host : new Window("palette", TITLE, undefined, {resizeable:false});
        panel = w;
        w.alignChildren = ["fill", "top"];
        w.margins = 12;
        w.spacing = 8;

        var head = w.add("group");
        head.orientation = "row";
        head.alignChildren = ["fill", "center"];
        var compLabel = head.add("statictext", undefined, "目前合成：請先開啟合成");
        compLabel.alignment = ["fill", "center"];
        var refresh = head.add("button", undefined, "重新整理");
        refresh.preferredSize.width = 76;

        var tabs = w.add("tabbedpanel");
        tabs.alignChildren = ["fill", "top"];
        var manualTab = tabs.add("tab", undefined, "手動節拍");
        manualTab.alignChildren = ["fill", "top"];
        manualTab.margins = 10;
        manualTab.spacing = 8;

        var tempo = manualTab.add("group");
        tempo.orientation = "row";
        tempo.alignChildren = ["left", "center"];
        tempo.add("statictext", undefined, "BPM");
        var bpm = controlWidth(tempo.add("edittext", undefined, setting("bpm", "120")), 72);
        var tap = tempo.add("button", undefined, "Tap Tempo");
        tap.preferredSize.width = 82;
        var tapHint = tempo.add("statictext", undefined, "連續點擊取平均");

        var meter = manualTab.add("group");
        meter.orientation = "row";
        meter.alignChildren = ["left", "center"];
        meter.add("statictext", undefined, "拍號");
        var numerator = controlWidth(meter.add("edittext", undefined, setting("numerator", "4")), 42);
        meter.add("statictext", undefined, "/");
        var denominator = meter.add("dropdownlist", undefined, DENOMS);
        var savedDen = Number(setting("denominator", "4"));
        var denValues = [1, 2, 4, 8, 16, 32, 64], denIndex = 0;
        for (var d = 0; d < denValues.length; d++) if (denValues[d] === savedDen) denIndex = d;
        denominator.selection = denIndex;
        meter.add("statictext", undefined, "     Swing %（50–75）");
        var swing = controlWidth(meter.add("edittext", undefined, setting("swing", "50")), 46);

        var manualInfo = manualTab.add("statictext", undefined, "手動 BPM 會建立固定速度；需要變速或變拍請載入 MIDI。");
        manualInfo.characters = 46;

        var midiTab = tabs.add("tab", undefined, "MIDI 檔案");
        midiTab.alignChildren = ["fill", "top"];
        midiTab.margins = 10;
        midiTab.spacing = 7;
        var fileRow = midiTab.add("group");
        fileRow.orientation = "row";
        fileRow.alignChildren = ["left", "center"];
        var loadMidi = fileRow.add("button", undefined, "載入 MIDI…");
        loadMidi.preferredSize.width = 94;
        var midiFileLabel = fileRow.add("statictext", undefined, "尚未載入");
        midiFileLabel.characters = 32;
        var midiSummary = midiTab.add("statictext", undefined, "選擇標準 MIDI（格式 0／1）以取得速度與拍號。");
        midiSummary.characters = 48;
        midiSummary.preferredSize.height = 46;
        var notesRow = midiTab.add("group");
        notesRow.orientation = "row";
        var noteMarkers = notesRow.add("checkbox", undefined, "加入音符起點標記");
        noteMarkers.value = false;
        var filters = midiTab.add("group");
        filters.enabled = false;
        var trackMenu = makeFilter(filters, "音軌", [], "track");
        var channelMenu = makeFilter(filters, "通道", [], "channel");
        var pitchMenu = makeFilter(filters, "音高", [], "note");
        var noteHint = midiTab.add("statictext", undefined, "同時發聲的音符合併成一個標記，最多 5000 個。");
        noteHint.characters = 46;
        try { tabs.selection = manualTab; } catch (ignoreTabs) {}

        var range = w.add("group");
        range.orientation = "row";
        range.alignChildren = ["left", "center"];
        range.add("statictext", undefined, "範圍");
        var startMenu = range.add("dropdownlist", undefined, ["合成起點", "目前時間", "工作區起點"]);
        startMenu.selection = 0;
        range.add("statictext", undefined, "至");
        var endMenu = range.add("dropdownlist", undefined, ["合成結尾", "工作區結尾"]);
        endMenu.selection = 0;

        var gridGroup = w.add("group");
        gridGroup.orientation = "row";
        gridGroup.alignChildren = ["left", "center"];
        gridGroup.add("statictext", undefined, "格線單位");
        var gridUnit = gridGroup.add("dropdownlist", undefined, GRID_UNITS);
        gridUnit.selection = Number(setting("unit", "0"));
        gridGroup.add("statictext", undefined, "每拍細分");
        var subdivisions = controlWidth(gridGroup.add("edittext", undefined, setting("subdivisions", "2")), 38);

        var guideGroup = w.add("group");
        guideGroup.alignChildren = ["fill", "left"];
        var makeGuide = guideGroup.add("checkbox", undefined, "建立拍點格線圖層");
        makeGuide.value = setting("makeGuide", "1") === "1";
        var keyRow = guideGroup.add("group");
        keyRow.orientation = "row";
        var makeMarkers = keyRow.add("checkbox", undefined, "時間軸標記");
        makeMarkers.value = setting("makeMarkers", "1") === "1";
        var makeKeys = keyRow.add("checkbox", undefined, "關鍵影格（Position／Anchor／Beat Position）");
        makeKeys.value = setting("makeKeys", "1") === "1";

        var visualGroup = w.add("group");
        visualGroup.orientation = "row";
        visualGroup.alignChildren = ["left", "center"];
        var makeVisual = visualGroup.add("checkbox", undefined, "同時建立 ChronoBeat 視覺");
        makeVisual.value = setting("makeVisual", "1") === "1";
        var styleMenu = visualGroup.add("dropdownlist", undefined, STYLES);
        styleMenu.selection = Number(setting("style", "3"));

        var actions = w.add("group");
        actions.orientation = "row";
        actions.alignChildren = ["fill", "center"];
        var applyButton = actions.add("button", undefined, "套用至目前合成", {name:"ok"});
        var clearButton = actions.add("button", undefined, "重設");
        var status = w.add("statictext", undefined, " " );
        status.characters = 50;

        var controls = {bpm:bpm, tap:tap, numerator:numerator, denominator:denominator, swing:swing,
            loadMidi:loadMidi, noteMarkers:noteMarkers, filters:filters, trackMenu:trackMenu,
            channelMenu:channelMenu, pitchMenu:pitchMenu, startMenu:startMenu, endMenu:endMenu,
            gridUnit:gridUnit, subdivisions:subdivisions, makeGuide:makeGuide,
            makeMarkers:makeMarkers, makeKeys:makeKeys, makeVisual:makeVisual,
            styleMenu:styleMenu, applyButton:applyButton, clearButton:clearButton, status:status,
            compLabel:compLabel, refresh:refresh, midiSummary:midiSummary, midiFileLabel:midiFileLabel,
            manualTab:manualTab, midiTab:midiTab, tabs:tabs};

        function setStatus(text) { status.text = text; }

        function refreshComp() {
            var comp = activeComp();
            compLabel.text = comp ? "合成：" + comp.name + " · " + comp.duration.toFixed(2) + " 秒" :
                "目前合成：請先開啟合成";
        }

        function refreshControls() {
            subdivisions.enabled = gridUnit.selection.index === 2;
            makeMarkers.enabled = makeKeys.enabled = makeGuide.value;
            noteMarkers.enabled = makeGuide.value && !!midi;
            filters.enabled = !!midi && noteMarkers.value && makeGuide.value;
            styleMenu.enabled = makeVisual.value;
        }

        function resetFilters() {
            var menus = [trackMenu, channelMenu, pitchMenu];
            var fields = ["track", "channel", "note"];
            for (var i = 0; i < menus.length; i++) {
                while (menus[i].items && menus[i].items.length) menus[i].remove(menus[i].items[0]);
                var items = [], seen = {}, j, value;
                for (j = 0; j < midi.notes.length; j++) {
                    value = midi.notes[j][fields[i]];
                    if (!seen[value]) { items.push(value); seen[value] = true; }
                }
                items.sort(function (a, b) { return a - b; });
                items.unshift("All");
                for (j = 0; j < items.length; j++) menus[i].add("item", undefined, String(items[j]));
                if (items.length) menus[i].selection = 0;
            }
        }

        function loadMidiFile() {
            var file = File.openDialog("選擇標準 MIDI 檔案", "MIDI:*.mid;*.midi", false);
            if (!file) return;
            var parsed = readMidi(file);
            midi = parsed;
            midiName = file.displayName;
            midiFileLabel.text = midiName;
            var first = midi.segments[0], meters = [], seen = {}, changes = 0, i, s, label;
            for (i = 0; i < midi.segments.length; i++) {
                s = midi.segments[i];
                label = s.numerator + "/" + s.denominator;
                if (!seen[label]) { seen[label] = true; meters.push(label); }
                if (i && s.bpm !== midi.segments[i - 1].bpm) changes++;
            }
            midiSummary.text = midi.duration.toFixed(2) + " 秒 · " + first.bpm.toFixed(2) +
                " BPM 起 · 變速 " + changes + " 次 · " + midi.notes.length + " 個音符\r拍號：" +
                meters.slice(0, 5).join("、") + (meters.length > 5 ? "…" : "");
            resetFilters();
            refreshControls();
            setStatus("已載入 " + midiName + "；按「套用」建立格線。");
        }

        function resolveRange(comp) {
            var starts = [0, comp.time, comp.workAreaStart];
            var ends = [comp.duration, comp.workAreaStart + comp.workAreaDuration];
            var start = starts[startMenu.selection.index], end = ends[endMenu.selection.index];
            ChronoBeatCore.validateRange(start, end);
            return {start: start, end: end};
        }

        function readNumber(control, label) {
            var text = String(control.text).replace(/^\s+|\s+$/g, "");
            var value = Number(text);
            if (!isFinite(value) || text === "" || value < 0) throw new Error(label + " 必須是大於零的數字。");
            return value;
        }

        function applyCurrent() {
            var comp = activeComp();
            if (!comp) throw new Error("請先開啟要建立格線的合成。");
            var bounds = resolveRange(comp), plan, options;
            var unit = GRID_UNITS[gridUnit.selection.index];
            var subs = Number(String(subdivisions.text).replace(/^\s+|\s+$/g, ""));
            if (tabs.selection === manualTab) {
                var input = {bpm: Number(String(bpm.text).replace(/^\s+|\s+$/g, "")),
                    numerator: Number(String(numerator.text).replace(/^\s+|\s+$/g, "")),
                    denominator: Number(DENOMS[denominator.selection.index].split("/")[1]),
                    subdivisions: subs, swing: Number(String(swing.text).replace(/^\s+|\s+$/g, "")),
                    start: bounds.start, end: bounds.end};
                plan = ChronoBeatCore.manualPlan(input, unit);
            } else {
                if (!midi) throw new Error("請先按「載入 MIDI…」選擇檔案。");
                plan = ChronoBeatCore.midiPlan(midi, {start: bounds.start, end: bounds.end, subdivisions: subs},
                    unit, noteMarkers.value && makeGuide.value ? {track:selectedFilter(trackMenu),
                    channel:selectedFilter(channelMenu), pitch:selectedFilter(pitchMenu)} : null);
                if (noteMarkers.value && makeGuide.value && !plan.markers.length)
                    throw new Error("範圍內沒有符合篩選的音符。");
            }
            options = {createGuide:makeGuide.value, markers:makeMarkers.value, keys:makeKeys.value,
                       createVisual:makeVisual.value, styleIndex:styleMenu.selection.index};
            if (!options.createGuide && !options.createVisual)
                throw new Error("請至少建立格線圖層或 ChronoBeat 視覺圖層。");
            var report = ChronoBeatCore.applyToComp(comp, plan, options);
            remember("bpm", bpm.text); remember("numerator", numerator.text);
            remember("denominator", denominatorValue(denominator.selection.index));
            remember("swing", swing.text); remember("unit", gridUnit.selection.index);
            remember("subdivisions", subdivisions.text); remember("makeGuide", makeGuide.value ? "1" : "0");
            remember("makeMarkers", makeMarkers.value ? "1" : "0"); remember("makeKeys", makeKeys.value ? "1" : "0");
            remember("makeVisual", makeVisual.value ? "1" : "0"); remember("style", styleMenu.selection.index);
            setStatus("已建立 " + report.layers + " 個圖層，格線事件 " + report.events + " 個。");
        }

        function denominatorValue(index) {
            return ["1", "2", "4", "8", "16", "32", "64"][index];
        }

        refresh.onClick = function () { refreshComp(); refreshControls(); };
        tap.onClick = function () {
            var now = new Date().getTime() / 1000;
            if (tapTimes.length && now - tapTimes[tapTimes.length - 1] > 2.5) tapTimes = [];
            tapTimes.push(now);
            if (tapTimes.length > 5) tapTimes.shift();
            if (tapTimes.length >= 2) {
                var bpmValue = 60 * (tapTimes.length - 1) / (tapTimes[tapTimes.length - 1] - tapTimes[0]);
                bpm.text = String(Math.round(bpmValue * 100) / 100);
                tapHint.text = "平均 " + bpmValue.toFixed(1) + " BPM";
            } else tapHint.text = "再點一下";
        };
        loadMidi.onClick = function () {
            try { loadMidiFile(); } catch (e) { setStatus("錯誤：" + e.message); }
        };
        gridUnit.onChange = refreshControls;
        makeGuide.onClick = refreshControls;
        noteMarkers.onClick = refreshControls;
        makeVisual.onClick = refreshControls;
        applyButton.onClick = function () {
            try { applyCurrent(); } catch (e) { setStatus("錯誤：" + e.message); }
        };
        clearButton.onClick = function () {
            bpm.text = "120"; numerator.text = "4"; denominator.selection = 2; swing.text = "50";
            gridUnit.selection = 0; subdivisions.text = "2"; makeGuide.value = true;
            makeVisual.value = true; makeMarkers.value = true; makeKeys.value = true;
            styleMenu.selection = 3; noteMarkers.value = false; midi = null; midiName = "";
            midiFileLabel.text = "尚未載入"; midiSummary.text = "選擇標準 MIDI（格式 0／1）以取得速度與拍號。";
            tapTimes = []; tapHint.text = "連續點擊取平均"; refreshControls(); refreshComp();
            setStatus("已重設選項。");
        };

        refreshComp();
        refreshControls();
        try { panel._chronobeat = controls; } catch (ignoreControls) {}
        try { panel.layout.layout(true); panel.layout.resize(); } catch (ignore) {}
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
