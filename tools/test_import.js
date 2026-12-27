// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise the shared timing model and the built ScriptUI panel in a mock AE host.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.join(__dirname, '..');
const scripts = path.join(root, 'scripts');
const midiSource = fs.readFileSync(path.join(scripts, 'midi.jsxinc'), 'utf8');
const coreSource = fs.readFileSync(path.join(scripts, 'chronobeat_core.jsxinc'), 'utf8');
const demoBytes = fs.readFileSync(path.join(root, 'demo', 'Mixed-Meter.mid'));
const near = (a, b, e = 1e-7) => assert.ok(Math.abs(a - b) < e, `expected ${a} ≈ ${b}`);
const arr = value => Array.from(value);
const plain = value => JSON.parse(JSON.stringify(value));

function loadMidi() {
    const context = {};
    vm.runInNewContext(midiSource, context);
    return context.ChronoMidi.parse(demoBytes.toString('latin1'));
}
function loadCore(context = {}) {
    vm.runInNewContext(coreSource, context);
    return context.ChronoBeatCore;
}

// Manual timing: every supported denominator, odd bars, swing and range clipping.
const core = loadCore();
for (const denominator of [1, 2, 4, 8, 16, 32, 64]) {
    for (let numerator = 1; numerator <= 32; numerator++) {
        const beat = 60 / 120 * 4 / denominator;
        const end = beat * (numerator + .5);
        const plan = core.manualPlan({bpm: 120, numerator, denominator, subdivisions: 12, swing: 50,
            start: .125, end: .125 + end}, 'Beats');
        const events = plan.events;
        assert.ok(events.length >= numerator);
        assert.equal(events[0].time, .125);
        assert.equal(events[0].label, 'Beat 1.1');
        near(events[numerator].time, .125 + numerator * beat);
        assert.equal(events[numerator].bar, 1);
        assert.equal(events[numerator].label, 'Beat 2.1');
        assert.ok(events[events.length - 1].time < .125 + end);
    }
}
const bars = core.manualPlan({bpm: 120, numerator: 7, denominator: 8, subdivisions: 2,
    swing: 50, start: 0, end: 3}, 'Bars');
assert.deepEqual(arr(bars.events).map(e => e.time), [0, 1.75]);
assert.deepEqual(arr(bars.events).map(e => e.label), ['Bar 1 · 7/8', 'Bar 2 · 7/8']);
const sub = core.manualPlan({bpm: 120, numerator: 4, denominator: 4, subdivisions: 2,
    swing: 66.6667, start: 0, end: 1}, 'Subdivisions');
assert.deepEqual(arr(sub.events).map(e => e.time), [0, .3333335, .5, .8333335]);
assert.equal(sub.events[1].label, 'Bar 1 · Beat 1 · 2/2');
assert.deepEqual(arr(sub.events).map(e => e.total), [0, .5, 1, 1.5]);
for (const bad of [
    {bpm: 0, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 33, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 3, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 1.5, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 80, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 1, end: 1}
]) assert.throws(() => core.manualPlan(bad, 'Beats'), /必須|支援/);

// Mixed-meter MIDI: bars reset at the new meter, tempo ramps stay piecewise linear,
// and filtered Note On events share the correct grid-marker timestamp.
const demo = loadMidi();
const midiPlan = core.midiPlan(demo, {start: 0, end: 8, subdivisions: 2}, 'Bars',
    {track: 2, channel: 10, pitch: 36});
assert.deepEqual(arr(midiPlan.events).map(e => e.time), [0, 1.5, 3, 4.4, 7.4]);
assert.deepEqual(arr(midiPlan.events).map(e => e.label), ['Bar 1 · 3/4', 'Bar 2 · 6/8',
    'Bar 3 · 7/8', 'Bar 4 · 5/4', 'Bar 5 · 5/4']);
