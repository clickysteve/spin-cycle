// The page's own machine: the plugin's engine, its picture, and every knob it has.
"use strict";
(() => {
const $ = (s, e = document) => e.querySelector(s), $$ = (s, e = document) => [...e.querySelectorAll(s)], el = (t, c, h = "") => { const e = document.createElement(t); if (c) e.className = c; e.innerHTML = h; return e; };
const D = window.LAUNDRY, params = Object.fromEntries(D.params.map(p => [p.id, p])), fresh = () => Object.fromEntries(D.params.map(p => [p.id, p.default])), v = fresh();
const scene = new Scene(D.programmes.map(p => p.name)), calm = matchMedia("(prefers-reduced-motion: reduce)").matches; scene.v = v;
const say = t => { $("#said").textContent = t; };

// ---- the engine: on this thread and silent until somebody presses play, then on its own
let bytes, idle, ctx, node, volume, starting, playing = false, source = 0, tapes = [], before = [], preset = 0, dry = false;
const tape = i => tapes[i] ||= TAPES[i][1](), send = m => { if (node) node.port.postMessage(m); };
async function load() {
  try { bytes = await (await fetch("site/engine.wasm")).arrayBuffer(); idle = new Wash(await WebAssembly.compile(bytes), SR); idle.set(v); idle.play(tape(0)); for (let i = 0; i < 1500; i++) idle.run(128); scene.now.read(idle.look()); }
  catch (e) { console.error(e); scene.words = "This browser cannot run it. Sorry"; }
}
const loaded = load();
async function wake() {
  if (node) { if (ctx.state !== "running") await ctx.resume(); return true; }
  return starting ||= (async () => {
    try {
      ctx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: SR, latencyHint: "interactive" }); const going = ctx.resume(); await Promise.all([loaded, ctx.audioWorklet.addModule("site/engine.js")]); await going;
      node = new AudioWorkletNode(ctx, "wash", { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { bytes, values: v } }); volume = ctx.createGain(); volume.gain.value = $("#volume").value / 100; node.connect(volume).connect(ctx.destination);
      node.port.onmessage = e => scene.now.read(e.data); node.onprocessorerror = () => { say("The machine has broken down. Reload the page to fix it."); }; send({ tape: tape(source) }); idle = null; return true;
    } catch (e) { console.error(e); starting = null; node = null; say("The sound would not start in this browser."); return false; }
  })();
}
async function play(on = true) {
  if (on && !await wake()) return; playing = on; send({ on, playing: on }); $$("[data-play]").forEach(b => { b.setAttribute("aria-pressed", on); $("span", b).textContent = on ? "STOP" : b.dataset.play; });
}
const engine = { set(x) { idle?.set(x); send({ values: x }); }, kick() { idle?.w.web_kick(); send({ kick: 1 }); scene.kicking = true; setTimeout(() => scene.kicking = false, 160); }, hold(...a) { idle?.w.web_hold(...a); send({ hold: a }); }, back(i) { idle?.w.web_throw(i); send({ throwBack: i }); }, tape(t) { idle?.play(t); send({ tape: t }); }, shot(s) { idle?.throwIn(s); send({ shot: s }); } };

// ---- what the knobs say
const pc = x => `${Math.round(x)}%`, reads = { speed: x => `${Math.round(x)} rpm`, load: x => `${Math.round(x)} item${Math.round(x) === 1 ? "" : "s"}`, heat: x => `${Math.round(x)}\u00b0`, level: x => `${x.toFixed(1)} dB`, peg: x => `${Math.round(x)}\u00b0`, gravity: x => x < 1 ? "Space" : Math.abs(x - 16) < 1 ? "The Moon" : Math.abs(x - 38) < 1 ? "Mars" : Math.abs(x - 100) < 1 ? "Earth" : pc(x) };
const toKnob = (p, x) => p.id === "speed" ? Math.log(x / p.min) / Math.log(p.max / p.min) : (x - p.min) / (p.max - p.min), fromKnob = (p, k) => { k = lim(k, 0, 1); if (p.id === "speed") return p.min * Math.pow(p.max / p.min, k); let x = p.min + k * (p.max - p.min); if (p.step) x = Math.round(x / p.step) * p.step; return lim(x, p.min, p.max); };
const knobs = {}, picks = {};
function change(values, quietly) {
  Object.assign(v, values); engine.set(values); for (const id in values) { knobs[id]?.(); if (picks[id]) picks[id].value = v[id]; }
  if ("programme" in values) $$("[data-programme]").forEach(b => b.setAttribute("aria-pressed", +b.dataset.programme === v.programme));
  if ("door" in values) { const b = $("#lock"); b.setAttribute("aria-pressed", !!v.door); b.textContent = v.door ? "DOOR LOCKED" : "LOCK THE DOOR"; }
  if ("turn" in values) $("#k-speed").classList.toggle("off", v.turn > 0); if ("pocket" in values) $("#k-pocketLevel").classList.toggle("off", !v.pocket); near(); if (!quietly) $$("[data-act].did").forEach(b => b.classList.remove("did"));
}
function loadPreset(i) { preset = (i + D.presets.length) % D.presets.length; $("#preset").value = preset; change({ ...fresh(), ...D.presets[preset].values, door: 0 }); }
function choose(i) { source = i; $("#source").value = i; engine.tape(tape(i)); }

