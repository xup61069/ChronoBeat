// SPDX-License-Identifier: GPL-3.0-or-later
// Run with File > Scripts > Run Script File in After Effects.
(function () {
#include "midi.jsxinc"

    var MATCH = "ChronoBeat BPM Clock";
    var MAX_MARKERS = 5000;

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

    function filterMenu(parent, label, notes, field) {
        var items = [], seen = {}, i, value;
        for (i = 0; i < notes.length; i++) {
            value = notes[i][field];
            if (!seen[value]) {
                items.push(value);
                seen[value] = true;
            }
        }
        items.sort(function (a, b) { return a - b; });
        for (i = 0; i < items.length; i++) items[i] = String(items[i]);
        items.unshift("全部");
        parent.add("statictext", undefined, label);
        var menu = parent.add("dropdownlist", undefined, items);
        menu.selection = 0;
        return menu;
    }

    function selected(menu) {
        return menu.selection.index ? Number(menu.selection.text) : -1;
    }

    // One marker per simultaneous chord. Keep pitches, channels, and velocities.
    function collectMarkers(notes, start, end, track, channel, pitch) {
        var markers = [], i, n, group, time;
        for (i = 0; i < notes.length; i++) {
            n = notes[i];
            time = start + n.seconds;
            if (time >= end) break;
            if ((track >= 0 && n.track !== track) || (channel >= 0 && n.channel !== channel) ||
                (pitch >= 0 && n.note !== pitch)) continue;
            if (!group || group.time !== time) {
                if (markers.length === MAX_MARKERS) {
                    throw new Error("超過 5000 個標記，請縮小音軌、通道或音高範圍。");
                }
                group = {time: time, notes: []};
                markers.push(group);
            }
            group.notes.push(n.note + " (T" + n.track + " Ch" + n.channel + " V" + n.velocity + ")");
        }
        return markers;
    }

    function options(comp, name, midi) {
        var dialog = new Window("dialog", "ChronoBeat · 匯入 MIDI");
        dialog.alignChildren = ["fill", "top"];
        var first = midi.segments[0], meters = [], seen = {}, i, s, meter, changes = 0;
        for (i = 0; i < midi.segments.length; i++) {
            s = midi.segments[i];
            meter = s.numerator + "/" + s.denominator;
            if (!seen[meter]) {
                meters.push(meter);
                seen[meter] = true;
            }
            if (i && s.bpm !== midi.segments[i - 1].bpm) changes++;
        }
        dialog.add("statictext", undefined, name).characters = 48;
        dialog.add("statictext", undefined, midi.duration.toFixed(2) + " 秒    " +
                   first.bpm.toFixed(2) + " BPM 起    變速 " + changes + " 次    " + midi.notes.length + " 個音符");
        dialog.add("statictext", undefined, "拍號    " + meters.slice(0, 6).join("、") + (meters.length > 6 ? "…" : ""));
        var align = dialog.add("group");
        align.add("statictext", undefined, "第一拍");
        var placement = align.add("dropdownlist", undefined, ["合成起點", "目前時間（" + comp.time.toFixed(3) + " 秒）"]);
        placement.selection = 0;
        var summary = dialog.add("statictext", undefined, " ");
        summary.characters = 48;
        var addNotes = dialog.add("checkbox", undefined, "加入音符起點標記（同時發聲合併，最多 5000 個）");
        addNotes.enabled = midi.notes.length > 0;
        var filters = dialog.add("group");
        var track = filterMenu(filters, "音軌", midi.notes, "track");
        var channel = filterMenu(filters, "通道", midi.notes, "channel");
        var pitch = filterMenu(filters, "音高", midi.notes, "note");
        filters.enabled = false;
        var buttons = dialog.add("group");
        buttons.alignment = "right";
        buttons.add("button", undefined, "取消", {name: "cancel"});
        var accept = buttons.add("button", undefined, "新增節拍圖層", {name: "ok"});
        var result;
        function startTime() { return placement.selection.index ? comp.time : 0; }
        function refresh() {
            var room = comp.duration - startTime();
            summary.text = room < midi.duration ? "超出合成範圍的部分不會匯入。" :
                "MIDI 結束後沿用最後的拍號與速度，直到合成結尾。";
            filters.enabled = addNotes.value;
        }
        placement.onChange = refresh;
        addNotes.onClick = refresh;
        refresh();
        accept.onClick = function () {
            try {
                var start = startTime();
                if (start < 0 || start >= comp.duration) throw new Error("起點必須在合成時間內。");
                var markers = addNotes.value ? collectMarkers(midi.notes, start, comp.duration,
                    selected(track), selected(channel), selected(pitch)) : [];
                if (addNotes.value && !markers.length) throw new Error("範圍內沒有符合的音符，請調整篩選條件。");
                result = {start: start, markers: markers};
                dialog.close(1);
            } catch (e) {
                alert(e.message);
            }
        };
        return dialog.show() === 1 ? result : null;
    }

    function lane() { return {times: [], values: []}; }

    function append(row, time, value) {
        if (!isFinite(value) || Math.abs(value) > 1000000) throw new Error("拍數超出外掛範圍，請縮短匯入區段。");
        row.times.push(time);
        row.values.push(value);
    }

    // Total beats form a continuous, piecewise linear curve. New meters also
    // anchor the bar counter, including a cut through a partial old bar.
    function timing(segments, start, end) {
        var map = {bpm: lane(), beats: lane(), unit: lane(), total: lane(), origin: lane(), bar: lane()};
        var i, s, prev, time, unit;
        for (i = 0; i < segments.length; i++) {
            s = segments[i];
            time = start + s.seconds;
            if (time >= end) break;
            if (!prev || s.bpm !== prev.bpm) append(map.bpm, time, s.bpm);
            if (!prev || prev.numerator !== s.numerator || prev.denominator !== s.denominator) {
                unit = 2;
                while ((1 << (unit - 2)) < s.denominator) unit++;
                append(map.unit, time, unit);
                append(map.beats, time, s.numerator);
                append(map.origin, time, s.total - s.beat);
                append(map.bar, time, s.bar);
            }
            if (!prev || s.bpm !== prev.bpm || s.denominator !== prev.denominator ||
                    s.numerator !== prev.numerator) append(map.total, time, s.total);
            prev = s;
        }
        append(map.total, end, prev.total + (end - start - prev.seconds) * prev.bpm * prev.denominator / 240);
        return map;
    }

    function control(effect, id, label) {
        var match = MATCH + "-" + ("0000" + id).slice(-4);
        var p = id <= effect.numProperties ? effect.property(id) : null;
        if (p && p.name === label) return p;
        p = effect.property(match);
        if (p && p.name === label) return p;
        p = effect.property(label);
        if (p && p.name === label) return p;
        throw new Error("找不到「" + label + "」。請安裝支援 MIDI 的 ChronoBeat 原生版並重新啟動 AE。");
    }

    function writeKeys(p, row, mode) {
        if (row.times.length === 1) {
            p.setValue(row.values[0]);
            return;
        }
        p.setValuesAtTimes(row.times, row.values);
        if (p.numKeys !== row.times.length) throw new Error(p.name + " 的事件過密，AE 無法分辨相鄰時間。");
        for (var k = 1; k <= p.numKeys; k++) {
            if (p.keyInInterpolationType(k) !== mode || p.keyOutInterpolationType(k) !== mode) {
                p.setInterpolationTypeAtKey(k, mode, mode);
            }
        }
    }

    function apply(comp, name, map, settings) {
        var layer, source, effect, markers, i, note;
        var hold = KeyframeInterpolationType.HOLD;
        app.beginUndoGroup("ChronoBeat · 匯入 MIDI");
        try {
            layer = comp.layers.addSolid([0, 0, 0], "ChronoBeat · " + name, comp.width, comp.height,
                                         comp.pixelAspect, comp.duration);
            source = layer.source;
            layer.startTime = 0;
            layer.inPoint = settings.start;
            layer.outPoint = comp.duration;
            var effects = layer.property("ADBE Effect Parade");
            if (!effects.canAddProperty(MATCH)) throw new Error("請先安裝 ChronoBeat 原生外掛。");
            effect = effects.addProperty(MATCH);
            control(effect, 65, "Use MIDI Map").setValue(1);
            control(effect, 59, "Composite Over Source").setValue(0);
            writeKeys(control(effect, 2, "BPM"), map.bpm, hold);
            writeKeys(control(effect, 3, "Beats per Measure"), map.beats, hold);
            writeKeys(control(effect, 63, "Beat Unit"), map.unit, hold);
            writeKeys(control(effect, 66, "MIDI Total Beats"), map.total, KeyframeInterpolationType.LINEAR);
            writeKeys(control(effect, 67, "MIDI Beat Origin"), map.origin, hold);
            writeKeys(control(effect, 68, "MIDI Bar Index"), map.bar, hold);
            if (settings.markers.length) {
                markers = layer.property("ADBE Marker");
                for (i = 0; i < settings.markers.length; i++) {
                    note = settings.markers[i];
                    markers.setValueAtTime(note.time, new MarkerValue(note.notes.join(", ")));
                }
                if (markers.numKeys !== settings.markers.length) throw new Error("標記過密，請縮小音符篩選範圍。");
            }
        } catch (e) {
            if (layer) layer.remove();
            if (source && !source.usedIn.length) source.remove();
            throw e;
        } finally {
            app.endUndoGroup();
        }
    }

    try {
        var comp = app.project && app.project.activeItem;
        if (!(comp instanceof CompItem)) throw new Error("請先開啟要加入節拍圖層的合成。");
        var file = File.openDialog("選擇標準 MIDI 檔案", "MIDI:*.mid;*.midi", false);
        if (!file) return;
        var midi = readMidi(file);
        var settings = options(comp, file.displayName, midi);
        if (settings) apply(comp, file.displayName, timing(midi.segments, settings.start, comp.duration), settings);
    } catch (e) {
        alert("ChronoBeat\n" + e.message);
    }
}());
