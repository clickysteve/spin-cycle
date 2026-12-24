// Checks on the drum and the engine, with no plugin around them.
//   build/EngineTests [physics | programmes <i> <of> | behaviour | rates]     no words: everything. tools/check.sh runs the parts side by side
#include "WashEngine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace wash;

static int bad = 0;
static void check (bool ok, const char* what) { printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); bad += ! ok; }

struct Take { std::vector<float> l, r; };
static Take beat (double sr, double secs, double bpm = 120)
{   // kick, snare, hats, and a bit of a tune
    Take t; const int n = (int) (sr * secs); t.l.resize ((size_t) n); t.r.resize ((size_t) n); Dice d;
    for (int i = 0; i < n; ++i)
    {
        const double b = i / sr * bpm / 60, half = std::fmod (b, 0.5) * 60 / bpm, k = std::fmod (b, 1.0) * 60 / bpm, s = std::fmod (b + 1, 2.0) * 60 / bpm, q = std::fmod (b, 0.75) * 60 / bpm;
        const double hz = std::array<double, 4> { 220, 261.6, 329.6, 196 }[(size_t) std::fmod (b, 4.0)];
        const float v = (float) (0.7 * std::sin (2 * M_PI * (50 * k + 4 * (1 - std::exp (-k * 30)))) * std::exp (-k * 9) + 0.4 * d.both() * std::exp (-s * 18) + 0.15 * d.both() * std::exp (-half * 60) + 0.2 * std::sin (2 * M_PI * hz * i / sr) * std::exp (-q * 7));
        t.l[(size_t) i] = v; t.r[(size_t) i] = v * 0.9f;
    }
    return t;
}
static Take wash_ (WashEngine& e, const Take& in, const Controls& c, double sr, int block, double bpm = 120, bool playing = true)
{
    Take o; o.l.resize (in.l.size()); o.r.resize (in.l.size()); Host h; h.known = h.hasPpq = true; h.playing = playing; h.bpm = bpm;
    for (size_t at = 0; at < in.l.size(); at += (size_t) block)
    {
        h.ppq = playing ? (double) at / sr * bpm / 60 : 0; const int n = (int) std::min (in.l.size() - at, (size_t) block);
        e.process (in.l.data() + at, in.r.data() + at, o.l.data() + at, o.r.data() + at, n, c, h);
    }
    return o;
}
static double rms (const Take& t, size_t from = 0) { double s = 0; for (size_t i = from; i < t.l.size(); ++i) s += t.l[i] * t.l[i] + t.r[i] * t.r[i]; return std::sqrt (s / (2.0 * (double) (t.l.size() - from))); }
static double peak (const Take& t) { double p = 0; for (size_t i = 0; i < t.l.size(); ++i) p = std::max ({ p, (double) std::abs (t.l[i]), (double) std::abs (t.r[i]) }); return p; }
static bool finite (const Take& t) { for (size_t i = 0; i < t.l.size(); ++i) if (! std::isfinite (t.l[i] + t.r[i])) return false; return true; }

static void physics()
{
    // Below 61 rpm things fall. Above it they stick.
    const auto run = [] (float rpm, float gravity) { Drum d; for (int i = 0; i < 8; ++i) { auto& b = d.bodies[(size_t) i]; b.live = true; b.x = 0.5f * std::sin ((float) i); b.y = 0.5f * std::cos ((float) i * 2); b.r = 0.2f; }
        Weather w; w.omega = rpm * kTwoPi / 60; w.gravity = kEarth * gravity; int lands = 0; float y = 0, stuck = 0; const int n = 750 * 20;
        for (int i = 0; i < n; ++i) { d.step (1 / 750.0f, w); if (i < n / 2) continue; for (int k = 0; k < d.numHits; ++k) lands += d.hits[(size_t) k].type == Hit::landed; for (auto& b : d.bodies) if (b.live) { y += b.y; stuck += b.onWall; } }
        return std::array<float, 3> { lands / 10.0f, y / (4.0f * n), stuck / (4.0f * n) }; };
    for (float rpm : { 0.0f, 10.0f, 30.0f, 45.0f, 55.0f, 65.0f, 80.0f, 120.0f, 400.0f, 1200.0f }) { const auto a = run (rpm, 1); printf ("      %4.0f rpm: %5.1f landings/s, average height %+.2f, on the wall %3.0f%%\n", rpm, a[0], -a[1], a[2] * 100); }
    check (run (0, 1)[1] > 0.3f && run (0, 1)[0] < 0.5f, "still: everything lies in the bottom");
    check (run (50, 1)[0] > 2, "50 rpm: things tumble");
    check (run (400, 1)[2] > 0.95f && run (400, 1)[0] < 0.5f && std::abs (run (400, 1)[1]) < 0.3f, "400 rpm: everything sticks to the wall");
    check (run (30, 0.16f)[2] > run (30, 1)[2], "on the Moon, things stick at lower speeds");
}

