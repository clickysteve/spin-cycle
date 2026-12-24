// Things to wash. All made here from sums, in time, at 48 kHz.
"use strict";
const SR = 48000, hz = m => 440 * Math.pow(2, (m - 69) / 12);
let seed = 5; const noise = () => (seed = seed * 16807 % 2147483647) / 1073741823.5 - 1;
const made = (secs, f) => { const a = new Float32Array(Math.round(secs * SR)); for (let i = 0; i < a.length; i++) a[i] = f(i / SR, i); const e = Math.min(240, a.length); for (let i = 0; i < e; i++) a[a.length - 1 - i] *= i / e; return a; };
const S = {
  kick: () => made(.3, t => Math.sin(TAU * (46 * t + 3.2 * (1 - Math.exp(-t * 30)))) * Math.exp(-t * 11) + .12 * noise() * Math.exp(-t * 400)),
  snare: () => { let l = 0; return made(.24, t => { const n = noise(), h = n - l; l = n; return (.42 * h + .3 * n) * Math.exp(-t * 20) + .5 * Math.sin(TAU * 188 * t) * Math.exp(-t * 30); }); },
  hat: (secs = .1, d = 60) => { let a = 0, b = 0; return made(secs, t => { const n = noise(), h = n - 2 * a + b; b = a; a = n; return .28 * h * Math.exp(-t * d); }); },
  tom: m => made(.32, t => Math.sin(TAU * (hz(m) * t + 2 * (1 - Math.exp(-t * 26)))) * Math.exp(-t * 10)),
  bass: (m, secs = .4) => { let z = 0; return made(secs, t => { const p = hz(m) * t % 1; z += (.05 + .22 * Math.exp(-t * 9)) * (2 * p - 1 - z); return .6 * z * Math.min(1, t * 400) * Math.exp(-t * 2.5) + .8 * Math.sin(TAU * hz(m) * t) * Math.exp(-t * 2.5); }); },
  keys: (m, secs) => made(secs, t => Math.sin(TAU * hz(m) * t + 1.3 * Math.exp(-t * 5) * Math.sin(TAU * hz(m) * t) + .35 * Math.exp(-t * 14) * Math.sin(TAU * 14 * hz(m) * t)) * Math.exp(-t * 1.5) * Math.min(1, t * 300)),
  box: (m, secs = 1) => made(secs, t => (Math.sin(TAU * hz(m) * t) + .45 * Math.sin(TAU * 3.01 * hz(m) * t) * Math.exp(-t * 7) + .2 * Math.sin(TAU * 6.2 * hz(m) * t) * Math.exp(-t * 16)) * Math.exp(-t * 4.2) * Math.min(1, t * 900)),
  pluck: m => { const n = Math.round(SR / hz(m)), d = Array.from({ length: n }, noise); for (let k = 0; k < 6; k++) for (let i = 0; i < n; i++) d[i] = (d[i] + d[(i + 1) % n]) / 2; let l = 0; return made(.36, (t, i) => { const v = d[i % n]; d[i % n] = .497 * (v + l); l = v; return 1.8 * v * Math.exp(-t * 3); }); },
  // a throat: buzzing, through three resonances that move from one vowel to another
  voice: (m, secs, from, to) => { const y = [0, 0, 0], x = [0, 0, 0]; return made(secs, t => { const u = Math.min(1, t / secs * 1.6), f = hz(m) * (1 + .012 * Math.sin(TAU * 5.5 * t) * Math.min(1, t * 4)), ph = f * t % 1, src = (ph < .5 ? Math.sin(Math.PI * ph * 2) ** 2 : 0) - .25 + .03 * noise(); let o = 0; for (let k = 0; k < 3; k++) { const c = from[k] + (to[k] - from[k]) * u, r = Math.exp(-Math.PI * [80, 100, 140][k] / SR), v = src * (1 - r) * 9 + 2 * r * Math.cos(TAU * c / SR) * y[k] - r * r * x[k]; x[k] = y[k]; y[k] = v; o += v * [1, .7, .4][k]; } return .5 * o * Math.min(1, t * 60) * Math.min(1, (secs - t) * 18); }); }
};
function mixTape(bpm, beats, put) {
  const n = Math.round(beats * 60 / bpm * SR), l = new Float32Array(n), r = new Float32Array(n), at = (beat, s, g, pan = 0) => { let i = Math.round(beat * 60 / bpm * SR); const a = g * Math.min(1, 1 - pan), b = g * Math.min(1, 1 + pan); for (let k = 0; k < s.length; k++, i++) { l[i % n] += a * s[k]; r[i % n] += b * s[k]; } };
  put(at); let top = 0; for (let i = 0; i < n; i++) top = Math.max(top, Math.abs(l[i]), Math.abs(r[i])); for (let i = 0; i < n; i++) { l[i] *= .75 / top; r[i] *= .75 / top; } return { l, r, bpm, beats };
}
const drums = (at, bars, g = 1) => { const k = S.kick(), s = S.snare(), h = S.hat(), o = S.hat(.2, 16), t1 = S.tom(45), t2 = S.tom(41); for (let b = 0; b < bars; b++) { const q = b * 4; for (const x of [0, 1.5, 2.5]) at(q + x, k, g); for (const x of [1, 3]) at(q + x, s, .8 * g, .1); for (let i = 0; i < 8; i++) at(q + i / 2, h, (i % 2 ? .75 : .4) * g, -.3); at(q + 3.5, o, .45 * g, -.3); if (b % 2) { at(q + 3.25, t1, .6 * g, -.4); at(q + 3.75, t2, .7 * g, .4); at(q + 1.75, s, .25 * g, .1); } } };
const CHORDS = [[50, 57, 60, 64, 65], [43, 58, 62, 65, 69], [48, 55, 58, 62, 64], [53, 57, 60, 64, 67]], TUNE = [[0, 74], [.75, 72], [1.5, 69], [2, 67], [3, 69], [3.5, 72], [4, 70], [4.75, 69], [5.5, 65], [6, 62], [7, 64], [7.5, 65]];
const AH = [730, 1090, 2440], EE = [280, 2250, 2900], OH = [500, 850, 2400], OO = [310, 870, 2240];
const TAPES = [
  ["Drums", () => mixTape(120, 8, at => drums(at, 2))],
  ["Electric piano", () => mixTape(96, 16, at => CHORDS.forEach((c, i) => { c.forEach((m, k) => at(i * 4 + k * .03, S.keys(m, 2.3), .3, (k - 2) * .2)); at(i * 4 + 2.5, S.keys(c[3] + 12, .8), .16, .3); at(i * 4 + 3, S.keys(c[4] + 12, .6), .14, -.3); }))],
  ["Music box", () => mixTape(104, 8, at => { TUNE.forEach(([b, m], i) => at(b, S.box(m + 12), .5, i % 2 ? .35 : -.35)); [50, 57, 58, 53].forEach((m, i) => at(i * 2, S.box(m + 12, 1.4), .3)); })],
  ["A robot, singing", () => mixTape(100, 8, at => [[0, 57, .9, AH, EE], [1, 60, .45, OH, OH], [1.5, 62, .45, EE, AH], [2, 64, 1.7, AH, OO], [4, 62, .45, OO, EE], [4.5, 60, .45, AH, AH], [5, 57, .9, EE, OH], [6, 55, 1.7, OH, AH]].forEach(([b, m, n, x, y]) => at(b, S.voice(m, n * .6, x, y), 1)))],
  ["The whole band", () => mixTape(120, 16, at => { drums(at, 4, .8); CHORDS.forEach((c, i) => { for (const x of [0, 1.5, 2.5, 3]) at(i * 4 + x, S.bass(c[0] - 12), .55); for (const x of [.5, 2]) c.slice(1).forEach((m, k) => at(i * 4 + x, S.keys(m, .7), .16, (k - 1.5) * .3)); }); TUNE.forEach(([b, m]) => at(b + 8, S.box(m + 12), .2, .3)); })]
];
const SHOTS = { bass: () => S.bass(33, .42), kick: () => S.kick().slice(0, 6800), hat: () => S.hat(.1, 40), snare: () => S.snare(), pluck: () => S.box(69, .4), chord: () => { const a = new Float32Array(43200); [57, 60, 64, 67].forEach((m, k) => S.keys(m, .9).forEach((v, i) => a[i] += v * .22)); return a; } };
if (typeof globalThis !== "undefined") Object.assign(globalThis, { TAPES, SHOTS });
