// The laundry room, drawn as the plugin draws it. A copy of Source/LaundryScene.cpp: change them together.
"use strict";
const INK = "#22263d", CREAM = "#fbeed3", ENAMEL = "#fdf6e6", SHADE = "#e9dcc3", RED = "#e2513a", MUST = "#f2b33d", WATER = "#4fb0d9", DEEP = "#2f86b8", CHROME = "#b9c3cc", CHROMED = "#8996a3", DRUM = "#4a5470", WOOD = "#e0a96a", GLOW = "#ffc65a";
const DYES = ["#e2513a", "#f2b33d", "#2f9c8f", "#f28fa8", "#4a7fd0", "#7cb052", "#f08a3c", "#9466b8"], TAU = Math.PI * 2, FACE = "Futura, Jost, 'Century Gothic', sans-serif";
const lim = (v, a, b) => Math.min(b, Math.max(a, v)), hex = c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)), rgb = a => "#" + a.map(v => Math.round(lim(v, 0, 255)).toString(16).padStart(2, "0")).join("");
const mixed = (a, b, t) => { const x = hex(a), y = hex(b); return rgb(x.map((v, i) => v + (y[i] - v) * t)); }, alpha = (c, a) => `rgba(${hex(c).join()},${lim(a, 0, 1)})`;

// ---- clothes, one unit from the middle to the edge. Straight corners are rounded off, as JUCE does it
function rounded(path, radius) {
  const t = path.trim().split(/\s+/), cmds = []; for (let i = 0; i < t.length;) { const c = t[i++]; if (c === "Z") { cmds.push([c]); continue; } const n = { M: 2, L: 2, Q: 4, C: 6 }[c]; cmds.push([c, ...t.slice(i, i + n).map(Number)]); i += n; }
  const out = new Path2D(); let start = 0;
  while (start < cmds.length) {
    let end = start + 1; while (end < cmds.length && cmds[end][0] !== "M") end++;
    let sub = cmds.slice(start, end); const closed = sub[sub.length - 1][0] === "Z"; if (closed) sub.pop();
    const first = sub[0].slice(1), tail = c => c.slice(-2); if (closed) { const l = tail(sub[sub.length - 1]); if (Math.hypot(l[0] - first[0], l[1] - first[1]) > 1e-6) sub.push(["L", ...first]); }
    const segs = sub.slice(1).map((c, i) => ({ k: c[0], a: tail(sub[i]), v: c.slice(1), b: tail(c) })), n = segs.length, cut = (p, q) => { const d = Math.hypot(q[0] - p[0], q[1] - p[1]) || 1, r = Math.min(radius, d / 2); return [p[0] + (q[0] - p[0]) * r / d, p[1] + (q[1] - p[1]) * r / d]; };
    const corner = i => { const s = segs[i], next = i + 1 < n ? segs[i + 1] : closed ? segs[0] : null; return next && s.k === "L" && next.k === "L"; };
    let p = closed && corner(n - 1) ? cut(first, segs[0].b) : first; out.moveTo(...p);
    segs.forEach((s, i) => { if (corner(i)) { const next = segs[(i + 1) % n]; out.lineTo(...cut(s.b, s.a)); out.quadraticCurveTo(...s.b, ...cut(next.a, next.b)); } else if (s.k === "L") out.lineTo(...s.b); else if (s.k === "Q") out.quadraticCurveTo(...s.v); else out.bezierCurveTo(...s.v); });
    if (closed) out.closePath(); start = end;
  }
  return out;
}
const CUTS = [
  ["M -.42 -1 L .22 -1 L .22 .05 C .3 .3 .95 .3 .95 .66 C .95 1 .5 .98 .1 .95 C -.5 .9 -.5 .4 -.42 .1 Z", "M-.42-.72H.22"],
  ["M -.95 -.62 L .95 -.62 L .92 -.1 C .5 .05 .3 .3 .24 .7 L -.24 .7 C -.3 .3 -.5 .05 -.92 -.1 Z", "M-.94-.4H.94"],
  ["M -.3 -.85 Q 0 -.55 .3 -.85 L .98 -.48 L .76 0 L .52 -.13 L .54 .88 L -.54 .88 L -.52 -.13 L -.76 0 L -.98 -.48 Z", "M-.54.74H.54"],
  ["M -.28 -.88 L .28 -.88 C .7 -.8 .85 -.4 1 .5 L .7 .6 L .5 0 L .52 .86 L -.52 .86 L -.5 0 L -.7 .6 L -1 .5 C -.85 -.4 -.7 -.8 -.28 -.88 Z", "M-.52.62H.52M-.3-.68Q0-.52.3-.68"],
  ["M -.56 -1 L .56 -1 L .74 .98 L .2 1 L 0 -.2 L -.2 1 L -.74 .98 Z", "M-.57-.8H.57M0-.8V-.2M-.54-.45Q-.25-.45-.22-.78M.54-.45Q.25-.45.22-.78"],
  ["M -.72 -.98 Q 0 -.88 .72 -.98 Q .62 0 .74 .96 Q 0 .86 -.74 .96 Q -.62 0 -.72 -.98 Z", "M-.67.62Q0 .54.67.62M-.68.74Q0 .66.68.74"]].map(([s, m]) => ({ shape: rounded(s, .12), seams: new Path2D(m) }));