assert.deepEqual(arr(midiPlan.map.bpm.times), [0, 3, 4.4]);
assert.deepEqual(arr(midiPlan.map.bpm.values), [120, 150, 100]);
assert.deepEqual(arr(midiPlan.map.unit.values), [4, 5, 5, 4]);
assert.deepEqual(arr(midiPlan.map.total.times), [0, 1.5, 3, 4.4, 8]);
assert.deepEqual(arr(midiPlan.map.total.values), [0, 3, 9, 16, 22]);
assert.equal(midiPlan.markers.length, 4);
const allNotes = core.midiPlan(demo, {start: 0, end: 8, subdivisions: 2}, 'Subdivisions', null);
assert.equal(allNotes.markers.length, 0);
assert.equal(allNotes.events[0].label, 'Bar 1 · Beat 1 · 1/2');
const shifted = core.midiPlan(demo, {start: 1.25, end: 6, subdivisions: 2}, 'Beats',
    {track: 2, channel: 10, pitch: 36});
assert.equal(shifted.events[0].time, 1.25);
assert.equal(shifted.markers[0].time, 1.25);
assert.deepEqual(arr(shifted.map.total.times), [1.25, 2.75, 4.25, 5.65, 6]);
const meterChange = core.midiPlan(demo, {start: 0, end: 4.6, subdivisions: 4}, 'Subdivisions', null);
const around = arr(meterChange.events).filter(e => e.time >= 2.999);
assert.deepEqual(around.slice(0, 6).map(e => Number(e.time.toFixed(7))), [3, 3.05, 3.1, 3.15, 3.2, 3.25]);
assert.equal(around.find(e => Math.abs(e.time - 4.4) < 1e-7).label, 'Bar 4 · Beat 1 · 1/4');
assert.equal(around.find(e => Math.abs(e.time - 4.55) < 1e-7).label, 'Bar 4 · Beat 1 · 2/4');

