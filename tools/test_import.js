// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise ES3 compatibility, MIDI summary, phrase markers, BPM detection,
// clicktrack WAV synthesis, frame snapping, guide/visual/click layer creation,
// in-place updates, rollback, and the rewritten ScriptUI panel in a mock AE host.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.join(__dirname, '..');
const scripts = path.join(root, 'scripts');
const midiSource = fs.readFileSync(path.join(scripts, 'midi.jsxinc'), 'utf8');
const clickSource = fs.readFileSync(path.join(scripts, 'clicktrack.jsxinc'), 'utf8');
const coreSource = fs.readFileSync(path.join(scripts, 'chronobeat_core.jsxinc'), 'utf8');
const demoBytes = fs.readFileSync(path.join(root, 'demo', 'Mixed-Meter.mid'));
const near = (a, b, e = 1e-7) => assert.ok(Math.abs(a - b) < e, `expected ${a} ≈ ${b}`);
const arr = value => Array.from(value);
const plain = value => JSON.parse(JSON.stringify(value));

// 1. Static ES3 guard across every script source (excluding comments/strings).
function stripCommentsAndStrings(src) {
    return src
        .replace(/\/\/[^\r\n]*/g, '')
        .replace(/\/\*[\s\S]*?\*\//g, '')
        .replace(/"(?:\\.|[^"\\])*"/g, '""')
        .replace(/'(?:\\.|[^'\\])*'/g, "''");
}
for (const name of ['midi.jsxinc', 'clicktrack.jsxinc', 'chronobeat_core.jsxinc', 'ChronoBeat.jsx']) {
    const raw = fs.readFileSync(path.join(scripts, name), 'utf8');
    const code = stripCommentsAndStrings(raw);
    for (const [label, pattern] of [
        ['let/const', /\b(?:let|const)\s+[A-Za-z_$]/],
        ['arrow fn', /=>/],
        ['template literal', /`/],
        ['forEach/map/filter/includes/find', /\.(?:forEach|map|filter|includes|find|findIndex|some|every|trim|startsWith|endsWith)\s*\(/],
        ['Object.keys/assign', /\bObject\.(?:keys|values|entries|assign|hasOwn)\b/],
        ['class decl', /\bclass\s+[A-Za-z_$]/],
        ['JSON global', /\bJSON\./],
        ['optional chaining/nullish', /\?\.|\?\?/],
        ['trailing comma', /,\s*[\]}]/],
        ['chained ternary (AE ExtendScript quirk)', /\?[^:?;\r\n,]+:[^:?;\r\n,]+\?/]
    ]) {
        assert.ok(!pattern.test(code), `ES3 violation (${label}) in scripts/${name}`);
    }
}

function loadEngine(context = {}) {
    vm.runInNewContext(midiSource, context, {filename: 'midi.jsxinc'});
    vm.runInNewContext(clickSource, context, {filename: 'clicktrack.jsxinc'});
    vm.runInNewContext(coreSource, context, {filename: 'chronobeat_core.jsxinc'});
    return context;
}

const eng = loadEngine();
const core = eng.ChronoBeatCore;
const midiMod = eng.ChronoMidi;
const clickMod = eng.ChronoBeatClick;
const demo = midiMod.parse(demoBytes.toString('latin1'));

// 2. MIDI note names & summary helper.
assert.equal(midiMod.noteName(36), 'C2');
assert.equal(midiMod.noteName(60), 'C4');
assert.equal(midiMod.noteName(69), 'A4');
const summary = midiMod.summarize(demo);
assert.equal(summary.noteCount, demo.notes.length);
assert.deepEqual(arr(summary.meters), ['3/4', '6/8', '7/8', '5/4']);
assert.ok(summary.bars >= 4);
assert.equal(summary.minBpm, 100);
assert.equal(summary.maxBpm, 150);

// 3. Manual timing: every supported denominator, odd bars, swing and range clipping.
for (const denominator of [1, 2, 4, 8, 16, 32, 64]) {
    for (let numerator = 1; numerator <= 32; numerator++) {
        const beat = 60 / 120 * 4 / denominator;
        const end = beat * (numerator + 0.5);
        const plan = core.manualPlan({
            bpm: 120, numerator, denominator, subdivisions: 12, swing: 50,
            start: 0.125, end: 0.125 + end
        }, 'Beats');
        const events = plan.events;
        assert.ok(events.length >= numerator);
        assert.equal(events[0].time, 0.125);
        assert.equal(events[0].label, '1.1');
        near(events[numerator].time, 0.125 + numerator * beat);
        assert.equal(events[numerator].bar, 1);
        assert.equal(events[numerator].label, '2.1');
        assert.ok(events[events.length - 1].time < 0.125 + end);
        assert.ok(plan.bars.length >= 2);
        const simulated = {duration: end, notes: [], segments: [
            {seconds: 0, total: 0, beat: 0, bar: 0, bpm: 120, numerator, denominator}
        ]};
        near(core.midiBarEnd(simulated, 2), 2 * beat * numerator);
        near(core.detectBpmFromMarkers([0, beat, 2 * beat], denominator).bpm, 120);
        const fromMidi = core.midiPlan(simulated, {start: 0.125, end: 0.125 + end, subdivisions: 12}, 'Beats', null);
        assert.deepEqual(arr(fromMidi.events).map(e => e.label), arr(events).map(e => e.label));
        const clicks = clickMod.buildEvents(fromMidi, {phraseAccent: false});
        assert.equal(clicks[numerator].role, 'bar');
        near(clicks[numerator].time, events[numerator].time);
    }
}

const bars = core.manualPlan({
    bpm: 120, numerator: 7, denominator: 8, subdivisions: 2,
    swing: 50, start: 0, end: 3
}, 'Bars');
assert.deepEqual(arr(bars.events).map(e => e.time), [0, 1.75]);
assert.deepEqual(arr(bars.events).map(e => e.label), ['1', '2']);

const sub = core.manualPlan({
    bpm: 120, numerator: 4, denominator: 4, subdivisions: 2,
    swing: 66.6667, start: 0, end: 1
}, 'Subdivisions');
assert.deepEqual(arr(sub.events).map(e => e.time), [0, 0.3333335, 0.5, 0.8333335]);
assert.equal(sub.events[1].label, '1.1.2');
assert.deepEqual(arr(sub.events).map(e => e.total), [0, 0.5, 1, 1.5]);

for (const bad of [
    {bpm: 0, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 33, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 3, subdivisions: 2, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 1.5, swing: 50, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 80, start: 0, end: 1},
    {bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 1, end: 1}
]) assert.throws(() => core.manualPlan(bad, 'Beats'), /必須|支援/);

// 4. Phrase markers: progressive 1-2-3-4-5 every 4 bars, Beatgrid bar numbers,
//    range, custom template, prefix, startBar pickup, duration and alternating colors.
{
    const longPlan = core.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50,
        start: 0, end: 40, // 20 bars (2s/bar)
        phrase: {enabled: true, interval: 4, startBar: 1, startIndex: 1, style: 'seq', extendDuration: true, color: -1}
    }, 'Beats');
    assert.deepEqual(arr(longPlan.phraseMarkers).map(m => m.label), ['1', '2', '3', '4', '5']);
    assert.deepEqual(arr(longPlan.phraseMarkers).map(m => m.time), [0, 8, 16, 24, 32]);
    assert.deepEqual(arr(longPlan.phraseMarkers).map(m => m.duration), [8, 8, 8, 8, 8]);
    assert.deepEqual(arr(longPlan.phraseMarkers).map(m => m.color), [14, 10, 14, 10, 14]);

    const classic = core.buildPhraseMarkers(longPlan.bars, 40,
        {enabled: true, interval: 4, startBar: 1, startIndex: 1, style: 'bar', extendDuration: false});
    assert.deepEqual(arr(classic).map(m => m.label), ['1', '5', '9', '13', '17']);
    assert.deepEqual(arr(classic).map(m => m.duration), [0, 0, 0, 0, 0]);

    const withPickup = core.buildPhraseMarkers(longPlan.bars, 40,
        {enabled: true, interval: 4, startBar: 2, startIndex: 1, style: 'range', prefix: 'P '});
    assert.deepEqual(arr(withPickup).map(m => m.label), ['P 2-5', 'P 6-9', 'P 10-13', 'P 14-17', 'P 18-20']);
    assert.equal(withPickup[0].time, 2);

    const custom = core.buildPhraseMarkers(longPlan.bars, 40,
        {enabled: true, interval: 4, style: 'custom', template: 'Sec {p}/{total} (Bar {b} {m} @{bpm})'});
    assert.equal(custom[0].label, 'Sec 1/5 (Bar 1 4/4 @120)');
    assert.equal(custom[4].label, 'Sec 5/5 (Bar 17 4/4 @120)');

    assert.equal(core.previewPhraseLabels({interval: 4, style: 'seq'}, '4/4', 120, 5), '1  →  2  →  3  →  4  →  5');
}

// 5. Mixed-meter MIDI + phrase markers + velocity filter.
{
    const midiPlan = core.midiPlan(demo, {
        start: 0, end: 8, subdivisions: 2,
        phrase: {enabled: true, interval: 4, startBar: 1, startIndex: 1, style: 'seq_meter'}
    }, 'Bars', {track: 2, channel: 10, pitch: 36, minVelocity: 100});
    assert.deepEqual(arr(midiPlan.events).map(e => e.time), [0, 1.5, 3, 4.4, 7.4]);
    assert.deepEqual(arr(midiPlan.events).map(e => e.label), ['1', '2', '3', '4', '5']);
    assert.deepEqual(arr(midiPlan.phraseMarkers).map(m => m.label), ['1 · 3/4', '2 · 5/4']);
    assert.deepEqual(arr(midiPlan.phraseMarkers).map(m => m.time), [0, 7.4]);
    assert.deepEqual(arr(midiPlan.map.bpm.times), [0, 3, 4.4]);
    assert.deepEqual(arr(midiPlan.map.bpm.values), [120, 150, 100]);
    assert.deepEqual(arr(midiPlan.map.unit.values), [4, 5, 5, 4]);
    assert.deepEqual(arr(midiPlan.map.total.times), [0, 1.5, 3, 4.4, 8]);
    assert.deepEqual(arr(midiPlan.map.total.values), [0, 3, 9, 16, 22]);
    assert.equal(midiPlan.markers.length, 4);

    // High velocity filter drops quieter notes.
    const highVel = core.collectMarkers(demo.notes, 0, 8, -1, -1, -1, 127);
    assert.ok(highVel.length < demo.notes.length);

    const shifted = core.midiPlan(demo, {start: 1.25, end: 6, subdivisions: 2}, 'Beats',
        {track: 2, channel: 10, pitch: 36});
    assert.equal(shifted.events[0].time, 1.25);
    assert.equal(shifted.markers[0].time, 1.25);
    assert.deepEqual(arr(shifted.map.total.times), [1.25, 2.75, 4.25, 5.65, 6]);

    const meterChange = core.midiPlan(demo, {start: 0, end: 4.6, subdivisions: 4}, 'Subdivisions', null);
    const around = arr(meterChange.events).filter(e => e.time >= 2.999);
    assert.deepEqual(around.slice(0, 6).map(e => Number(e.time.toFixed(7))), [3, 3.05, 3.1, 3.15, 3.2, 3.25]);
    assert.equal(around.find(e => Math.abs(e.time - 4.4) < 1e-7).label, '4.1.1');
    assert.equal(around.find(e => Math.abs(e.time - 4.55) < 1e-7).label, '4.1.2');
}

// Mid-beat meter change after a tempo ramp. The fractional total must
// not move the first subdivision or the downbeat of the new measure.
{
    const pickup = {duration: 2.5, notes: [], segments: [
        {seconds: 0, total: 0, beat: 0, bar: 0, bpm: 120, numerator: 4, denominator: 4},
        {seconds: 0.5, total: 1, beat: 1, bar: 0, bpm: 60, numerator: 4, denominator: 4},
        {seconds: 1, total: 1.5, beat: 0, bar: 1, bpm: 60, numerator: 3, denominator: 8}
    ]};
    near(core.midiBarEnd(pickup, 1), 1);
    near(core.midiBarEnd(pickup, 2), 2.5);
    near(core.midiBarEnd({duration: 2, segments: pickup.segments.slice(0, 2)}, 1), 3.5);
    const plan = core.midiPlan(pickup, {start: 0, end: 2.5, subdivisions: 2}, 'Subdivisions', null);
    const changes = plan.events.filter(e => e.time >= 1);
    assert.equal(changes[0].label, '2.1.1');
    assert.equal(changes[1].label, '2.1.2');
    assert.equal(changes[0].subdivision, 0);
    const clicks = clickMod.buildEvents(plan, {subTicks: true, subdivisions: 2, phraseAccent: false});
    assert.equal(clicks.find(e => e.time === 1).role, 'bar');
    assert.deepEqual(arr(plan.map.bar.values), [0, 1]);
    assert.deepEqual(arr(plan.map.origin.values), [0, 1.5]);
    const chord = core.collectMarkers([60, 64, 67, 72, 74].map(note =>
        ({note, seconds: 0, track: 1, channel: 1, velocity: 120})), 0, 1, -1, -1, -1);
    assert.equal(chord[0].label, 'C4 E4 G4 +2');
    assert.equal(core.mergeMarkers(plan.events, chord, 2.5, [])[0].label, '1.1.1 ♪C4 E4 G4 +2');
}

// 6. Frame snapping and BPM detection from markers (with outlier rejection).
{
    const snapped = core.manualPlan({
        bpm: 128, numerator: 4, denominator: 4, subdivisions: 2, swing: 50,
        start: 0, end: 4, fps: 24, snapToFrames: true
    }, 'Beats');
    for (const ev of snapped.events) {
        const frame = ev.time * 24;
        assert.ok(Math.abs(frame - Math.round(frame)) < 1e-6, `event ${ev.time} not snapped to 24fps`);
    }
    const detected = core.detectBpmFromMarkers([0.1, 0.6, 1.1, 1.6, 2.6 /* stray gap */, 3.1, 3.6]);
    near(detected.bpm, 120, 0.05);
    assert.equal(detected.used, 5);
    assert.throws(() => core.detectBpmFromMarkers([1.0]), /至少需要 2/);
}

// 7. Clicktrack WAV synthesizer (manual + swing + mixed-meter MIDI + tight spacing).
{
    const mPlan = core.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 66.6667, start: 0, end: 10
    }, 'Bars'); // Note: Bars grid STILL gets every-beat clicktrack!
    const events = clickMod.buildEvents(mPlan, {
        subTicks: true, subdivisions: 2, phraseAccent: true, phraseInterval: 4, phraseStartBar: 1
    });
    assert.equal(events[0].role, 'phrase');
    assert.equal(events[1].role, 'sub');
    near(events[1].time, 1 / 3, 1e-3);
    assert.equal(events[2].role, 'beat');
    assert.equal(events.find(e => Math.abs(e.time - 8) < 1e-6).role, 'phrase');

    const res = clickMod.synthesizeWav(events, 0, 10, {preset: 'woodblock', volume: 0.8, sampleRate: 22050});
    const buf = Buffer.from(res.wav, 'latin1');
    assert.equal(buf.toString('ascii', 0, 4), 'RIFF');
    assert.equal(buf.toString('ascii', 8, 12), 'WAVE');
    assert.equal(buf.toString('ascii', 12, 16), 'fmt ');
    assert.equal(buf.readUInt32LE(16), 16);
    assert.equal(buf.readUInt16LE(20), 1); // PCM
    assert.equal(buf.readUInt16LE(22), 1); // mono
    assert.equal(buf.readUInt32LE(24), 22050);
    assert.equal(buf.readUInt16LE(34), 16); // bits/sample
    assert.equal(buf.toString('ascii', 36, 40), 'data');
    assert.equal(buf.readUInt32LE(40), 22050 * 10 * 2);
    assert.equal(buf.length, 44 + 22050 * 10 * 2);
    assert.equal(buf.readUInt32LE(4), buf.length - 8);
    // Verify signal actually exists at phrase start (sample ~20..200) and silence far away.
    let peak0 = 0;
    for (let s = 10; s < 300; s++) peak0 = Math.max(peak0, Math.abs(buf.readInt16LE(44 + s * 2)));
    assert.ok(peak0 > 10000, `expected strong downbeat click, got ${peak0}`);
    assert.equal(buf.readInt16LE(44 + 22050 * 5 * 2 + 12000), 0); // silent between beats

    // Mixed-meter MIDI clicktrack with very high tight tempo still stays exact length.
    const midiP = core.midiPlan(demo, {start: 0, end: 8, subdivisions: 2}, 'Beats', null);
    const midiClicks = clickMod.buildEvents(midiP, {phraseAccent: true, phraseInterval: 4});
    assert.equal(midiClicks[0].role, 'phrase');
    assert.equal(midiClicks.find(e => Math.abs(e.time - 7.4) < 1e-6).role, 'phrase');
    const wavM = clickMod.synthesizeWav(midiClicks, 0, 8, {preset: 'beep', volume: 70, sampleRate: 22050});
    assert.equal(wavM.wav.length, 44 + 22050 * 8 * 2);
    assert.equal(wavM.clicks, midiClicks.length);
}

// A rest of > 2^19 samples must retain every sample.
{
    const wav = clickMod.synthesizeWav([{time: 0, role: 'bar'}], 0, 27, {sampleRate: 22050});
    assert.equal(wav.wav.length, 44 + 27 * 22050 * 2);
}

// 8. Mock AE host supporting Guide, Visual, Clicktrack, Comp Markers & Update Selected.
function mockAE(opts = {}) {
    const state = {undo: 0, ended: 0, layers: [], writtenFiles: {}, items: []};
    class Property {
        constructor(name) { this.name = name; this.numKeys = 0; this.types = []; this.times = []; this.values = []; }
        setValue(value) { this.constant = value; }
        setValueAtTime(t, v) {
            this.times.push(t); this.values.push(v); this.numKeys = this.times.length;
        }
        setValuesAtTimes(times, values) {
            this.times = Array.from(times); this.values = Array.from(values);
            this.numKeys = times.length - (opts.collision ? 1 : 0); this.types = [];
        }
        removeKey(k) {
            this.times.splice(k - 1, 1); this.values.splice(k - 1, 1);
            this.types.splice(k - 1, 1); this.numKeys = this.times.length;
        }
        keyInInterpolationType() { return 'BEZIER'; }
        keyOutInterpolationType() { return 'BEZIER'; }
        setInterpolationTypeAtKey(k, a, b) { assert.equal(a, b); this.types[k - 1] = b; }
    }
    const labels = {
        2: 'BPM', 3: 'Beats per Measure', 5: 'Animated BPM', 6: 'Beat Offset',
        9: 'Backdrop', 18: 'Guide Ticks', 20: 'Pulse Ring', 26: 'Hands', 33: 'Sweep Trail',
        38: 'Quadrant Dial', 49: 'Clock Readouts', 52: 'Quadrant Readouts', 59: 'Composite Over Source',
        61: 'Reverse', 62: 'Swing', 63: 'Beat Unit', 65: 'Use MIDI Map', 66: 'MIDI Total Beats',
        67: 'MIDI Beat Origin', 68: 'MIDI Bar Index', 70: 'Style'
    };
    function makeParams() {
        const props = {};
        for (const [id, label] of Object.entries(labels)) props[id] = new Property(opts.legacy ? label : '中文參數' + id);
        return {props, effect: {
            matchName: 'ChronoBeat BPM Clock',
            numProperties: opts.oldPlugin ? 69 : (opts.legacy ? 70 : 82),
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
            const rec = {time: t, comment: marker.comment, duration: marker.duration, label: marker.label || 0};
            if (old) Object.assign(old, rec);
            else this.entries.push(rec);
            this.entries.sort((a, b) => a.time - b.time);
        }
        get numKeys() { return this.entries.length; }
        keyTime(k) { return this.entries[k - 1].time; }
        removeKey(k) { this.entries.splice(k - 1, 1); }
    }
    class SliderEffect {
        constructor(name) { this.name = name || 'Slider Control'; this.numProperties = 1; this.slider = new Property('Slider'); }
        property(id) { return id === 1 || id === 'ADBE Slider Control-0001' ? this.slider : null; }
    }
    class Layer {
        constructor(src) {
            this.source = src || {usedIn: [this], remove() { state.sourceRemoved = (state.sourceRemoved || 0) + 1; }};
            this.marker = new MarkerProp();
            this.position = new Property('Position');
            this.anchor = new Property('Anchor Point');
            this.params = makeParams();
            this.sliders = [];
            this.effectsList = [];
            this.removed = false;
            this.comment = '';
            this.name = '';
            this.transform = {
                property: key => key === 'ADBE Position' ? this.position :
                    key === 'ADBE Anchor Point' ? this.anchor : assert.fail('unknown transform ' + key)
            };
            this.parade = {
                get numProperties() { return layer.effectsList.length; },
                canAddProperty: id => id === 'ChronoBeat BPM Clock' ? !opts.noPlugin && !opts.oldPlugin : true,
                property: key => {
                    if (typeof key === 'number') return layer.effectsList[key - 1] || null;
                    return layer.effectsList.find(x => x.name === key) || null;
                },
                addProperty: id => {
                    if (id === 'ADBE Slider Control') {
                        const sl = new SliderEffect();
                        layer.sliders.push(sl);
                        layer.effectsList.push(sl);
                        return sl;
                    }
                    assert.equal(id, 'ChronoBeat BPM Clock');
                    layer.effectsList.push(layer.params.effect);
                    return layer.params.effect;
                }
            };
            const layer = this;
        }
        property(key) {
            if (key === 'ADBE Marker') return this.marker;
            if (key === 'ADBE Transform Group') return this.transform;
            if (key === 'ADBE Effect Parade') return this.parade;
            assert.fail('unknown layer property ' + key);
        }
        remove() {
            this.removed = true;
            this.source.usedIn = [];
            const i = comp._layers.indexOf(this);
            if (i >= 0) comp._layers.splice(i, 1);
        }
    }
    class FolderItem {
        constructor(name) { this.name = name; }
    }
    class CompItem {
        constructor() {
            this.name = 'Test Comp';
            this.duration = opts.duration || 6;
            this.frameRate = opts.fps || 30;
            this.time = 1;
            this.workAreaStart = 0.5;
            this.workAreaDuration = 4;
            this.width = 1920;
            this.height = 1080;
            this.pixelAspect = 1;
            this._layers = [];
            this.selectedLayers = [];
            this.markerProperty = new MarkerProp();
            this.layers = {
                addShape: () => {
                    const layer = new Layer();
                    this._layers.push(layer);
                    state.layers.push(layer);
                    return layer;
                },
                add: footage => {
                    const layer = new Layer(footage);
                    footage.usedIn = [layer];
                    this._layers.push(layer);
                    state.layers.push(layer);
                    return layer;
                }
            };
        }
    }
    class MockFile {
        constructor(p) { this.fsName = p; this.displayName = path.basename(p); this.error = ''; this.length = 0; }
        open() { return true; }
        write(data) { state.writtenFiles[this.fsName] = data; this.length = data.length; return true; }
        close() {}
    }
    class MockFolder {
        constructor(p) { this.fsName = p; this.exists = true; }
        create() { this.exists = true; return true; }
    }
    MockFolder.userData = new MockFolder('C:/MockUserData');
    MockFolder.temp = new MockFolder('C:/MockTemp');
    function ImportOptions(file) { this.file = file; }

    const comp = new CompItem();
    const settings = {};
    const projectItems = [];
    const context = {
        CompItem, FolderItem, File: MockFile, Folder: MockFolder, ImportOptions,
        MarkerValue: function (comment) { this.comment = comment; this.duration = 0; this.label = 0; },
        KeyframeInterpolationType: {HOLD: 'HOLD', LINEAR: 'LINEAR'},
        app: {
            project: {
                activeItem: comp,
                file: null,
                numItems: 0,
                items: {
                    addFolder: name => {
                        const f = new FolderItem(name);
                        projectItems.push(f);
                        context.app.project.numItems = projectItems.length;
                        return f;
                    }
                },
                item: i => projectItems[i - 1],
                importFile: imp => {
                    const ft = {name: imp.file.displayName, usedIn: [], remove() { state.sourceRemoved = (state.sourceRemoved || 0) + 1; }};
                    projectItems.push(ft);
                    state.items.push(ft);
                    context.app.project.numItems = projectItems.length;
                    return ft;
                }
            },
            beginUndoGroup() { state.undo++; },
            endUndoGroup() { state.ended++; },
            settings: {
                haveSetting: (s, k) => Object.hasOwn(settings, s + k),
                getSetting: (s, k) => settings[s + k],
                saveSetting: (s, k, v) => { settings[s + k] = v; }
            }
        },
        alert: msg => { state.alert = msg; }
    };
    loadEngine(context);
    return {context, comp, state, settings};
}

// 9. Backward-compatible core apply + new Beatgrid keyMode / holdDownbeats / extraSliders / comp phrase markers.
{
    const host = mockAE();
    const plan = host.context.ChronoBeatCore.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0.25, end: 1.25
    }, 'Subdivisions');
    host.context.ChronoBeatCore.applyToComp(host.comp, plan, {
        createGuide: true, markers: true, keys: true, createVisual: true, styleIndex: 3
    });
    assert.equal(host.comp._layers.length, 2);
    const [guide, visual] = host.comp._layers;
    assert.equal(guide.marker.entries.length, 4);
    assert.deepEqual(guide.position.times, [0.25, 0.5, 0.75, 1]);
    assert.deepEqual(plain(guide.position.values), [[0, 0], [0.5, 0], [1, 0], [1.5, 0]]);
    assert.deepEqual(plain(guide.sliders[0].slider.values), [0, 0.5, 1, 1.5]);
    assert.equal(guide.marker.entries[0].comment, '1.1.1');
    near(guide.marker.entries[0].duration, 0.25);
    assert.equal(guide.guideLayer, true);
    assert.equal(visual.params.props[70].constant, 2);
    assert.equal(visual.params.props[63].constant, 4);
    near(visual.params.props[6].constant, -0.5);
    assert.equal(host.state.undo, host.state.ended);
    assert.equal(host.state.ended, 1);
    host.comp.selectedLayers = [visual];
    const importPlan = host.context.ChronoBeatCore.midiPlan(demo,
        {start: 0, end: 1.25, subdivisions: 2}, 'Beats', null);
    host.context.ChronoBeatCore.updateSelectedInComp(host.comp, importPlan,
        {createVisual: true, styleIndex: 1});
    assert.equal(visual.params.props[6].constant, 0);
    assert.equal(visual.params.props[65].constant, 1);
}
{
    const host = mockAE({duration: 24});
    const plan = host.context.ChronoBeatCore.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 24,
        phrase: {enabled: true, interval: 4, startBar: 1, startIndex: 1, style: 'seq', extendDuration: true, color: 14}
    }, 'Beats');
    const report = host.context.ChronoBeatCore.applyToComp(host.comp, plan, {
        createGuide: true, markers: true, keys: true, keyMode: 'beatgrid',
        holdDownbeats: true, extraSliders: true, phraseTarget: 'comp',
        createVisual: false, createClick: true, clickPreset: 'woodblock', clickVolume: 0.7
    });
    assert.equal(report.layers, 2); // guide + clicktrack
    assert.equal(report.compMarkers, 3);
    assert.deepEqual(host.comp.markerProperty.entries.map(x => x.comment), ['1', '2', '3']);
    assert.deepEqual(host.comp.markerProperty.entries.map(x => x.time), [0, 8, 16]);
    assert.deepEqual(host.comp.markerProperty.entries.map(x => x.duration), [8, 8, 8]);
    assert.deepEqual(host.comp.markerProperty.entries.map(x => x.label), [14, 14, 14]);
    const [guide, click] = host.comp._layers;
    // Beatgrid key layout: Anchor Point = 12 bars, Position = 48 beats, Beat Position slider = strictly LINEAR.
    assert.equal(guide.anchor.numKeys, 12);
    assert.equal(guide.position.numKeys, 48);
    assert.equal(guide.position.types[0], 'HOLD');   // Bar 1 beat 1
    assert.equal(guide.position.types[1], 'LINEAR'); // Bar 1 beat 2
    assert.equal(guide.position.types[4], 'HOLD');   // Bar 2 beat 1
    assert.equal(guide.sliders[0].name, 'Beat Position');
    assert.equal(guide.sliders[0].slider.types[0], 'LINEAR');
    assert.equal(guide.sliders[1].name, 'Bar Index');
    assert.equal(guide.sliders[2].name, 'Beat in Bar');
    assert.equal(click.comment, 'ChronoBeat:Click');
    assert.ok(Object.keys(host.state.writtenFiles).length === 1);
    const wavBytes = Object.values(host.state.writtenFiles)[0];
    assert.equal(wavBytes.substring(0, 4), 'RIFF');

    // Update selected guide layer in place with new BPM (150 BPM).
    host.comp.selectedLayers = [guide];
    const updatedPlan = host.context.ChronoBeatCore.manualPlan({
        bpm: 150, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 16,
        phrase: {enabled: true, interval: 4, style: 'seq', color: 11}
    }, 'Beats');
    const upd = host.context.ChronoBeatCore.updateSelectedInComp(host.comp, updatedPlan, {
        createGuide: true, markers: true, keys: true, keyMode: 'beatgrid',
        holdDownbeats: true, extraSliders: true, phraseTarget: 'layer'
    });
    assert.equal(upd.updated, 1);
    assert.equal(host.comp._layers.length, 2); // No duplicate layer!
    assert.equal(guide.position.numKeys, 40); // 16s at 150 BPM = 40 beats
    assert.equal(guide.anchor.numKeys, 10);
    assert.equal(guide.marker.entries[0].comment, '1');
    assert.equal(guide.marker.entries[0].label, 11);
}

// Long offset fallback to MIDI Map (> 64 beats).
{
    const host = mockAE({duration: 50});
    const plan = host.context.ChronoBeatCore.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 57, start: 40, end: 44
    }, 'Beats');
    host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: false, markers: false, keys: false, createVisual: true, styleIndex: 0});
    const visual = host.comp._layers[0];
    assert.equal(visual.params.props[65].constant, 1);
    assert.equal(visual.params.props[6].constant, 0);
    assert.deepEqual(Array.from(visual.params.props[66].times), [40, 44]);
    assert.deepEqual(Array.from(visual.params.props[66].values), [0, 8]);
    assert.equal(visual.params.props[62].constant, 57);
}

// Rollback tests.
for (const opts of [{noPlugin: true}, {oldPlugin: true}, {collision: true}]) {
    const host = mockAE(opts);
    const plan = host.context.ChronoBeatCore.manualPlan({
        bpm: 120, numerator: 4, denominator: 4, subdivisions: 2, swing: 50, start: 0, end: 2
    }, 'Beats');
    assert.throws(() => host.context.ChronoBeatCore.applyToComp(host.comp, plan,
        {createGuide: true, markers: true, keys: true, createVisual: true, styleIndex: 0}),
        /安裝|無法分辨/);
    assert.equal(host.comp._layers.length, 0);
    assert.equal(host.state.undo, host.state.ended);
}

// 10. Full ScriptUI panel test (manual + BPM helpers + detect + phrase markers + clicktrack + MIDI + rollback).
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
            if (type === 'item') this.items.push({text: String(pos)});
            else this.children.push(c);
            if (type === 'tab' && this.type === 'tabbedpanel' && !this._selection) this._selection = c;
            return c;
        }
        remove(item) {
            const i = this.items.indexOf(item); if (i >= 0) this.items.splice(i, 1);
            const child = this.children.indexOf(item); if (child >= 0) this.children.splice(child, 1);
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
        show() { this.shown = true; }
        center() {}
    }
    class Panel extends Control { constructor() { super('panel'); } }
    const fileMock = Object.assign(host.context.File, {
        openDialog: () => ({
            displayName: 'Mixed-Meter.mid', length: demoBytes.length, open: () => true,
            seek() {}, read() { assert.equal(this.encoding, 'BINARY'); return demoBytes.toString('latin1'); },
            close() { this.closed = true; }
        }),
        saveDialog: () => ({fsName: 'C:/MockOut/test_click.wav', displayName: 'test_click.wav'})
    });
    Object.assign(host.context, {Window, Panel, File: fileMock});
    const src = process.argv[2] ? fs.readFileSync(process.argv[2], 'utf8') :
        fs.readFileSync(path.join(scripts, 'ChronoBeat.jsx'), 'utf8')
            .replace('#include "midi.jsxinc"', () => midiSource)
            .replace('#include "clicktrack.jsxinc"', () => clickSource)
            .replace('#include "chronobeat_core.jsxinc"', () => coreSource);
    vm.runInNewContext(src, host.context, {filename: 'ChronoBeat.jsx'});
    assert.equal(host.state.alert, undefined);
    assert.ok(lastWindow && lastWindow.shown);
    return {host, window: lastWindow, controls: lastWindow._chronobeat};
}

{
    const run = runPanel({duration: 40});
    const c = run.controls;
    assert.equal(c.phrasePreview.text, '預覽：1  →  2  →  3  →  4  →  5');
    c.bpmPlus.onClick(); assert.equal(c.bpm.text, '121');
    c.bpmMinus.onClick(); assert.equal(c.bpm.text, '120');
    c.bpmDouble.onClick(); assert.equal(c.bpm.text, '240');
    c.bpmHalf.onClick(); assert.equal(c.bpm.text, '120');
    c.createClick.value = true; c.createClick.onClick();
    c.applyButton.onClick();
    assert.match(c.status.text, /^已建立 3 個圖層/);
    assert.match(c.status.text, /合成段落標記 5 個/);
    assert.match(c.status.text, /節拍音軌/);
    assert.deepEqual(run.host.comp.markerProperty.entries.map(x => x.comment), ['1', '2', '3', '4', '5']);
    assert.equal(run.host.comp._layers.length, 3);
    assert.equal(run.host.comp._layers[1].params.props[70].constant, 2); // Timeline
    assert.equal(run.host.comp._layers[0].anchor.numKeys, 20); // Beatgrid Anchor = 20 bars
    assert.equal(run.host.comp._layers[0].position.numKeys, 80); // 80 beats

    // Detect BPM from those 4-bar markers? No, test with 120 BPM beat markers on comp!
    const dRun = runPanel();
    for (let i = 0; i < 6; i++) {
        dRun.host.comp.markerProperty.setValueAtTime(i * 0.5, {comment: String(i + 1), duration: 0});
    }
    dRun.controls.detectBtn.onClick();
    assert.equal(dRun.controls.bpm.text, '120');
    assert.match(dRun.controls.status.text, /120 BPM/);
}
{
    const run = runPanel({duration: 8});
    const c = run.controls;
    c.tabs.selection = c.midiTab;
    c.loadMidi.onClick();
    assert.equal(c.midiFileLabel.text, 'Mixed-Meter.mid');
    assert.match(c.midiSummary.text, /3\/4/);
    assert.match(c.midiSummary.text, /7\/8/);
    assert.match(c.pitchMenu.items[1].text, /36 · C2/);
    c.noteMarkers.value = true; c.noteMarkers.onClick();
    c.trackMenu.selection = 1;
    c.channelMenu.selection = 1;
    c.pitchMenu.selection = 1;
    c.makeVisual.value = false; c.makeVisual.onClick();
    c.phraseEnabled.value = false; c.phraseEnabled.onClick();
    c.applyButton.onClick();
    assert.match(c.status.text, /^已建立 1 個圖層/);
    const marker = run.host.comp._layers[0].marker.entries;
    assert.equal(marker.filter(x => x.comment.includes('♪C2')).length, 4);
}
{
    const run = runPanel({noPlugin: true});
    run.controls.applyButton.onClick();
    assert.match(run.controls.status.text, /^錯誤：/);
    assert.match(run.controls.status.text, /安裝/);
    assert.equal(run.host.comp._layers.length, 0);
    assert.equal(run.host.comp.markerProperty.entries.length, 0); // Comp markers NOT added on failed run!
    assert.equal(run.host.state.undo, run.host.state.ended);
}
{
    // Range: custom fixed bars (8 bars at 120 BPM 4/4 = 16s).
    const run = runPanel({duration: 30});
    const c = run.controls;
    c.endMenu.selection = 2; // Fixed bars
    c.endCustom.text = '8';
    c.makeVisual.value = false; c.makeVisual.onClick();
    c.applyButton.onClick();
    assert.equal(run.host.comp._layers[0].outPoint, 16);
    assert.deepEqual(run.host.comp.markerProperty.entries.map(x => x.comment), ['1', '2']);
    assert.deepEqual(run.host.comp.markerProperty.entries.map(x => x.duration), [8, 8]);
}
// MIDI stays active when a settings tab is selected, including fixed bars across meter changes.
{
    const run = runPanel({duration: 12});
    const c = run.controls;
    c.tabs.selection = c.midiTab;
    c.loadMidi.onClick();
    c.tabs.selection = c.gridTab;
    c.endMenu.selection = 2;
    c.endCustom.text = '3';
    c.styleMenu.selection = 1;
    c.applyButton.onClick();
    const [guide, visual] = run.host.comp._layers;
    near(guide.outPoint, 4.4);
    assert.equal(guide.position.numKeys, 16);
    assert.equal(visual.params.props[65].constant, 1);
    assert.equal(visual.params.props[70].constant, 6);
    assert.equal(visual.params.props[18].constant, undefined);
    assert.equal(visual.params.props[49].constant, 1);
    c.useMidi.value = false;
    c.useMidi.onClick();
    c.applyButton.onClick();
    near(run.host.comp._layers[2].outPoint, 6);
    assert.equal(run.host.comp._layers[3].params.props[65].constant, 0);
}
for (const legacy of [false, true]) {
    for (let style = 0; style < 7; style++) {
        const run = runPanel({duration: 0.25, legacy});
        const c = run.controls;
        c.styleMenu.selection = style;
        c.applyButton.onClick();
        const [guide, visual] = run.host.comp._layers;
        assert.equal(guide.position.numKeys, 1);
        assert.equal(guide.anchor.numKeys, 1);
        const mapping = legacy ? [1, 1, 1, 2, 3, 4, 5] : [1, 6, 7, 2, 3, 4, 5];
        assert.equal(visual.params.props[70].constant, mapping[style]);
    }
}
// Never overwrite an existing comp marker by default, or at the excluded end of the range.
for (const replace of [false, true]) {
    const run = runPanel({duration: 17});
    const c = run.controls;
    const mp = run.host.comp.markerProperty;
    mp.setValueAtTime(0, {comment: 'head'});
    mp.setValueAtTime(16, {comment: 'tail'});
    c.endMenu.selection = 2;
    c.endCustom.text = '8';
    c.replaceCompMarkers.value = replace;
    c.applyButton.onClick();
    assert.deepEqual(mp.entries.map(e => e.comment), [replace ? '1' : 'head', '2', 'tail']);
}
{
    const run = runPanel({duration: 40});
    let c = run.controls;
    const count = run.window.children.length;
    c.loadMidi.onClick();
    c.bpm.text = '133.5';
    c.tabs.selection = c.midiTab;
    for (const [index, label, code] of [[1, 'テンポ', 'ja'], [2, 'Tempo', 'en'], [0, '節拍', 'zh-TW']]) {
        c.languageMenu.selection = index;
        c.languageMenu.onChange();
        c = run.window._chronobeat;
        assert.equal(c.manualTab.text, label);
        assert.equal(c.tabs.selection, c.midiTab);
        assert.equal(c.bpm.text, '133.5');
        assert.equal(c.midiFileLabel.text, 'Mixed-Meter.mid');
        assert.equal(run.window.children.length, count);
        assert.equal(run.host.context.app.settings.getSetting('ChronoBeatPanel', 'language'), code);
    }
}
console.log('PASS: ES3 lint, MIDI summary, 224 meters, phrase markers (1-2-3-4-5), BPM detect, clicktrack WAV, frame snap, Beatgrid keys, update-in-place, rollback and ScriptUI panel');