const STRIPES = new Path2D("M-1.1-.35H1.1V-.18H-1.1zM-1.1.07H1.1V.24H-1.1zM-1.1.49H1.1V.66H-1.1z"), DOTS = new Path2D(), STAINS = new Path2D();
for (let i = 0; i < 9; i++) { const x = -.6 + .55 * (i % 3) + (Math.floor(i / 3) === 1 ? .25 : 0), y = -.4 + .5 * Math.floor(i / 3); DOTS.moveTo(x + .1, y); DOTS.arc(x, y, .1, 0, TAU); }
for (const [x, y, w, h] of [[-.75, -.1, .85, .7], [.05, -.75, .5, .55], [.2, .35, .4, .35]]) { STAINS.moveTo(x + w, y + h / 2); STAINS.ellipse(x + w / 2, y + h / 2, w / 2, h / 2, 0, 0, TAU); }

function garment(g, size, t) {   // at the origin, already turned
  const c = CUTS[t.kind] || CUTS[2], jeans = t.kind === 4, dye = DYES[t.colour & 7]; let col = jeans ? mixed(DYES[4], dye, .25) : dye, trim = jeans ? MUST : t.colour % 3 === 0 ? CREAM : t.colour % 3 === 1 ? RED : MUST;
  col = mixed(col, CREAM, lim((1 - t.life) * .9, 0, .85)); col = mixed(col, "#000000", 1 - 1 / (1 + t.wet * .18)); if (t.insideOut) { col = mixed(col, CREAM, .45); trim = alpha(INK, .65); }
  g.save(); g.scale(size, size); g.lineJoin = "round"; const u = 1 / size;
  if (t.glow > .03) { g.strokeStyle = alpha("#ffffff", Math.min(.95, t.glow * 1.3)); g.lineWidth = (4 + 7 * t.glow) * u; g.stroke(c.shape); }
  g.fillStyle = col; g.fill(c.shape); g.save(); g.clip(c.shape);
  if (!t.insideOut && !jeans) { g.fillStyle = trim[0] === "#" ? mixed(trim, CREAM, (1 - t.life) * .7) : trim; if (t.kind === 0 || t.kind === 3) g.fill(STRIPES); else if (t.colour % 2 === 0) g.fill(DOTS); }
  if (t.stain >= 0 && t.stain !== t.colour) { g.fillStyle = alpha(DYES[t.stain & 7], .8); g.fill(STAINS); }
  g.restore();
  if (t.insideOut) { g.save(); g.scale(.8, .8); g.setLineDash([.17, .15]); g.lineWidth = 1.6 * u; g.strokeStyle = trim; g.stroke(c.shape); g.restore(); g.fillStyle = "#fff"; g.strokeStyle = INK; g.lineWidth = 1.2 * u; g.beginPath(); g.rect(-.13, -.55, .26, .3); g.fill(); g.stroke(); }
  else { g.strokeStyle = jeans ? MUST : alpha(INK, .75); g.lineWidth = Math.max(1, size * .05) * u; g.stroke(c.seams); }
  g.strokeStyle = INK; g.lineWidth = lim(size * .075, 1.6, 2.6) * u; g.stroke(c.shape); g.restore();
}

