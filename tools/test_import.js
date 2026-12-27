// SPDX-License-Identifier: GPL-3.0-or-later
// Run the actual importer against a minimal AE/ScriptUI host and real SMF bytes.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const scripts = path.join(__dirname, '..', 'scripts');
const filename = path.join(scripts, 'ChronoBeat MIDI.jsx');
const code = process.argv[2] ? fs.readFileSync(process.argv[2], 'utf8') : fs.readFileSync(filename, 'utf8').replace('#include "midi.jsxinc"',
    () => fs.readFileSync(path.join(scripts, 'midi.jsxinc'), 'utf8'));

function midi(events) {
    const track = Buffer.from(events);
    const header = Buffer.from('4d546864000000060000000100604d54726b00000000', 'hex');
    header.writeUInt32BE(track.length, 18);
    return Buffer.concat([header, track]).toString('latin1');
}

// 96 PPQ. Start in 3/4. At 0.5s halve the tempo; at 1.5s enter
// 7/8, cutting the bar short. At 2.5s the MIDI ends on beat 3.
const song = midi([
    0, 255, 88, 4, 3, 2, 24, 8,
    0, 0x99, 36, 127, 0, 42, 110, 0, 0x90, 60, 100,
    96, 255, 81, 3, 15, 66, 64,
    96, 255, 88, 4, 7, 3, 24, 8,
    0, 0x99, 36, 64, 96, 255, 47, 0
]);

function mock(opts = {}) {
    const data = opts.data ?? song;
    const result = {errors: [], groups: 0, ended: 0, markers: [], props: {}};
    const name = 'ChronoBeat BPM Clock';
    const labels = {2: 'BPM', 3: 'Beats per Measure', 59: 'Composite Over Source', 63: 'Beat Unit',
        65: 'Use MIDI Map', 66: 'MIDI Total Beats', 67: 'MIDI Beat Origin', 68: 'MIDI Bar Index'};
    for (const [id, label] of Object.entries(labels)) {
        result.props[id] = {
            name: label,
            setValue(v) { this.constant = v; },
            setValuesAtTimes(times, values) {
                this.times = Array.from(times);
                this.values = Array.from(values);
                this.numKeys = times.length - (opts.collision ? 1 : 0);
                this.types = [];
            },
            keyInInterpolationType() { return 'BEZIER'; },
            keyOutInterpolationType() { return 'BEZIER'; },
            setInterpolationTypeAtKey(index, a, b) { assert.equal(a, b); this.types[index - 1] = b; }
        };
    }
    if (opts.oldVersion) delete result.props[65];
    const effect = {
        numProperties: opts.oldVersion ? 62 : 69,
        property(key) {
            if (typeof key === 'number') return opts.fallback ? null : result.props[key];
            if (key.startsWith(name + '-')) return result.props[Number(key.slice(-4))];
            return null;
        }
    };
    const effects = {
        canAddProperty(id) { assert.equal(id, name); return !opts.noPlugin; },
        addProperty(id) { assert.equal(id, name); return effect; }
    };
    const markers = {
        setValueAtTime(time, v) { result.markers.push([time, v.comment]); },
        get numKeys() { return result.markers.length; }
    };
    class CompItem {
        time = 1;
        duration = opts.duration || 6;
        layers = {
            addSolid() {
                result.layer = {
                    source: {usedIn: [], remove() { result.deletedSource = true; }},
                    property(id) { return {'ADBE Effect Parade': effects, 'ADBE Marker': markers}[id]; },
                    remove() { result.deletedLayer = true; }
                };
                return result.layer;
            }
        };
    }
    function Window() {
        const menus = [];
        let checkbox, ok, status = 0;
        this.add = (type, pos, label, options) => {
            const obj = {add: this.add, text: label};
            if (type === 'dropdownlist') menus.push(obj);
            if (type === 'checkbox') checkbox = obj;
            if (options?.name === 'ok') ok = obj;
            return obj;
        };
        this.show = () => {
            if (opts.cancel) return 2;
            menus.forEach((m, i) => {
                const idx = i ? (opts.filters?.[i - 1] || 0) : Number(!!opts.cti);
                m.selection = {index: idx, text: m.text[idx]};
            });
            checkbox.value = !!opts.notes;
            ok.onClick();
            return status;
        };
        this.close = n => { status = n; };
    }
    const file = {
        displayName: '節拍.mid', length: data.length, open: () => true, seek() {},
        read() { assert.equal(this.encoding, 'BINARY'); return data; },
        close() { result.closed = true; }
    };
    vm.runInNewContext(code, {
        Window, CompItem, File: {openDialog: () => file},
        MarkerValue: function (comment) { this.comment = comment; },
        KeyframeInterpolationType: {HOLD: 'HOLD', LINEAR: 'LINEAR'},
        app: {
            project: {activeItem: opts.noComp ? null : new CompItem()},
            beginUndoGroup() { result.groups++; }, endUndoGroup() { result.ended++; }
        },
        alert: msg => result.errors.push(msg)
    }, {filename});
    assert.equal(result.groups, result.ended);
    return result;
}

