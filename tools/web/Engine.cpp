// The plugin's own engine, for a web page. tools/web/build.sh compiles this; docs/site/engine.js talks to it.
#include "../../Source/Drum.h"
#include "../../Source/Programmes.h"
#include <atomic>
#include <memory>
#include <vector>
#ifndef __wasm__
 #include <new>
#endif
#define private public   // web_wear puts a sound straight in the drum, as if it had been heard
#include "../../Source/WashEngine.h"
#undef private
#ifdef __wasm__
static char* top = nullptr;
void* operator new (size_t n) { auto* p = top; top += (n + 15) & ~(size_t) 15; const size_t have = __builtin_wasm_memory_size (0) * 65536; if ((size_t) top > have) __builtin_wasm_memory_grow (0, ((size_t) top - have) / 65536 + 1); return p; }
void* operator new[] (size_t n) { return operator new (n); } void operator delete (void*) noexcept {} void operator delete (void*, size_t) noexcept {}
#else
static char* top = nullptr;   // tools/web/parity.sh builds this natively too, to compare
#endif
#define EXPORT extern "C" __attribute__((used, visibility ("default")))

alignas (16) static unsigned char room[sizeof (wash::WashEngine)]; static wash::WashEngine* engine;
static float inL[1024], inR[1024], outL[1024], outR[1024], knobs[32], shown[600]; static wash::Picture pic;
EXPORT float* web_knobs() { return knobs; } EXPORT float* web_shown() { return shown; } EXPORT float* web_audio (int i) { return i == 0 ? inL : i == 1 ? inR : i == 2 ? outL : outR; }
static void web_sound_room();
EXPORT void web_start (double rate, int heap) { top = (char*) (size_t) heap; engine = new (room) wash::WashEngine(); engine->prepare (rate); web_sound_room(); }
EXPORT void web_reset() { engine->reset(); }
EXPORT void web_kick() { engine->kicks.store (1); } EXPORT void web_throw (int i) { engine->throwBack.store (i); }
EXPORT void web_hold (int i, float x, float y) { engine->heldX.store (x); engine->heldY.store (y); engine->held.store (i); }

// The order of the knobs is in engine.js too. The lists and the hundredths are PluginProcessor.cpp's.
EXPORT void web_wash (int n, double bpm, double ppq)
{
    static constexpr double chops[] { 0, 2, 1, 0.5, 1.0 / 3, 0.25, 0.125 }, turns[] { 0, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125 }, irons[] { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 }, cycles[] { 0, 4, 8, 16, 32 };
    const auto pick = [] (int i) { return (int) (knobs[i] + 0.5f); }; const auto part = [] (int i) { return knobs[i] * 0.01f; };
    wash::Controls c; c.programme = pick (0); c.chopBeats = chops[pick (1)]; c.turnBeats = turns[pick (2)]; c.rpm = knobs[3]; c.ironBeats = irons[pick (4)]; c.cycleBars = cycles[pick (5)]; c.pocket = (wash::Pocket) pick (6); c.load = pick (7);
    c.water = part (8); c.heat = knobs[9]; c.suds = part (10); c.softener = part (11); c.gravity = part (12); c.fresh = part (13); c.iron = part (14); c.insideOut = part (15); c.colourRun = part (16); c.fade = part (17); c.wobble = part (18);
    c.length = part (19); c.pocketLevel = part (20); c.width = part (21); c.mix = part (22); c.levelDb = knobs[23]; c.peg = knobs[24] * wash::kPi / 180; c.door = knobs[25] > 0.5f;
    wash::Host h; h.known = h.playing = h.hasPpq = true; h.bpm = bpm; h.ppq = ppq; engine->process (inL, inR, outL, outR, n, c, h);
}
static float* sound; EXPORT float* web_sound() { return sound; }
EXPORT void web_wear (int n)   // the first n samples of web_sound
{
    auto& e = *engine; if (e.ctl.door) return;
    const auto wasStart = e.fragStart; const float low = e.lowE, mid = e.midE, high = e.highE; float a = 0, b = 0; e.fragStart = e.now; e.lowE = e.midE = e.highE = 0;   // written just ahead of what is being recorded, which has not got there yet
    for (int i = 0; i < n; ++i) { const float v = sound[i]; for (auto& r : e.ring) r[(size_t) ((e.now + i) & e.mask)] = v; a += e.kLow * (v - a); b += e.kHigh * (v - b); const float hi = v - b, m = v - a - hi; e.lowE += a * a; e.highE += 14 * hi * hi; e.midE += 4 * m * m; }
    e.wear (n); e.fragStart = wasStart; e.lowE = low; e.midE = mid; e.highE = high;
}
EXPORT void web_look()
{
    if (! engine->look (pic)) return;
    float* p = shown; const auto put = [&p] (float v) { *p++ = v; };
    for (float v : { pic.angle, pic.omega, pic.water, pic.foam, pic.shakeX, pic.shakeY, pic.flung, pic.gees, pic.rpm, pic.pegGlow, pic.phase, pic.in, pic.out, (float) pic.garments }) put (v);
    const auto thing = [&] (const wash::Picture::Thing& t) { for (float v : { (float) t.live, (float) t.garment, (float) t.insideOut, (float) t.kind, (float) t.colour, (float) t.stain, t.x, t.y, t.r, t.angle, t.wet, t.life, t.glow, t.size, (float) (t.id & 0xfffff) }) put (v); };
    for (const auto& t : pic.body) thing (t);
    for (const auto& t : pic.line) thing (t);
    for (const auto& b : pic.bubble) { put (b.live); put (b.x); put (b.y); put (b.r); }
}
static void web_sound_room() { sound = new float[48000]; }
