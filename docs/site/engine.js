// The plugin's own engine (engine.wasm, made from Source/WashEngine.h by tools/web/build.sh), and the thread it plays on.
// The page loads this file twice: once for itself, to have something going round before you press play, and once as an AudioWorklet.
const KNOBS = ["programme", "chop", "turn", "speed", "ironTo", "cycle", "pocket", "load", "water", "heat", "suds", "softener", "gravity", "fresh", "iron", "insideOut", "colourRun", "fade", "wobble", "length", "pocketLevel", "width", "mix", "level", "peg", "door"];
const HEAD = ["angle", "omega", "water", "foam", "shakeX", "shakeY", "flung", "gees", "rpm", "pegGlow", "phase", "in", "out", "garments"];
const THING = ["live", "garment", "insideOut", "kind", "colour", "stain", "x", "y", "r", "angle", "wet", "life", "glow", "size", "id"];
const BODIES = 20, LINES = 8, BUBBLES = 28, SHOWN = HEAD.length + (BODIES + LINES) * THING.length + BUBBLES * 4;

class Wash {
  constructor(module, rate) {
    const memory = new WebAssembly.Memory({ initial: 32 }), stack = 1 << 20;
    this.w = new WebAssembly.Instance(module, { env: {
      __linear_memory: memory, __stack_pointer: new WebAssembly.Global({ value: "i32", mutable: true }, stack), __indirect_function_table: new WebAssembly.Table({ initial: 16, element: "anyfunc" }),
      js_sin: Math.sin, js_cos: Math.cos, js_exp: Math.exp, js_exp_d: Math.exp, js_exp2: v => Math.pow(2, v), js_pow: Math.pow, js_tanh: Math.tanh, js_atan2: Math.atan2 } }).exports;
    this.w.web_start(rate, stack); this.rate = rate; this.beat = 0;
    const at = (p, n) => new Float32Array(memory.buffer, p, n);   // after web_start, which is the last time the memory grows
    this.knobs = at(this.w.web_knobs(), KNOBS.length); this.shown = at(this.w.web_shown(), SHOWN); this.audio = [0, 1, 2, 3].map(i => at(this.w.web_audio(i), 1024));
    this.sound = at(this.w.web_sound(), 48000); this.tape = null; this.playing = true; this.gain = 1;
  }
  set(values) { KNOBS.forEach((k, i) => { if (values[k] !== undefined) this.knobs[i] = +values[k]; }); }
  play(tape) { const same = this.tape && tape.bpm === this.tape.bpm; this.tape = tape; if (!same || !tape.beats) { this.beat = 0; this.at = 0; } }
  throwIn(sound) { const n = Math.min(sound.length, 48000); this.sound.set(sound.subarray(0, n)); this.w.web_wear(n); }   // straight in the drum. It is heard when it lands
  // n samples, 1024 at most, into audio[2] and [3]
  run(n) {
    const [l, r] = this.audio, t = this.tape, bpm = t ? t.bpm : 120, per = bpm / 60 / this.rate;
    if (t && this.playing) {
      const size = t.l.length; let i = t.beats ? Math.round(this.beat % t.beats / per) % size : this.at % size;
      for (let k = 0; k < n; k++) { l[k] = t.l[i]; r[k] = t.r[i]; if (++i >= size) i = 0; }
      this.at = i;
    } else { l.fill(0, 0, n); r.fill(0, 0, n); }
    this.w.web_wash(n, bpm, this.beat); this.beat += n * per;
  }
  look() { this.w.web_look(); return this.shown; }
}

if (typeof registerProcessor === "function") registerProcessor("wash", class extends AudioWorkletProcessor {
  constructor(o) {
    super(); const { bytes, values } = o.processorOptions; this.wash = new Wash(new WebAssembly.Module(bytes), sampleRate); this.wash.set(values); this.count = 0; this.loud = 0; this.on = false;
    this.port.onmessage = ({ data: d }) => {
      const w = this.wash;
      if (d.values) w.set(d.values); if (d.tape) w.play(d.tape); if (d.shot) w.throwIn(d.shot); if (d.playing !== undefined) w.playing = d.playing; if (d.on !== undefined) this.on = d.on;
      if (d.kick) w.w.web_kick(); if (d.throwBack !== undefined) w.w.web_throw(d.throwBack); if (d.hold) w.w.web_hold(...d.hold); if (d.dry !== undefined) this.dry = d.dry;
    };
  }
  process(_, outputs) {
    const out = outputs[0], n = out[0].length, w = this.wash;
    w.run(n); const from = this.dry ? 0 : 2;
    for (let i = 0; i < n; i++) { this.loud += ((this.on ? 1 : 0) - this.loud) * 0.002; out[0][i] = w.audio[from][i] * this.loud * 0.8; if (out[1]) out[1][i] = w.audio[from + 1][i] * this.loud * 0.8; }
    if ((this.count += n) >= 1000) { this.count = 0; this.port.postMessage(w.look().slice()); }
    return true;
  }
});
if (typeof globalThis !== "undefined") Object.assign(globalThis, { Wash, KNOBS, HEAD, THING, BODIES, LINES, BUBBLES });
