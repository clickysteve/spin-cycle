#!/usr/bin/env python3
"""Makes docs/Spin-Cycle-Manual.pdf and the web page, docs/index.html, drawing the pictures with the plugin's own code.

    cmake --build build --target Art
    python3 tools/manual/build.py [work folder]            everything
    python3 tools/manual/build.py [work folder] --keep     the same, with the pictures already in the work folder
    python3 tools/manual/build.py [work folder] --web      only the web page's words, keeping its pictures

Needs Google Chrome for the PDF (set CHROME if it lives somewhere else) and ffmpeg for the web page's pictures.
"""
import json, math, os, shutil, subprocess, sys, tempfile
from pathlib import Path
import words as W, web

root = Path(__file__).resolve().parents[2]
flags = [a for a in sys.argv[1:] if a.startswith("--")]; args = [a for a in sys.argv[1:] if not a.startswith("--")]
work = Path(args[0] if args else tempfile.mkdtemp(prefix="spin-manual-")).resolve(); art = work / "art"
INK, CREAM, WALL, GROUT, RED, MUST, WATER, PANEL = "#22263d", "#fbeed3", "#a9dbd3", "#96cdc6", "#e2513a", "#f2b33d", "#4fb0d9", "#2b3f6b"

# ---------------------------------------------------------------- pictures
shots = []
def shot(name, scale, area, settings=""): shots.append(f"{name} {scale} {area} {settings}")
door = "78,264,396,396"                       # the round part
def port(name, settings, scale=1.6): shot(name, scale, door, settings)
shot("logo", 4, "logo"); shot("window", 2, "0,0,1080,716", "preset=0 secs=9"); shot("window-spin", 2, "0,0,1080,716", "preset=9 secs=8"); shot("machine", 2.4, "machine", "preset=0 secs=7 suds=45"); shot("share", 1.12, "0,0,1080,716", "preset=9 secs=8")
for i in range(3): shot(f"cat{i}", 4, f"cat={i}")
for k in range(6):
    for c in range(8): shot(f"g{k}{c}", 3, f"garment={k},{c}")
for i in range(1, 5): shot(f"thing{i}", 4, f"thing={i}")
for i in range(12): shot(f"icon{i}", 4, f"icon={i}"); port(f"prog{i}", f"programme={i} chop=3 secs={(7.6, 7.2, 8.1, 7.7, 9, 8, 6.9, 7.4, 8.2, 8.8, 6.6, 7.1)[i]} water={0 if i in (9, 10) else 34}")
port("tumble", "turn=0 speed=48 water=0 suds=0 chop=3 secs=7"); port("stuck", "turn=0 speed=190 water=0 suds=0 chop=3 fresh=0 secs=7 wobble=0"); port("blur", "turn=0 speed=900 water=0 suds=0 chop=3 load=6 fresh=0 secs=7")
port("water", "water=68 suds=0 secs=8 chop=3"); port("suds", "water=35 suds=100 secs=9 chop=3"); port("hot", "programme=7 heat=95 water=30 suds=10 chop=3 secs=8"); port("soft", "programme=3 softener=100 water=25 suds=60 chop=3 secs=8")
shot("small", 3, "garment=2,2,-1,1,-2.6"); shot("smaller", 3, "garment=2,2,-1,1,-4.4"); shot("inside", 3, "garment=3,4,-1,1,0,1"); shot("ran", 3, "garment=2,1,0"); shot("ran2", 3, "garment=0,3,4"); shot("pale", 3, "garment=4,4,-1,0.5"); shot("paler", 3, "garment=4,4,-1,0.12")
port("static", "programme=1 water=0 suds=0 chop=3 fresh=0 secs=7"); shot("shaken", 2.4, "360,60,130,130", "preset=18 turn=0 speed=270 load=3 secs=5")
shot("peg", 2.4, "160,262,232,232", "turn=3 water=0 suds=0 chop=3 peg=25 secs=7"); shot("lock", 2.4, "370,370,132,132", "door=1 chop=3 secs=7"); shot("boot", 2.4, "-1,600,112,112", "kick=0 secs=2"); shot("line", 2.4, "700,40,130,130", "chop=3 load=5 secs=8"); shot("grab", 2.4, "170,390,150,150", "chop=3 secs=8 load=6 water=0 suds=0")
for n, s in dict(fill="water=14 suds=10 speed=26 secs=5", wash="water=38 suds=40 speed=50 secs=6", rinse="water=70 suds=15 speed=50 secs=7", spin="water=0 suds=0 speed=700 secs=7", stop="water=0 suds=0 speed=4 secs=9").items(): port("cyc-" + n, f"turn=0 chop=3 {s}")

