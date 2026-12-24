# Building Spin Cycle

Needs macOS, Xcode's command line tools, CMake and Ninja. JUCE is not included; link or clone a JUCE 8 checkout to `JUCE`:

```bash
ln -s /path/to/JUCE JUCE
```

## Dev build
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```
```bash
cmake --build build
```

That makes universal AU, VST3, CLAP and Standalone builds and copies the plugins to `~/Library/Audio/Plug-Ins`. Add
`-DSC_COPY_PLUGIN_AFTER_BUILD=OFF` if you'd rather it didn't, and `-DCMAKE_OSX_ARCHITECTURES=arm64` for a quicker build.
The first configure fetches the CLAP wrapper from GitHub, at a pinned commit.

## Checks
```bash
cmake --build build --target EngineTests ProcessorTests HostTests Snapshot Render
```
```bash
tools/check.sh
```

`check.sh` runs every engine and plugin test side by side, in a few seconds. Also:
- `HostTests <Spin Cycle.vst3>` loads the finished VST3 the way a DAW does
- `auval -v aufx SpCy Amfs` checks the AU, once installed
- `Snapshot <folder> <preset>[:seconds]` draws the window to a PNG
- `Render <in.wav> <folder> [preset ...]` runs a file through presets

## Release: signed and notarised installer
Needs both Developer ID certificates in the login keychain. A notarytool profile belongs to the team, not the app, so
Loop Saboteur's works here:

```bash
SC_NOTARY_PROFILE=LOOPSAB_NOTARY tools/package-macos.sh
```

The result is `dist/Spin_Cycle_<version>.pkg`: AU, VST3 and CLAP, universal, macOS 12 or later. `--no-notarize` signs and
packages only; `--skip-build` repackages `build_release/`. The version, and the label people see, live in `CMakeLists.txt`.

A dev copy in `~/Library` hides the installed one in `/Library` in some DAWs. Delete it before testing an installer.

## The manual and the web page
Both are made from the same words, `tools/manual/words.py`, and from pictures the plugin draws of itself. Needs Google
Chrome, Python 3 and ffmpeg:

```bash
cmake --build build --target Art
```
```bash
python3 tools/manual/build.py <work folder>
```

That writes `docs/Spin-Cycle-Manual.pdf`, `docs/index.html`, `docs/site/art` and `docs/site/data.js`. `--web` or `--paper`
makes only one of them. Edit the page's own code by hand: `engine.js` runs the engine, `scene.js` draws it, `sounds.js`
makes things to wash, `app.js` is the rest. `scene.js` is a copy of `Source/LaundryScene.cpp`, so change them together.

After changing the engine, make the web copy again. Apple's own compiler does it, with nothing to install, and
`parity.sh` checks that it still sounds like the plugin. Needs Node:

```bash
tools/web/build.sh
```
```bash
tools/web/parity.sh && node tools/web/clothes.mjs
```

To look at the page: `python3 -m http.server -d docs`, as it will not run from a file. For GitHub Pages, serve `/docs`.

## Where things are
- `Source/Drum.h`: the physics. No audio
- `Source/Programmes.h`: the twelve programmes, one row each
- `Source/WashEngine.h`: chopping, playing, water, suds. No JUCE, so `EngineTests` builds in a moment
- `Source/LaundryScene.cpp`: everything drawn on the left. `Source/Look.h`: colours, clothes, lettering