// ---- small tools
const pen = g => ({
  ink(p, c, w = 2.4) { g.fillStyle = c; g.fill(p); g.strokeStyle = INK; g.lineWidth = w; g.lineJoin = "round"; g.stroke(p); },
  box(x, y, w, h, r) { const p = new Path2D(); p.roundRect(x, y, w, h, r); return p; },
  oval(x, y, rx, ry = rx) { const p = new Path2D(); p.ellipse(x, y, rx, ry, 0, 0, TAU); return p; },
  arc(x, y, r, a, b, w, c) { g.beginPath(); g.arc(x, y, r, a - Math.PI / 2, b - Math.PI / 2); g.lineWidth = w; g.lineCap = "round"; g.strokeStyle = c; g.stroke(); g.lineCap = "butt"; },
  line(p, c, w, cap = "round") { g.strokeStyle = c; g.lineWidth = w; g.lineCap = cap; g.lineJoin = "round"; g.stroke(p); g.lineCap = "butt"; },
  say(t, x, y, size, c, bold, align = "left") { g.font = `${bold ? 700 : 400} ${size}px ${FACE}`; g.fillStyle = c; g.textAlign = align; g.textBaseline = "middle"; g.fillText(t, x, y); }
});
const P = s => new Path2D(s);
const HEADSHAPE = rounded("M -16 -6 L -15 -23 L -5 -13 L 5 -13 L 15 -23 L 16 -6 C 19 14 -19 14 -16 -6 Z", 2.5), BOOT = rounded("M 8 622 L 35 622 L 36 662 C 48 664 60 670 60 686 L 8 686 Z", 4), PADDLE = P("M-34-160C-22-150-16-121 0-119C16-121 22-150 34-160Z");
const STAR = (() => { const p = new Path2D(); for (let i = 0; i < 22; i++) { const r = i & 1 ? 20 : 11, a = .2 + i * Math.PI / 11; p[i ? "lineTo" : "moveTo"](99 + r * Math.sin(a), 143 - r * Math.cos(a)); } p.closePath(); return p; })();
const thingPic = {
  1(g, b, w) { b.ink(b.oval(0, 0, 1), MUST, w); b.say("5", 0, .06, 1.5, INK, true, "center"); },
  2(g, b, w) { const k = P("M.75.05H.95V.43H.75zM1.05.05H1.25V.33H1.05z"); b.ink(k, MUST, w); b.ink(b.oval(-.6, -.05, .5), MUST, w); b.ink(P("M-.15-.18H1.25V.08H-.15z"), MUST, w); b.ink(b.oval(-.65, -.1, .25), DRUM, w); },
  3(g, b, w) { b.ink(P("M-1.05 0C-.9 1.1.8 1.1.85.25C.85-.1.4 0 .2.05C-.3.2-.7.2-1.05 0Z"), "#ffcf3a", w); b.ink(b.oval(.42, -.42, .52), "#ffcf3a", w); b.ink(P("M.85-.5L1.35-.32L.88-.18Z"), "#f08a3c", w); g.fillStyle = INK; g.fill(b.oval(.58, -.57, .1, .11)); },
  4(g, b, w) { b.ink(b.box(-1.05, -.62, 2.1, 1.24, .08), "#bb5a3c", w); g.fillStyle = alpha(INK, .75); for (const x of [-.6, 0, .6]) g.fill(b.oval(x, 0, .17)); }
};

// ---- what the engine last said
class Picture {
  constructor() { HEAD.forEach(k => this[k] = 0); this.phase = -1; this.body = []; this.line = []; this.bubble = []; }
  read(a) { let i = 0; HEAD.forEach(k => this[k] = a[i++]); const thing = () => { const t = {}; THING.forEach(k => t[k] = a[i++]); return t; }; this.body = Array.from({ length: BODIES }, thing); this.line = Array.from({ length: LINES }, thing); this.bubble = Array.from({ length: BUBBLES }, () => ({ live: a[i++], x: a[i++], y: a[i++], r: a[i++] })); }
}