def draw():
    tool = root / "build/Art"
    if not tool.exists(): sys.exit("build it first: cmake --build build --target Art")
    shutil.rmtree(art, ignore_errors=True); art.mkdir(parents=True); jobs = []; slow = [s for s in shots if "=" in s.split(None, 2)[2] and "," in s.split()[2] and "garment" not in s]; quick = [s for s in shots if s not in slow]; n = 6
    for i in range(n): (work / f"list{i}").write_text("\n".join((["data"] if i == 0 else []) + slow[i::n] + quick[i::n])); jobs.append(subprocess.Popen([str(tool), str(art), str(work / f"list{i}")], cwd="/"))
    if any([j.wait() for j in jobs]) or len(list(art.glob("*.png"))) != len(shots): sys.exit("some pictures did not draw")

# ---------------------------------------------------------------- pages
pages = []; total = 17
img = lambda name, cls="", alt="": f'<img class="{cls}" src="art/{name}.png" alt="{alt}">'
ported = lambda name: f'<div class="port">{img(name)}</div>'
tiles = f'<svg class="tiles"><defs><pattern id="t" width="60" height="80" patternUnits="userSpaceOnUse"><path d="M0 1H60M0 41H60M1 0V40M31 40V80" stroke="{GROUT}" stroke-width="1.6"/></pattern></defs><rect width="100%" height="100%" fill="url(#t)"/></svg>'
def floor(h=32):
    out = f'<rect width="1123" height="{h}" fill="#f6e3c5"/>'; ys = [0, h] if h < 60 else [10, h * .3, h * .6, h]
    for j in range(len(ys) - 1):
        px = lambda i, y: 561 + (i - 10) * (80 + 50 * y / 112)
        for i in range(-2, 22):
            if (i + j) & 1: out += f'<path d="M{px(i, ys[j]):.0f} {ys[j]:.0f}L{px(i + 1, ys[j]):.0f} {ys[j]:.0f}L{px(i + 1, ys[j + 1]):.0f} {ys[j + 1]:.0f}L{px(i, ys[j + 1]):.0f} {ys[j + 1]:.0f}z" fill="#e58a6d"/>'
    out += f'<rect x="-4" y="{-1 if h < 60 else 0}" width="1131" height="{3 if h < 60 else 11}" fill="{CREAM}" stroke="{INK}" stroke-width="2.4"/>'
    return f'<svg class="floor" viewBox="0 0 1123 {h}">{out}</svg>'
