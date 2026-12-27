// SPDX-License-Identifier: GPL-3.0-or-later
// node tools/test_midi.js — no AE, MIDI library or fixture downloads required.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const context = {};
const filename = path.join(__dirname, '..', 'scripts', 'midi.jsxinc');
vm.runInNewContext(fs.readFileSync(filename, 'utf8'), context, {filename});
const parse = bytes => JSON.parse(JSON.stringify(context.ChronoMidi.parse(bytes.toString('latin1'))));

function vlq(value) {
    const out = [value & 127];
    while ((value >>>= 7)) out.unshift((value & 127) | 128);
    return out;
}
function chunk(id, bytes) {
    const header = Buffer.alloc(8);
    header.write(id);
    header.writeUInt32BE(bytes.length, 4);
    return Buffer.concat([header, Buffer.from(bytes)]);
}
const header = (format, n, ppq) => chunk('MThd', [0, format, n >> 8, n & 255, ppq >> 8, ppq & 255]);
const smf = (ppq, ...tracks) => Buffer.concat([header(tracks.length > 1 ? 1 : 0, tracks.length, ppq),
    ...tracks.map(events => chunk('MTrk', events.flat()))]);
const event = (delta, ...data) => [...vlq(delta), ...data];
const meter = (delta, n, d) => event(delta, 255, 88, 4, n, Math.log2(d), 24, 8);
const tempo = (delta, us) => event(delta, 255, 81, 3, us >> 16, (us >> 8) & 255, us & 255);
const end = (delta = 0) => event(delta, 255, 47, 0);
const segment = (seconds, bpm, numerator, denominator, bar, beat, total) =>
    ({seconds, bpm, numerator, denominator, bar, beat, total});

assert.deepEqual(parse(smf(480, [end()])), {
    format: 0, ppq: 480, duration: 0, notes: [], segments: [segment(0, 120, 4, 4, 0, 0, 0)]
});
// Check every supported meter at a partial beat, a bar boundary, and just after.
let meters = 0;
for (let n = 1; n <= 32; n++) {
    for (let d = 1; d <= 64; d *= 2) {
        const one = 1920 / d, bar = n * one;
        const song = parse(smf(480, [
            meter(0, n, d), tempo(one / 2, 1000000),
            meter(bar - one / 2, n, d), end(one / 2)
        ]));
        assert.deepEqual(song.segments, [
            segment(0, 120, n, d, 0, 0, 0),
            segment(1/d, 60, n, d, 0, .5, .5),
            segment((n*4-1)/d, 60, n, d, 1, 0, n),
            segment((n*4+1)/d, 60, n, d, 1, .5, n+.5)
        ]);
        meters++;
    }
}

// A tempo change halfway through a beat, simultaneous meter + tempo,
// repeated signature in mid-bar, and a change that cuts a bar short.
const mixed = parse(smf(480, [
    meter(0, 3, 4), tempo(720, 1000000), meter(720, 6, 8),
    tempo(0, 500000), meter(240, 6, 8), meter(360, 7, 8), end(1680)
]));
assert.deepEqual(mixed.segments, [
    segment(0, 120, 3, 4, 0, 0, 0),
    segment(.75, 60, 3, 4, 0, 1.5, 1.5),
    segment(2.25, 120, 6, 8, 1, 0, 3),
    segment(2.5, 120, 6, 8, 1, 1, 4),
    segment(2.875, 120, 7, 8, 2, 0, 5.5),
    segment(4.625, 120, 7, 8, 3, 0, 12.5)
]);