class Scene {
  constructor(programmes) { this.names = programmes; this.now = new Picture(); this.v = {}; this.clock = 0; this.alarm = 0; this.boot = 0; this.handle = 0; this.ids = []; this.dropped = []; this.over = ["", 0]; this.grab = ["", 0]; this.kicking = false; this.words = null; }
  tick(s) {
    const n = this.now; this.clock += s; const want = lim((Math.abs(n.shakeX) + Math.abs(n.shakeY)) * 9 + (Math.abs(n.rpm) > 300 ? .45 : 0), 0, 1); this.alarm += (want - this.alarm) * Math.min(1, s * (want > this.alarm ? 9 : .8));
    this.boot += ((this.kicking ? 1 : 0) - this.boot) * Math.min(1, s * 22); this.handle += ((this.v.door > .5 ? 1 : 0) - this.handle) * Math.min(1, s * 16);
    n.line.forEach((t, i) => { if (t.id !== this.ids[i]) { this.ids[i] = t.id; this.dropped[i] = 0; } this.dropped[i] += s; });
  }
  get shake() { return [lim(this.now.shakeX * 110, -14, 14), lim(this.now.shakeY * 70, -9, 9)]; }
  is(part, i) { return this.over[0] === part && (i === undefined || this.over[1] === i) || this.grab[0] === part && (i === undefined || this.grab[1] === i); }

  // the machine and everything touching it. 520 by 612, from 100 down in the plugin's window
  machine(g) {
    const b = pen(g), [sx, sy] = this.shake, v = this.v, n = this.now; g.save(); g.translate(0, -100);
    g.save(); g.translate(sx * 1.15, sy * 1.2); b.ink(b.box(76, 114, 46, 57, 3), RED); b.ink(STAR, MUST, 1.6); b.say("SUDS", 99, 143.5, 11, INK, true, "center");
    { const bottle = b.box(134, 126, 30, 45, 7), h = 45 * v.softener / 100; b.ink(bottle, "#fff"); g.save(); g.clip(bottle); g.fillStyle = "#f28fa8"; g.fillRect(134, 171 - h, 30, h); g.restore(); b.line(bottle, INK, 2.4); b.ink(b.box(141, 115, 16, 12, 3), DYES[4], 2.2); } g.restore();
    g.fillStyle = alpha(INK, .22); g.fill(b.oval(277, 697, 237, 13));
    g.save(); g.translate(sx, sy); g.translate(276, 690); g.rotate(n.shakeX * .05); g.translate(-276, -690);
    for (const x of [82, 440]) b.ink(b.box(x, 684, 32, 13, 3), INK, 1);
    const body = b.box(56, 170, 440, 518, 18); b.ink(body, ENAMEL, 3.4); g.save(); g.clip(body); g.fillStyle = SHADE; g.fillRect(478, 170, 18, 518); g.fillRect(56, 672, 440, 16); g.restore(); b.line(body, INK, 3.4); g.fillStyle = INK; g.fillRect(57, 256, 438, 3);
    b.ink(b.box(424, 634, 50, 28, 5), SHADE, 2); g.fillStyle = INK; g.fillRect(440, 646, 18, 3); b.say("AMFAS", 76, 658, 12, RED, true); this.fascia(g, b);
    b.ink(b.oval(276, 462, 198), CHROME, 3.4); b.arc(276, 462, 189, -1.2, .4, 5, alpha("#ffffff", .8)); b.ink(b.oval(276, 462, 174), ENAMEL, 2.6); b.ink(b.oval(276, 462, 158), INK, 2);
    b.ink(b.box(64, 428, 24, 68, 5), CHROMED); g.fillStyle = INK; for (const y of [440.5, 484.5]) g.fill(b.oval(75.5, y, 3.5));
    g.save(); g.translate(462, 420); g.rotate(.16 * (1 - this.handle)); g.translate(-462, -420); b.ink(b.box(449, 420, 25, 84, 9), this.is("handle") ? "#f06a53" : RED, 2.6); { const p = new Path2D(), from = this.handle > .5 ? 0 : .7; p.ellipse(461.5, 455, 5, 7, 0, Math.PI + from, TAU); b.line(p, CREAM, 2.6, "butt"); g.fillStyle = CREAM; g.fill(b.box(454, 456, 15, 12, 2)); } g.restore();
    g.save(); g.translate(276, 462); this.inside(g); g.restore();
    this.glass(g, b, 276, 462); this.peg(g, b, 276, 462); g.restore(); this.cat(g, b); this.wellington(g, b); g.restore();
  }
  glass(g, b, x, y) { b.arc(x, y, 137, -1.35, -.62, 11, alpha("#ffffff", .42)); b.arc(x, y, 137, -.45, -.32, 11, alpha("#ffffff", .42)); b.arc(x, y, 143, 1.9, 2.5, 4, alpha("#ffffff", .22)); }
  // only the door, 360 across, for the little one that follows you down the page
  door(g) { const b = pen(g); g.save(); g.translate(180, 180); g.scale(.89, .89); b.ink(b.oval(0, 0, 198), CHROME, 5); b.arc(0, 0, 189, -1.2, .4, 5, alpha("#ffffff", .8)); b.ink(b.oval(0, 0, 174), ENAMEL, 2.6); b.ink(b.oval(0, 0, 158), INK, 2); g.save(); this.inside(g); g.restore(); this.glass(g, b, 0, 0); this.peg(g, b, 0, 0); g.restore(); }