int main (int argc, char** argv)
{
    const auto part = [&] (const char* name) { return argc < 2 || std::strcmp (argv[1], name) == 0; };
    const int which = argc > 3 ? std::atoi (argv[2]) : 0, of = argc > 3 ? std::max (1, std::atoi (argv[3])) : 1;
    if (part ("physics")) physics();
    const double sr = 48000; const auto in = beat (sr, 16);
    if (part ("programmes")) for (int p = 0; p < kProgrammes; ++p)
        for (int stage = 0; stage < 3; ++stage)
        {
            if (p % of != which) continue;
            WashEngine e; e.prepare (sr); Controls c; c.programme = p; c.mix = 1; if (stage == 1) { c.water = 0.8f; c.suds = 0.8f; c.softener = 0.7f; } if (stage == 2) { c.turnBeats = 0.25; c.iron = 1; c.pocket = Pocket::brick; c.colourRun = 1; c.insideOut = 1; c.fade = 0.5f; c.heat = 90; c.wobble = 1; }
            const auto t0 = std::chrono::steady_clock::now(); const auto o = wash_ (e, in, c, sr, 512); const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            char s[160]; snprintf (s, sizeof s, "%-11s %-7s rms %.3f peak %.2f, cpu %.1f%%", programmes()[(size_t) p].name, stage == 0 ? "plain" : stage == 1 ? "soapy" : "extreme", rms (o, 48000), peak (o), took / 16 * 100);
            check (finite (o) && peak (o) <= 1.001 && rms (o, 48000) > 0.012, s);
        }
    if (part ("behaviour")) {
    {   Controls c; c.mix = 1; c.programme = 0; WashEngine a, b; a.prepare (sr); b.prepare (sr); const auto x = wash_ (a, in, c, sr, 512), y = wash_ (b, in, c, sr, 37); double d = 0; for (size_t i = 0; i < x.l.size(); ++i) d = std::max (d, (double) std::abs (x.l[i] - y.l[i])); printf ("      worst difference %.2g\n", d); check (d < 1e-4, "the same at any block size"); }
    {   Controls c; c.mix = 0; WashEngine e; e.prepare (sr); const auto o = wash_ (e, in, c, sr, 256); double d = 0; for (size_t i = 0; i < o.l.size(); ++i) d = std::max (d, (double) std::abs (o.l[i] - in.l[i])); check (d < 1e-5, "mix at 0% is the input, untouched"); }
    {   // locked: goes on for ever after the input stops. Unlocked: finishes.
        for (bool door : { true, false })
        {
            WashEngine e; e.prepare (sr); Controls c; c.mix = 1; wash_ (e, beat (sr, 8), c, sr, 512); c.door = door; Take none; none.l.assign ((size_t) sr * 30, 0); none.r = none.l; const auto o = wash_ (e, none, c, sr, 512); const double tail = rms (o, (size_t) sr * 25);
            check (door ? tail > 0.01 : tail < 1e-5, door ? "door locked: still going half a minute later" : "door open: finishes when the sound does");
            if (door) { const auto p = wash_ (e, none, c, sr, 512, 120, false); check (rms (p, (size_t) sr * 5) < 1e-5, "door locked, song stopped: waits"); 
                auto l = e.takeOut(); check (l.size() == 9, "the load can be taken out for the project file"); WashEngine f; f.prepare (sr); f.putIn (std::make_unique<Laundry> (l)); const auto q = wash_ (f, none, c, sr, 512); check (rms (q, (size_t) sr * 20) > 0.01, "and put back"); }
        }
    }
    {   // ironed flat: onsets on the sixteenths
        WashEngine e; e.prepare (sr); Controls c; c.mix = 1; c.iron = 1; c.suds = 0; c.water = 0; c.wobble = 0; Take clicks; clicks.l.assign ((size_t) sr * 20, 0); for (size_t i = 0; i < clicks.l.size(); i += 6000) for (size_t k = 0; k < 400; ++k) clicks.l[i + k] = 0.8f * std::exp (-(float) k / 60) * std::sin ((float) k * 0.4f); clicks.r = clicks.l; c.chopBeats = 0.25;
        const auto o = wash_ (e, clicks, c, sr, 512); int on = 0, off = 0; float before = 0; for (size_t i = (size_t) sr; i < o.l.size(); i += 48) { float m = 0; for (size_t k = 0; k < 48; ++k) m = std::max (m, std::abs (o.l[i + k]) + std::abs (o.r[i + k])); if (m > 0.08f && before < 0.02f) { const size_t w = i % 6000; (w < 1300 || w > 5700 ? on : off)++; } before = m; }
        printf ("      %d on the grid, %d off it\n", on, off); check (on > 40 && off * 12 < on, "ironing at 100% puts everything on the grid");
    }
    }
    if (part ("rates")) for (double rate : { 44100.0, 96000.0, 192000.0 }) { WashEngine e; e.prepare (rate); Controls c; c.mix = 1; c.cycleBars = 4; c.programme = 9; const auto o = wash_ (e, beat (rate, 10), c, rate, 1024); char s[80]; snprintf (s, sizeof s, "whole cycle at %.0f Hz, rms %.3f", rate, rms (o)); check (finite (o) && rms (o) > 0.01, s); }
    printf (bad ? "\n%d FAILED\n" : "\nall good\n", bad); return bad ? 1 : 0;
}