const SVG = k => { const a = -2.356 + 4.712 * k, s = Math.sin(a), c = -Math.cos(a), top = 15 - 30 * k; return `<circle r="27" fill="var(--ink)"/><circle class="rim" r="25" fill="var(--enamel)"/><circle r="17" fill="var(--ink)"/><circle r="15.4" fill="#4a5470"/>${k > .004 ? `<path clip-path="url(#hole)" d="M-16 17V${top}Q-8 ${top - 3} 0 ${top}Q8 ${top + 3} 16 ${top}V17z" fill="var(--water)"/>` : ""}<path d="M-10.5-4A11 11 0 0 1-4.8-10" fill="none" stroke="#fff" stroke-opacity=".55" stroke-width="2.6" stroke-linecap="round"/><path d="M${17.5 * s} ${17.5 * c}L${24.6 * s} ${24.6 * c}" stroke="var(--red)" stroke-width="5"/>`; };
function makeKnob(id, label) {
  const p = params[id], read = reads[id] || pc, k = el("div", "knob", `<b>${label}</b><svg viewBox="-28 -28 56 56" role="slider" tabindex="0" aria-label="${p.name}" aria-valuemin="0" aria-valuemax="100"></svg><output></output>`), s = $("svg", k); k.id = "k-" + id; k.title = p.tip;
  const show = knobs[id] = () => { const u = toKnob(p, v[id]); s.innerHTML = SVG(u); s.setAttribute("aria-valuenow", Math.round(u * 100)); s.setAttribute("aria-valuetext", read(v[id])); $("output", k).textContent = read(v[id]); };
  const turn = u => { const x = { [id]: fromKnob(p, u) }; if (id === "speed" && v.turn) x.turn = 0; change(x); }; let at, from;
  s.onpointerdown = e => { s.setPointerCapture(e.pointerId); at = [e.clientX, e.clientY]; from = toKnob(p, v[id]); s.focus({ preventScroll: true }); };
  s.onpointermove = e => { if (!at) return; from = lim(from + (e.clientX - at[0] - e.clientY + at[1]) / (e.shiftKey ? 1200 : 190), 0, 1); at = [e.clientX, e.clientY]; turn(from); }; s.onpointerup = s.onpointercancel = () => at = null; s.ondblclick = () => change({ [id]: p.default });
  s.onkeydown = e => { const d = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1, PageUp: 5, PageDown: -5 }[e.key]; if (d) { e.preventDefault(); const u = toKnob(p, v[id]), one = Math.max(.02, p.id === "speed" ? 0 : p.step / (p.max - p.min)); turn(u + d * one); } else if (e.key === "Home" || e.key === "End") { e.preventDefault(); turn(e.key === "Home" ? 0 : 1); } }; show(); return k;
}
function fillPanel() {
  const rack = $("#rack"); D.programmes.forEach((p, i) => { const b = el("button", "", `<img src="site/art/icon${i}.webp" width="44" height="44" alt=""><span>${p.name}</span>`); b.dataset.programme = i; b.title = p.blurb; b.onclick = () => change({ programme: i }); rack.append(b); });
  for (const [id, label] of [["chop", "CHOP BY"], ["turn", "ONE TURN"], ["ironTo", "IRON TO"], ["cycle", "WHOLE CYCLE"], ["pocket", "IN A POCKET"]]) { const l = el("label", "pick", `<b>${label}</b><select>${params[id].choices.map((c, i) => `<option value="${i}">${c}</option>`).join("")}</select>`); l.title = params[id].tip; picks[id] = $("select", l); picks[id].onchange = e => change({ [id]: +e.target.value }); $("#picks").append(l); }
  const rows = [["load:LOAD", "speed:SPEED", "gravity:GRAVITY", "water:WATER", "suds:SUDS", "heat:HEAT", "softener:SOFTENER"], ["fresh:NEW WASHING", "length:LENGTH", "iron:IRON", "insideOut:INSIDE OUT", "colourRun:COLOUR RUN", "fade:FADE", "wobble:WOBBLE"], ["pocketLevel:POCKET", "width:WIDTH", "mix:MIX", "level:LEVEL"]];
  rows.forEach((r, i) => r.forEach(x => $("#row" + i).append(makeKnob(...x.split(":"))))); $("#row2").append($("#buttons"));
  $("#preset").innerHTML = D.presets.map((p, i) => `<option value="${i}">${p.name}</option>`).join(""); $("#preset").onchange = e => loadPreset(+e.target.value); $("#prev").onclick = () => loadPreset(preset - 1); $("#next").onclick = () => loadPreset(preset + 1);
  $("#source").innerHTML = TAPES.map(([n], i) => `<option value="${i}">${n}</option>`).join("") + `<option value="own">Something of yours...</option>`;
  $("#source").onchange = e => { if (e.target.value === "own") { e.target.value = source; $("#file").click(); } else { choose(+e.target.value); play(); } };
  $("#lock").onclick = () => change({ door: v.door ? 0 : 1 }); $("#kick").onclick = () => engine.kick(); $("#dip").onclick = dip; $("#undip").onclick = () => { if (before.length) change(before.pop()); $("#undip").disabled = !before.length; };
}
// the same dice as the plugin's LUCKY DIP
function dip() {
  before.push({ ...v }); if (before.length > 30) before.shift(); $("#undip").disabled = false; const n = k => Math.floor(Math.random() * k), of = a => a[n(a.length)], often = (p, a, b, or) => Math.random() < p ? Math.round(a + Math.random() * (b - a)) : or;
  change({ programme: n(12), chop: of([0, 0, 3, 3, 5, 5]), turn: of([2, 3, 3, 4, 4, 4, 5, 6]), load: 4 + n(11), water: often(.7, 5, 85, 0), heat: often(.4, 0, 95, 30), suds: often(.6, 5, 90, 0), softener: often(.5, 5, 80, 10), gravity: often(.4, 10, 180, 100), fresh: often(.4, 10, 90, 100), insideOut: often(.35, 20, 100, 0), colourRun: often(.35, 20, 100, 0), fade: often(.25, 10, 60, 0), wobble: often(.5, 5, 70, 10), length: often(.35, 15, 90, 100), pocket: Math.random() < .25 ? 1 + n(4) : 0, peg: often(.3, 0, 359, 0) });
}
async function own(file) {
  if (!file) return; say("Sorting your washing..."); try { if (!await wake()) return; const b = await ctx.decodeAudioData(await file.arrayBuffer()), n = Math.min(b.length, 180 * SR), l = b.getChannelData(0).slice(0, n), r = (b.numberOfChannels > 1 ? b.getChannelData(1) : l).slice(0, n); let o = $("#source option[value='99']"); if (!o) { o = el("option"); o.value = 99; $("#source").prepend(o); } o.textContent = file.name.slice(0, 40); tapes[99] = { l, r, bpm: +$("#bpm").value || 120, beats: 0 }; $("#tempo").hidden = false; choose(99); play(); say(`Washing ${file.name}. It stays on your computer.`); } catch (e) { say("That does not seem to be a sound."); }
}