function mockAE(opts = {}) {
    const state = {undo: 0, ended: 0, layers: []};
    class Property {
        constructor(name) { this.name = name; this.numKeys = 0; this.types = []; }
        setValue(value) { this.constant = value; }
        setValueAtTime(t, v) {
            this.times = (this.times || []).concat([t]); this.values = (this.values || []).concat([v]);
            this.numKeys = this.times.length;
        }
        setValuesAtTimes(times, values) {
            this.times = Array.from(times); this.values = Array.from(values);
            this.numKeys = times.length - (opts.collision ? 1 : 0); this.types = [];
        }
        keyInInterpolationType() { return 'BEZIER'; }
        keyOutInterpolationType() { return 'BEZIER'; }
        setInterpolationTypeAtKey(k, a, b) {
            assert.equal(a, b); this.types[k - 1] = b;
        }
    }
    const labels = {2: 'BPM', 3: 'Beats per Measure', 5: 'Animated BPM', 6: 'Beat Offset',
        9: 'Backdrop', 18: 'Guide Ticks', 20: 'Pulse Ring', 26: 'Hands', 33: 'Sweep Trail',
        38: 'Quadrant Dial', 49: 'Clock Readouts', 52: 'Quadrant Readouts', 59: 'Composite Over Source',
        61: 'Reverse', 62: 'Swing', 63: 'Beat Unit', 65: 'Use MIDI Map', 66: 'MIDI Total Beats',
        67: 'MIDI Beat Origin', 68: 'MIDI Bar Index', 70: 'Style'};
    function makeParams() {
        const props = {};
        for (const [id, label] of Object.entries(labels)) props[id] = new Property(label);
        return {props, effect: {
            numProperties: opts.oldPlugin ? 69 : 70,
            property(key) {
                if (typeof key === 'number') return props[key];
                if (String(key).includes('BPM Clock-')) return props[Number(String(key).slice(-4))];
                for (const id of Object.keys(labels)) if (labels[id] === key) return props[id];
                return null;
            }
        }};
    }
    class MarkerProp {
        constructor() { this.entries = []; }
        setValueAtTime(t, marker) {
            const old = this.entries.find(x => Math.abs(x.time - t) < 1e-7);
            if (old) Object.assign(old, {comment: marker.comment, duration: marker.duration});
            else this.entries.push({time: t, comment: marker.comment, duration: marker.duration});
        }
        get numKeys() { return this.entries.length; }
    }
    class SliderEffect {
        constructor() { this.numProperties = 1; this.slider = new Property('Slider'); }
        property(id) { return id === 1 || id === 'ADBE Slider Control-0001' ? this.slider : null; }
    }
    class Layer {
        constructor() {
            this.source = {usedIn: [this], remove() { state.sourceRemoved = (state.sourceRemoved || 0) + 1; }};
            this.marker = new MarkerProp();
            this.position = new Property('Position'); this.anchor = new Property('Anchor Point');
            this.params = makeParams(); this.slider = null; this.removed = false;
            this.transform = {property: key => key === 'ADBE Position' ? this.position :
                key === 'ADBE Anchor Point' ? this.anchor : assert.fail('unknown transform ' + key)};
            this.parade = {
                canAddProperty: id => id === 'ChronoBeat BPM Clock' ? !opts.noPlugin && !opts.oldPlugin : true,
                addProperty: id => {
                    if (id === 'ADBE Slider Control') { this.slider = new SliderEffect(); return this.slider; }
                    assert.equal(id, 'ChronoBeat BPM Clock'); return this.params.effect;
                }
            };
        }
        property(key) {
            if (key === 'ADBE Marker') return this.marker;
            if (key === 'ADBE Transform Group') return this.transform;
            if (key === 'ADBE Effect Parade') return this.parade;
            assert.fail('unknown layer property ' + key);
        }
        remove() {
            this.removed = true; this.source.usedIn = [];
            const i = comp._layers.indexOf(this); if (i >= 0) comp._layers.splice(i, 1);
        }
    }
    class CompItem {
        constructor() {
            this.name = 'Test Comp'; this.duration = opts.duration || 6; this.time = 1;
            this.workAreaStart = .5; this.workAreaDuration = 4; this.width = 1920; this.height = 1080;
            this.pixelAspect = 1; this._layers = [];
            this.layers = {addShape: () => { const layer = new Layer(); this._layers.push(layer);
                state.layers.push(layer); return layer; }};
        }
    }
    const comp = new CompItem();
    const settings = {};
    const context = {CompItem, MarkerValue: function (comment) { this.comment = comment; this.duration = 0; },
        KeyframeInterpolationType: {HOLD: 'HOLD', LINEAR: 'LINEAR'},
        app: {project: {activeItem: comp}, beginUndoGroup() { state.undo++; }, endUndoGroup() { state.ended++; },
            settings: {haveSetting: (s, k) => Object.hasOwn(settings, s + k),
                getSetting: (s, k) => settings[s + k], saveSetting: (s, k, v) => { settings[s + k] = v; }}},
        alert: msg => { state.alert = msg; }
    };
    context.ChronoBeatCore = loadCore(context);
    return {context, comp, state};
}

