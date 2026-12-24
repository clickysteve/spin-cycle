#!/usr/bin/env bash
# Is the web page's engine still the plugin's? Puts the same sound through both, on every programme, and compares.
# They drift apart in detail, because rounding differs and the drum is chaotic, but should be about as loud and as bright.
set -euo pipefail
cd "$(dirname "$0")/../.."
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
cat > "$T/native.cpp" <<'C'
#include "tools/web/Engine.cpp"
#include <cstdio>
#include <cstdlib>
int main (int c, char** v)
{   // <in.f32> <out.f32> knobs...
    FILE* in = fopen (v[1], "rb"); FILE* out = fopen (v[2], "wb"); web_start (48000, 0); for (int i = 3; i < c; ++i) knobs[i - 3] = (float) atof (v[i]);
    double beat = 0; while (fread (inL, 4, 128, in) == 128) { for (int i = 0; i < 128; ++i) inR[i] = inL[i]; web_wash (128, 120, beat); beat += 128 * 2 / 48000.0; fwrite (outL, 4, 128, out); fwrite (outR, 4, 128, out); }
    fclose (out); return 0;
}
C
clang++ -std=c++17 -O2 -I. "$T/native.cpp" -o "$T/native"
node tools/web/parity.mjs "$T"