// ---- the picture
const machine = $("#machine"), line = $("#line"), small = $("#small"), fit = (c, w, h) => { const d = Math.min(2, devicePixelRatio || 1), k = c.clientWidth * d / w; if (!k) return null; const W = Math.round(w * k), H = Math.round(h * k); if (c.width !== W || c.height !== H) { c.width = W; c.height = H; } const g = c.getContext("2d"); g.setTransform(k, 0, 0, k, 0, 0); g.clearRect(0, 0, w, h); return g; };
let last = 0, seen = true, owed = 0, logoTurn = 0; const letters = $$("#logo g[data-i]");
function frame(t) {
  requestAnimationFrame(frame); const s = Math.min(.1, (t - last) / 1000 || 0); last = t;
  if (idle && !(calm && !scene.grab[0])) { owed += s * SR; while (owed >= 256) { idle.run(256); owed -= 256; } scene.now.read(idle.look()); }
  scene.tick(s); if (seen) { const g = fit(machine, 520, 616); if (g) scene.machine(g); const l = fit(line, 560, 92); if (l) scene.line(l); if (!calm) { logoTurn += s * lim(scene.now.omega * .5, -9, 9); letters.forEach((e, i) => { const k = +e.dataset.i; e.setAttribute("transform", `translate(${e.dataset.x} ${(.05 * Math.cos(k * 1.7 + logoTurn)).toFixed(3)}) rotate(${(5.73 * Math.sin(k * 2.1 + logoTurn)).toFixed(2)} ${e.dataset.w / 2} .5)`); }); } }
  else { const g = fit(small, 360, 360); if (g) scene.door(g); }
  const n = scene.now; $("#rpm").textContent = Math.round(Math.abs(n.rpm)); const what = Math.abs(n.gees) < 1 ? 0 : Math.abs(n.rpm) < 400 ? 1 : 2; if (speedState !== what) { speedState = what; $$("#fast [data-state]").forEach((e, i) => e.classList.toggle("now", i === what)); }
  $("#play-head").setAttribute("transform", `translate(${14 + 630 * Math.max(0, n.phase)} 0)`); $("#play-head").style.opacity = n.phase >= 0 ? 1 : 0;
}
let speedState = -1;
const spot = (c, e, w) => { const r = c.getBoundingClientRect(); return [(e.clientX - r.left) * w / r.width, (e.clientY - r.top) * w / r.width]; }, inDrum = (x, y) => { const [sx, sy] = scene.shake; return [(x - 276 - sx) / 150, (y - 362 - sy) / 150]; };
const CURSORS = { garment: "grab", peg: "grab", glass: "ns-resize", handle: "pointer", dial: "pointer", boot: "pointer" }, HINTS = { garment: "A piece of the sound. Drag it, fling it, drop it.", peg: "Things stuck to the wall play as they pass this. Drag it round.", glass: "Drag up or down for more or less water.", handle: "Locks the door. What is in there goes round for ever.", dial: "The programme. Drag it, or click for the next one.", boot: "Kick it.", cat: "She likes the slow programmes." };
let from, start;
machine.addEventListener("touchstart", e => { const [x, y] = spot(machine, e.touches[0], 520); if (["garment", "peg", "dial", "handle", "boot"].includes(scene.at(x, y)[0])) e.preventDefault(); }, { passive: false });
machine.onpointerdown = e => {
  const [x, y] = spot(machine, e, 520), [part, i] = scene.at(x, y); if (!part || part === "glass" && e.pointerType === "touch") return; scene.grab = [part, i]; start = [x, y]; machine.setPointerCapture(e.pointerId);
  if (part === "garment") engine.hold(i, ...inDrum(x, y)); if (part === "boot") engine.kick(); if (part === "handle") change({ door: v.door ? 0 : 1 }); if (part === "glass") from = v.water; if (part === "dial") from = v.programme;
};
machine.onpointermove = e => {
  const [x, y] = spot(machine, e, 520), [part, i] = scene.grab; if (!part) { scene.over = scene.at(x, y); machine.style.cursor = CURSORS[scene.over[0]] || ""; machine.title = HINTS[scene.over[0]] || ""; return; }
  if (part === "garment") engine.hold(i, ...inDrum(x, y)); if (part === "glass") change({ water: lim(from + (start[1] - y) / 3, 0, 100) }); if (part === "dial") change({ programme: ((from + Math.round((start[1] - y + x - start[0]) / 14)) % 12 + 12) % 12 });
  if (part === "peg") { const [dx, dy] = inDrum(x, y); let a = Math.atan2(dx, -dy) * 180 / Math.PI; if (a < 0) a += 360; change({ peg: e.shiftKey ? Math.round(a / 15) * 15 % 360 : a }); }
};
const drop = e => { const [part] = scene.grab; if (part === "garment") engine.hold(-1, 0, 0); if (part === "dial" && e.type === "pointerup") { const [x, y] = spot(machine, e, 520); if (Math.hypot(x - start[0], y - start[1]) < 3) change({ programme: (v.programme + 1) % 12 }); } scene.grab = ["", 0]; };
machine.onpointerup = machine.onpointercancel = drop; machine.onpointerleave = () => scene.over = ["", 0]; machine.ondblclick = e => { if (scene.at(...spot(machine, e, 520))[0] === "peg") change({ peg: 0 }); };
const pegged = e => { const [x, y] = spot(line, e, 560); let best = -1; scene.now.line.forEach((t, i) => { const [a, b] = scene.onLine(i); if (t.live && Math.abs(x - a) < 28 && y > b - 8 && y < b + 62) best = i; }); return best; };
line.onpointermove = e => { const i = pegged(e); scene.over = i < 0 ? ["", 0] : ["line", i]; line.style.cursor = i < 0 ? "" : "pointer"; }; line.onpointerleave = () => scene.over = ["", 0]; line.onclick = e => { const i = pegged(e); if (i >= 0) engine.back(i); };