  inside(g) {
    const b = pen(g), n = this.now, v = this.v, t = this.clock, D = 150; g.save(); g.clip(b.oval(0, 0, 156)); g.fillStyle = DRUM; g.fillRect(-160, -160, 320, 320); const blur = lim((Math.abs(n.omega) / 45 - .12) * 4, 0, 1);
    for (let ring = 0; ring < 5; ring++) { const r = 24 + 28 * ring, c = 5 + ring * 6; if (blur > 0) { g.strokeStyle = alpha(INK, .35 * blur); g.lineWidth = 5; g.stroke(b.oval(0, 0, r)); } if (blur < 1) { g.fillStyle = alpha(INK, .55 * (1 - blur)); g.beginPath(); for (let i = 0; i < c; i++) { const a = n.angle + TAU * i / c, x = r * Math.sin(a), y = -r * Math.cos(a); g.moveTo(x + 3, y); g.arc(x, y, 3, 0, TAU); } g.fill(); } }
    for (let p = 0; p < 3; p++) { g.save(); g.rotate(n.angle + TAU * p / 3); b.ink(PADDLE, CHROME); g.restore(); }
    const level = lim(n.water, 0, 1), y0 = (1 - 2 * level) * D, thick = 1 - Math.sqrt(1 - level), busy = lim(1.5 + Math.abs(n.omega) * .7, 1, 7), tilt = lim(-n.omega * .045, -.35, .35) * (1 - n.flung), at = x => y0 + tilt * x + busy * Math.sin(x * .045 + t * 4.1) + busy * .6 * Math.sin(x * .021 - t * 2.7), wet = level > .004;
    let flat, round, edge; if (wet) { edge = new Path2D(); flat = new Path2D(); flat.moveTo(-160, 170); for (let x = -160; x <= 160; x += 8) { flat.lineTo(x, at(x)); edge[x === -160 ? "moveTo" : "lineTo"](x, at(x)); } flat.lineTo(160, 170); flat.closePath(); round = new Path2D(); round.arc(0, 0, 160, 0, TAU); round.closePath(); round.moveTo(D * (1 - thick), 0); round.arc(0, 0, D * (1 - thick), 0, TAU, true); }
    const pour = (c, a) => { if (!wet) return; if (n.flung < .98) { g.fillStyle = alpha(c, a * (1 - n.flung)); g.fill(flat); } if (n.flung > .02) { g.fillStyle = alpha(c, a * n.flung); g.fill(round, "evenodd"); } };
    pour(DEEP, .75); const pocket = Math.round(v.pocket), odd = q => { g.save(); g.translate(q.x * D, q.y * D); g.rotate(pocket === 3 ? .35 * Math.sin(q.angle) : q.angle); const r = q.r * D; g.scale(r, r); thingPic[pocket]?.(g, b, 2.2 / r); g.restore(); };
    for (let pass = 0; pass < 2; pass++) n.body.forEach((q, i) => {
      if (!q.live || (q.glow > .35) !== (pass === 1) || !q.garment && pocket === 3) return; if (!q.garment) return odd(q);
      const out = Math.atan2(q.x, -q.y), s = this.is("garment", i) ? { ...q, glow: Math.max(q.glow, .6) } : q; g.save(); g.translate(q.x * D, q.y * D); g.rotate(out); g.scale(1 + .16 * n.flung, 1 - .34 * n.flung); g.rotate(-out + q.angle); garment(g, q.r * D * 1.28 * (1 + .06 * q.size), s); g.restore();
    });
    pour(WATER, .36); if (pocket === 3) { const q = n.body[16]; if (q && q.live && !q.garment) odd(q); }
    if (wet && n.flung < .9) b.line(edge, alpha("#ffffff", .8 * (1 - n.flung)), 2.4, "butt");
    const blobs = Math.round(lim(n.foam * 1.6, 0, 1) * 26);
    for (let i = 0; i < blobs; i++) { const u = (i * 11 % 26) / 25, r = 9 + 11 * (i * 7 % 5) / 4 * (.5 + n.foam), x = -148 + 296 * u, y = Math.min(at(x), Math.sqrt(Math.max(0, 22500 - x * x)) - 4) - r * .35 + 2 * Math.sin(t * 1.7 + i * 1.9), a = n.angle * .6 + TAU * u, m = D * (1 - thick) - r * .4, px = x * (1 - n.flung) + m * Math.sin(a) * n.flung, py = y * (1 - n.flung) - m * Math.cos(a) * n.flung; g.fillStyle = alpha("#ffffff", .93); g.fill(b.oval(px, py, r)); b.arc(px, py, r * .65, 1.6, 3, 1.8, alpha(WATER, .55)); }
    for (const q of n.bubble) if (q.live) { const r = q.r * D * 1.25, x = q.x * D, y = q.y * D; g.fillStyle = alpha("#ffffff", .25); g.fill(b.oval(x, y, r)); g.strokeStyle = alpha("#ffffff", .95); g.lineWidth = 1.8; g.stroke(b.oval(x, y, r)); g.fillStyle = "#fff"; g.fill(b.oval(x - r * .33, y - r * .38, r * .22)); }
    g.restore();
  }
  peg(g, b, x, y) {
    const n = this.now; g.save(); g.translate(x, y); g.rotate(this.v.peg * Math.PI / 180); if (n.pegGlow > .03) { g.fillStyle = alpha(MUST, n.pegGlow * .75); g.fill(b.oval(0, -166, 26)); }
    for (const s of [-1, 1]) { g.save(); g.translate(0, -176); g.rotate(s * (.05 + .1 * n.pegGlow)); g.translate(0, 176); b.ink(b.box(s < 0 ? -8 : .5, -194, 7.5, 48, 2.5), this.is("peg") ? "#f7c98e" : WOOD, 2); g.restore(); } b.line(b.oval(0, -178, 7, 4), INK, 2.4); g.restore();
  }
  wellington(g, b) { g.fillStyle = alpha(INK, .2); g.fill(b.oval(33, 696, 29, 5)); g.save(); g.translate(10 * this.boot, -8 * this.boot); g.translate(20, 620); g.rotate(-.35 * this.boot); g.translate(-20, -620); b.ink(BOOT, this.is("boot") ? "#3fae7c" : "#2c8a5f"); b.ink(b.box(6, 684, 56, 8, 2), INK, 1); b.ink(b.box(6, 618, 31, 10, 3), MUST, 2); g.restore(); }
  cat(g, b) {
    const n = this.now, t = this.clock, up = this.alarm > .5, awake = Math.abs(n.rpm) > 85 || this.alarm > .15 || this.is("cat"), br = Math.sin(t * 1.6) * .7, [sx, sy] = this.shake, fur = "#f0943f", s = (x, y) => `${x} ${y} `; g.save(); g.translate(sx * 1.25 + 418 + (up ? 1.4 * Math.sin(t * 47) : 0), 171 + sy);
    const tail = P(up ? "M34-10C52-16 44-44 54-62" : `M34-10C56-4 60 ${14 + 5 * Math.sin(t * 1.3)} 50 26`); b.line(tail, INK, up ? 17 : 11.5); b.line(tail, fur, up ? 12.5 : 7);
    let body = `M-32 0C-38 ${-30 - br} 4 ${-40 - br} 24 ${-28 - br}C42-20 42 0 34 0Z`; if (up) { body = "M-30 0L-26-22"; for (let i = 0; i <= 8; i++) { const x = -26 + 62 * i / 8, y = -26 - 22 * Math.sin(i / 8 * Math.PI); body += "L" + s(x, y - 7) + "L" + s(x + 4, y + 2); } body += "L38 0L28 0L24-12L-14-12L-18 0Z"; }
    b.ink(P(body), fur); for (let i = 0; i < 3; i++) b.line(P(`M${10 * i} ${up ? -40 : -31}l2 10`), "#c9692a", 3.4);
    const hx = -30, hy = up ? -38 : awake ? -27 : -15; g.save(); g.translate(hx, hy); b.ink(HEADSHAPE, fur);
    for (const e of [-7, 7]) if (!awake || t % 4.3 < .13) b.line(P(`M${e - 3.5}-3Q${e} 0 ${e + 3.5}-3`), INK, 1.8, "butt"); else { b.ink(b.oval(e, -3, up ? 5.8 : 4), "#fff", 1.5); g.fillStyle = INK; g.fill(b.oval(e + 1.5 * Math.sin(n.angle), -2 - 1.2 * Math.cos(n.angle), up ? 1.6 : 2.4)); }
    g.fillStyle = "#f28fa8"; g.fill(b.oval(0, 3, 2, 1.5)); b.line(up ? b.oval(0, 7.25, 2.5, 2.25) : P("M-4 5Q-2 7.5 0 4.5Q2 7.5 4 5"), INK, 1.6, "butt");
    if (!awake) for (let i = 0; i < 3; i++) { const u = (t * .35 + i / 3) % 1; b.say("z", -19 - 10 * u + 3 * Math.sin(u * 8), -21 - 24 * u, 13, alpha(INK, Math.sin(u * Math.PI)), true, "center"); } g.restore(); g.restore();
  }
  status() { const n = this.now; return this.words || (n.garments === 0 ? this.v.door > .5 ? "Locked with nothing in it. Oh dear" : "Empty. Play something into it" : n.phase >= 0 ? n.phase < .125 ? "Filling" : n.phase < .5 ? "Washing" : n.phase < .75 ? "Rinsing" : n.phase < .97 ? "Spinning" : "Finished!" : this.alarm > .75 ? "Load is unbalanced" : n.gees > 6 ? "It has stuck to the wall" : `${n.garments} thing${n.garments === 1 ? "" : "s"} in the wash`); }
  fascia(g, b) {
    const v = this.v, n = this.now, prog = Math.round(v.programme), k = v.suds / 100; b.ink(b.box(72, 184, 104, 58, 7), SHADE); b.ink(b.box(80, 191, 88, 22, 4), "#fff", 2); if (k > .01) { g.fillStyle = "#bfe3f2"; g.fill(b.box(82, 193, 84 * k, 18, 3)); g.fillStyle = WATER; for (let i = 0; i < Math.round(k * 16); i++) g.fill(b.oval(86.3 + 78 * k * (i * 7 % 16) / 16, 196.3 + i * 5 % 4 * 3.6, 1.3)); } b.ink(b.box(98, 222, 52, 10, 5), CHROME, 2);
    b.ink(b.box(190, 184, 196, 58, 7), INK); b.say(this.names[prog].toUpperCase(), 200, 199, 17, GLOW, true); b.say(`${Math.round(Math.abs(n.rpm))} rpm`, 378, 199, 14, GLOW, true, "right"); b.say(this.status(), 200, 217, 12.5, alpha(GLOW, .85));
    if (n.phase >= 0) { g.fillStyle = alpha(GLOW, .25); g.fill(b.box(200, 229, 176, 5, 2.5)); g.fillStyle = GLOW; g.fill(b.box(200, 229, Math.max(5, 176 * n.phase), 5, 2.5)); } else for (let i = 0; i < 22; i++) { g.fillStyle = i < Math.pow(lim(n.out, 0, 1), .6) * 22 ? i > 18 ? RED : GLOW : alpha(GLOW, .2); g.fillRect(200 + 8 * i, 229, 6, 5); }
    for (let i = 0; i < 12; i++) { const a = TAU * i / 12; g.fillStyle = i === prog ? RED : INK; g.fill(b.oval(438 + 37 * Math.sin(a), 213 - 37 * Math.cos(a), i === prog ? 4 : 2)); } b.ink(b.oval(438, 213, 30), this.is("dial") ? "#fff" : CHROME, 2.6); b.ink(b.oval(438, 213, 21), ENAMEL, 2); g.save(); g.translate(438, 213); g.rotate(TAU * prog / 12); b.ink(b.box(-5, -27, 10, 40, 5), RED, 2); g.restore();
  }
  // the washing line, 560 by 112
  line(g) {
    const b = pen(g), rope = P("M10 14Q280 42 550 14"); b.line(rope, INK, 3.6, "butt"); b.line(rope, CREAM, 1.4, "butt"); for (const x of [10, 550]) b.ink(b.oval(x, 14, 5), CHROME, 2); let any = false;
    this.now.line.forEach((t, i) => { if (!t.live) return; any = true; const [x, y] = this.onLine(i), over = this.is("line", i), s = this.dropped[i], swing = .07 * Math.sin(this.clock * 1.9 + i) + .45 * Math.exp(-s * 2.2) * Math.sin(s * 9), size = over ? 29 : 26, w = t.kind === 0; g.save(); g.translate(x - Math.sin(swing) * size, y + Math.cos(swing) * size); g.rotate(swing); garment(g, size, { ...t, wet: 0, glow: over ? .7 : 0 }); g.restore(); for (const k of [-.4, .4]) b.ink(b.box(x + k * size * (w ? .5 : 1) - 2.5 - (w ? 3 : 0), y - 7, 5, 14, 1.5), WOOD, 1.4); });
    if (!any) b.say("What comes out of the machine hangs here. Click it to put it back in.", 280, 58, 13, alpha(INK, .7), false, "center");
  }
  onLine(i) { const u = (i + .6) / 8.2; return [10 + 540 * u, 14 + 56 * u * (1 - u)]; }
  // what is at a place in the machine's picture
  at(x, y) {
    y += 100; const [sx, sy] = this.shake; if (x < 60 && y > 612 && y < 702) return ["boot", 0]; const qx = x - sx, qy = y - sy, dx = qx - 276, dy = qy - 462, r = Math.hypot(dx, dy), p = this.v.peg * Math.PI / 180;
    if (Math.hypot(dx - 170 * Math.sin(p), dy + 170 * Math.cos(p)) < 26) return ["peg", 0]; if (qx > 444 && qx < 480 && qy > 414 && qy < 510) return ["handle", 0]; if (Math.hypot(qx - 438, qy - 213) < 42) return ["dial", 0];
    if (r < 156) { let best = -1, near = 1; this.now.body.forEach((q, i) => { if (q.live) { const e = Math.hypot(dx - q.x * 150, dy - q.y * 150) / (q.r * 150 * 1.15); if (e < near) { near = e; best = i; } } }); return best >= 0 ? ["garment", best] : ["glass", 0]; }
    return qx > 370 && qx < 474 && qy > 104 && qy < 170 ? ["cat", 0] : ["", 0];
  }
}