// Shared layer creation: guide keyframes and the native visual use one timeline.
{
    const host = mockAE();
    const plan = host.context.ChronoBeatCore.manualPlan({bpm: 120, numerator: 4, denominator: 4,
        subdivisions: 2, swing: 50, start: .25, end: 1.25}, 'Subdivisions');
    host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: true, markers: true, keys: true, createVisual: true, styleIndex: 3});
    assert.equal(host.comp._layers.length, 2);
    const [guide, visual] = host.comp._layers;
    assert.equal(guide.marker.entries.length, 4);
    assert.deepEqual(guide.position.times, [.25, .5, .75, 1]);
    assert.deepEqual(plain(guide.position.values), [[0, 0], [.5, 0], [1, 0], [1.5, 0]]);
    assert.deepEqual(plain(guide.slider.slider.values), [0, .5, 1, 1.5]);
    assert.equal(guide.marker.entries[0].comment, 'Bar 1 · Beat 1 · 1/2');
    near(guide.marker.entries[0].duration, .25);
    assert.equal(guide.guideLayer, true);
    assert.equal(visual.params.props[70].constant, 2); // native popup Timeline
    assert.equal(visual.params.props[63].constant, 4); // 1/4
    near(visual.params.props[6].constant, -.5); // start .25s at 120 BPM: -0.5 beat
    assert.equal(host.state.undo, host.state.ended);
    assert.equal(host.state.ended, 1);
}
{
    // A long composition can exceed the native +/-64 beat offset slider. Use
    // the same explicit total-beat map as MIDI rather than silently clamping.
    const host = mockAE({duration: 50});
    const plan = host.context.ChronoBeatCore.manualPlan({bpm: 120, numerator: 4, denominator: 4,
        subdivisions: 2, swing: 57, start: 40, end: 44}, 'Beats');
    host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: false, markers: false, keys: false, createVisual: true, styleIndex: 0});
    assert.equal(host.comp._layers.length, 1);
    const visual = host.comp._layers[0];
    assert.equal(visual.params.props[65].constant, 1);
    assert.equal(visual.params.props[6].constant, undefined);
    assert.deepEqual(Array.from(visual.params.props[66].times), [40, 44]);
    assert.deepEqual(Array.from(visual.params.props[66].values), [0, 8]);
    assert.equal(visual.params.props[62].constant, 57);
}
{
    const host = mockAE({duration: 8});
    const plan = host.context.ChronoBeatCore.midiPlan(demo, {start: 0, end: 8, subdivisions: 2},
        'Bars', {track: 2, channel: 10, pitch: 36});
    host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: true, markers: true, keys: true, createVisual: true, styleIndex: 6});
    assert.equal(host.comp._layers.length, 2);
    const [guide, visual] = host.comp._layers;
    assert.equal(guide.marker.entries.length, 5); // note filter marks coincide with bars
    assert.equal(guide.marker.entries[0].comment, 'Bar 1 · 3/4 | ♪ 36 (T2 Ch10 V120)');
    assert.ok(guide.marker.entries[1].comment.includes('♪ 36'));
    assert.deepEqual(visual.params.props[66].times, [0, 1.5, 3, 4.4, 8]);
    assert.deepEqual(visual.params.props[66].values, [0, 3, 9, 16, 22]);
    assert.equal(visual.params.props[70].constant, 5); // Pendulum
    assert.equal(visual.params.props[65].constant, 1);
}
for (const opts of [{noPlugin: true}, {oldPlugin: true}, {collision: true}]) {
    const host = mockAE(opts);
    const plan = host.context.ChronoBeatCore.manualPlan({bpm: 120, numerator: 4, denominator: 4,
        subdivisions: 2, swing: 50, start: 0, end: 2}, 'Beats');
    assert.throws(() => host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: true, markers: true, keys: true, createVisual: true, styleIndex: 0}),
        /安裝|無法分辨/);
    assert.equal(host.comp._layers.length, 0);
    assert.equal(host.state.undo, host.state.ended);
}

