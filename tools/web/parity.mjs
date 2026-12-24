import fs from "node:fs"; import { execFile } from "node:child_process"; import { promisify } from "node:util"; import vm from "node:vm";
const T = process.argv[2], run = promisify(execFile), sr = 48000, secs = 24, n = Math.floor(sr * secs / 128) * 128, inp = new Float32Array(n); let s = 7; const rnd = () => (s = s * 16807 % 2147483647) / 1073741823.5 - 1;
for (let i = 0; i < n; i++) { const t = i / sr, k = t % .5, h = t % .25, sn = (t + .5) % 1; inp[i] = .7 * Math.sin(6.2832 * (50 * k + 4 * (1 - Math.exp(-k * 30)))) * Math.exp(-k * 9) + .4 * rnd() * Math.exp(-sn * 18) + .15 * rnd() * Math.exp(-h * 60) + .2 * Math.sin(6.2832 * [220, 262, 330, 196][Math.floor(t * 2) % 4] * t) * Math.exp(-(t % .375) * 7); }
fs.writeFileSync(`${T}/in.f32`, inp); vm.runInThisContext(fs.readFileSync("docs/site/engine.js", "utf8"));
const mod = new WebAssembly.Module(fs.readFileSync("docs/site/engine.wasm")), base = { programme: 0, chop: 3, turn: 4, speed: 50, ironTo: 3, cycle: 0, pocket: 0, load: 9, water: 30, heat: 30, suds: 20, softener: 15, gravity: 100, fresh: 100, iron: 60, insideOut: 0, colourRun: 0, fade: 0, wobble: 15, length: 100, pocketLevel: 50, width: 100, mix: 100, level: 0, peg: 0, door: 0 };
const about = a => { let e = 0, d = 0, peak = 0; for (let i = 256 * 750; i < a.length; i++) { e += a[i] ** 2; const x = a[i] - a[i - 1]; d += x * x; peak = Math.max(peak, Math.abs(a[i])); if (!Number.isFinite(a[i])) return [NaN, NaN, NaN]; } return [Math.sqrt(e / a.length), Math.sqrt(d / e), peak]; };
const tries = [...Array(12)].map((_, i) => [`programme ${i}`, { programme: i }]).concat([["everything", { colourRun: 100, insideOut: 60, heat: 90, pocket: 4, wobble: 60, suds: 80 }], ["buzzing", { turn: 0, speed: 900 }]]);
let bad = 0;
const rows = await Promise.all(tries.map(async ([name, more], j) => {
  const v = { ...base, ...more }, out = `${T}/o${j}`; await run(`${T}/native`, [`${T}/in.f32`, out, ...KNOBS.map(k => v[k])]); const b = fs.readFileSync(out), a = about(new Float32Array(b.buffer, b.byteOffset, b.length / 4));
  const w = new Wash(mod, sr); w.set(v); const web = new Float32Array(n * 2), t0 = performance.now(); w.play({ l: inp, r: inp, bpm: 120, beats: secs * 2 });
  for (let i = 0; i < n; i += 128) { w.run(128); web.set(w.audio[2].subarray(0, 128), i * 2); web.set(w.audio[3].subarray(0, 128), i * 2 + 128); }
  return [name, a, about(web), (performance.now() - t0) / secs / 10];
}));
for (const [name, a, b, cpu] of rows) { const db = 20 * Math.log10(b[0] / a[0]), br = b[1] / a[1], ok = Math.abs(db) < 3 && br > .6 && br < 1.67; bad += !ok; console.log(`${ok ? "ok  " : "FAIL"}  ${name.padEnd(13)} level ${db.toFixed(1).padStart(5)} dB   brightness x${br.toFixed(2)}   peak ${a[2].toFixed(2)} / ${b[2].toFixed(2)}   web ${cpu.toFixed(1)}% of one core`); }
process.exit(bad ? 1 : 0);