// Conductor events can occur in a later track. A simultaneous change must
// not move the note at that tick. Note-off and velocity 0 must be ignored.
const notes = parse(smf(96, [
    event(0, 0xc0, 1), event(0, 7), event(0, 0xd0, 2),
    event(0, 0x99, 36, 127), event(96, 36, 0), event(0, 42, 80),
    event(48, 38, 64), event(48, 0x89, 38, 64), end(96)
], [
    event(0, 0xf0, 3, 1, 2, 0xf7), event(0, 0xf7, 1, 0xf8),
    tempo(96, 400000), meter(0, 5, 4), event(0, 0x9f, 127, 1), end(96)
], [
    tempo(96, 1000000), meter(0, 4, 4), end()
]));
assert.equal(notes.duration, 2.5);
assert.equal(notes.format, 1);
assert.deepEqual(notes.segments, [
    segment(0, 120, 4, 4, 0, 0, 0),
    segment(.5, 60, 4, 4, 0, 1, 1),
    segment(2.5, 60, 4, 4, 0, 3, 3)
]);
assert.deepEqual(notes.notes, [
    {seconds: 0, note: 36, channel: 10, velocity: 127, track: 1},
    {seconds: .5, note: 42, channel: 10, velocity: 80, track: 1},
    {seconds: .5, note: 127, channel: 16, velocity: 1, track: 2},
    {seconds: 1, note: 38, channel: 10, velocity: 64, track: 1}
]);

// Tick precision at nonstandard PPQ under a dense tempo curve.
const ramp = [meter(0, 7, 8)];
let microseconds = 0;
for (let i = 0; i < 7 * 997; i++) {
    const us = 500001 + i;
    microseconds += us;
    ramp.push(tempo(i ? 1 : 0, us));
}
const last = parse(smf(997, [...ramp, end(1)])).segments.pop();
assert.deepEqual(last, segment(microseconds / 997000000, 60000000/(500000 + 7*997), 7, 8, 2, 0, 14));

// Unknown chunk, extended header, multi-byte metadata length and maximum VLQ.
const extended = Buffer.concat([
    chunk('MThd', [0, 0, 0, 1, 0, 1, 0, 0]), chunk('JUNK', [1, 2]),
    chunk('MTrk', [...event(0, 255, 3, ...vlq(130)), ...Array(130).fill(0), ...end(0xfffffff)])
]);
assert.equal(parse(extended).duration, 0xfffffff / 2);

const invalid = [
    Buffer.from('bad'), header(2, 1, 480), header(0, 2, 480), header(0, 0, 480),
    smf(0, [end()]), smf(0xe728, [end()]), smf(480, [tempo(0, 0), end()]),
    smf(480, [meter(0, 0, 4), end()]), smf(480, [meter(0, 33, 4), end()]),
    smf(480, [meter(0, 4, 128), end()]), smf(480, [event(0, 255, 88, 4, 4, 2, 24, 4), end()]),
    smf(480, [event(0, 60, 90), end()]), smf(480, [event(0, 0x90, 60, 128), end()]),
    smf(480, [event(0, 0x90, 60, 80), tempo(0, 500000), event(0, 61, 80), end()]),
    smf(480, [event(0, 0x90, 60, 80), event(0, 0xf7, 0), event(0, 61, 80), end()]),
    smf(480, [event(0, 255, 81, 3, 1, 2)], [end()]),
    smf(480, [event(0, 255, 88, 2, 4, 2), end()]),
    smf(480, [event(0, 0xf0, 20), end()]), smf(480, [event(0, 0xf1), end()]),
    smf(480, [[128, 128, 128, 128, 0], end()]), smf(480, [tempo(0, 500000)]),
    smf(480, [end(), end()]), smf(480, [end()]).subarray(0, -1),
    Buffer.concat([smf(480, [end()]), chunk('MTrk', end())])
];
for (const bytes of invalid) assert.throws(() => parse(bytes), /MIDI/);
const manyChanges = Buffer.concat([header(0, 1, 480), chunk('MTrk',
    Buffer.concat([Buffer.alloc(700007, Buffer.from(tempo(1, 500000))), Buffer.from(end())]))]);
assert.throws(() => parse(manyChanges), /100000/);
console.log('PASS MIDI: %d meters, mixed signatures, %d tempo changes, format 0/1, running status, %d invalid files',
            meters, ramp.length-1, invalid.length);