// ScriptUI panel: default action builds guide + Timeline visual; MIDI load uses
// the same button; all failures stay in the panel status and roll back layers.
function runPanel(opts = {}) {
    const host = mockAE(opts);
    let lastWindow = null;
    class Control {
        constructor(type, text, options) {
            this.type = type; this.text = text; this.children = []; this.items = []; this.value = false;
            this.enabled = true; this.alignment = []; this.preferredSize = {};
            this.layout = {layout() {}, resize() {}}; this._selection = null;
            if (type === 'dropdownlist' && Array.isArray(text)) {
                this.text = '';
                for (const label of text) this.items.push({text: label, toString() { return label; }});
            }
            if (options && options.name === 'ok') this.ok = true;
        }
        add(type, pos, text, options) {
            const c = new Control(type, text, options);
            if (type === 'item') this.items.push({text: String(text)});
            else this.children.push(c);
            if (type === 'tab' && this.type === 'tabbedpanel' && !this._selection) this._selection = c;
            return c;
        }
        remove(item) {
            const i = this.items.indexOf(item); if (i >= 0) this.items.splice(i, 1);
        }
        get selection() { return this._selection; }
        set selection(value) {
            if (typeof value === 'number') {
                assert.ok(this.items[value], `missing menu item ${value} in ${this.text}`);
                this._selection = {index: value, text: this.items[value].text || this.items[value]};
            } else this._selection = value;
        }
    }
    class Window extends Control {
        constructor(type, title) { super('window', title); this.title = title; lastWindow = this; }
        show() { this.shown = true; } center() {}
    }
    class Panel extends Control { constructor() { super('panel'); } }
    const file = {displayName: 'Mixed-Meter.mid', length: demoBytes.length, open: () => true,
        seek() {}, read() { assert.equal(this.encoding, 'BINARY'); return demoBytes.toString('latin1'); },
        close() { this.closed = true; }};
    Object.assign(host.context, {Window, Panel, File: {openDialog: () => file}});
    host.context.ChronoMidi = (() => { const c = {}; vm.runInNewContext(midiSource, c); return c.ChronoMidi; })();
    const src = process.argv[2] ? fs.readFileSync(process.argv[2], 'utf8') :
        fs.readFileSync(path.join(scripts, 'ChronoBeat.jsx'), 'utf8')
            .replace('#include "midi.jsxinc"', () => midiSource)
            .replace('#include "chronobeat_core.jsxinc"', () => coreSource);
    vm.runInNewContext(src, host.context, {filename: 'ChronoBeat.jsx'});
    assert.equal(host.state.alert, undefined);
    assert.ok(lastWindow && lastWindow.shown);
    return {host, window: lastWindow, controls: lastWindow._chronobeat};
}
{
    const run = runPanel();
    run.controls.applyButton.onClick();
    assert.match(run.controls.status.text, /^已建立 2 個圖層/);
    assert.equal(run.host.comp._layers.length, 2);
    assert.equal(run.host.comp._layers[1].params.props[70].constant, 2); // Timeline
    assert.equal(run.host.comp._layers[0].marker.entries.length, 12);
}
{
    const run = runPanel();
    const c = run.controls;
    c.tabs.selection = c.midiTab;
    c.loadMidi.onClick();
    assert.equal(c.midiFileLabel.text, 'Mixed-Meter.mid');
    assert.match(c.midiSummary.text, /3\/4/); assert.match(c.midiSummary.text, /7\/8/);
    c.noteMarkers.value = true; c.noteMarkers.onClick();
    c.trackMenu.selection = 1; // track 2 (only tracks with notes are listed)
    c.channelMenu.selection = 1; // channel 10
    c.pitchMenu.selection = 1; // first MIDI pitch (36)
    c.makeVisual.value = false; c.makeVisual.onClick();
    c.applyButton.onClick();
    assert.match(c.status.text, /^已建立 1 個圖層/);
    assert.equal(run.host.comp._layers.length, 1);
    const marker = run.host.comp._layers[0].marker.entries;
    assert.ok(marker.some(x => x.comment.includes('♪ 36')));
    assert.equal(marker.filter(x => x.comment.includes('♪ 36')).length, 4);
}
{
    const run = runPanel({noPlugin: true});
    run.controls.applyButton.onClick();
    assert.match(run.controls.status.text, /^錯誤：/);
    assert.match(run.controls.status.text, /安裝/);
    assert.equal(run.host.comp._layers.length, 0);
    assert.equal(run.host.state.undo, run.host.state.ended);
}
{
    const run = runPanel();
    const c = run.controls;
    c.startMenu.selection = 1; // playhead at 1s
    c.endMenu.selection = 1; // work area ends at 4.5s
    c.makeVisual.value = false; c.makeVisual.onClick();
    c.applyButton.onClick();
    assert.match(c.status.text, /^已建立 1 個圖層/);
    const entries = run.host.comp._layers[0].marker.entries;
    assert.equal(entries[0].time, 1);
    assert.ok(entries[entries.length - 1].time < 4.5);
    const bad = runPanel();
    bad.host.comp.time = bad.host.comp.duration;
    bad.controls.startMenu.selection = 1;
    bad.controls.applyButton.onClick();
    assert.match(bad.controls.status.text, /^錯誤：開始時間/);
    assert.equal(bad.host.comp._layers.length, 0);
}
console.log('PASS: shared grid timing, 224 meter combinations, mixed MIDI, guide keys, visual alignment, rollback and ScriptUI panel');