order = [4, 0, 2, 5, 3, 1]
def rope(now):   # every page is a piece of washing
    out = f'<path d="M0 12Q561 40 1123 12" fill="none" stroke="{INK}" stroke-width="4.4"/><path d="M0 12Q561 40 1123 12" fill="none" stroke="{CREAM}" stroke-width="1.7"/>'
    for i in range(1, total):
        x = 40 + (i - 1) * 69.5; u = x / 1123; y = 12 + 56 * u * (1 - u); on = i == now; s = 62 if on else 44; lean = 5 * math.sin(i * 2.1); k = order[i % 6]
        out += f'<g transform="rotate({lean:.1f} {x:.0f} {y:.0f})"><g{"" if on else " opacity=" + chr(34) + ".55" + chr(34)}><image href="art/g{k}{i * 3 % 8}.png" x="{x - s / 2:.1f}" y="{y - 1:.1f}" width="{s}" height="{s}"/></g>' + "".join(f'<rect x="{x + d * s * (.16 if k == 0 else .24) - 2.5 - (s * .08 if k == 0 else 0):.1f}" y="{y - 6:.1f}" width="5" height="13" rx="1.5" fill="#e0a96a" stroke="{INK}" stroke-width="1.4"/>' for d in (-1, 1)) + "</g>"
        if on: out += f'<circle cx="{x + 27:.0f}" cy="{y + 50:.0f}" r="12" fill="{RED}" stroke="{INK}" stroke-width="2.4"/><text x="{x + 27:.0f}" y="{y + 54.6:.0f}" text-anchor="middle" font-size="13" font-weight="700" fill="{CREAM}">{i}</text>'
    return f'<svg class="rope" viewBox="0 0 1123 96">{out}</svg>'
def basket():
    heap = [(5, 4, 60, 34, -24), (3, 1, 200, 24, 10), (2, 6, 128, 4, -6), (0, 2, 22, 52, -40), (4, 4, 176, 40, 38), (1, 3, 96, 52, 10), (0, 0, 226, 50, 14)]
    weave = "".join(f'<path d="M{34 + 3 * j} {128 + j * 21}H{306 - 3 * j}" stroke="#c98a45" stroke-width="4" stroke-dasharray="16 9" stroke-dashoffset="{12 * (j % 2)}"/>' for j in range(1, 5))
    return f'<svg class="basket" viewBox="0 0 340 236">' + "".join(f'<image href="art/g{k}{c}.png" x="{x}" y="{y}" width="100" height="100" transform="rotate({r} {x + 50} {y + 50})"/>' for k, c, x, y, r in heap) + f'<path d="M24 118H316L294 228H46z" fill="#e0a96a" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>{weave}<rect x="14" y="108" width="312" height="20" rx="9" fill="#f0c48a" stroke="{INK}" stroke-width="4"/></svg>'
def page(title, sub, body): pages.append(f'<section class="page">{tiles}{floor()}{rope(len(pages))}<header><h1>{title}</h1><p>{sub}</p></header><main>{body}</main></section>')
card = lambda title, text, cls="", top="": f'<div class="card {cls}">{top}<div><h3>{title}</h3><p>{text}</p></div></div>'

def cycle_graph(more=""):   # how full and how fast, from tick() in Source/WashEngine.h
    def water(u): return u / .125 if u < .125 else 1 if u < .5 else .5 + .5 * math.cos(2 * math.pi * (u - .5) * 8) if u < .75 else max(0, 1 - (u - .75) * 12) if u < .97 else 0
    def speed(u): return .5 if u < .125 else 1 if u < .75 else 2 ** min(4, (u - .75) / .055 + .5) if u < .97 else 0
    X = lambda u: 14 + 630 * u; line = "M" + "L".join(f"{X(i / 300):.1f} {158 - 32 * math.log2(1 + speed(i / 300) * 1.0) * 1.1:.1f}" for i in range(301)); wet = f"M{X(0)} 158" + "".join(f"L{X(i / 300):.1f} {158 - 92 * water(i / 300):.1f}" for i in range(301)) + f"L{X(1)} 158z"
    return f'<svg viewBox="0 0 658 186" width="100%"><path d="{wet}" fill="{WATER}" opacity=".75"/><path d="{line}" fill="none" stroke="{RED}" stroke-width="4.5" stroke-linejoin="round"/><path d="M14 158H644" stroke="{INK}" stroke-width="3"/>' + "".join(f'<path d="M{X(a / 100):.0f} 6V164" stroke="{INK}" stroke-width="1.6" stroke-dasharray="4 5"/>' + (f'<text x="{(X(a / 100) + X(b / 100)) / 2:.0f}" y="180" text-anchor="middle" font-size="14" font-weight="700">{n}</text>' if n != "Stop" else "") for n, a, b, _ in W.cycle) + more + "</svg>"