// ---- the rest of the page works the same machine
const BASE = { ...fresh(), ...{ chop: 3, mix: 100, iron: 80, suds: 10, water: 25 } };
function act(b) {
  const a = JSON.parse(b.dataset.act); if (a.kick) { engine.kick(); if (!playing) play(); return; } if (a.dip) { dip(); play(); return; } if (a.lock) { change({ door: v.door ? 0 : 1 }); play(); return; }
  if (a.shot) { if (v.door) change({ door: 0 }); if (!node && v.chop) change({ chop: 0 }); wake().then(ok => { if (ok) { if (!playing) { send({ on: true, playing: false }); } engine.shot((shots[a.shot] ||= SHOTS[a.shot]())); } }); b.classList.remove("did"); void b.offsetWidth; b.classList.add("did"); return; }
  if (a.source !== undefined && a.source !== source) choose(a.source); if (a.preset !== undefined) loadPreset(a.preset); if (a.set) change({ ...(a.clean ? BASE : {}), ...a.set, door: 0 }); b.classList.add("did"); play();
}
const shots = {};
function near() { const f = $("#rate"); if (document.activeElement !== f) f.value = toKnob(params.speed, v.speed) * 1000; const i = $("#flat"); if (document.activeElement !== i) i.value = v.iron; press(); }
function press() { $$("#pressed g").forEach(g => { const u = v.iron / 100, x = +g.dataset.a + (g.dataset.b - g.dataset.a) * u; g.setAttribute("transform", `translate(${x} 0) rotate(${(1 - u) * g.dataset.r} 0 39)`); }); $("#flat-is").textContent = pc(v.iron); }