const demo = mock({data: fs.readFileSync(path.join(scripts, '../demo/Mixed-Meter.mid'), 'latin1'),
                   notes: true, duration: 8});
assert.deepEqual(demo.errors, []);
assert.deepEqual(demo.props[3].times, [0, 1.5, 3, 4.4]);
assert.deepEqual(demo.props[3].values, [3, 6, 7, 5]);
assert.deepEqual(demo.props[63].values, [4, 5, 5, 4]);
assert.deepEqual(demo.props[68].values, [0, 1, 2, 3]);
assert.deepEqual(demo.props[67].values, [0, 3, 9, 16]);
assert.deepEqual(demo.props[66].values, [0, 3, 9, 16, 22]);
assert.equal(demo.markers.length, 21);

const added = mock({notes: true, cti: true, fallback: true});
assert.deepEqual(added.errors, []);
assert.equal(added.groups, 1);
assert.equal(added.closed, true);
assert.equal(added.layer.startTime, 0);
assert.equal(added.layer.inPoint, 1);
assert.equal(added.layer.outPoint, 6);
assert.equal(added.props[59].constant, 0);
assert.equal(added.props[65].constant, 1);
assert.deepEqual(added.props[2].times, [1, 1.5]);
assert.deepEqual(added.props[2].values, [120, 60]);
assert.deepEqual(added.props[3].times, [1, 2.5]);
assert.deepEqual(added.props[3].values, [3, 7]);
assert.deepEqual(added.props[63].values, [4, 5]);
assert.deepEqual(added.props[66].times, [1, 1.5, 2.5, 6]);
assert.deepEqual(added.props[66].values, [0, 1, 2, 9]);
assert.deepEqual(added.props[67].values, [0, 2]);
assert.deepEqual(added.props[68].values, [0, 1]);
for (const id of [2, 3, 63, 66, 67, 68]) {
    const prop = added.props[id];
    assert.deepEqual(prop.types, Array(prop.times.length).fill(id === 66 ? 'LINEAR' : 'HOLD'));
}
assert.deepEqual(added.markers, [
    [1, '36 (T1 Ch10 V127), 42 (T1 Ch10 V110), 60 (T1 Ch1 V100)'],
    [2.5, '36 (T1 Ch10 V64)']
]);
const clipped = mock({duration: 1.25, notes: true, filters: [1, 2, 1]});
assert.deepEqual(clipped.errors, []);
assert.deepEqual(clipped.markers, [[0, '36 (T1 Ch10 V127)']]);
assert.deepEqual(clipped.props[66].values, [0, 1, 1.75]);
assert.equal(clipped.props[63].constant, 4);
const empty = mock({data: midi([0, 255, 47, 0])});
assert.deepEqual(empty.errors, []);
assert.deepEqual(empty.props[66].values, [0, 12]);
assert.deepEqual(empty.markers, []);
for (const opts of [{noComp: true}, {data: 'broken'}, {notes: true, filters: [1, 1, 1]}]) {
    const failed = mock(opts);
    assert.equal(failed.groups, 0);
    assert.equal(failed.errors.length, 1);
}
assert.equal(mock({cancel: true}).groups, 0);
for (const opts of [{noPlugin: true}, {oldVersion: true}, {collision: true}]) {
    const failed = mock(opts);
    assert.equal(failed.errors.length, 1);
    assert.equal(failed.deletedLayer, true);
    assert.equal(failed.deletedSource, true);
}
const dense = mock({data: midi([...Array(5001).fill([1, 0x90, 60, 64]).flat(), 0, 255, 47, 0]),
    duration: 30, notes: true});
assert.match(dense.errors[0], /5000/);
assert.equal(dense.groups, 0);
console.log('PASS: JSX MIDI map, CTI, meter and tempo changes, clipping, markers, cancellation and cleanup');