def manual(data):
    version = data["version"]; pages.clear()
    pages.append(f'''<section class="page cover">{tiles}{floor(112)}{img("logo", "logo", "Spin Cycle")}<h2>The Owner&rsquo;s Manual</h2><p class="tag">{W.tag}</p><p class="ver">Version {version}. Read it before the first wash. Nobody does.</p>
    <svg class="coverline" viewBox="0 0 600 230"><path d="M-4 20Q300 70 760 -6" fill="none" stroke="{INK}" stroke-width="5"/><path d="M-4 20Q300 70 760 -6" fill="none" stroke="{CREAM}" stroke-width="2"/>{"".join(f'<g transform="rotate({r} {x} {y})"><image href="art/g{g}.png" x="{x - 52}" y="{y - 4}" width="104" height="104"/><rect x="{x - 26}" y="{y - 9}" width="7" height="20" rx="2" fill="#e0a96a" stroke="{INK}" stroke-width="2"/><rect x="{x + 16}" y="{y - 9}" width="7" height="20" rx="2" fill="#e0a96a" stroke="{INK}" stroke-width="2"/></g>' for g, x, y, r in (("44", 76, 33, 4), ("20", 192, 42, -5), ("51", 306, 44, 3), ("37", 420, 38, -3)))}</svg>{basket()}{img("machine", "machine")}</section>''')
    pics = [f'<svg viewBox="0 0 200 110" width="222"><path d="M0 55' + "".join(f'L{i * 2} {55 + (-1) ** i * 46 * math.exp(-(i % 25) / 7) * (1 if i // 25 % 2 == 0 else .6):.1f}' for i in range(100)) + f'" fill="none" stroke="{INK}" stroke-width="2.6"/>' + "".join(f'<path d="M{x} 0V110" stroke="{RED}" stroke-width="3" stroke-dasharray="7 5"/>' for x in (49, 99, 149)) + "</svg>",
            img("g44") + img("g00"), ported("tumble").replace('class="port"', 'class="port" style="width:168px"'), ported("water").replace('class="port"', 'class="port" style="width:168px"')]
    page("What happens in there", "It is a washing machine. You know how this goes", f'<p class="lead">{W.lead}</p><div class="story">' + "".join(card(a, b, "", f'<div class="pic">{pics[i]}</div>') for i, (a, b) in enumerate(W.story)) + '</div><ol class="steps">' + "".join(f"<li><b>{a}</b> {b}</li>" for a, b in W.steps) + "</ol>")
    page("What your sound is wearing", "It looks at each piece, and decides what sort of clothes it is", '<div class="grid g2 clothes">' + "".join(f'<div class="card">{img(f"g{k}{c}")}<div><h3>{n}</h3><i>{a}</i><p>{b}</p></div></div>' for k, c, n, a, b, _ in W.garments) + "</div>")
    spots = [(645, 112), (930, 28), (124, 226), (352, 226), (438, 213), (438, 146), (276, 296), (226, 440), (340, 600), (458, 480), (30, 650), (521, 246), (521, 332), (521, 430), (521, 540), (521, 646), (843, 600)]
    page("The whole laundry", "If it is in the picture, you can probably pull it", f'<div class="map"><div class="shot">{img("window")}{"".join(f"""<b class="dot" style="left:{x / 10.8:.2f}%;top:{y / 7.16:.2f}%">{i + 1}</b>""" for i, (x, y) in enumerate(spots))}</div><ul>{"".join(f"""<li><b class="dot">{i + 1}</b><span>{t}</span></li>""" for i, t in enumerate(W.legend))}</ul></div>')
    lx = lambda rpm: 20 + 610 * math.log(rpm / 4) / math.log(300)
    zones = [(4, 61, WATER, "tumbles"), (61, 400, MUST, "loops"), (400, 1200, RED, "sings")]
    dial = f'<svg viewBox="0 0 650 96" width="100%">' + "".join(f'<rect x="{lx(a):.0f}" y="22" width="{lx(b) - lx(a):.0f}" height="34" fill="{c}" stroke="{INK}" stroke-width="3"/><text x="{(lx(a) + lx(b)) / 2:.0f}" y="45" text-anchor="middle" font-size="17" font-weight="700" fill="{INK}">{t}</text>' for a, b, c, t in zones) + "".join(f'<path d="M{lx(r):.0f} 56v8" stroke="{INK}" stroke-width="3"/><text x="{lx(r):.0f}" y="80" text-anchor="middle" font-size="14">{r}</text>' for r in (4, 10, 25, 61, 150, 400, 1200)) + "</svg>"
    page("How fast?", "The one thing worth knowing about washing machines", '<div class="fast">' + "".join(f'<div class="one">{ported(p)}<h3>{a}</h3><i>{b}</i><p>{c}</p></div>' for p, (a, b, c) in zip(("tumble", "stuck", "blur"), W.speeds)) + f'</div><div class="dial"><div class="card"><h3>SPEED, in rpm</h3>{dial}<p>{W.speed_why}</p></div>{card("And then it hums", W.speed_sum + " Fewer things, lower note.", "blue")}</div>')
    for half in (0, 1):
        page(("Twelve programmes", "Six more programmes")[half], ("Each one moves the drum differently, and plays what is in it differently", "These are the ones your mother warned you about")[half], '<div class="grid g3 prog">' + "".join(f'<div class="card">{ported(f"prog{i}")}{img(f"icon{i}", "icon")}<div><h3>{p["name"]}</h3><p>{p["blurb"]}</p><i>{W.programmes[i]}</i></div></div>' for i, p in list(enumerate(data["programmes"]))[half * 6:half * 6 + 6]) + "</div>")
    ramp = ["#8fc7e8", "#b4d9ec", "#d7e8ea", CREAM, "#f7cf86", "#f0a05c", "#e8705a"]; temp = '<div class="temp">' + "".join(f'<span style="background:{c}"><b>{a}</b>{b.replace("an octave", "octave").replace("a f", "f")}</span>' for c, (a, b) in zip(ramp, W.heat)) + "</div>"
    page("What goes in the drawer", "Water, powder, heat, and the pink stuff", '<div class="grid g2 adds">' + "".join(f'<div class="card">{ported(p)}<div><h3>{n}</h3><p>{t}</p>{temp if k == "heat" else ""}</div></div>' for p, (k, n, t) in zip(("water", "suds", "hot", "soft"), W.additives)) + "</div>")
    grid = [30 + i * 74 for i in range(9)]; loose = [44, 131, 167, 262, 286, 410, 505, 588]; tidy = [grid[i] for i in (1, 2, 3, 4, 5, 6, 7, 8)]
    def ironed(k, amount): return f'<svg viewBox="0 0 690 78" width="100%">' + "".join(f'<path d="M{x} 0V78" stroke="{INK}" stroke-width="{3 if i % 4 == 0 else 1.6}" stroke-dasharray="{"" if i % 4 == 0 else "4 5"}" opacity="{.8 if i % 4 == 0 else .5}"/>' for i, x in enumerate(grid)) + "".join(f'<image href="art/g{order[i % 6]}{i * 3 % 8}.png" x="{a + (b - a) * amount - 27:.0f}" y="{12 + 5 * math.sin(i * 3 + k)}" width="54" height="54" transform="rotate({(1 - amount) * 40 * math.sin(i * 2.4 + 1):.0f} {a + (b - a) * amount:.0f} 39)"/>' for i, (a, b) in enumerate(zip(loose, tidy))) + "</svg>"
    page("The ironing", "How neat you want it is up to you", '<div class="iron">' + "".join(f'<div class="card"><div><h3>{a}</h3><p>{b}</p></div>{ironed(i, (0, .6, 1)[i])}</div>' for i, (a, b) in enumerate(W.ironing)) + '</div><div class="under">' + "".join(card(a, b, "blue") for a, b in W.timing) + "</div>")
    wp = dict(shrink=img("g22") + img("small") + img("smaller"), inside=img("inside"), run=img("ran") + img("ran2"), fade=img("g44") + img("pale") + img("paler"), wobble=ported("shaken"), static=ported("static"))
    page("Accidents", "Things that go wrong in the wash. All of them are knobs", '<div class="grid g3 wear">' + "".join(card(n, t, k, f'<div class="pic">{wp[k]}</div>') for k, n, t, _ in W.wear) + "</div>")
    def planet(g): 
        cols = {0: PANEL, 16: "#d9dbe0", 38: "#d9714d", 100: WATER, 200: RED}[g]; r = {0: 0, 16: 27, 38: 32, 100: 40, 200: 44}[g]; h = {0: 8, 16: 50, 38: 34, 100: 22, 200: 10}[g]
        arc = f'<path d="M18 {112 - r * .5:.0f}Q75 {112 - r - h * 2.0:.0f} 132 {112 - r * .5:.0f}" fill="none" stroke="{CREAM}" stroke-width="3" stroke-dasharray="3 8" stroke-linecap="round"/>' if g else f'<path d="M14 96L136 34" stroke="{CREAM}" stroke-width="3" stroke-dasharray="3 8" stroke-linecap="round"/>'
        return f'<svg viewBox="0 0 150 156" width="150">{"".join(f"<circle cx={chr(34)}{(i * 53 + g) % 146}{chr(34)} cy={chr(34)}{(i * 37 + g * 3) % 150}{chr(34)} r={chr(34)}{1 + i % 2}{chr(34)} fill={chr(34)}{CREAM}{chr(34)} opacity={chr(34)}.6{chr(34)}/>" for i in range(12))}' + (f'<circle cx="75" cy="112" r="{r}" fill="{cols}" stroke="{INK}" stroke-width="3"/>' if r else "") + arc + f'<image href="art/g0{(g // 16) % 8}.png" x="{53}" y="{(112 - r - h - 24) if g else 42:.0f}" width="44" height="44" transform="rotate({20 - g / 4:.0f} 75 {(112 - r - h) if g else 62:.0f})"/></svg>'
    page("Check your pockets", "And check which planet you are on", '<div class="pock">' + "".join(card(n, t, "", img(f"thing{i}")) for i, n, t in W.pockets) + '</div><div class="card blue planets">' + "".join(f"<div>{planet(g)}<h3>{n}{'' if g in (0, 100) else f', {g}%'}</h3><p>{t}</p></div>" for n, g, t in W.planets) + "</div>")
    hp = dict(grab="grab", peg="peg", lock="lock", kick="boot", line="line")
    dip = f'<div class="pic" style="background:{PANEL};display:grid;place-items:center"><svg viewBox="0 0 150 150" width="150">' + "".join(f'<image href="art/g{k}{c}.png" x="{x}" y="{y}" width="62" height="62" transform="rotate({r} {x + 31} {y + 31})"/>' for k, c, x, y, r in ((0, 1, 8, 14, -20), (1, 3, 74, 10, 15), (3, 5, 44, 44, 8), (2, 0, 4, 82, -12), (4, 6, 82, 82, 20))) + "</svg></div>"
    page("Getting your hands in", "None of this is on a knob", '<div class="grid g2 hands">' + "".join(card(n, t, "", dip if k == "dip" else f'<div class="pic">{img(hp[k])}</div>') for k, n, t in W.hands) + "</div>")
    page("The whole cycle", "From dry to dry, in as many bars as you like", '<div class="cyc">' + "".join(f'<div>{ported("cyc-" + n.lower())}<h3>{n}</h3><p>{t}</p></div>' for n, a, b, t in W.cycle) + f'</div><div class="graph"><div class="card"><h3>Water, and <span style="color:#a63322">speed</span></h3>{cycle_graph()}</div><div class="card blue"><h3>How long</h3><p>{W.cycle_words}</p><br><h3>Try this</h3><p>{W.cycle_tip}</p></div></div>')
    icon_of = lambda p: int(p["values"].get("programme", 0))
    page("Twenty-four loads", "The presets, and what to expect", '<div class="grid g4 loads">' + "".join(card(p["name"], W.presets[i], "", img(f"icon{icon_of(p)}")) for i, p in enumerate(data["presets"])) + "</div>")
    page("Things to try", "Six loads to put on when you have nothing else in", '<div class="grid g3 rec">' + "".join(f'<div class="card blue"><h3>{n}</h3><i>{on}</i><ol>{"".join(f"<li>{s}</li>" for s in steps)}</ol><div class="disc">{img("icon" + str(icon_of(data["presets"][d["preset"]])))}</div></div>' for n, on, steps, d in W.recipes) + "</div>")
    page("Fault codes", "Before you call an engineer", '<div class="grid g3 faults">' + "".join(card(n, t, "", f'<div class="lcd">{c}</div>') for c, n, t in W.faults) + "</div>")
    pages.append(f'''<section class="page back">{tiles}{floor(112)}{rope(16)}<div class="center">{img("logo", "logo", "Spin Cycle")}<p class="lead" style="margin:0 auto">Thank you for washing with AMFAS.</p></div><div class="cols">
    {card("Plumbing it in", "macOS 12 or later, Apple silicon or Intel. Open the installer, then restart your DAW. It comes as an Audio Unit, VST3 and CLAP. Signed and notarised, so your Mac should not make a fuss.")}
    {card("Your own presets", "SAVE keeps them in<br><b>~/Library/Audio/Presets/AMFAS/Spin Cycle</b><br>One file each. Copy them to share them. Nothing here ever phones home.")}
    {card("Care label", "Free software, under the GNU AGPLv3. Use it, change it, share it, but share your source under the same terms. Music you make with it is yours.<br><br><b>github.com/clickysteve/spin-cycle</b>")}</div>
    <p class="low">Made by AMFAS, with JUCE and clap-juce-extensions. Pictures drawn by the plugin itself, version {version}. No socks were lost that we know of.</p>{img("cat1", "cat")}</section>''')
    assert len(pages) == total, len(pages)
    html = work / "manual.html"; html.write_text(f'<!DOCTYPE html><html lang="en"><meta charset="utf-8"><title>Spin Cycle: The Owner\'s Manual</title><style>{(Path(__file__).parent / "manual.css").read_text()}</style>{"".join(pages)}</html>')
    chrome = os.environ.get("CHROME", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"); pdf = root / "docs/Spin-Cycle-Manual.pdf"; pdf.unlink(missing_ok=True)
    subprocess.run([chrome, "--headless", "--disable-gpu", f"--user-data-dir={work / 'chrome'}", "--no-pdf-header-footer", f"--print-to-pdf={pdf}", html.as_uri()], check=True, stderr=subprocess.DEVNULL, timeout=120)
    print(pdf, f"{pdf.stat().st_size / 1e6:.1f} MB")

if __name__ == "__main__":
    if "--web" not in flags and "--keep" not in flags: draw()
    if "--web" not in flags: manual(json.loads((art / "data.json").read_text()))
    if "--paper" not in flags: web.make(root, art, W, cycle_graph('<path id="play-head" d="M0 2V164" stroke="#22263d" stroke-width="5" style="opacity:0"/>'), "--web" not in flags)