fillPanel(); change({ ...v }, true); loadPreset(0); requestAnimationFrame(frame);
document.addEventListener("click", e => { const b = e.target.closest("[data-act]"); if (b) act(b); });
$$("[data-play]").forEach(b => b.onclick = () => play(!playing)); $("#volume").oninput = e => { if (volume) volume.gain.setTargetAtTime(e.target.value / 100, ctx.currentTime, .02); };
const hear = $("#dry"); hear.onclick = () => { dry = !dry; hear.setAttribute("aria-pressed", dry); hear.textContent = dry ? "UNWASHED" : "WASHED"; send({ dry }); };
$("#rate").oninput = e => { change({ turn: 0, speed: fromKnob(params.speed, e.target.value / 1000) }); }; $("#flat").oninput = e => change({ iron: +e.target.value });
$("#file").onchange = e => { own(e.target.files[0]); e.target.value = ""; }; $("#bpm").onchange = () => { if (tapes[99]) { tapes[99].bpm = lim(+$("#bpm").value || 120, 40, 240); if (source === 99) choose(99); } };
addEventListener("dragover", e => e.preventDefault()); addEventListener("drop", e => { e.preventDefault(); own(e.dataTransfer.files[0]); });
new IntersectionObserver(([e]) => { seen = e.isIntersecting; $("#follow").classList.toggle("up", !seen); }, { threshold: .12 }).observe(machine);
const chapters = $$("nav a[href^='#']"), look = new IntersectionObserver(es => es.forEach(e => { if (e.isIntersecting) chapters.forEach(a => { const on = a.hash === "#" + e.target.id; a.classList.toggle("on", on); if (on) { const d = a.parentNode; d.scrollLeft = a.offsetLeft - (d.clientWidth - a.offsetWidth) / 2; } }); }), { rootMargin: "-30% 0px -60%" }); $$("main > section[id]").forEach(s => look.observe(s));
document.fonts?.load("700 17px Jost"); window.laundry = { v, scene, get on() { return playing; }, get awake() { return !!node; }, get where() { return idle ? "page" : "worklet"; } };
})();
